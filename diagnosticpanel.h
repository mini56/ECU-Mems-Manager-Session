#ifndef DIAGNOSTICPANEL_H
#define DIAGNOSTICPANEL_H

#include <QWidget>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include "rosco.h"
#include "mems16na_session_evidence.h"
#include "mems217_passive.h"
#include "mems222_sensor_observation.h"
#include <QElapsedTimer>
#include "mems2jworkshop.h"

class MEMSInterface;
class QLabel;
class QPushButton;
class QTableWidget;
class QPlainTextEdit;

class DiagnosticPanel : public QWidget
{
    Q_OBJECT
public:
    explicit DiagnosticPanel(QWidget *parent = nullptr);
    void setTestBookWorker(MEMSInterface *worker){m_testBookWorker=worker;}
    static QString workshopTitle();
    static QStringList workshopCatalog(const QString &group);
    static QString workshopEvidenceNote(const QString &group,int selected);
    QString workshopLiveGroup() const;
    bool workshopReady(const QString &group) const;
    enum class WorkshopState { NotTested=0, Running=1, Conform=2, Incomplete=3, Fault=4 };
    static WorkshopState finalizeWorkshopState(WorkshopState state,bool sameSession,bool interrupted){
        if(!sameSession||interrupted||state==WorkshopState::NotTested||state==WorkshopState::Running)return WorkshopState::Incomplete;
        return state;
    }
    // DDBR2907 one-letter orders with proven DDBR8002 dependency K.
    static int guidedKOrderId(int index){
        switch(index){case 4:return 19;case 13:return 22;case 1:return 23;case 12:return 35;case 10:return 36;default:return 0;}
    }
    static QString guidedKOrder(int index){
        const int id=guidedKOrderId(index);
        const QString mask=QStringLiteral("BKKBBBBBBKBBBBBBKKKKKKKKLLLLLZLJJJKKKKKJJZZZKNZJ");
        if(id<=0||id>mask.size()||mask.at(id-1)!=QLatin1Char('K'))return {};
        QString order(id,QLatin1Char('0'));order[id-1]=QLatin1Char('A');
        return order;
    }
    static WorkshopState guidedWorkshopState(WorkshopState child,bool prerequisitesQualified){
        if(child==WorkshopState::Fault)return WorkshopState::Fault;
        return child==WorkshopState::Conform&&prerequisitesQualified?WorkshopState::Conform:WorkshopState::Incomplete;
    }
    struct WorkshopResult {
        WorkshopState state=WorkshopState::Incomplete;
        QStringList details;
    };
    WorkshopResult runWorkshopTest(const QString &group,int selected);
    void updateData(const mems_data *data, const Mems16Na::SessionEvidence *na = nullptr);
    void endNaSession();
    void showOfflinePresentation(const QString &family);
    bool clearRecordedAnomalies();
    void invalidateCoolantTest(bool connectionLost=true);
    void update2JData(const QVariantMap &values, const QStringList &faults,
                      const QString &family = QStringLiteral("MEMS 2J"),
                      const Mems16Na::SessionEvidence *ordinaryEvidence = nullptr);
    void setEcuId(const QByteArray &id);
    void refreshFaultTextColors();
    // The IA consumes the same decoded evidence, not a competing set of diagnostic rules.
    QString formattedDiagnosticReport() const;
    QString naDiagnosticReport() const { return m_coolantFresh.isValid()&&m_coolantFresh.elapsed()<=3000&&m_naEvidence.identifiedProfile()?buildNaReport():QString(); }
    QString structuredDiagnosticReport() const { return m_showing2J&&diagnosticFresh()?buildReport():QString(); }
    QString receivedDiagnosticReport() const { return diagnosticFresh()?buildReport():QString(); }

private slots:
    void exportReport();

private:
    QLabel *m_status;
    QLabel *m_score;
    QTableWidget *m_checks;
    QPlainTextEdit *m_report;
    QPushButton *m_export;
    QPushButton *m_testBook;
    void runTestBookSensor();
    void dispatchWorkshopTest(int selected,const QString &expected);
    void runTestBookThrottleSweep();
    void runTestBookLegacyBattery(const QString &title);
    void runTestBookActive(int kind,const QString &title,QString *selfTestCode=nullptr);
    void runTestBookValveClicks(const QString &title,bool purge=false,bool acoustic=false);
    void runTestBookSwitch(bool ignition,const QString &title,bool timedIgnitionCycle=false);
    void runTestBookCurrent(const QString &title,int fixedOutput=-1,int inheritedProfile=-1);
    void runTestBookElectrical(int kind,const QString &title,bool *batteryPassed=nullptr);
    void runTestBookIdleCorrection(const QString &title);
    void runTestBookIdleWorkshop(bool adjustment,const QString &title,int chainProfile=-1);
    MEMSInterface *m_testBookWorker=nullptr;
    Mems16Na::SessionEvidence m_naEvidence;
    Mems16Na::SessionEvidence m_observationIdentity;
    void checkObservationIdentity(const Mems16Na::SessionEvidence *evidence);
    Mems217::Observation m_passive;
    Mems222::Observation m_sensorObservation;
    // Raw observations remain available without a firmware-specific interpretation.
    Mems222::Range m_receivedSensors[6];
    void resetReceivedSensors();
    QString receivedSensorRange(int index) const;
    void addSensorObservations();
    QElapsedTimer m_coolantFresh;
    bool m_coolantConnected=false;
    void resetCoolantTest();
    void addPassiveChecks();
    void rebuildNa(const mems_data &d);
    void restoreNaChecksStyle();
    QString m_naOriginalChecksStyle;
    bool m_naStyleActive = false;
    QString buildNaReport() const;
    mems_data m_last{};
    bool m_haveData = false;
    bool m_showing2J = false;
    QString m_structuredEcuName = QStringLiteral("MEMS 2J");
    Mems2JWorkshop::StartHistory m_workshopStart;
    QVariantMap m_mems2jValues;
    QStringList m_mems2jFaults;
    QByteArray m_ecuId;

    void rebuild(const mems_data &d);
    void rebuildStructured(bool offline=false);
    bool diagnosticFresh() const;
    void refreshExportButton();
    void captureReport(const QString &technical);
    QString m_reportOriginDirectory,m_reportAppendixTitle,m_reportStaleText;
    void addCheck(const QString &name, const QString &value,
                  const QString &state, const QString &advice,const QString &reportKey=QString());
    QString buildReport() const;
    static QString hexByte(quint8 v);
};

#endif
