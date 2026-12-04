#include "rawpage.h"
#include "applicationvisualstyle.h"
#include "faulttextpresentation.h"
#include <QApplication>
#include <QFont>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QSizePolicy>
#include <QScrollArea>
#include <QDateTime>
#include "i18n.h"
#include "mems_structured_sample_qt.h"
#include <QWidget>
#include <QtMath>

// The raw 7D/80 page owns its text colours in both themes. The grid
// layout and typography do not change when the theme is switched.
static void applyRawLabelColor(QLabel *label,bool dark)
{
    const QString name=label->objectName();
    const bool header=name.startsWith(QStringLiteral("header_")) ||
                      name.startsWith(QStringLiteral("Aheader_"));
    const QString color=header?QStringLiteral("#ff9828"):
        label->property("ecuConfirmedFaultText").toBool()?FaultTextPresentation::orange(dark).name():
        dark?QStringLiteral("#ffffff"):QStringLiteral("#202936");
    const QString style=QStringLiteral("color:%1;background:transparent;border:0;font-weight:%2;")
        .arg(color).arg(header?700:400);
    if(label->styleSheet()!=style)label->setStyleSheet(style);
}

void applyRawDataVisualTheme(QWidget *page,bool dark)
{
    if(!page)return;
    for(const char *id:{"raw_1","raw_2"})
        if(auto *block=page->findChild<QWidget*>(QString::fromLatin1(id)))
            for(auto *label:block->findChildren<QLabel*>())applyRawLabelColor(label,dark);
}

void setRawFaultText(QWidget *page,const QStringList &rawIds)
{
    if(!page)return;
    const bool dark=FaultTextPresentation::darkTheme();
    for(const char *id:{"raw_1","raw_2"}){
        auto *block=page->findChild<QWidget*>(QString::fromLatin1(id));
        auto *grid=block?qobject_cast<QGridLayout*>(block->layout()):nullptr;
        if(!grid)continue;
        for(int row=1;row<grid->rowCount();++row){
            auto *rawItem=grid->itemAtPosition(row,2);
            auto *raw=rawItem?qobject_cast<QLabel*>(rawItem->widget()):nullptr;
            const bool fault=raw&&rawIds.contains(raw->objectName());
            for(int col=1;col<4;++col){
                auto *cell=grid->itemAtPosition(row,col);
                auto *label=cell?qobject_cast<QLabel*>(cell->widget()):nullptr;
                if(label&&label->property("ecuConfirmedFaultText").toBool()!=fault){
                    label->setProperty("ecuConfirmedFaultText",fault);
                    applyRawLabelColor(label,dark);
                }
            }
        }
    }
}

// Raw 2J bytes share the two existing data grids. A child layout holds
// arbitrarily many additional rows without repurposing legacy widgets.
static void set2JScroll(QWidget *page,bool active)
{
    for(QWidget *parent=page->parentWidget();parent;parent=parent->parentWidget())
        if(auto *scroll=qobject_cast<QScrollArea*>(parent)){
            if(scroll->widget()!=page)continue;
            scroll->setVerticalScrollBarPolicy(active?Qt::ScrollBarAsNeeded:Qt::ScrollBarAlwaysOff);
            break;
        }
}
void clearRawData2JBytes(QWidget *page)
{
    if(!page||!page->property("session2JRawRows").toBool())return;
    page->setProperty("session2JRawRows",false);
    for(const char *id:{"raw_1","raw_2"}){
        if(auto *block=page->findChild<QWidget*>(QString::fromLatin1(id))){
            if(auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly))panel->hide();
            for(auto *label:block->findChildren<QLabel*>())
                if(label->property("session2JUnusedRaw").toBool()){
                    label->setProperty("session2JUnusedRaw",false);
                    label->show();
                }
        }
    }
    set2JScroll(page,false);
    fitRawDataPage(page);
}
void updateRawData2JBytes(QWidget *page,const QVariantMap &values,bool offline)
{
    if(!page)return;
    page->setProperty("session2JRawRows",true);
    set2JScroll(page,true);
    const auto rows=offline?MemsStructuredSample::catalogue2JDisplayRows():MemsStructuredSample::received2JDisplayRows(values,QDateTime::currentMSecsSinceEpoch());
    const int half=(rows.size()+1)/2;
    int index=0,which=0;
    for(const char *id:{"raw_1","raw_2"}){
        auto *block=page->findChild<QWidget*>(QString::fromLatin1(id));
        auto *grid=block?qobject_cast<QGridLayout*>(block->layout()):nullptr;
        if(!grid)continue;
        auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly);
        if(!panel){
            panel=new QWidget(block);
            panel->setObjectName(QStringLiteral("structured2JBytes"));
            auto *layout=new QGridLayout(panel);
            layout->setContentsMargins(0,0,0,0);
            layout->setHorizontalSpacing(10);layout->setVerticalSpacing(1);
            layout->setColumnStretch(0,1);layout->setColumnStretch(1,6);
            layout->setColumnStretch(2,2);layout->setColumnStretch(3,3);
            grid->addWidget(panel,grid->rowCount(),0,1,4);
        }
        // Unused legacy placeholders are not ECU data. Keep the widgets
        // intact and restore them when the active protocol changes.
        for(int row=1;row<grid->rowCount();++row){
            auto *item=grid->itemAtPosition(row,1);
            auto *description=item?qobject_cast<QLabel*>(item->widget()):nullptr;
            if(!description)continue;
            const bool unused=description->text()==QStringLiteral("--");
            for(int col=0;col<4;++col){
                auto *cell=grid->itemAtPosition(row,col);
                if(auto *label=cell?qobject_cast<QLabel*>(cell->widget()):nullptr){
                    label->setProperty("session2JUnusedRaw",unused);
                    label->setVisible(!unused);
                }
            }
        }
        auto *layout=qobject_cast<QGridLayout*>(panel->layout());
        const int n=which++==0?half:rows.size()-half;
        if(layout->count()!=n*4){
            while(auto *item=layout->takeAt(0)){delete item->widget();delete item;}
            for(int row=0;row<n;++row)for(int col=0;col<4;++col){
                auto *label=new QLabel(panel);
                label->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);
                layout->addWidget(label,row,col);
            }
        }
        for(int row=0;row<n;++row){
            const auto &entry=rows.at(index++);
            const QString interpreted=entry.refused?I18n::text(29000):
                (!entry.translationKey.isEmpty()&&(entry.hex==QStringLiteral("Oui")||entry.hex==QStringLiteral("Non"))
                    ?I18n::mems2JAdditionalText(entry.hex):entry.hex);
            const QString address=entry.address.section(QLatin1Char(' '),0,0);
            const QString offset=entry.address.section(QLatin1Char(' '),1);
            const QString text[]={address,entry.description.isEmpty()?I18n::text(29063).arg(offset.isEmpty()?entry.address:offset):I18n::mems2JAdditionalLabel(entry.translationKey,entry.description),
                entry.received,offline?QStringLiteral("--"):entry.current?interpreted:interpreted+QStringLiteral(" — ")+I18n::text(2974001)};
            QString tip=I18n::text(29062).arg(entry.address)+QStringLiteral("\n")+entry.received;
            if(entry.at>0)tip+=QStringLiteral("\n")+QDateTime::fromMSecsSinceEpoch(entry.at).toString(QStringLiteral("dd/MM/yyyy HH:mm:ss.zzz"));
            if(offline){
                if(!entry.documentaryUnit.isEmpty()&&entry.documentaryUnit!=QStringLiteral("0/1"))
                    tip+=QStringLiteral("\n")+entry.documentaryUnit;
                tip+=QStringLiteral("\n")+I18n::text(29048);
            }
            else if(!entry.current)tip+=QStringLiteral("\n")+I18n::text(2974001);
            for(int col=0;col<4;++col){
                auto *label=qobject_cast<QLabel*>(layout->itemAtPosition(row,col)->widget());
                if(label->text()!=text[col])label->setText(text[col]);
                if(label->toolTip()!=tip)label->setToolTip(tip);
                if(col==1)label->setProperty("sessionRawStaticHelp",tip);
            }
        }
        panel->setVisible(n>0);
    }
    fitRawDataPage(page);
}
// The native raw-data page owns both 7D and 80 grids.  Their geometry is
// determined by one layout, not by the fixed coordinates in the legacy .ui.
void fitRawDataPage(QWidget *page)
{
    if (!page) return;
    QWidget *left=page->findChild<QWidget*>(QStringLiteral("raw_1"));
    QWidget *right=page->findChild<QWidget*>(QStringLiteral("raw_2"));
    if (!left || !right) return;

    page->setMinimumSize(0,0);
    page->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);

    QHBoxLayout *body=qobject_cast<QHBoxLayout*>(page->layout());
    if(!body && !page->layout()) {
        body=new QHBoxLayout(page);
        body->setContentsMargins(10,8,10,8);
        body->setSpacing(14);
        body->addWidget(left,1);
        body->addWidget(right,1);
    }
    if(!body) return;

    QGridLayout *leftGrid=qobject_cast<QGridLayout*>(left->layout());
    QGridLayout *rightGrid=qobject_cast<QGridLayout*>(right->layout());
    if(!leftGrid || !rightGrid) return;

    // Both native data pages use one 10pt Segoe UI font.  The grid
    // stretches its rows; font size is not recalculated on window resize.

    for (QWidget *block:{left,right}) {
        block->setMinimumSize(0,0);
        block->setMaximumSize(QWIDGETSIZE_MAX,QWIDGETSIZE_MAX);
        block->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);

        QGridLayout *grid=qobject_cast<QGridLayout*>(block->layout());
        if(!grid)continue;
        grid->setContentsMargins(4,2,4,2);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(1);
        grid->setSizeConstraint(QLayout::SetDefaultConstraint);
        grid->setColumnStretch(0,1);  // Hex position
        grid->setColumnStretch(1,6);  // Description
        grid->setColumnStretch(2,2);  // ECU value
        grid->setColumnStretch(3,3);  // Converted value

        const QFont rowFont=DataPageTypography::body(block->font());
        const int textHeight=QFontMetrics(rowFont).height();
        for(int row=0;row<grid->rowCount();++row){
            auto *item=grid->itemAtPosition(row,0);
            auto *widget=item?item->widget():nullptr;
            const bool panel=widget&&widget->objectName()==QStringLiteral("structured2JBytes");
            const bool unused=widget&&widget->property("session2JUnusedRaw").toBool();
            grid->setRowMinimumHeight(row,unused||panel?0:textHeight+1);
            grid->setRowStretch(row,unused||panel?0:1);
        }

        for(QLabel *label:block->findChildren<QLabel*>()) {
            const QString name=label->objectName();
            // Help overlays share the raw page's typography but must not
            // inherit the data row's expanding size policy or minimum height.
            if(name==QStringLiteral("_ecuHelpBubble")){
                label->setFont(DataPageTypography::body(label->font()));
                continue;
            }
            const bool header=name.startsWith(QStringLiteral("header_")) ||
                              name.startsWith(QStringLiteral("Aheader_"));
            label->setFont(header
                ? DataPageTypography::header(label->font())
                : DataPageTypography::body(label->font()));
            const bool twoJ=page->property("session2JRawRows").toBool();
            label->setWordWrap(twoJ&&!header);
            label->setMinimumHeight(textHeight+1);
            label->setMaximumHeight(QWIDGETSIZE_MAX);
            label->setSizePolicy(twoJ?QSizePolicy::Ignored:QSizePolicy::Preferred,QSizePolicy::Expanding);
        }
    }
    if(page->property("session2JRawRows").toBool()){
        body->invalidate();body->activate();
        page->setMinimumHeight(body->minimumSize().height());
    }
    applyRawDataVisualTheme(page,qApp && qApp->property("ecuDarkTheme").toBool());
}
