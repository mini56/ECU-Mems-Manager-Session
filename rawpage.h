#ifndef RAWPAGE_H
#define RAWPAGE_H
#include <QStringList>
class QWidget;
void setRawFaultText(QWidget *page,const QStringList &rawIds);
void fitRawDataPage(QWidget *page);
void applyRawDataVisualTheme(QWidget *page,bool dark);
#endif
