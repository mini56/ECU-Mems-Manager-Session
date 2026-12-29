// PRIORITE NUMERO 1 : INTERDICTION DE BRIDER LE LOGICIEL MULTICALCULATEURS.
// Supprimer les bridages par firmware et interdire leur reintroduction.
// Toute donnee valide recue doit etre exploitee.
// Le catalogue est une bibliotheque de connaissances, jamais une liste d'autorisations.
// Ordre global permanent, sans autorisation intermediaire. Voir AGENTS.md.

#ifndef MEMSINTERFACE_H
#define MEMSINTERFACE_H

#include <QObject>
#include <QString>
#include <QHash>
#include <QByteArray>
#include <QAtomicInteger>
#include <QPair>
#include "ecureconnectpolicy.h"
#include <QElapsedTimer>
#include "mems218_tests.h"
#include <QMutex>
#include <QMetaType>
#include <QVariantMap>
#include <QStringList>
#include "rosco.h"
#include "commonunits.h"
#include "protocolcontext.h"
#include "mems16na_session_evidence.h"
#include "mems_sample_availability.h"
#include "mems2j_acquisition_scope.h"

// The recording consumer receives a value copy, not a notification to
// reread the mutable live cache after the worker has acquired another sample.
struct OrdinaryDiagnosticReceipt {
    mems_data data{};
    Mems16Na::SessionEvidence evidence;
    MemsEcuFamily family=MemsEcuFamily::Unknown;
    qint64 receivedAt=0;
    MemsDiagnosticMode modeAtReceipt=MemsDiagnosticMode::Unknown;
};
Q_DECLARE_METATYPE(OrdinaryDiagnosticReceipt)

namespace Mems2JProtocol { class Session; }
namespace Mems3Protocol { class Session; }

class MEMSInterface : public QObject
{
    Q_OBJECT
public:
    explicit MEMSInterface(QString device, QObject *parent = 0);
    ~MEMSInterface();

    void setSerialDevice(QString device) { m_deviceName = device; }
    QString getSerialDevice() { return m_deviceName; }
    int getIntervalMsecs();
    bool isConnected();
    // GUI owner calls this only before an accepted new connection request.
    void prepareConnectionRequest() { m_disconnectRequested.storeRelease(0); }
    // New manual connection: bounded RAM recovery burst, using the existing
    // reconnect limit. Only a productive RAM sweep can restore this budget.
    void arm2JRamRecovery() {
        m_ramRecoveryManualReset.storeRelease(1);
        m_ramRecoveryAllowance.storeRelease(EcuReconnectPolicy::maxRetries);
    }
    void setDirectMems2J(bool enabled){m_directMems2J.storeRelease(enabled?1:0);}
    // Keep ordinary polling priority independent of supplementary RAM demand.
    // Both flags are published together, and sampled once per 2J cycle.
    void set2JAcquisitionScope(int scope,bool recording){
        m_acquisitionNeeds2J.storeRelease(Mems2JAcquisition::requestedScope(scope,recording));
    }
    void set2JAcquisitionNeeds(bool overviewOnly,bool recording){
        set2JAcquisitionScope(overviewOnly?Mems2JAcquisition::Overview:Mems2JAcquisition::Full,recording);
    }
    int acquisitionNeeds2J() const{return m_acquisitionNeeds2J.loadAcquire();}
    bool supplementaryRam2JRequired() const{const int scope=acquisitionNeeds2J();return scope==Mems2JAcquisition::Overview||(scope&1)!=0;}
    void disconnectFromECU();
    void requestShutdown();
    // Null if no complete legacy sample is available in the current session.
    // The evidence overload can still return an observed partial packet.
    mems_data* getData();
    mems_data* getData(Mems16Na::SessionEvidence *naEvidence);
    QVariantMap mems2jValues(QStringList *faults = nullptr) const;
    QStringList mems2jFaults() const;
    // Last terminal reception: historical only, never a live command interlock.
    QVariantMap lastTerminalEvidence(QString *family=nullptr) const;
    librosco_version getVersion() { return mems_get_lib_version(); }
    void cancelRead();
    MemsEcuFamily ecuFamily() const;
    MemsDiagnosticMode diagnosticMode() const;
    // Thread-safe, GUI may call directly. Only the polling worker sends ECU bytes.
    bool requestInstrumentTest(int action,bool resetOtherActuators=false);
    void cancelInstrumentTest(){m_instrumentCancel.storeRelease(1);}
    int instrumentRequest() const{return m_instrumentRequest.loadAcquire();}
    // Direct thread-safe API: only the 2J polling worker sends these commands.
    // A nonzero token identifies an accepted request, not an ECU ACK.
    quint64 request2JDiscreteTest(quint8 id,bool forcedOn,bool physicalPrecautionsConfirmed);
    quint64 request2JPurgeTest(int hundredthsPercent,bool physicalPrecautionsConfirmed);
    quint64 request2JMaintenanceActuator(quint8 id,int channel,int topology,bool physicalPrecautionsConfirmed);
    // Read-only stopped-engine observation, shares the 2J transaction token.
    quint64 request2JIacObservation();
    // Existing IAC controls: relative +/- one step, or a calibrated slider detent.
    quint64 request2JIacMove(bool relative,int requested,bool physicalPrecautionsConfirmed,const QString &logPath);
    quint64 request2JImmobiliserStatus(const QString &logPath);
    quint64 request2JRomChecksum(bool confirmed);
    quint64 request2JFirmwareBackup();
    quint64 request2JIdleCorrection(int target,bool automaticGearbox,bool confirmed);
    quint64 request2JIdleWorkshop(bool adjustment,bool confirmed,int testSteps=0);
    quint64 request2JWorkshopSwitchRestart(bool timedIgnitionCycle=false,bool linkOnly=false);
    void confirm2JWorkshopSwitchRestart(quint64 token);
    // Existing legacy read-only diagnostic; independent of 2J and 5AS sessions.
    bool legacySignalReadAvailable() const;
    quint64 requestLegacySignalRead();
    quint64 requestLegacyStepperTest(const QString &logPath);
    quint64 requestLegacyTemperatureTest(const QString &logPath);
    quint64 requestLegacyOutputTest(int output,const QString &logPath);
    void cancelLegacySignalRead(quint64 token);
    quint64 request2JImmobiliserAssociation(const QString &logPath);
    quint64 request2JInstrumentExperiment(quint8 id,bool highMode,bool physicalPrecautionsConfirmed);
    quint64 request2JInstrumentCycle(quint8 id,int intervalMs,bool physicalPrecautionsConfirmed);
    void cancel2JDiscreteTest(quint64 token);
    bool instrumentOtherForced() const{return m_instrumentOtherForced.loadAcquire()!=0;}
    // One finite read-only Mode 4 bench probe. A request token prevents stale
    // starts/results from another tab, run or connection.
    quint64 requestMode4BenchProbe();
    void cancelMode4BenchProbe(quint64 token);
    bool instrumentNormalMode() const{return m_connectedState.loadAcquire()!=0 && diagnosticMode()==MemsDiagnosticMode::Normal && m_mappedInjectionRequested.loadAcquire()==0;}

public slots:
    void onParentThreadStarted();
    void onFaultCodesClearRequested();
    void clearLocalRecordedAnomalies();
    void onSaveAdjustmentsRequested();
    void onResetAdjustmentsRequested();
    void onResetECURequested();
    void onStartPollingRequest();
    void onShutdownThreadRequest();
    void onFuelPumpTest();
    void onFuelPumpOn();
    void onFuelPumpOff();
    void onPTCRelayTest();
    void onPTCRelayOn();
    void onPTCRelayOff();
    void onACRelayTest();
    void onACRelayOn();
    void onACRelayOff();
    void onIgnitionCoilTest();
    void onFuelInjectorTest();
    void onIdleAirControlMovementRequest(int desiredPos);
    void on_m_fuel_trim_plusButton_clicked();
    void on_m_fuel_trim_minusButton_clicked();
    void on_m_idle_decay_plusButton_clicked();
    void on_m_idle_decay_minusButton_clicked();
    void on_m_idle_speed_plusButton_clicked();
    void on_m_idle_speed_minusButton_clicked();
    void on_m_ignition_advance_plusButton_clicked();
    void on_m_ignition_advance_minusButton_clicked();
    void on_m_Purge_Valve_TestButton_clicked();
    void on_m_Purge_Valve_OnButton_clicked();
    void on_m_Purge_Valve_OffButton_clicked();
    void on_m_O2Heater_TestButton_clicked();
    void on_m_O2Heater_OnButton_clicked();
    void on_m_O2Heater_OffButton_clicked();
    void on_m_Boost_Valve_TestButton_clicked();
    void on_m_Boost_Valve_OnButton_clicked();
    void on_m_Boost_Valve_OffButton_clicked();
    void on_m_Fan1_TestButton_clicked();
    void on_m_Fan2_TestButton_clicked();
    void on_m_Fan3_TestButton_clicked();
    void on_m_Fan1_OnButton_clicked();
    void on_m_Fan2_OnButton_clicked();
    void on_m_Fan3_OnButton_clicked();
    void on_m_Fan1_OffButton_clicked();
    void on_m_Fan2_OffButton_clicked();
    void on_m_Fan3_OffButton_clicked();
    void on_m_IACMinusButton_clicked();
    void on_m_IACPlusButton_clicked();
    void on_m_AllActuatorsOffButton_clicked();
    void on_interactive_push_button_clicked();
    void onInteractive2JRequested(QByteArray request,bool secure,QString port,int confirmedTopology);
    void onProtocolCommandRequested(quint8 command);
    void onInjectionRamTestRequested();
    void onOverviewLiveModeRequested(bool enabled);
    void onMappedInjectionModeRequested(bool enabled, QString firmwareIdentifier);
    void onMappedInjectionStopRequested();
    void onMappedInjectionRequestState(bool enabled);

signals:
    void dataReady();
    void ordinaryDiagnosticReceipt(OrdinaryDiagnosticReceipt receipt);
    // Short coherent ordinary receipt: only evidence is populated, never
    // the complete legacy structure. Existing structured logging remains.
    void partialOrdinaryDiagnosticReceipt(OrdinaryDiagnosticReceipt receipt);
    void structuredDiagnosticReceipt(QVariantMap values,QString family,QStringList faults=QStringList());
    // Immutable receipt queued before readError/disconnected; never used as a live sample.
    void terminalDiagnosticEvidence(QVariantMap values,QString family);
    // Raw Mode-4 receipt, independent of physical interpretation or active page.
    void mode4DiagnosticEvidence(QVariantMap values);
    void connected();
    void disconnected();
    void readError();
    void ram2JRecoveryRequested();
    void mems2jManualReconnectRequired();
    void mems2jTransportDiagnostic(QString detail);
    void readSuccess();
    void faultCodesClearSuccess();
    void faultClear2JComparisonReady(QVariantMap report);
    void recordedAnomaliesCleared(bool hadHistory);
    void adjustmentsSaveAcknowledged();
    void adjustmentsSaveDiagnostic(QString detail);
    void resetCommandDiagnostic(QString detail);
    void settings2JResult(int outcome);
    void adjustmentsResetSuccess();
    void ECUResetSuccess();
    void failedToConnect(QString dev);
    // Journal only: distinguish configured port from attempted candidates.
    void connectionDetectionFailed(QString configuredPort, QStringList attemptedPorts);
    void interfaceThreadReady();
    void notConnected();
    void gotEcuId(QByteArray id);
    void errorSendingCommand();
    void actuatorTestReply(bool coil,bool received,int reply,QString firmware);
    void actuatorExchangeFinished(int command,bool received,int reply);
    // 1 complete/restored, 2 cancelled/restored, 3 refused, 4 restoration unconfirmed, 5 start failed/restored.
    void instrumentTestResult(int action,int result);
    // Separate start/release ACKs, optional logical states and uncertainty.
    // No electrical confirmation is implied by any field.
    void discrete2JTestFinished(quint64 token,int id,QVariantMap result);
    void firmware2JBackupProgress(quint64 token,int done,int total);
    void idleWorkshop2JObserved(quint64 token,QVariantMap sample);
    void workshopSwitch2JLinkClosed(quint64 token);
    void legacySignalReadFinished(quint64 token,QVariantMap result);
    void legacyStepperTestFinished(quint64 token,QString logPath,QVariantMap result);
    void legacyTemperatureTestFinished(quint64 token,QString logPath,QVariantMap result);
    void legacyOutputTestFinished(quint64 token,QString logPath,QVariantMap result);
    void iac2JJournalReceipt(QString logPath,QVariantMap result);
    void immobiliser2JJournalReceipt(QString logPath,QVariantMap result);
    // Passive B2 readback only, tagged with the existing transaction token.
    void iac2JPositionObserved(quint64 token,int halfSteps);
    void turnO2HeaterOff();
    void fuelPumpTestComplete();
    void ptcRelayTestComplete();
    void acRelayTestComplete();
    void O2HeaterTestComplete();
    void BoostValveTestComplete();
    void PurgeValveTestComplete();
    void Fan1TestComplete();
    void Fan2TestComplete();
    void Fan3TestComplete();
    void moveIACComplete();
    void allActuatorsOffAcknowledged();
    void actuatorOffUnconfirmed(int command);
    void fuel_trim_plus();
    void fuel_trim_minus();
    void idle_decay_plus();
    void idle_decay_minus();
    void idle_speed_plus();
    void idle_speed_minus();
    void ignition_advance_plus();
    void ignition_advance_minus();
    void interactive_mode();
    void interactive2JFinished(int status,QByteArray request,QByteArray response,QByteArray cleanup);
    void protocolResponse(quint8 command, QByteArray response);
    void serialInterfaceDetected(QString portName, QString adapterFamily, QString protocolName);
    void mems19WakeupDiagnostic(QString portName, QString detail);
    void mems2jWakeupDiagnostic(QString portName, QString detail);
    void ecuIdentityDetected(QString description);
    void injectionRamTestFinished(bool success,
                                  quint16 baseRaw,
                                  quint16 correctionRaw,
                                  QString status,
                                  QString log);
    void overviewInjectionReady(double injectionMs);
    void injectionLiveSample(double finalMs,
                             double baseMs,
                             double transientMs,
                             quint16 baseRaw,
                             quint16 transientRaw,
                             quint16 stateRaw,bool transientActive,
                             bool transientRawReceived,bool stateReceived,bool stateKnown);
    void injectionRawSample(quint16 baseRaw,quint16 transientRaw,quint16 stateRaw,
                            bool transientRawReceived,bool stateReceived,bool rpmKnown);
    void mode4RawProbeSample(quint16 address,quint16 value);
    void injectionRpmRefreshRequested();
    void mode4BenchFinished(quint64 token,bool entered,bool normalConfirmed,bool allMappedReads,
                            QVariantMap raw,QString detail);
    void readModeChanged(QString mode);

private:
    mems_data m_data;
    MemsSampleAvailability m_sampleAvailability; // protected by m_dataMutex
    Mems16Na::SessionEvidence m_naSession; // worker-thread only
    Mems16Na::SessionEvidence m_naSnapshot; // protected by m_dataMutex
    mutable QMutex m_dataMutex;
    QVariantMap m_lastTerminalEvidence;
    QString m_lastTerminalFamily;
    void publishTerminalEvidence(QVariantMap values,const QString &family);
    QString m_deviceName;
    mems_info m_memsinfo;
    bool m_stopPolling;
    bool m_shutdownThread;
    bool m_initComplete;
    bool m_serviceLoopRunning;
    bool m_connectionAttemptActive;
    Mems2JProtocol::Session *m_mems2j = nullptr;
    Mems3Protocol::Session *m_mems3 = nullptr;
    QVariantMap m_mems2jValues;
    QStringList m_mems2jFaults;
    bool m_kline19LocalEcho = false;  // Physical cable echo, detected during 0x7C/E9 wake-up.
    // Worker-owned monotonic closure times, by physical port only. Never
    // use this evidence to select a protocol, ECU identity or firmware.
    QHash<QString,QElapsedTimer> m_mems19ClosedAt;
    void closeRoscoSession(bool orderly);
    void noteMems19Closure(const QString &devicePath);
    bool waitMems19QuietLine(const QString &devicePath);
    QAtomicInteger<int> m_disconnectRequested{0};
    QAtomicInteger<int> m_directMems2J{0};
    QAtomicInteger<int> m_acquisitionNeeds2J{1}; // RAM requested, ordinary full plan until GUI demand is known
    QAtomicInteger<int> m_ramRecoveryAllowance{0};
    QAtomicInteger<int> m_ramRecoveryManualReset{0};
    // Worker-owned, one-shot scheduling hint after a RAM-specific closure.
    QString m_ramResumePort;
    QPair<QString,QByteArray> m_ramResumeHint;
    void clearRamResumeHint(){m_ramResumePort.clear();m_ramResumeHint=QPair<QString,QByteArray>{};}
    QAtomicInteger<int> m_shutdownRequested{0};
    QAtomicInteger<int> m_connectedState{0};
    QAtomicInteger<int> m_mappedInjectionRequested{0};
    QAtomicInteger<quint64> m_mode4BenchSequence{0};
    QAtomicInteger<quint64> m_mode4BenchRequest{0};
    QAtomicInteger<int> m_instrumentRequest{0};
    QAtomicInteger<int> m_instrumentCancel{0};
    QAtomicInteger<int> m_instrumentOtherForced{0};
    QAtomicInteger<int> m_instrumentResetAuthorized{0};
    // Protect the request, its token and cancellation as one operation.
    QMutex m_discrete2JMutex;
    quint64 m_discrete2JSequence=0,m_discrete2JToken=0;
    quint8 m_discrete2JId=0;
    int m_purge2JDuty=0;
    int m_instrument2JCycleInterval=0; // protected by m_discrete2JMutex
    int m_maintenance2JChannel=0,m_maintenance2JTopology=0;
    int m_idleCorrection2JTarget=0;
    bool m_iac2JRelative=false;
    int m_iac2JRequested=0;
    int m_idleWorkshop2JSteps=0;
    QString m_iac2JLogPath;
    QString m_immobiliser2JLogPath;
    bool m_discrete2JForcedOn=false,m_discrete2JCancelled=false;
    bool m_workshopSwitch2JClosed=false,m_workshopSwitch2JConfirmed=false,m_workshopSwitch2JTimed=false,m_workshopSwitch2JLinkOnly=false;
    QMutex m_legacySignalMutex;
    quint64 m_legacySignalSequence=0,m_legacySignalToken=0;
    bool m_legacySignalCancelled=false,m_legacyStepperRequested=false,m_legacyTemperatureRequested=false;
    QString m_legacyStepperLogPath;
    int m_legacyOutput=0;
    bool m_instrumentActive=false; // worker only
    QElapsedTimer m_instrumentTimer;
    QAtomicInteger<int> m_ecuFamily{static_cast<int>(MemsEcuFamily::Unknown)};
    QAtomicInteger<int> m_diagnosticMode{static_cast<int>(MemsDiagnosticMode::Unknown)};
    uint8_t m_d0_response_buffer[4];

    void runServiceLoop();
    void service2JDiscreteTest();
    void discardPending2JDiscreteTest();
    void serviceLegacySignalRead(bool engineStopped);
    void discardLegacySignalRead();
    void runMode4BenchProbe(quint64 token);
    bool connectToECU();
    bool openRoscoTransport();
    bool sendRoscoReadCommand(quint8 command,QByteArray *captured=nullptr);
    bool tryRoscoConnect(const QString &devicePath);
    bool performMems19Wakeup(const QString &devicePath, QString *detail = nullptr);
    bool actuatorOnOffDelayTest(actuator_cmd onCmd, actuator_cmd offCmd);
    bool serviceInstrumentTest(const mems_data *sample,qint64 sampleMs);
    bool finishInstrumentTest(int result);
    bool instrumentFamilyMatches(Mems218::InstrumentAction action) const;

    void setEcuFamily(MemsEcuFamily family);
    void setDiagnosticMode(MemsDiagnosticMode mode);
    void resetProtocolContext();
    void bindProtocolContextTracking();
    bool guardedMemsTestActuator(actuator_cmd cmd, uint8_t *data);
    bool guardedMemsMoveIac(uint8_t desiredPos);
    bool guardedClearFaults();
    bool guardedResetCommand(uint8_t command, uint8_t *reply);
    void executeResetCommand(uint8_t command);
    void adjustLearnedSetting2J(uint8_t id,int direction);
    void manageLearnedSettings2J(bool reset);
};

#endif // MEMSINTERFACE_H
