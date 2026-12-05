#ifndef RAWPAGE_H
#define RAWPAGE_H
#include <QStringList>
#include <QVariantMap>
class QWidget;
void setRawFaultText(QWidget *page,const QStringList &rawIds);
void fitRawDataPage(QWidget *page);
QString raw2JTemperatureHelp(const QString &key);
void updateRawData2JBytes(QWidget *page,const QVariantMap &values,bool offline=false);
void clearRawData2JBytes(QWidget *page);
void applyRawDataVisualTheme(QWidget *page,bool dark);
#endif
