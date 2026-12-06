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
#include <QScrollBar>
#include <QPointer>
#include <QTimer>
#include <QEvent>
#include <QResizeEvent>
#include <QDateTime>
#include "i18n.h"
#include "mems_structured_sample_qt.h"
#include "mems2jrowhelp.h"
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

// Per-page lifetime, cleared on disconnection/family or offline/live transition.
class Raw2JPresentationState : public QObject {
public:
    explicit Raw2JPresentationState(QWidget *parent):QObject(parent),page(parent){
        setObjectName(QStringLiteral("raw2JPresentationState"));
        parent->installEventFilter(this);
        for(const char *id:{"raw_1","raw_2"})
            if(auto *block=parent->findChild<QWidget*>(QString::fromLatin1(id)))
                block->installEventFilter(this);
    }
    MemsStructuredSample::Stable2JColumns columns;
    bool offline=false;
protected:
    bool eventFilter(QObject *watched,QEvent *event) override{
        Q_UNUSED(watched);
        // A change in content height is already handled by fitRawDataPage.
        // Do not schedule another pass for each such height-only resize.
        const bool changedWidth=event->type()==QEvent::Resize&&
            static_cast<QResizeEvent*>(event)->size().width()!=static_cast<QResizeEvent*>(event)->oldSize().width();
        if(page->property("session2JRawRows").toBool()&&
           (changedWidth||event->type()==QEvent::FontChange||event->type()==QEvent::Show)&&!scheduled){
            scheduled=true;
            QTimer::singleShot(0,this,[this]{
                scheduled=false;
                if(page->property("session2JRawRows").toBool())fitRawDataPage(page);
            });
        }
        return false;
    }
private:
    QWidget *page;
    bool scheduled=false;
};
static Raw2JPresentationState *raw2JState(QWidget *page){
    auto *object=page->findChild<QObject*>(QStringLiteral("raw2JPresentationState"),Qt::FindDirectChildrenOnly);
    return object?static_cast<Raw2JPresentationState*>(object):new Raw2JPresentationState(page);
}
// Raw 2J bytes share the two existing data grids. A child layout holds
// arbitrarily many additional rows without repurposing legacy widgets.
static QScrollArea *rawScroll(QWidget *page){
    for(QWidget *parent=page->parentWidget();parent;parent=parent->parentWidget())
        if(auto *scroll=qobject_cast<QScrollArea*>(parent))
            if(scroll->widget()==page)return scroll;
    return nullptr;
}
static void set2JScroll(QWidget *page,bool active)
{
    if(auto *scroll=rawScroll(page)){
        const auto policy=active?Qt::ScrollBarAlwaysOn:Qt::ScrollBarAlwaysOff;
        if(scroll->verticalScrollBarPolicy()!=policy)scroll->setVerticalScrollBarPolicy(policy);
    }
}
// Preserve the first visible existing row when a new long value expands
// a preceding row. Never follow the bottom of the growing catalogue.
class Raw2JScrollAnchor {
public:
    explicit Raw2JScrollAnchor(QWidget *p,bool active=true):page(p),scroll(rawScroll(p)){
        if(!active||!scroll||!page->isVisible())return;
        if(scroll->verticalScrollBar()->value()<=0)return;
        // Anchor only the description cell of a data row, never a help
        // overlay or a value cell whose alignment can change on wrapping.
        auto inspect=[&](QGridLayout *grid){
            if(!grid)return;
            for(int row=0;row<grid->rowCount();++row){
                auto *item=grid->itemAtPosition(row,1);
                auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
                if(!label||!label->isVisible())continue;
                const int y=label->mapTo(scroll->viewport(),QPoint()).y();
                if(y<=0&&(!anchor||y>top)){anchor=label;top=y;}
            }
        };
        for(const char *id:{"raw_1","raw_2"})
            if(auto *block=page->findChild<QWidget*>(QString::fromLatin1(id))){
                inspect(qobject_cast<QGridLayout*>(block->layout()));
                if(auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly))
                    inspect(qobject_cast<QGridLayout*>(panel->layout()));
            }
    }
    void restore(){
        if(anchor&&scroll&&anchor->isVisible()){
            const int y=anchor->mapTo(scroll->viewport(),QPoint()).y();
            auto *bar=scroll->verticalScrollBar();
            if(y!=top)bar->setValue(bar->value()+y-top);
        }
    }
private:
    QWidget *page;
    QScrollArea *scroll;
    QPointer<QLabel> anchor;
    int top=0;
};
// A 2J receipt must never change the height of a data row. Keep the
// existing cells, and expose any clipped text through the help presenter.
static void sizeFixedRaw2JRows(QGridLayout *grid,int height){
    for(int row=0;row<grid->rowCount();++row){
        auto *first=grid->itemAtPosition(row,0);
        if(first&&first->widget()&&first->widget()->objectName()==QStringLiteral("structured2JBytes"))continue;
        bool shown=false;
        for(int col=0;col<4;++col){
            auto *item=grid->itemAtPosition(row,col);
            auto *label=item?qobject_cast<QLabel*>(item->widget()):nullptr;
            if(label&&!label->isHidden())shown=true;
        }
        const int minimum=shown?height:0;
        if(grid->rowMinimumHeight(row)!=minimum)grid->setRowMinimumHeight(row,minimum);
        grid->setRowStretch(row,0);
    }
}
void clearRawData2JBytes(QWidget *page)
{
    if(!page||!page->property("session2JRawRows").toBool())return;
    page->setProperty("session2JRawRows",false);
    raw2JState(page)->columns.clear();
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
// Preserve the existing public temperature-help entry point.
QString raw2JTemperatureHelp(const QString &key)
{
    if(key==QStringLiteral("coolant_c")||key==QStringLiteral("oil_c")||
       key==QStringLiteral("coolant_acquired_c")||key==QStringLiteral("oil_acquired_c"))
        return Mems2JRowHelp::text(key);
    return {};
}
void updateRawData2JBytes(QWidget *page,const QVariantMap &values,bool offline)
{
    if(!page)return;
    auto *state=raw2JState(page);
    const bool samePresentation=page->property("session2JRawRows").toBool()&&state->offline==offline;
    Raw2JScrollAnchor anchor(page,samePresentation);
    page->setProperty("session2JRawRows",true);
    set2JScroll(page,true);
    const qint64 now=QDateTime::currentMSecsSinceEpoch();
    const auto components=Mems2JRowHelp::reportedComponents(values,now,offline);
    auto rows=offline?MemsStructuredSample::catalogue2JDisplayRows(false):MemsStructuredSample::received2JDisplayRows(values,now,false);
    Mems2JRowHelp::appendFaultOnlyRows(rows,components);
    if(state->offline!=offline){state->columns.clear();state->offline=offline;}
    MemsStructuredSample::updateStable2JColumns(state->columns,rows,{0,0});
    int which=0;
    for(const char *id:{"raw_1","raw_2"}){
        auto *block=page->findChild<QWidget*>(QString::fromLatin1(id));
        auto *grid=block?qobject_cast<QGridLayout*>(block->layout()):nullptr;
        if(!grid)continue;
        auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly);
        if(!panel){
            panel=new QWidget(block);
            panel->setObjectName(QStringLiteral("structured2JBytes"));
            panel->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Minimum);
            auto *layout=new QGridLayout(panel);
            layout->setSizeConstraint(QLayout::SetMinimumSize);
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
                    if(label->property("session2JUnusedRaw").toBool()!=unused)
                        label->setProperty("session2JUnusedRaw",unused);
                    if(label->isHidden()!=unused)label->setVisible(!unused);
                }
            }
        }
        auto *layout=qobject_cast<QGridLayout*>(panel->layout());
        const auto &stable=state->columns.at(which++);
        const int n=stable.size();
        // Keep all existing widgets on ordinary updates. A shorter live packet
        // changes availability, not row identity. Shrink only after reset.
        for(int row=layout->count()/4-1;row>=n;--row){
            for(int col=0;col<4;++col){
                auto *item=layout->itemAtPosition(row,col);
                if(item){auto *widget=item->widget();layout->removeWidget(widget);delete widget;}
            }
            layout->setRowMinimumHeight(row,0);layout->setRowStretch(row,0);
        }
        for(int row=layout->count()/4;row<n;++row)for(int col=0;col<4;++col){
            auto *label=new QLabel(panel);
            label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            layout->addWidget(label,row,col);
        }
        for(int row=0;row<n;++row){
            const auto &entry=stable.at(row);
            const QString interpreted=entry.refused?I18n::text(29000):
                entry.hex.isEmpty()?I18n::text(29002):
                (!entry.translationKey.isEmpty()&&(entry.hex==QStringLiteral("Oui")||entry.hex==QStringLiteral("Non"))
                    ?I18n::mems2JAdditionalText(entry.hex):entry.hex);
            const QString address=entry.address.section(QLatin1Char(' '),0,0);
            const QString offset=entry.address.section(QLatin1Char(' '),1);
            const QString reported=Mems2JRowHelp::reportedFault(entry.translationKey,components);
            const QString text[]={address,entry.description.isEmpty()?I18n::text(29063).arg(offset.isEmpty()?entry.address:offset):I18n::mems2JAdditionalLabel(entry.translationKey,entry.description),
                entry.received,Mems2JRowHelp::withFault(offline?QStringLiteral("--"):entry.received==QStringLiteral("--")?I18n::text(29000):entry.current?interpreted:interpreted+QStringLiteral(" — ")+I18n::text(2974001),reported)};
            // Help is permanent and independent of reception or connection.
            const QString tip=Mems2JRowHelp::text(entry.translationKey);
            const bool fault=!reported.isEmpty()||(entry.current&&Mems2JRowHelp::highlight(entry.translationKey,entry.received,entry.hex,offline));
            for(int col=0;col<4;++col){
                auto *label=qobject_cast<QLabel*>(layout->itemAtPosition(row,col)->widget());
                if(label->text()!=text[col])label->setText(text[col]);
                const bool cellFault=fault&&col!=0;
                if(label->property("ecuConfirmedFaultText").toBool()!=cellFault){
                    label->setProperty("ecuConfirmedFaultText",cellFault);
                    applyRawLabelColor(label,FaultTextPresentation::darkTheme());
                }
                const QString cellTip=col==1?tip:QString();
                if(label->toolTip()!=cellTip)label->setToolTip(cellTip);
                if(col==1&&label->property("sessionRawStaticHelp").toString()!=tip)
                    label->setProperty("sessionRawStaticHelp",tip);
            }
        }
        if(panel->isHidden()==(n>0))panel->setVisible(n>0);
    }
    fitRawDataPage(page);
    anchor.restore();
}
// The native raw-data page owns both 7D and 80 grids.  Their geometry is
// determined by one layout, not by the fixed coordinates in the legacy .ui.
void fitRawDataPage(QWidget *page)
{
    if (!page) return;
    QWidget *left=page->findChild<QWidget*>(QStringLiteral("raw_1"));
    QWidget *right=page->findChild<QWidget*>(QStringLiteral("raw_2"));
    if (!left || !right) return;

    const bool twoJ=page->property("session2JRawRows").toBool();
    Raw2JScrollAnchor anchor(page,twoJ);
    page->setMinimumWidth(0);
    if(!twoJ)page->setMinimumHeight(0);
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
        block->setMinimumWidth(0);
        if(!twoJ)block->setMinimumHeight(0);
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
        // Do not distribute the surplus height of the taller parallel
        // column between the shorter column's rows. Restore the original
        // alignment on return to the historical non-2J grid.
        if(twoJ&&!grid->property("session2JSavedAlignment").isValid()){
            grid->setProperty("session2JSavedAlignment",int(grid->alignment()));
            grid->setAlignment(Qt::AlignTop);
        }else if(!twoJ&&grid->property("session2JSavedAlignment").isValid()){
            grid->setAlignment(Qt::Alignment(grid->property("session2JSavedAlignment").toInt()));
            grid->setProperty("session2JSavedAlignment",QVariant());
        }

        const QFont rowFont=DataPageTypography::body(block->font());
        const int textHeight=QFontMetrics(rowFont).height();
        const int fixedHeight=qMax(24,textHeight+6);
        for(int row=0;row<grid->rowCount();++row){
            auto *item=grid->itemAtPosition(row,0);
            auto *widget=item?item->widget():nullptr;
            const bool panel=widget&&widget->objectName()==QStringLiteral("structured2JBytes");
            const bool unused=widget&&widget->property("session2JUnusedRaw").toBool();
            if(!twoJ||unused)
                grid->setRowMinimumHeight(row,unused||panel?0:textHeight+1);
            grid->setRowStretch(row,unused||panel||twoJ?0:1);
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
            const QFont desired=header?DataPageTypography::header(label->font()):DataPageTypography::body(label->font());
            if(label->font()!=desired)label->setFont(desired);
            if(label->wordWrap())label->setWordWrap(false);
            if(twoJ){
                if(label->minimumHeight()!=fixedHeight||label->maximumHeight()!=fixedHeight)
                    label->setFixedHeight(fixedHeight);
            }else{
                label->setMinimumHeight(textHeight+1);
                label->setMaximumHeight(QWIDGETSIZE_MAX);
            }
            QSizePolicy policy(twoJ?QSizePolicy::Ignored:QSizePolicy::Preferred,
                               twoJ?QSizePolicy::Fixed:QSizePolicy::Expanding);
            policy.setHeightForWidth(false);
            if(label->sizePolicy()!=policy)label->setSizePolicy(policy);
        }
        if(twoJ){
            // Propagate the full nested grid minimum through every layout level.
            // A spanning widget in the outer grid must not be squeezed into a
            // single ordinary row when its catalogue contains dozens of rows.
            if(auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly)){
                auto *extra=qobject_cast<QGridLayout*>(panel->layout());
                if(extra&&!panel->isHidden()){
                    const int count=extra->count()/4;
                    for(int row=0;row<extra->rowCount();++row){
                        if(row>=count)extra->setRowMinimumHeight(row,0);
                        extra->setRowStretch(row,0);
                    }
                    sizeFixedRaw2JRows(extra,fixedHeight);
                    extra->invalidate();
                    const int height=extra->minimumSize().height();
                    panel->setMinimumHeight(height);
                    const int index=grid->indexOf(panel);
                    if(index>=0){int row,col,rs,cs;grid->getItemPosition(index,&row,&col,&rs,&cs);
                        grid->setRowMinimumHeight(row,height);}
                }else{
                    panel->setMinimumHeight(0);
                    const int index=grid->indexOf(panel);
                    if(index>=0){int row,col,rs,cs;grid->getItemPosition(index,&row,&col,&rs,&cs);
                        grid->setRowMinimumHeight(row,0);}
                }
            }
            sizeFixedRaw2JRows(grid,fixedHeight);
            grid->invalidate();
            const int height=grid->minimumSize().height();
            block->setMinimumHeight(height);
        }
    }
    if(twoJ){
        body->invalidate();
        page->setMinimumHeight(qMax(left->minimumHeight(),right->minimumHeight())+
                               body->contentsMargins().top()+body->contentsMargins().bottom());
        body->activate();
        for(auto *block:{left,right}){
            block->layout()->activate();
            if(auto *panel=block->findChild<QWidget*>(QStringLiteral("structured2JBytes"),Qt::FindDirectChildrenOnly))
                if(panel->layout())panel->layout()->activate();
        }
    }
    applyRawDataVisualTheme(page,qApp && qApp->property("ecuDarkTheme").toBool());
    if(twoJ)anchor.restore();
}
