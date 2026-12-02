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
            grid->setRowMinimumHeight(row,textHeight+1);
            grid->setRowStretch(row,1);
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
            label->setWordWrap(false);
            label->setMinimumHeight(textHeight+1);
            label->setMaximumHeight(QWIDGETSIZE_MAX);
            label->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Expanding);
        }
    }
    applyRawDataVisualTheme(page,qApp && qApp->property("ecuDarkTheme").toBool());
}
