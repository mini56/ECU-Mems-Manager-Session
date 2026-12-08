#ifndef ECUPAGES_H
#define ECUPAGES_H
#include <QStringList>
#include <QVariantMap>
#include "rosco.h"
class QMainWindow;
namespace Mems16Na { class SessionEvidence; }
unsigned updateAdditionalErrors(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,int legacy0=-1,int legacy1=-1,int legacy2=-1,int raw0=-1,int raw1=-1,int raw2=-1,int raw3=-1,int raw4=-1,int raw5=-1,const mems_data *received=nullptr);
void updateDtcGroupErrors(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,int legacy0=-1,int legacy1=-1,int legacy2=-1,int raw0=-1,int raw1=-1,int raw2=-1,int raw3=-1,int raw4=-1,int raw5=-1);
void updateErrorDetails(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,const mems_data *received=nullptr);
void updateErrorStructuredFaults(QMainWindow *window,const QString &family,const QStringList &faults,bool received,bool complete,const QVariantMap *values=nullptr,bool offline=false);
void updateGaugeTestAvailability(QMainWindow *window,bool connected,const Mems16Na::SessionEvidence *evidence,const mems_data *received=nullptr);
void update2JActuatorControls(QMainWindow *window,bool show2J,bool connected);
void update2JIdleMonitoring(QMainWindow *window,const QVariantMap &values,bool offline=false);
// Native Errors and Actuators pages; retains the original ECU controls.
void buildEcuControlPages(QMainWindow *window);
#endif
