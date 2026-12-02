#pragma once
#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QTableWidget>

namespace FaultTextPresentation {
// Presentation metadata only. Never reinterpret an ECU byte or change a state.
constexpr int FaultRole=Qt::UserRole+118;
inline QColor orange(bool dark){return QColor(dark?"#ff9828":"#a04a00");}
inline bool darkTheme(){return qApp&&qApp->property("ecuDarkTheme").toBool();}
inline void applyTableColors(QTableWidget *table,const QColor &normal)
{
    // Qt 5 item-level QSS color overrides ForegroundRole. Disable only that
    // color declaration on this table; leave its original font, padding,
    // border, selection, background and geometry rules untouched.
    const QString overrideColor=QStringLiteral("QTableWidget::item{color:none;}");
    if(!table->styleSheet().contains(overrideColor))
        table->setStyleSheet(table->styleSheet()+overrideColor);
    const QColor highlight=orange(darkTheme());
    for(int row=0;row<table->rowCount();++row)
        for(int col=0;col<table->columnCount();++col)
            if(auto *item=table->item(row,col)){
                const QBrush brush(item->data(FaultRole).toBool()?highlight:normal);
                if(item->foreground()!=brush)item->setForeground(brush);
            }
}
}
