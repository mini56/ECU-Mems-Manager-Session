#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include "ecureconnectpolicy.h"
#include <QSet>

#include <QMainWindow>
#include <QThread>
#include <QMessageBox>
#include <QTimer>
#include <QHash>
#include <QTreeWidget>
#include <QCloseEvent>
#include <QWidget>
#include <QByteArray>
#include <QTextEdit>
#include <QLabel>
#include <QMargins>
#include <QStringList>

#include <analogwidgets/manometer.h>
#include <analogwidgets/manometer100.h>
#include <analogwidgets/manometer900.h>
#include <qledindicator/qledindicator.h>
#include "summarytab.h"
#include "diagnosticpanel.h"
#include "optionsdialog.h"
#include "memsinterface.h"
#include "mems16na_received.h"
#include "memslogic.h"
#include "aboutbox.h"
#include "logger.h"
#include "commonunits.h"
#include "helpviewer.h"
#include "scr/ecu/ecumanager.h"

class QMenu;
class QAction;
class QProgressDialog;
namespace Ui
{
class MainWindow;
}


class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    void applyNaFaultLabels(const Mems16Na::SessionEvidence &na,const mems_data *received);
    void applyOrdinaryFaultLabels(const Mems16Na::SessionEvidence &na);
    void clearOfflineEcuPresentation();
    void renderStructuredPresentation(MemsEcuFamily sampleFamily,const QVariantMap &values,
                                      const QStringList &faults,qint64 now,bool offline=false);
    QHash<QObject*,QVariantMap> m_offlineGaugeProperties;
    QHash<QWidget*,bool> m_offlineVisibility;
    QString m_offlineEcu;
    void displayDiagnosticReceipt(MemsEcuFamily sampleFamily,
        Mems16Na::SessionEvidence naEvidence,const mems_data *received,
        const QVariantMap &structuredValues=QVariantMap(),const QStringList &faults=QStringList());
    MEMSLogic *m_memsLogic;
    QThread *m_logicThread;

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    MEMSInterface *memsInterface() const { return m_mems; }
    void refreshConnectionTestAcquisition() { update2JAcquisitionNeeds(); }
    bool isEcuDisconnected() const;
    QString communicationPortForDisplay() const;
    bool requestInteractive2J(const QByteArray &request,bool secure,int confirmedTopology);
    void refreshOfflineEcuPresentation();
    bool showOfflineEcuPresentation(const QString &selection);

public slots:
    void onDataReady();
    void onConnect();
    void onDisconnect();
    void onReadError();
    void onReadSuccess();
    void onFailedToConnect(QString dev);
    void onInterfaceThreadReady();
    void onNotConnected();
    void onEcuIdReceived(QByteArray id);
    void onProtocolResponse(quint8 command, QByteArray response);

    void LambdaMaxOnce();
    void LambdaMinOnce();
    void IACMinOnce();
    void clearRecordedAnomalies();
    void onRecordedAnomaliesCleared(bool workerHadHistory);

    void onFuelPumpTestComplete();
    void onO2HeaterTestComplete();
    void onBoostValveTestComplete();
    void onPurgeValveTestComplete();
    void onACRelayTestComplete();
    void onPTCRelayTestComplete();
    void onFan1TestComplete();
    void onFan2TestComplete();
    void onFan3TestComplete();
    void onMoveIACComplete();
    void onCommandError();
    void onFaultCodeClearComplete();
    void onAdjustmentsResetComplete();
    void onECUResetComplete();

    void onConfirmResetECU();
    void onConfirmResetAdjustments();

signals:
    void offlineEcuPresentationChanged(const QString &selection);
    void requestToStartPolling();
    void requestThreadShutdown();

    void ResetAdjustmentsRequested();
    void ResetECURequested();

    void fuelPumpTest();
    void fuelPumpOn();
    void fuelPumpOff();

    void ptcRelayTest();
    void ptcRelayOn();
    void ptcRelayOff();

    void acRelayTest();
    void acRelayOn();
    void acRelayOff();

    void injectorTest();
    void coilTest();

    void moveIAC(int desiredPos);

    void fuel_trim_plus();
    void fuel_trim_minus();

    void idle_decay_plus();
    void idle_decay_minus();

    void idle_speed_plus();
    void idle_speed_minus();

    void ignition_advance_plus();
    void ignition_advance_minus();

    void Purge_Valve_Test();
    void Purge_Valve_On();
    void Purge_Valve_Off();

    void O2Heater_Test();
    void O2Heater_On();
    void O2Heater_Off();

    void Boost_Valve_Test();
    void Boost_Valve_On();
    void Boost_Valve_Off();

    void Fan1_Test();
    void Fan2_Test();
    void Fan3_Test();

    void Fan1_On();
    void Fan2_On();
    void Fan3_On();

    void Fan1_Off();
    void Fan2_Off();
    void Fan3_Off();

    void OpenIAC();
    void CloseIAC();

    void AllActuators_Off();

    void interactive_mode();
    void requestProtocolCommand(quint8 command);

protected:
    void closeEvent(QCloseEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

private:

    Ui::MainWindow *m_ui;
    bool m_uiShellScheduled = false;
    void setupFirmwareBackupMenu();
    void retranslateFirmwareBackupMenu();
    void startFirmwareBackup();
    void verifyFirmwareBackup();
    QMenu *m_firmwareBackupMenu=nullptr;
    QAction *m_firmwareBackupAction=nullptr,*m_firmwareVerifyAction=nullptr;
    QProgressDialog *m_firmwareBackupProgress=nullptr;
    quint64 m_firmwareBackupToken=0;
    bool m_firmwareBackupCancelRequested=false;
    QString m_firmwareBackupPath;

    QThread *m_memsThread;
    MEMSInterface *m_mems;

    /*
     * Nouveau gestionnaire ECU.
     *
     * MEMSInterface reste présent pour conserver
     * le fonctionnement actuel de l'application.
     */
    ECUManager *m_ecuManager;
    SummaryTab *m_summaryTab;
    DiagnosticPanel *m_diagnosticPanel;
    OptionsDialog *m_options;
    void notifyNewEcuFault();
    QMessageBox *m_pleaseWaitBox;
    HelpViewer *m_helpViewerDialog;

    Logger *m_logger;
    QObject *m_structuredLogReceiver=nullptr;
    QObject *m_iac2JLogReceiver=nullptr;
    QObject *m_legacySignalLogReceiver=nullptr;
    bool m_final2JLogDrain=false;
    bool m_final2JLogError=false;

    QTimer *m_reconnectTimer;
    EcuReconnectPolicy m_reconnectPolicy;
    EcuAcquisitionResume m_legacyResume;
    quint64 m_legacyResumeToken=0;
    QString m_legacyResumeDirectory,m_legacyResumePort;
    QByteArray m_legacyResumeId;
    MemsEcuFamily m_legacyResumeFamily=MemsEcuFamily::Unknown;
    void observeLegacyResume(const OrdinaryDiagnosticReceipt &receipt,bool complete);
    void finishLegacyResume(const QString &result);
    void updateLegacyResumeAfterClosure(EcuReconnectPolicy::Outcome outcome);
    QString m_activeSerialPort; // GUI-thread copy of the confirmed transport port.
    QString m_rawEcuIdText; // D0 identity, independent of the D1 firmware.
    QByteArray m_rawEcuId; // Raw D0 for the confirmed communications log.
    bool m_recordedAnomalyClearPending=false;
    QString m_recordingEcuIdentity; // Preserve the existing legacy recording metadata.
    void startConnectionAttempt(const QString &origin);
    void update2JAcquisitionNeeds(bool recordingOverride=false);
    void handleConnectionOutcome(EcuReconnectPolicy::Outcome outcome,const QString &device=QString());
    bool m_closing = false;
    bool m_interactive2JPending = false;

    Mems16Na::FaultAlertHistory m_faultAlertHistory;
    QSet<QString> m_previousStructuredFaults;
    bool m_previousStructuredFaultsValid=false;
    QVariantMap m_pending2JClearComparison;
    QHash<QLabel*, QStringList> m_naOriginalLabels;
    QHash<QLabel*, QMargins> m_naOriginalMargins;
    QHash<QLabel*, QLabel*> m_naExtraValues;

    bool m_naIdentityTipActive = false;
    QString m_naIdentityTipOriginal;
    void clearNaIdentityStatus();
    void showNaPages(const Mems16Na::SessionEvidence &na,bool documentationOnly=false,const mems_data *received=nullptr);
    void restoreNaPages(bool keep2JRawRows=false);
    void rememberNaLabel(QLabel *label);
    void setDefaultFaultLabels();

    const float mapGaugeMaxPsi = 16.0f;
    const float mapGaugeMaxKPa = 160.0f;

    bool m_actuatorTestsEnabled;
    bool m_iacMovePending=false;
    void finishIacMoveUi();
    bool m_actuatorsOffEnabled;
    bool m_adjustmentsEnabled;

    QTextEdit *m_protocolOutput;
    QLabel *m_protocolModeLabel;

    QHash<TemperatureUnits, QString> *m_tempUnitSuffix;
    QHash<TemperatureUnits, QPair<int, int> > *m_tempRange;
    QHash<TemperatureUnits, QPair<int, int> > *m_tempLimits;
    QHash<TemperatureUnits, QPair<int, int> > *m_airtempRange;
    QHash<TemperatureUnits, QPair<int, int> > *m_airtempLimits;

    void buildSpeedAndTempUnitTables();
    void setupWidgets();
    void refreshConnectionHeader();
    void makeFixedTabsScrollable();

    int convertTemperature(int tempF);
    int convertLambda(int scaleMems);

    void addTreeRoot(QString name, QString description);
    void addTreeChild(
        QTreeWidgetItem *parent,
        QString name,
        QString description
    );

private slots:
    void onExitSelected();
    void onEditOptionsClicked();
    void onHelpContentsClicked();
    void onHelpAboutClicked();

    void onConnectClicked();
    void onDisconnectClicked();
    void onReconnectAttempt();

    void onToggleAlwaysOnTop(bool checked);

    void onSnapshotClicked();
    void onViewCapturesClicked();

    void onStartLogging();
    void onStopLogging();

    void onMoveIACClicked();

    void onTestFuelPumpRelayClicked();
    void onTestFuelPumpOnClicked();
    void onTestFuelPumpOffClicked();

    void onTestACRelayClicked();
    void onOnACRelayClicked();
    void onOffACRelayClicked();

    void onTestPTCRelayClicked();
    void onOnPTCRelayClicked();
    void onOffPTCRelayClicked();

    void setActuatorTestsEnabled(bool enabled);
    void setActuatorsOffEnabled(bool enabled);
    void setAdjustmentsEnabled(bool enabled);

    void on_m_fuel_trim_plusButton_clicked();
    void on_m_fuel_trim_minusButton_clicked();

    void on_m_idle_decay_plusButton_clicked();
    void on_m_idle_decay_minusButton_clicked();

    void on_m_idle_speed_plusButton_clicked();
    void on_m_idle_speed_minusButton_clicked();

    void on_exitButton_clicked();

    void on_m_ignition_advance_plusButton_clicked();
    void on_m_ignition_advance_minusButton_clicked();

    void on_m_idle_air_plusButton_clicked();
    void on_m_idle_air_minusButton_clicked();

    void on_interactive_push_button_clicked();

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
};

class MainWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MainWidget(
        QWidget *parent = nullptr,
        const char *name = nullptr
    );
};

#endif // MAINWINDOW_H
