#include <QThread>
#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QCoreApplication>
#include <QMutexLocker>
#include <string.h>
#ifdef WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <sys/select.h>
#endif
#include "memsinterface.h"
#include "mems16na_live_trace.h"
#include "mems_structured_sample_qt.h"
#include "mems_partial_values.h"
#ifdef MEMS_NATIVE_KLINE_19
#include "mems_raw_decode.h"
#include "mems_independent_read.h"
static bool readIndependentOrdinary(mems_info *info,bool kline,bool localEcho,mems_raw_frames &raw) {
    if(!mems_lock(info))return false;
    const auto read=[&](uint8_t *p,uint16_t n){return mems_read_serial(info,p,n);};
    const auto send=[&](uint8_t command){
        if(!kline)return mems_send_command(info,command);
        uint8_t echo=0;
        if(mems_write_serial(info,&command,1)!=1)return false;
        if(localEcho&&(read(&echo,1)!=1||echo!=command))return false;
        return read(&echo,1)==1&&echo==command;
    };
    const bool complete=MemsIndependent::pair(raw.frame80,raw.frame7d,send,read);
    mems_unlock(info);
    return complete;
}
#endif
#include <QFile>
#include <QFileInfo>
#include "ecucommunicationtraceapp.h"
#include "mems19protocol.h"
#include "mems2jprotocol.h"
#include "mems3protocol.h"
#include "mems222_sensor_observation.h"
#include "testbook2jsensors.h"

/**
 * Constructor. Sets the serial device and measurement units.
 * @param device Name of (or path to) the serial device used to comminucate
 *  with the ECU.
 */
MEMSInterface::MEMSInterface(QString device, QObject * parent):
QObject(parent), m_deviceName(device), m_stopPolling(false), m_shutdownThread(false), m_initComplete(false), m_serviceLoopRunning(false), m_connectionAttemptActive(false)
{
  qRegisterMetaType<OrdinaryDiagnosticReceipt>("OrdinaryDiagnosticReceipt");
  memset(&m_data, 0, sizeof(mems_data));
  memset(m_d0_response_buffer, 0, 4);
  bindProtocolContextTracking();
}

/**
 * Destructor.
 */
MEMSInterface::~MEMSInterface()
{
  delete m_mems2j;
  delete m_mems3;
}

/**
 * Clears the block of fault codes.
 */
void MEMSInterface::clearLocalRecordedAnomalies()
{
    // Executed on the worker thread between complete serial transactions.
    const bool hadHistory=m_naSession.clearRecordedCoolantAnomaly();
    {
        QMutexLocker locker(&m_dataMutex);
        m_naSnapshot.clearRecordedCoolantAnomaly();
    }
    emit recordedAnomaliesCleared(hadHistory);
}

void MEMSInterface::onFaultCodesClearRequested()
{
  // A live 2J/3 QSerialPort session is not a librosco handle.
  // The user explicitly requested fault clearing; connection never does.
  if (!isConnected()) { emit notConnected(); return; }
  if (guardedClearFaults()) emit faultCodesClearSuccess();
  else emit errorSendingCommand();
}

void MEMSInterface::onSaveAdjustmentsRequested()
{
    if (!isConnected()) {
        emit notConnected();
        return;
    }

    const MemsEcuFamily family = ecuFamily();
    if(family==MemsEcuFamily::Mems2J){manageLearnedSettings2J(false);return;}
    if (family != MemsEcuFamily::Rosco13_16 && family != MemsEcuFamily::Mems19) {
        emit errorSendingCommand();
        return;
    }

    // Both legacy transports use SAVE 0x81. The 2026-12-02 MEMS 1.9
    // wire logs show the ACK after 186, 189 and 190 ms from TX.
    // No firmware-specific gate and no automatic retransmission.
    if (!m_initComplete || !mems_is_connected(&m_memsinfo) ||
        diagnosticMode()!=MemsDiagnosticMode::Normal || m_stopPolling) {
        emit errorSendingCommand();
        return;
    }
    constexpr auto saveAdjustments = static_cast<actuator_cmd>(0x81);
    uint8_t reply = 0xff;

    // runServiceLoop() executes this slot through its worker-thread event
    // pump. While this synchronous transaction is running, no new 0x80/0x7D
    // measurement request can consume the late reply to 0x81.
#ifdef WIN32
    const HANDLE port = m_memsinfo.sd;
    COMMTIMEOUTS previousTimeouts = {};
    if (port == nullptr || port == INVALID_HANDLE_VALUE ||
        !GetCommTimeouts(port, &previousTimeouts)) {
        emit adjustmentsSaveDiagnostic(QStringLiteral("SAVE81_LECTURE_TIMEOUT_ECHEC_COMMANDE_NON_ENVOYEE"));
        emit errorSendingCommand();
        return;
    }
    COMMTIMEOUTS saveTimeouts = previousTimeouts;
    // Keep the existing 700 ms SAVE-specific window for both transports.
    // Leave write and interval settings, and every other command, unchanged.
    saveTimeouts.ReadTotalTimeoutMultiplier = 0;
    saveTimeouts.ReadTotalTimeoutConstant = 700;
    if (!SetCommTimeouts(port, &saveTimeouts)) {
        if (!SetCommTimeouts(port, &previousTimeouts))
            m_stopPolling=true;
        emit adjustmentsSaveDiagnostic(QStringLiteral("SAVE81_CONFIGURATION_TIMEOUT_ECHEC_COMMANDE_NON_ENVOYEE"));
        emit errorSendingCommand();
        return;
    }
#endif

    QElapsedTimer transactionTimer;
    transactionTimer.start();
    const bool received = guardedMemsTestActuator(saveAdjustments, &reply);
    const qint64 durationMs = transactionTimer.elapsed();

#ifdef WIN32
    // Always restore the original serial timings before polling resumes.
    if (!SetCommTimeouts(port, &previousTimeouts)) {
        m_stopPolling=true;
        emit adjustmentsSaveDiagnostic(QStringLiteral("SAVE81_RESTAURATION_TIMEOUT_ECHEC"));
    }
#endif

    if (received && reply == 0x00) {
        emit adjustmentsSaveDiagnostic(
            QStringLiteral("SAVE81_ACK_00_DUREE_TRANSACTION_MS=%1").arg(durationMs));
        emit adjustmentsSaveAcknowledged();
    } else {
        const QString response = received
            ? QStringLiteral("%1").arg(reply, 2, 16, QLatin1Char('0')).toUpper()
            : QStringLiteral("ABSENTE");
        // No false modal 'command failed': missing ACK does not prove that
        // the ECU did not save. A failed exchange can leave the serial stream
        // unsynchronised: stop before another request can consume a late byte.
        // A complete nonzero reply is not a missing byte; keep polling then.
        if (!received) m_stopPolling=true;
        emit adjustmentsSaveDiagnostic(
            QStringLiteral("SAVE81_CONFIRMATION_NON_RECUE_DUREE_TRANSACTION_MS=%1_REPONSE=%2")
                .arg(durationMs).arg(response));
    }
}

/**
 * Execute a single historical reset request, synchronously on the serial
 * worker. Preserve the existing command assignments; their physical
 * semantics vary across documented MEMS implementations.
 */
void MEMSInterface::executeResetCommand(uint8_t command)
{
    if (!isConnected()) {
        emit notConnected();
        return;
    }
    const QString tag=command==0x0Fu?QStringLiteral("RESET0F"):QStringLiteral("RESETFA");
    if (!m_initComplete || !mems_is_connected(&m_memsinfo) || m_stopPolling ||
        m_shutdownRequested.loadAcquire()!=0 || m_disconnectRequested.loadAcquire()!=0 ||
        property("injectionRamTestRunning").toBool() ||
        property("mappedInjectionModeActive").toBool() ||
        !MemsProtocolSafety::allowsMutation(ecuFamily(),diagnosticMode(),command)) {
        emit resetCommandDiagnostic(tag+QStringLiteral("_COMMANDE_NON_ENVOYEE"));
        emit errorSendingCommand();
        return;
    }

    // Separate bounded receive windows for the two historical operations.
    // 700 ms is a conservative transaction budget, NOT a measured reset
    // response time. No other serial setting, command or firmware is changed.
    constexpr unsigned resetAdjustmentsTimeoutMs=700;
    constexpr unsigned resetEcuTimeoutMs=700;
#ifdef WIN32
    const HANDLE port=m_memsinfo.sd;
    COMMTIMEOUTS previousTimeouts={};
    if (port==nullptr || port==INVALID_HANDLE_VALUE ||
        !GetCommTimeouts(port,&previousTimeouts)) {
        emit resetCommandDiagnostic(tag+QStringLiteral("_LECTURE_TIMEOUT_ECHEC_COMMANDE_NON_ENVOYEE"));
        emit errorSendingCommand();
        return;
    }
    COMMTIMEOUTS resetTimeouts=previousTimeouts;
    resetTimeouts.ReadTotalTimeoutMultiplier=0;
    resetTimeouts.ReadTotalTimeoutConstant=command==0x0Fu
        ?resetAdjustmentsTimeoutMs:resetEcuTimeoutMs;
    if (!SetCommTimeouts(port,&resetTimeouts)) {
        if (!SetCommTimeouts(port,&previousTimeouts))m_stopPolling=true;
        emit resetCommandDiagnostic(tag+QStringLiteral("_CONFIGURATION_TIMEOUT_ECHEC_COMMANDE_NON_ENVOYEE"));
        emit errorSendingCommand();
        return;
    }
#else
    Q_UNUSED(resetAdjustmentsTimeoutMs)
    Q_UNUSED(resetEcuTimeoutMs)
#endif

    uint8_t reply=0xff;
    QElapsedTimer timer;
    timer.start();
    // The slot runs between polling exchanges; no event pump or retransmit.
    const bool received=guardedResetCommand(command,&reply);
    const qint64 elapsed=timer.elapsed();
#ifdef WIN32
    if (!SetCommTimeouts(port,&previousTimeouts)) {
        m_stopPolling=true;
        emit resetCommandDiagnostic(tag+QStringLiteral("_RESTAURATION_TIMEOUT_ECHEC"));
    }
#endif
    if (received && reply==0x00) {
        emit resetCommandDiagnostic(tag+QStringLiteral("_ACK_00_DUREE_TRANSACTION_MS=%1").arg(elapsed));
        // Historical UI completion means a positive protocol acknowledgement,
        // not independent verification of adaptation values or a physical reboot.
        if (command==0x0Fu)emit adjustmentsResetSuccess();
        else emit ECUResetSuccess();
        return;
    }

    // A missing reply cannot distinguish a completed reset from a failed
    // transaction; stop polling before a late byte can enter the next read.
    // A complete nonzero reply is recorded without claiming success.
    if (!received)m_stopPolling=true;
    const QString response=received?QStringLiteral("%1").arg(reply,2,16,QLatin1Char('0')).toUpper()
        :QStringLiteral("ABSENTE");
    emit resetCommandDiagnostic(tag+QStringLiteral("_CONFIRMATION_NON_RECUE_DUREE_TRANSACTION_MS=%1_REPONSE=%2")
        .arg(elapsed).arg(response));
}

/**
 * Resets all adjustments.
 */
void MEMSInterface::onResetAdjustmentsRequested()
{
    if(ecuFamily()==MemsEcuFamily::Mems2J){manageLearnedSettings2J(true);return;}
    executeResetCommand(0x0Fu);
}

/**
 * Resets complete ECU.
 */
void MEMSInterface::onResetECURequested()
{
    if(ecuFamily()!=MemsEcuFamily::Mems2J){executeResetCommand(0xFAu);return;}
    if(!isConnected()){emit notConnected();return;}
    const auto cancelled=[this](){return m_shutdownRequested.loadAcquire()!=0||m_disconnectRequested.loadAcquire()!=0;};
    if(!m_mems2j||!m_mems2j->isOpen()||m_stopPolling||cancelled()||
       property("injectionRamTestRunning").toBool()||property("mappedInjectionModeActive").toBool()){
        emit errorSendingCommand();return;
    }
    QByteArray reply;
    bool mayHaveSent=false;
    Mems2JProtocol::LearnedResetReadback readback;
    const auto prior=mems2jValues();
    const auto status=m_mems2j->resetLearnedData(cancelled,&reply,&mayHaveSent,&readback);
    using Status=Mems2JProtocol::ReplyStatus;
    const bool acknowledged=status==Status::Positive||status==Status::StoppedPositive;
    const auto after=m_mems2j->values();
    if(MemsStructuredSample::hasNewEvidence(after,prior))publishTerminalEvidence(after,QStringLiteral("MEMS2J"));
    if(acknowledged){
        if(status==Status::StoppedPositive||readback.interrupted)m_stopPolling=true;
        {QMutexLocker locker(&m_dataMutex);m_mems2jValues=after;m_mems2jFaults=m_mems2j->faults();}
        emit resetCommandDiagnostic(QStringLiteral("RESET2J_C9_ACK_71C9_SESSION=%1_613A=%2_6119=%3")
            .arg(readback.sessionLevel).arg(QString::fromLatin1(readback.adaptations.toHex().toUpper()))
            .arg(QString::fromLatin1(readback.faults.toHex().toUpper())));
        if(status==Status::Positive&&!cancelled()&&readback.liveConfirmed()){
            emit resetCommandDiagnostic(QStringLiteral("RESET2J_C9_RELECTURE_CONFORME_ADAPTATIONS_HISTORIQUES"));
            emit ECUResetSuccess();
        }else{
            // ACK is not proof of completed reset. No false success or
            // false assertion that the ECU did not execute the command.
            emit resetCommandDiagnostic(QStringLiteral("RESET2J_C9_ACQUITTE_RELECTURE_NON_CONCLUANTE"));
            if(!cancelled()){
                emit dataReady();
                emit settings2JResult(int(readback.adaptationsLive&&readback.adaptationsAtDefaults()?
                    Mems2JProtocol::LearnedSettingOutcome::ResetAdaptationsConfirmed:
                    Mems2JProtocol::LearnedSettingOutcome::ResetReadbackUnconfirmed));
            }
        }
        return;
    }
    // A missing or malformed ACK after submission is ambiguous; no retry.
    if(m_mems2j->manualReconnectRequiredAfterActuation()||status==Status::StoppedNegative||readback.interrupted)m_stopPolling=true;
    emit resetCommandDiagnostic(Mems2JProtocol::mutationRefused(status,reply)?
        QStringLiteral("RESET2J_C9_REFUS_TERMINAL"):mayHaveSent?
        QStringLiteral("RESET2J_C9_EMISSION_INCERTAINE"):QStringLiteral("RESET2J_C9_NON_EMIS"));
    emit resetCommandDiagnostic(QStringLiteral("RESET2J_C9_CONFIRMATION_NON_RECUE_SESSION=%1_REPONSE=%2").arg(readback.sessionLevel).arg(QString::fromLatin1(reply.toHex().toUpper())));
    if(!cancelled())emit errorSendingCommand();
}

/**
 * Responds to a signal requesting that the idle air control valve be moved.
 */
void MEMSInterface::onIdleAirControlMovementRequest(int desiredPos)
{
  const bool connected=m_initComplete&&mems_is_connected(&m_memsinfo);
  const bool valid=desiredPos>=0&&desiredPos<=IAC_MAXIMUM;
  const bool ok=connected&&valid&&guardedMemsMoveIac(static_cast<uint8_t>(desiredPos));
  // Release the pending UI and wait cursor before showing any modal error.
  // Completion of the request is distinct from successful movement.
  emit moveIACComplete();
  if(!connected)emit notConnected();
  else if(!ok)emit errorSendingCommand();
}

/**
 * Attempts to open the serial device that is connected to the ECU.
 * @return True if serial device was opened successfully and the
 *  ECU is responding to commands; false otherwise.
 */
bool MEMSInterface::openRoscoTransport()
{
  setProperty("injectionRamPhase1Ready",false);
  setProperty("injectionRamPhase2Requested",false);
  setProperty("injectionRamPhase1Identity",QByteArray());
  m_naSession.reset();
  { QMutexLocker locker(&m_dataMutex); m_naSnapshot.reset();m_sampleAvailability.invalidate(); }
  if (m_shutdownRequested.loadAcquire() != 0)
    return false;

  bool status = mems_connect(&m_memsinfo, m_deviceName.toStdString().c_str()) &&
    mems_init_link(&m_memsinfo, m_d0_response_buffer);
  m_connectedState.storeRelease(status ? 1 : 0);
  if (status)
  {
    // Identity returned by the existing initialization, not a new ECU request.
    m_naSession.tx({0xD0});
    m_naSession.rx({0xD0,m_d0_response_buffer[0],m_d0_response_buffer[1],
                   m_d0_response_buffer[2],m_d0_response_buffer[3]});
    m_naSession.finish();
    emit gotEcuId(QByteArray(reinterpret_cast<const char*>(m_d0_response_buffer),4));
  }
  return status;
}

/**
 * Sets a thread-safe flag that will cause polling/injection to stop and the
 * serial session to be disconnected by the worker thread.
 */
void MEMSInterface::disconnectFromECU()
{
  m_disconnectRequested.storeRelease(1);
  cancelInstrumentTest();
  m_mappedInjectionRequested.storeRelease(0);
  m_mode4BenchRequest.storeRelease(0);
}

/**
 * Thread-safe shutdown request used by MainWindow before waiting for the
 * worker thread. Only atomics are touched here, so it is safe from the GUI thread.
 */
void MEMSInterface::requestShutdown()
{
  m_shutdownRequested.storeRelease(1);
  cancelInstrumentTest();
  m_disconnectRequested.storeRelease(1);
  m_mappedInjectionRequested.storeRelease(0);
  m_mode4BenchRequest.storeRelease(0);
}

/**
 * Cleans up and exits the worker thread.
 */
void MEMSInterface::onShutdownThreadRequest()
{
  requestShutdown();
  if (m_serviceLoopRunning)
  {
    m_shutdownThread = true;
  }
  else
  {
    QThread::currentThread()->quit();
  }
}

/**
 * Indicates whether the serial device is currently open/connected.
 * @return True when the device is connected; false otherwise
 */
bool MEMSInterface::isConnected()
{
  return m_connectedState.loadAcquire() != 0;
}

/**
 * Returns a stable per-calling-thread snapshot of the last complete ECU data
 * frame. The worker can continue polling without the GUI reading m_data while
 * librosco is updating it.
 */
mems_data* MEMSInterface::getData()
{
  return getData(nullptr);
}

mems_data* MEMSInterface::getData(Mems16Na::SessionEvidence *naEvidence)
{
  static thread_local mems_data snapshot;
  QMutexLocker locker(&m_dataMutex);
  const bool connected=isConnected();
  if (naEvidence) {
    if ((ecuFamily()==MemsEcuFamily::Rosco13_16 || ecuFamily()==MemsEcuFamily::Mems19) && connected)
      *naEvidence=m_naSnapshot;
    else naEvidence->reset();
  }
  const auto family=ecuFamily();
  if((family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)||
     !m_sampleAvailability.legacyAvailable(connected))return nullptr;
  snapshot = m_data;
  return &snapshot;
}

QVariantMap MEMSInterface::lastTerminalEvidence(QString *family) const
{
  QMutexLocker locker(&m_dataMutex);
  if(family)*family=m_lastTerminalFamily;
  return m_lastTerminalEvidence;
}

void MEMSInterface::publishTerminalEvidence(QVariantMap values,const QString &family)
{
  values.insert(QStringLiteral("_terminal_receipt"),true);
  values.insert(QStringLiteral("_faults_current"),false);
  {
    QMutexLocker locker(&m_dataMutex);
    m_lastTerminalEvidence=values;
    m_lastTerminalFamily=family;
  }
  emit terminalDiagnosticEvidence(values,family);
}

QVariantMap MEMSInterface::mems2jValues(QStringList *faults) const
{
  QMutexLocker locker(&m_dataMutex);
  const auto family=ecuFamily();
  if(!m_connectedState.loadAcquire()||
     (family!=MemsEcuFamily::Mems2J&&family!=MemsEcuFamily::Mems3)){
    if(faults)faults->clear();
    return {};
  }
  if(faults)*faults=m_mems2jFaults;
  return m_mems2jValues;
}
QStringList MEMSInterface::mems2jFaults() const
{
  QStringList faults;
  mems2jValues(&faults);
  return faults;
}

/**
 * Responds to the parent thread being started by initializing the library
 * struct and emitting a signal indicating that the interface is ready.
 */
void MEMSInterface::onParentThreadStarted()
{
  if (m_shutdownRequested.loadAcquire() != 0)
  {
    QThread::currentThread()->quit();
    return;
  }

  // Initialize the interface state info struct here, so that
  // it's in the context of the thread that will use it.
  if (!m_initComplete)
  {
    mems_init(&m_memsinfo);
    m_initComplete = true;
  }

  emit interfaceThreadReady();
}

/**
 * Responds to a signal to start polling the ECU.
 */
/**
 * Calls the library in a loop until commanded to stop.
 */
void MEMSInterface::runServiceLoop()
{
  const MemsEcuFamily family=ecuFamily();
  bool connected = family==MemsEcuFamily::Mems2J
      ? (m_mems2j && m_mems2j->isOpen())
      : (family==MemsEcuFamily::Mems3
             ? (m_mems3 && m_mems3->isOpen())
             : mems_is_connected(&m_memsinfo));
  m_connectedState.storeRelease(connected ? 1 : 0);

  m_serviceLoopRunning = true;
  // Use the actually negotiated transport; D1/catalogue membership is not
  // a prerequisite for ordinary MEMS 1.9 passive decoding.
  m_naSession.setOrdinary19Transport(family==MemsEcuFamily::Mems19);
  bool transportHealthy = true;
  // The connection handshake may already have returned valid 2J/3 data.
  // Its session owns that cache; clearing here loses the initial evidence.
  m_instrumentOtherForced.storeRelease(0);
  if(connected&&(family==MemsEcuFamily::Mems2J||family==MemsEcuFamily::Mems3)){
      QVariantMap initial=family==MemsEcuFamily::Mems2J?m_mems2j->values():m_mems3->values();
      if(MemsStructuredSample::latestJournalEvidence(initial)>0){
          initial.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
          emit structuredDiagnosticReceipt(initial,family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"),
              family==MemsEcuFamily::Mems3?m_mems3->faults():m_mems2j->faults());
      }
  }
  // Acquire and publish the first diagnostic receipt before attempting
  // optional identity enrichment. The ECU need not implement D1 at all.
  MemsOptionalIdentityRead identityDiscovery;
  while (!m_stopPolling && !m_shutdownThread &&
         m_disconnectRequested.loadAcquire() == 0 &&
         m_shutdownRequested.loadAcquire() == 0 && connected)
  {
    if (ecuFamily()==MemsEcuFamily::Mems2J ||
        ecuFamily()==MemsEcuFamily::Mems3)
    {
      // Each non-ROSCO family owns its serial transport and packet decoder.
      const auto cancelled=[this]() {
        return m_disconnectRequested.loadAcquire()!=0 ||
               m_shutdownRequested.loadAcquire()!=0;
      };
      // Execute the entire active transaction, including release, before polling.
      // Do not process queued GUI events inside the transaction; cancellation
      // and disconnect are direct thread-safe requests.
      if(family==MemsEcuFamily::Mems2J)service2JDiscreteTest();
      // A test that lost its terminal response may require session closure.
      // Do not immediately overwrite that context with an ordinary poll.
      if(m_stopPolling)break;
      const int needs2J=acquisitionNeeds2J();
      const bool ok=(family==MemsEcuFamily::Mems2J)
          ? (m_mems2j && m_mems2j->readCycle(cancelled,Mems2JAcquisition::ramRequired(needs2J),needs2J==Mems2JAcquisition::Overview,needs2J,
              m_ramRecoveryAllowance.loadAcquire()>0&&diagnosticMode()==MemsDiagnosticMode::Normal))
          : (m_mems3 && m_mems3->readCycle(cancelled));
      if(family==MemsEcuFamily::Mems2J&&m_mems2j)
          for(const auto &detail:m_mems2j->takePassiveTransportNotes())emit mems2jTransportDiagnostic(detail);
      bool recoverRam=false;
      // A genuinely productive background RAM sweep restores the bounded
      // burst after a later independent loss. Reconnects or ordinary data
      // alone can never restore this budget.
      if(ok&&family==MemsEcuFamily::Mems2J&&m_mems2j&&
         m_mems2j->takeRamRecoveryProgress()&&!cancelled())
          Mems2JProtocol::replenishRamRecoveryAllowance(m_ramRecoveryAllowance,true,EcuReconnectPolicy::maxRetries);
      if(ok&&family==MemsEcuFamily::Mems2J&&m_mems2j&&m_mems2j->ramRecoveryReady()&&
         supplementaryRam2JRequired()&&!cancelled()&&diagnosticMode()==MemsDiagnosticMode::Normal){
          // This is a complete worker transaction boundary. Do not interrupt
          // an admitted test, reopen a port in parallel, or replenish the
          // recovery budget merely because an ordinary packet was received.
          QMutexLocker lock(&m_discrete2JMutex);
          const bool eligible=m_discrete2JToken==0&&m_instrumentRequest.loadAcquire()==0&&
             !cancelled()&&supplementaryRam2JRequired();
          if(Mems2JProtocol::consumeRamRecoveryAllowance(m_ramRecoveryAllowance,eligible)){
              clearRamResumeHint();
              m_ramResumeHint=m_mems2j->ramRecoveryResumeHint();
              if(!m_ramResumeHint.first.isEmpty())m_ramResumePort=m_deviceName;
              m_connectedState.storeRelease(0);
              recoverRam=true;
          }
      }
      if (!ok||recoverRam)
      {
        QVariantMap terminal;
        if(family==MemsEcuFamily::Mems2J&&m_mems2j)terminal=m_mems2j->values();
        if(family==MemsEcuFamily::Mems3&&m_mems3)terminal=m_mems3->values();
        bool newEvidence=false;
        {
          QMutexLocker locker(&m_dataMutex);
          newEvidence=MemsStructuredSample::hasNewEvidence(terminal,m_mems2jValues);
          m_mems2jValues.clear();
          m_mems2jFaults.clear();
        }
        // A cancelled or failed cycle may already have received valid packets.
        // Queue the historical receipt before closing, without publishing it as live.
        if(newEvidence){
          terminal.insert(QStringLiteral("_terminal_receipt"),true);
          terminal.insert(QStringLiteral("_faults_current"),false);
          publishTerminalEvidence(terminal,family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"));
        }
        if (m_disconnectRequested.loadAcquire()==0 &&
            m_shutdownRequested.loadAcquire()==0){
          if(recoverRam)emit ram2JRecoveryRequested();
          emit readError();
        }
        break;
      }
      const QVariantMap received=family==MemsEcuFamily::Mems2J?m_mems2j->values():m_mems3->values();
      {
        QMutexLocker locker(&m_dataMutex);
        m_mems2jValues=received;
        m_mems2jFaults=family==MemsEcuFamily::Mems2J
            ? m_mems2j->faults() : m_mems3->faults();
      }
      QVariantMap record=received;
      record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
      emit structuredDiagnosticReceipt(record,family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"),
          family==MemsEcuFamily::Mems3?m_mems3->faults():m_mems2j->faults());
      emit readSuccess();
      emit dataReady();
      QCoreApplication::processEvents();
      continue;
    }

    // D1 is deferred while a test or another mode owns the ECU. It can
    // neither authorize the initial acquisition nor suppress the receipt
    // already published to the diagnostic consumers.
    const bool optionalIdentitySafe=(family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19)&&
        m_naSession.firmwareName().empty()&&
        MemsProtocolSafety::allowsGenericCommand(family,diagnosticMode(),0xD1u)&&
        m_instrumentRequest.loadAcquire()==0&&m_instrumentOtherForced.loadAcquire()==0&&
        m_mappedInjectionRequested.loadAcquire()==0&&m_mode4BenchRequest.loadAcquire()==0&&
        !property("injectionRamTestRunning").toBool()&&!property("mappedInjectionModeActive").toBool()&&
        m_disconnectRequested.loadAcquire()==0&&m_shutdownRequested.loadAcquire()==0;
    if(identityDiscovery.takeIfEligible(optionalIdentitySafe)){
      sendRoscoReadCommand(0xD1u);
      if(m_stopPolling||m_shutdownThread||m_disconnectRequested.loadAcquire()!=0||
         m_shutdownRequested.loadAcquire()!=0)break;
    }

    // Never keep m_dataMutex locked while librosco performs serial I/O.
    // mems_read() can block waiting for the ECU; holding the mutex here would
    // make GUI-side getData() wait on the serial timeout and can freeze the
    // whole window during the transition from diagnostic polling to Mode 4.
    mems_data nextData;
    {
      QMutexLocker locker(&m_dataMutex);
      nextData = m_data;
    }

    m_naSession.discardPair();
#ifndef MEMS_NATIVE_KLINE_19
    // Legacy binary: retain the original passive journal observer.
    QString naTracePath;
    qint64 naTraceStart=-1;
#ifdef WIN32
    if (family==MemsEcuFamily::Rosco13_16 || family==MemsEcuFamily::Mems19) {
      wchar_t path[4096];
      const DWORD n=GetEnvironmentVariableW(L"ECU_MEMS_COMM_TRACE_FILE",path,4096);
      if(n && n<4096) {
        naTracePath=QString::fromWCharArray(path,int(n));
        const QFileInfo info(naTracePath);
        if(info.isFile())naTraceStart=info.size();
      }
    }
#endif
#endif
    QElapsedTimer instrumentSampleClock;
    instrumentSampleClock.start();
    // One transport transaction, one raw pair, one legacy decoder.
    // Short pairs are kept separate from the legacy full sample.
#ifdef MEMS_NATIVE_KLINE_19
    mems_raw_frames raw{};
    const bool kline=family==MemsEcuFamily::Mems19;
    const bool rawOk=readIndependentOrdinary(&m_memsinfo,kline,kline&&m_kline19LocalEcho,raw);
    const bool observed=m_naSession.observeRawPair(raw.frame80,raw.frame80[0],raw.frame7d,raw.frame7d[0],QDateTime::currentMSecsSinceEpoch());
    if(!rawOk&&m_naSession.hasReceivedFrame()){
        // A terminal receipt is historical evidence, not a live safety sample.
        publishTerminalEvidence(MemsPartial::values(m_naSession),MemsPartial::logName(kline));
    }
    if(observed && m_naSession.partialPair()){
        // A short coherent pair can include every instrument safety field.
        // Evaluate the same fresh-sample interlock without a padded mems_data.
        if(!serviceInstrumentTest(nullptr,instrumentSampleClock.elapsed())){
            publishTerminalEvidence(MemsPartial::values(m_naSession),MemsPartial::logName(kline));
            transportHealthy=false;
            {
                QMutexLocker locker(&m_dataMutex);
                m_naSnapshot.discardPair();
                m_sampleAvailability.invalidate();
            }
            emit readError();
            break;
        }
        if(raw.frame80[0]>13)m_naSession.observeOrdinaryCoolantFault(raw.frame80[13],QDateTime::currentMSecsSinceEpoch());
        {
            QMutexLocker locker(&m_dataMutex);
            m_naSnapshot=m_naSession;
            m_sampleAvailability.invalidate();
        }
        emit structuredDiagnosticReceipt(MemsPartial::values(m_naSession),MemsPartial::logName(kline));
        OrdinaryDiagnosticReceipt receipt;
        receipt.evidence=m_naSession;
        receipt.family=family;
        receipt.receivedAt=m_naSession.rawPairReceivedAt();
        receipt.modeAtReceipt=diagnosticMode();
        emit partialOrdinaryDiagnosticReceipt(receipt);
        identityDiscovery.noteDiagnosticReceipt();
        emit readSuccess();
        emit dataReady();
        const auto frame=m_naSession.frame80();
        serviceLegacySignalRead(frame.bytes&&frame.size>25&&
            frame.bytes[1]==0&&frame.bytes[2]==0&&frame.bytes[25]==0);
        if(!m_stopPolling&&m_instrumentRequest.loadAcquire()==0)QCoreApplication::processEvents();
        continue;
    }
    const bool readOk=observed && mems_decode_raw_pair(&raw,&nextData);
#else
    const bool readOk = mems_read(&m_memsinfo, &nextData);
#endif

    if (readOk)
    {
      const qint64 receivedAt=QDateTime::currentMSecsSinceEpoch();
#ifndef MEMS_NATIVE_KLINE_19
      if (naTraceStart>=0) {
        QFile trace(naTracePath);
        if(trace.open(QIODevice::ReadOnly)) {
          const qint64 count=trace.size()-naTraceStart;
          if(count>0 && count<=qint64(Mems16Na::maxLiveTraceBytes) && trace.seek(naTraceStart)) {
            const QByteArray bytes=trace.read(count);
            if(bytes.size()==count &&
               Mems16Na::consumeExtendedPair(m_naSession,bytes.toStdString(),family==MemsEcuFamily::Mems19 && m_kline19LocalEcho,
                  nextData.engine_rpm,nextData.dtc2,nextData.dtc3,nextData.dtc4,nextData.dtc5,receivedAt)) {
              const auto &rawA=m_naSession.extended80();
              const auto &rawB=m_naSession.extended7d();
              const Mems16Na::Frame a{rawA.data(),rawA.size()}, b{rawB.data(),rawB.size()};
              // Verify the raw trace belongs to the same DLL sample.
              const auto differs=[](Mems16Na::Frame f,unsigned offset,unsigned value){
                  return offset<f.size&&f.bytes[offset]!=value;
              };
              if(differs(a,1,nextData.engine_rpm>>8) || differs(a,2,nextData.engine_rpm&255u) ||
                 differs(a,4,nextData.ambient_temp) || differs(a,6,nextData.fuel_temp) ||
                 differs(a,9,nextData.throttle_pot) || differs(a,13,nextData.dtc0) ||
                 differs(a,14,nextData.dtc1) || differs(a,16,nextData.idle_hot) ||
                 differs(b,2,nextData.throttle_angle) || differs(b,5,nextData.dtc2) ||
                 differs(b,6,nextData.lambda_voltage) || differs(b,9,nextData.lambda_sensor_status) ||
                 differs(b,10,nextData.closed_loop) || differs(b,19,nextData.idle_speed_offset) ||
                 differs(b,11,nextData.long_term_fuel_trim) ||
                 differs(b,12,nextData.short_term_fuel_trim) ||
                 differs(b,20,nextData.idle_error2) || differs(b,21,nextData.uk10) ||
                 differs(b,31,nextData.uk1C))
                m_naSession.discardPair();
            }
          }
        }
      }
#endif
      m_naSession.observeCompleteCoolantFault(nextData.dtc0,QDateTime::currentMSecsSinceEpoch());
      const bool instrumentOk=serviceInstrumentTest(&nextData,instrumentSampleClock.elapsed());
      if(!instrumentOk){
        // The same independently captured frame evidence is available on
        // both the native transport and the legacy DLL trace path.
        if(m_naSession.hasReceivedFrame())publishTerminalEvidence(MemsPartial::values(m_naSession),MemsPartial::logName(family==MemsEcuFamily::Mems19));
        transportHealthy = false;
        {
          QMutexLocker locker(&m_dataMutex);
          m_naSnapshot.discardPair();
          m_sampleAvailability.invalidate();
        }
        emit readError();
        break;
      }
      {
        QMutexLocker locker(&m_dataMutex);
        m_data = nextData;
        m_naSnapshot=m_naSession;
        m_sampleAvailability.publishComplete();
      }
      OrdinaryDiagnosticReceipt receipt;
      receipt.data=nextData;
      receipt.evidence=m_naSession;
      receipt.family=family;
      receipt.receivedAt=receivedAt;
      receipt.modeAtReceipt=diagnosticMode();
      emit ordinaryDiagnosticReceipt(receipt);
      identityDiscovery.noteDiagnosticReceipt();
      emit readSuccess();
      emit dataReady();
      serviceLegacySignalRead(nextData.engine_rpm==0&&nextData.uk3==0);
    }
    else
    {
      transportHealthy = false;
#ifndef MEMS_NATIVE_KLINE_19
      // The legacy DLL may fail the pair after receiving a valid first frame.
      // Recover only historical evidence from this transaction's trace, never
      // use it to authorize an actuator or continue normal polling.
      if(naTraceStart>=0){
        QFile trace(naTracePath);
        if(trace.open(QIODevice::ReadOnly)){
          const qint64 count=trace.size()-naTraceStart;
          if(count>0&&count<=qint64(Mems16Na::maxLiveTraceBytes)&&trace.seek(naTraceStart)){
            const QByteArray bytes=trace.read(count);
            Mems16Na::SessionEvidence receipt=m_naSession;
            if(bytes.size()==count&&Mems16Na::consumeExtendedReceipt(receipt,bytes.toStdString(),
                 family==MemsEcuFamily::Mems19&&m_kline19LocalEcho,QDateTime::currentMSecsSinceEpoch()))
              publishTerminalEvidence(MemsPartial::values(receipt),MemsPartial::logName(family==MemsEcuFamily::Mems19));
          }
        }
      }
#endif
      // No more normal polling after a lost/invalid reply. The independent
      // firmware timeout will remove the force if F4 cannot be acknowledged.
      {
        QMutexLocker locker(&m_dataMutex);
        m_naSnapshot.discardPair();
        m_sampleAvailability.invalidate();
      }
      if(m_instrumentRequest.loadAcquire()!=0)finishInstrumentTest(2);
      if(m_disconnectRequested.loadAcquire()==0 && m_shutdownRequested.loadAcquire()==0)
        emit readError();
      // Une coupure du contact ou une perte série ne doit pas laisser
      // la boucle tourner indéfiniment. La déconnexion ci-dessous
      // libère proprement la session ; l'UI pourra retenter sans alerte.
      break;
    }
    // Do not dispatch queued adjustment/Mode 4/actuator requests while the
    // instrument is forced. Stop and disconnection use direct atomic flags.
    if(!m_stopPolling&&m_instrumentRequest.loadAcquire()==0)QCoreApplication::processEvents();
  }
  // Refuse a new GUI request before the final cancellation/transport close.
  m_connectedState.storeRelease(0);
  discardPending2JDiscreteTest();
  discardLegacySignalRead();
  m_mode4BenchRequest.storeRelease(0);
  if(m_instrumentRequest.loadAcquire()!=0 && !finishInstrumentTest(2))
    transportHealthy = false;
  m_serviceLoopRunning = false;

  if (m_mems2j)
  {
    // Do not lose the active-transaction safety latch when destroying
    // the session. The GUI receives this before disconnected().
    if(family==MemsEcuFamily::Mems2J&&m_mems2j->manualReconnectRequiredAfterActuation()&&
       m_disconnectRequested.loadAcquire()==0&&m_shutdownRequested.loadAcquire()==0)
        emit mems2jManualReconnectRequired();
    m_mems2j->close();
    delete m_mems2j;
    m_mems2j=nullptr;
  }
  if (m_mems3)
  {
    m_mems3->close();
    delete m_mems3;
    m_mems3=nullptr;
  }
  if (connected && (family==MemsEcuFamily::Rosco13_16 ||
                    family==MemsEcuFamily::Mems19)){
    // Only a requested, orderly closure may send a final diagnostic byte.
    // Never refresh a failed actuator restore or a lost serial dialogue.
    closeRoscoSession(transportHealthy && !m_stopPolling &&
        (m_disconnectRequested.loadAcquire()!=0 || m_shutdownRequested.loadAcquire()!=0));
  }
  m_connectedState.storeRelease(0);
  if (m_shutdownRequested.loadAcquire() == 0)
    m_disconnectRequested.storeRelease(0);
  setProperty("injectionRamPhase1Ready",false);
  setProperty("injectionRamPhase2Requested",false);
  setProperty("injectionRamPhase1Identity",QByteArray());
  m_naSession.reset();
  { QMutexLocker locker(&m_dataMutex); m_naSnapshot.reset();m_sampleAvailability.invalidate();m_mems2jValues.clear();m_mems2jFaults.clear(); }
  emit disconnected();

  if (m_shutdownThread || m_shutdownRequested.loadAcquire() != 0)
  {
    QThread::currentThread()->quit();
  }
}

quint64 MEMSInterface::request2JDiscreteTest(quint8 id,bool forcedOn,bool physicalPrecautionsConfirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||Mems2JProtocol::discreteOutputBit(id)<0||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0)
        return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=id;
    m_discrete2JForcedOn=forcedOn;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JPurgeTest(int hundredthsPercent,bool physicalPrecautionsConfirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||Mems2JProtocol::purgeForceRequest(hundredthsPercent).isEmpty()||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0)
        return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=0xb1;
    m_purge2JDuty=hundredthsPercent;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JMaintenanceActuator(quint8 id,int channel,int topology,bool physicalPrecautionsConfirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||
       (id!=Mems2JProtocol::globalActuatorReleaseId()&&Mems2JProtocol::ignitionInjectionTestRequest(id,channel,topology).isEmpty())||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0||
       m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=id;
    m_maintenance2JChannel=channel;m_maintenance2JTopology=topology;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JRomChecksum(bool confirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!confirmed||ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0||
       m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=0xc8;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JIdleCorrection(int target,bool automaticGearbox,bool confirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!confirmed||!Mems2JProtocol::guidedIdleTargetValid(target,automaticGearbox)||ecuFamily()!=MemsEcuFamily::Mems2J||
       diagnosticMode()!=MemsDiagnosticMode::Normal||m_connectedState.loadAcquire()==0||
       m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_discrete2JToken!=0||m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=0xc6;
    m_idleCorrection2JTarget=target;m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JIdleWorkshop(bool adjustment,bool confirmed,int testSteps)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!confirmed||ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_discrete2JToken!=0||m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    if((adjustment&&testSteps!=0)||(!adjustment&&testSteps!=0&&testSteps!=13&&testSteps!=25&&testSteps!=50)){m_discrete2JToken=0;return 0;}
    m_idleWorkshop2JSteps=testSteps;
    m_discrete2JId=adjustment?Mems2JProtocol::throttleStopWorkshopId():Mems2JProtocol::idleWorkshopObservationId();
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JInstrumentExperiment(quint8 id,bool highMode,bool physicalPrecautionsConfirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||Mems2JProtocol::experimentalOutputBit(id)<0||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=id;
    m_discrete2JForcedOn=highMode;m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JInstrumentCycle(quint8 id,int intervalMs,bool physicalPrecautionsConfirmed)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||
       !((id==0xb7&&intervalMs==2000)||(id==0xba&&(intervalMs==2000||intervalMs==45000)))||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0||
       m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=id;
    m_instrument2JCycleInterval=intervalMs;
    m_discrete2JForcedOn=false;m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JIacMove(bool relative,int requested,bool physicalPrecautionsConfirmed,const QString &logPath)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(!physicalPrecautionsConfirmed||
       (relative?(requested!=2&&requested!=-2):(requested<0||requested>4))||
       ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0||
       m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=0xb2;
    m_iac2JRelative=relative;m_iac2JRequested=requested;m_iac2JLogPath=logPath;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JIacObservation()
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=0; // internal request type; never sent as an ECU selector
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JFirmwareBackup()
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       !isConnected()||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_discrete2JToken||m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=Mems2JProtocol::firmwareBackupId();
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}
quint64 MEMSInterface::request2JImmobiliserStatus(const QString &logPath)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=Mems2JProtocol::immobiliserStatusObservationId();
    m_immobiliser2JLogPath=logPath;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JImmobiliserAssociation(const QString &logPath)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       m_connectedState.loadAcquire()==0||m_disconnectRequested.loadAcquire()!=0||
       m_shutdownRequested.loadAcquire()!=0||m_discrete2JToken!=0||
       m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;
    m_discrete2JId=Mems2JProtocol::immobiliserAssociationId();
    m_immobiliser2JLogPath=logPath;
    m_discrete2JCancelled=false;
    return m_discrete2JToken;
}

quint64 MEMSInterface::request2JWorkshopSwitchRestart(bool timedIgnitionCycle,bool linkOnly)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(timedIgnitionCycle&&linkOnly)return 0;
    if(ecuFamily()!=MemsEcuFamily::Mems2J||diagnosticMode()!=MemsDiagnosticMode::Normal||
       !isConnected()||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_discrete2JToken||m_instrumentRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0)return 0;
    if(++m_discrete2JSequence==0)++m_discrete2JSequence;
    m_discrete2JToken=m_discrete2JSequence;m_discrete2JId=Mems2JProtocol::switchWorkshopRestartId();
    m_discrete2JCancelled=false;m_workshopSwitch2JClosed=false;m_workshopSwitch2JConfirmed=false;
    m_workshopSwitch2JTimed=timedIgnitionCycle;m_workshopSwitch2JLinkOnly=linkOnly;
    return m_discrete2JToken;
}
void MEMSInterface::confirm2JWorkshopSwitchRestart(quint64 token)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(token&&m_discrete2JToken==token&&m_discrete2JId==Mems2JProtocol::switchWorkshopRestartId()&&
       m_workshopSwitch2JClosed&&!m_discrete2JCancelled)m_workshopSwitch2JConfirmed=true;
}
void MEMSInterface::cancel2JDiscreteTest(quint64 token)
{
    QMutexLocker lock(&m_discrete2JMutex);
    if(token!=0&&m_discrete2JToken==token)m_discrete2JCancelled=true;
}

void MEMSInterface::service2JDiscreteTest()
{
    quint64 token=0;
    quint8 id=0;
    bool forcedOn=false,timedIgnitionCycle=false,linkOnly=false;
    int purgeDuty=0,instrumentCycleInterval=0;
    int maintenanceChannel=0,maintenanceTopology=0;
    int idleCorrectionTarget=0;
    bool iacRelative=false;
    int iacRequested=0,idleWorkshopSteps=0;
    QString iacLogPath,immobiliserLogPath;
    {
        QMutexLocker lock(&m_discrete2JMutex);
        token=m_discrete2JToken;
        id=m_discrete2JId;
        forcedOn=m_discrete2JForcedOn;
        timedIgnitionCycle=m_workshopSwitch2JTimed;linkOnly=m_workshopSwitch2JLinkOnly;
        purgeDuty=m_purge2JDuty;
        instrumentCycleInterval=m_instrument2JCycleInterval;
        m_instrument2JCycleInterval=0;
        maintenanceChannel=m_maintenance2JChannel;maintenanceTopology=m_maintenance2JTopology;
        idleCorrectionTarget=m_idleCorrection2JTarget;
        iacRelative=m_iac2JRelative;iacRequested=m_iac2JRequested;idleWorkshopSteps=m_idleWorkshop2JSteps;
        if(id==0xb2)iacLogPath=m_iac2JLogPath;
        if(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId())
            immobiliserLogPath=m_immobiliser2JLogPath;
    }
    if(!token)return;
    const auto cancelled=[this,token](){
        if(m_stopPolling||m_shutdownThread||m_disconnectRequested.loadAcquire()!=0||
           m_shutdownRequested.loadAcquire()!=0)return true;
        QMutexLocker lock(&m_discrete2JMutex);
        return m_discrete2JToken!=token||m_discrete2JCancelled;
    };
    using namespace Mems2JProtocol;
    if(id==switchWorkshopRestartId()){
        using namespace TestBook2JSensors;
        QVariantMap report;
        Series after;
        QString port;qulonglong baseline=0;
        bool closed=false,reopened=false,transportOk=false,complete=false;
        qint64 offWaitMs=0;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal&&
           m_instrumentRequest.loadAcquire()==0&&m_mappedInjectionRequested.loadAcquire()==0&&
           m_mems2j->closeForSwitchWorkshop(port,baseline)){
            closed=true;m_connectedState.storeRelease(0);
            {QMutexLocker lock(&m_dataMutex);m_mems2jValues.clear();m_mems2jFaults.clear();}
            // DDBR3908: DAUU0017 parameter 10 s after DAVP0048 shutdown.
            // Delay the confirmation gate itself; the UI cannot shorten it.
            if(timedIgnitionCycle){
                QElapsedTimer offWait;offWait.start();
                while(!cancelled()&&!ignitionCycleDelayComplete(offWait.elapsed()))QThread::msleep(25);
                offWaitMs=offWait.elapsed();
            }
            if(!cancelled()){
                {QMutexLocker lock(&m_discrete2JMutex);m_workshopSwitch2JClosed=true;}
                emit workshopSwitch2JLinkClosed(token);
            }
            // No queued command or ordinary read is serviced while the
            // operator restores contact II. Cancellation remains direct.
            QElapsedTimer wait;wait.start();
            bool confirmed=false;
            while(!cancelled()&&wait.elapsed()<30000){
                {QMutexLocker lock(&m_discrete2JMutex);confirmed=m_workshopSwitch2JConfirmed;}
                if(confirmed)break;
                QThread::msleep(25);
            }
            if(confirmed&&!cancelled()){
                QElapsedTimer wake;wake.start();
                const auto stopWake=[&](){return cancelled()||wake.elapsed()>=20000;};
                QVariantMap initial;
                reopened=m_mems2j->connectTo(port,stopWake,&initial,
                    [this,&port](const QString &detail){emit mems2jWakeupDiagnostic(port,detail);},
                    true,true,baseline)&&!stopWake();
                transportOk=reopened;
                if(!reopened&&MemsStructuredSample::latestJournalEvidence(initial)>0)
                    publishTerminalEvidence(initial,QStringLiteral("MEMS2J"));
                if(reopened){
                    // Ordinary connection remains available even if 61/09
                    // is refused; this specific stopped-engine test does not.
                    const auto start=QDateTime::currentMSecsSinceEpoch();
                    after.begin(initial.value(QStringLiteral("_receipt_sequence")).toULongLong());
                    const bool stopped=ramRecoveryEngineStopped(initial,baseline,start);
                    QElapsedTimer capture;capture.start();
                    if(linkOnly){
                        complete=transportOk&&!cancelled();
                    }else if(stopped){
                        while(!cancelled()&&capture.elapsed()<3000){
                            if(!m_mems2j->readCycle(cancelled,false,false,Mems2JAcquisition::WorkshopSwitch,false)){
                                transportOk=false;break;
                            }
                            const auto values=m_mems2j->values();
                            const auto at=QDateTime::currentMSecsSinceEpoch();
                            Reading reading;
                            if(switchReading(values,true,at,reading)&&switchWindowContains(reading,start,3000))after.add(reading);
                            if(after.interrupted)break;
                        }
                        complete=transportOk&&!cancelled()&&switchWindowComplete(after,start,3000);
                    }
                    report.insert(QStringLiteral("engine_stopped"),stopped);
                    const auto values=m_mems2j->values();
                    if(transportOk&&!cancelled()){
                        {QMutexLocker lock(&m_dataMutex);m_mems2jValues=values;m_mems2jFaults=m_mems2j->faults();}
                        m_connectedState.storeRelease(1);
                        QVariantMap record=values;record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
                        emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),m_mems2j->faults());
                        emit readSuccess();emit dataReady();
                    }else if(MemsStructuredSample::latestJournalEvidence(values)>0)
                        publishTerminalEvidence(values,QStringLiteral("MEMS2J"));
                }
            }
        }
        if(closed&&(!transportOk||!isConnected())){
            // The existing worker lifecycle owns final close and reconnect.
            m_stopPolling=true;
            if(m_disconnectRequested.loadAcquire()==0&&m_shutdownRequested.loadAcquire()==0)emit readError();
        }
        const bool stoppedOrCancelled=cancelled();
        {
            QMutexLocker lock(&m_discrete2JMutex);
            complete=complete&&!stoppedOrCancelled&&!m_discrete2JCancelled;
            m_discrete2JToken=0;m_discrete2JCancelled=false;
            m_workshopSwitch2JClosed=false;m_workshopSwitch2JConfirmed=false;m_workshopSwitch2JTimed=false;m_workshopSwitch2JLinkOnly=false;
        }
        if(timedIgnitionCycle)report.insert(QStringLiteral("off_wait_ms"),offWaitMs);
        report.insert(QStringLiteral("link_closed"),closed);
        report.insert(QStringLiteral("link_reinitialized"),reopened);
        report.insert(QStringLiteral("phase2_complete"),!linkOnly&&complete);
        if(linkOnly){
            report.insert(QStringLiteral("link_recovery_only"),true);
            report.insert(QStringLiteral("link_recovery_complete"),complete&&isConnected());
            report.insert(QStringLiteral("interrupted"),stoppedOrCancelled||!complete);
        }
        report.insert(QStringLiteral("count"),after.count);
        if(after.count){
            report.insert(QStringLiteral("minimum"),after.minimum);report.insert(QStringLiteral("maximum"),after.maximum);
            report.insert(QStringLiteral("first_received_at"),after.start);report.insert(QStringLiteral("last_received_at"),after.last);
            report.insert(QStringLiteral("last_receipt_sequence"),QVariant::fromValue(after.sequence));
        }
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==firmwareBackupId()){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=m_mems2j->readFirmwareBackup(cancelled,[this,token](int done,int total){
                emit firmware2JBackupProgress(token,done,total);
            });
        if(report.value(QStringLiteral("recovery_required")).toBool())m_stopPolling=true;
        const bool wasCancelled=cancelled();
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(wasCancelled||m_discrete2JCancelled){
                report.remove(QStringLiteral("image"));
                report.insert(QStringLiteral("interrupted"),true);
            }
            m_discrete2JToken=0;m_discrete2JCancelled=false;
        }
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==immobiliserStatusObservationId()||id==immobiliserAssociationId()){
        const bool association=id==immobiliserAssociationId();
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=association?m_mems2j->associateImmobiliser(cancelled):m_mems2j->readImmobiliserStatus(cancelled);
        if(association)report.insert(QStringLiteral("association"),true);
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        if(report.value(QStringLiteral("recovery_required")).toBool())m_stopPolling=true;
        {
            QMutexLocker lock(&m_discrete2JMutex);
            // Finalise cancellation under the same lock as request completion.
            if(m_discrete2JCancelled)report.insert(QStringLiteral("interrupted"),true);
            if(association){
                if(report.value(QStringLiteral("interrupted")).toBool())
                    report.insert(QStringLiteral("association_observed_now"),false);
            }else report.insert(QStringLiteral("protection_observed_now"),immobiliserProtectionObserved(report));
            m_discrete2JToken=0;m_discrete2JCancelled=false;
            m_immobiliser2JLogPath.clear();
        }
        emit immobiliser2JJournalReceipt(immobiliserLogPath,report);
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==0xc8){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=m_mems2j->runEcuRomChecksum(true,cancelled);
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(m_discrete2JCancelled)report.insert(QStringLiteral("interrupted"),true);
            if(m_mems2j&&m_mems2j->manualReconnectRequiredAfterActuation()){
                report.insert(QStringLiteral("recovery_required"),true);
                m_stopPolling=true;m_connectedState.storeRelease(0);
            }
            m_discrete2JToken=0;m_discrete2JCancelled=false;
        }
        emit resetCommandDiagnostic(QStringLiteral("DDBR4406 C8 ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==idleWorkshopObservationId()||id==throttleStopWorkshopId()){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=id==throttleStopWorkshopId()?m_mems2j->runThrottleStopWorkshop(cancelled,[this,token](QVariantMap sample){
                emit idleWorkshop2JObserved(token,sample);
            }):idleWorkshopSteps>0?m_mems2j->runIdleStepperWorkshop(idleWorkshopSteps,cancelled,[this,token](QVariantMap sample){
                emit idleWorkshop2JObserved(token,sample);
            }):m_mems2j->observeIdleWorkshop(cancelled);
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(m_discrete2JCancelled)report.insert(QStringLiteral("interrupted"),true);
            if(m_mems2j&&m_mems2j->manualReconnectRequiredAfterActuation()){
                report.insert(QStringLiteral("recovery_required"),true);m_stopPolling=true;m_connectedState.storeRelease(0);
            }
            m_discrete2JToken=0;m_discrete2JCancelled=false;
        }
        if(id==idleWorkshopObservationId()&&idleWorkshopSteps>0)
            emit resetCommandDiagnostic(QStringLiteral("DDBR5201 B2 ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
        emit resetCommandDiagnostic(QStringLiteral("TestBook %1 samples=%2 submitted=%3 released=%4 recovery=%5 reason=%6")
            .arg(id==throttleStopWorkshopId()?QStringLiteral("DDBR5203"):QStringLiteral("DDBR5201"))
            .arg(report.value(QStringLiteral("active_samples")).toInt()).arg(report.value(QStringLiteral("force_submitted")).toBool())
            .arg(report.value(QStringLiteral("release_verified")).toBool()).arg(report.value(QStringLiteral("recovery_required")).toBool())
            .arg(report.value(QStringLiteral("reason")).toString()));
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==0xc6){
        LearnedSettingResult result;
        const auto prior=mems2jValues();
        QVariantMap after=prior;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal){
            result=m_mems2j->adjustLearnedSetting(id,idleCorrectionTarget,cancelled,LearnedSettingsOperation::GuidedIdleTarget);
            after=m_mems2j->values();
            QMutexLocker locker(&m_dataMutex);m_mems2jValues=after;m_mems2jFaults=m_mems2j->faults();
        }
        QVariantMap report{{QStringLiteral("outcome"),int(result.outcome)},
            {QStringLiteral("target_rpm"),result.target},{QStringLiteral("requested_rpm"),idleCorrectionTarget},
            {QStringLiteral("before_hex"),QString::fromLatin1(result.before.toHex())},
            {QStringLiteral("ack_hex"),QString::fromLatin1(result.ack.toHex())},
            {QStringLiteral("after_hex"),QString::fromLatin1(result.after.toHex())},
            {QStringLiteral("interrupted"),cancelled()}, {QStringLiteral("recovery_required"),result.recoveryRequired}};
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(m_discrete2JCancelled)report.insert(QStringLiteral("interrupted"),true);
            if(result.recoveryRequired||(m_mems2j&&m_mems2j->manualReconnectRequiredAfterActuation())){
                report.insert(QStringLiteral("recovery_required"),true);m_stopPolling=true;m_connectedState.storeRelease(0);
            }
            m_discrete2JToken=0;m_discrete2JCancelled=false;m_idleCorrection2JTarget=0;
        }
        if(MemsStructuredSample::hasNewEvidence(after,prior)){
            if(report.value(QStringLiteral("interrupted")).toBool()||m_stopPolling)publishTerminalEvidence(after,QStringLiteral("MEMS2J"));
            else{
                auto record=after;record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
                emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),m_mems2j->faults());
            }
        }
        emit resetCommandDiagnostic(QStringLiteral("DDBR5202 C6 requested=%1 outcome=%2 target=%3 before=%4 ack=%5 after=%6 interrupted=%7 recovery=%8")
            .arg(idleCorrectionTarget).arg(int(result.outcome)).arg(result.target)
            .arg(QString::fromLatin1(result.before.toHex()),QString::fromLatin1(result.ack.toHex()),QString::fromLatin1(result.after.toHex()))
            .arg(report.value(QStringLiteral("interrupted")).toBool()).arg(report.value(QStringLiteral("recovery_required")).toBool()));
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==0){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=m_mems2j->readStoppedIacObservation(cancelled);
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        {
            QMutexLocker lock(&m_discrete2JMutex);
            m_discrete2JToken=0;m_discrete2JCancelled=false;
        }
        emit discrete2JTestFinished(token,0,report);
        return;
    }
    if(id==0xb2){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=m_mems2j->testIacMove(iacRelative?IacTargetMode::RelativeHalfSteps:IacTargetMode::CalibratedQuarter,
                                        iacRequested,cancelled,[this,token](int halfSteps){
                emit iac2JPositionObserved(token,halfSteps);
            });
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        {
            QMutexLocker lock(&m_discrete2JMutex);
            m_discrete2JToken=0;m_discrete2JCancelled=false;
            m_iac2JLogPath.clear();
        }
        emit iac2JJournalReceipt(iacLogPath,report);
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    if(id==0xc1||id==0xc2||id==globalActuatorReleaseId()){
        QVariantMap report;
        if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&diagnosticMode()==MemsDiagnosticMode::Normal)
            report=id==globalActuatorReleaseId()?m_mems2j->releaseAllActuators(cancelled):
                m_mems2j->testIgnitionInjection(id,maintenanceChannel,maintenanceTopology,cancelled);
        const bool close=report.value(QStringLiteral("session_closure_required")).toBool();
        if(cancelled())report.insert(QStringLiteral("interrupted"),true);
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(m_discrete2JCancelled)report.insert(QStringLiteral("interrupted"),true);
            if(close||report.value(QStringLiteral("recovery_required")).toBool()){
                m_stopPolling=true;
                m_connectedState.storeRelease(0);
            }
            m_discrete2JToken=0;m_discrete2JCancelled=false;
        }
        emit discrete2JTestFinished(token,int(id),report);
        return;
    }
    DiscreteOutputTestResult result;
    if(!cancelled()&&m_mems2j&&ecuFamily()==MemsEcuFamily::Mems2J&&
       diagnosticMode()==MemsDiagnosticMode::Normal)
        result=instrumentCycleInterval>0?m_mems2j->testInstrumentCycle(id,instrumentCycleInterval,cancelled):
            id==0xb1?m_mems2j->testPurgeOutput(purgeDuty,cancelled):
            experimentalOutputBit(id)>=0?m_mems2j->testExperimentalOutput(id,forcedOn?DiscreteOutputState::ForcedOn:DiscreteOutputState::ForcedOff,cancelled):
            m_mems2j->testDiscreteOutput(id,forcedOn?DiscreteOutputState::ForcedOn:
                                          DiscreteOutputState::ForcedOff,cancelled);
    else result.interrupted=cancelled();
    // Do not conflate an ACK, the logical readback and the physical output.
    const auto receipt=[](const DiscreteCommandReceipt &r){
        return QVariantMap{{QStringLiteral("may_have_sent"),r.mayHaveSent},
                           {QStringLiteral("acknowledged"),r.acknowledged},
                           {QStringLiteral("refused"),r.refused},
                           {QStringLiteral("ack_ambiguous"),r.acknowledgementAmbiguous},
                           {QStringLiteral("observed_state"),int(r.observed)},
                           {QStringLiteral("response_hex"),QString::fromLatin1(r.response.toHex(' ').toUpper())}};
    };
    QVariantMap report{{QStringLiteral("session_granted"),result.sessionGranted},
                       {QStringLiteral("engine_stopped"),result.engineStopped},
                       {QStringLiteral("interrupted"),result.interrupted},
                       {QStringLiteral("recovery_required"),result.recoveryRequired},
                       {QStringLiteral("start"),receipt(result.start)},
                       {QStringLiteral("release"),receipt(result.release)},
                       {QStringLiteral("release_accepted"),result.releaseAccepted()},
                       {QStringLiteral("electrical_confirmed"),false}};
    if(instrumentCycleInterval>0){
        report.insert(QStringLiteral("cycle_interval_ms"),instrumentCycleInterval);
        report.insert(QStringLiteral("cycle_second"),receipt(result.cycleSecond));
        report.insert(QStringLiteral("cycle_completed"),result.cycleCompleted);
        report.insert(QStringLiteral("cycle_logically_confirmed"),
            result.cycleCompleted&&!result.interrupted&&!result.recoveryRequired&&
            result.start.logicallyConfirmed(DiscreteOutputState::ForcedOff)&&
            result.cycleSecond.logicallyConfirmed(DiscreteOutputState::ForcedOn)&&
            result.releaseAccepted()&&result.release.observed==DiscreteOutputState::Normal);
    }
    if(result.hostStartExchangeEndOffsetMs>=0)
        report.insert(QStringLiteral("host_start_exchange_end_offset_ms"),result.hostStartExchangeEndOffsetMs);
    if(result.hostStartReadbackEndOffsetMs>=0)
        report.insert(QStringLiteral("host_start_readback_end_offset_ms"),result.hostStartReadbackEndOffsetMs);
    if(result.hostPostAckBeforeReleaseMs()>=0)
        report.insert(QStringLiteral("host_post_ack_before_release_ms"),result.hostPostAckBeforeReleaseMs());
    if(result.hostReleaseRequestOffsetMs>=0)
        report.insert(QStringLiteral("host_release_request_offset_ms"),result.hostReleaseRequestOffsetMs);
    if(result.hostReleaseExchangeEndOffsetMs>=0)
        report.insert(QStringLiteral("host_release_exchange_end_offset_ms"),result.hostReleaseExchangeEndOffsetMs);
    if(result.hostReadbackEndOffsetMs>=0)
        report.insert(QStringLiteral("host_readback_end_offset_ms"),result.hostReadbackEndOffsetMs);
    {
        QMutexLocker lock(&m_discrete2JMutex);
        if(m_discrete2JCancelled){
            report.insert(QStringLiteral("interrupted"),true);
            if(instrumentCycleInterval>0)report.insert(QStringLiteral("cycle_logically_confirmed"),false);
        }
        m_discrete2JToken=0;
        m_discrete2JCancelled=false;
    }
    emit discrete2JTestFinished(token,int(id),report);
}

// Admission and cancellation are thread-safe; only the polling worker
// performs the existing read-only exchange, after a newly received sample.
bool MEMSInterface::legacySignalReadAvailable() const
{
    const auto family=ecuFamily();
    return (family==MemsEcuFamily::Rosco13_16||family==MemsEcuFamily::Mems19)&&
        instrumentNormalMode()&&m_disconnectRequested.loadAcquire()==0&&
        m_shutdownRequested.loadAcquire()==0&&m_instrumentRequest.loadAcquire()==0&&
        m_instrumentOtherForced.loadAcquire()==0&&m_mode4BenchRequest.loadAcquire()==0;
}

quint64 MEMSInterface::requestLegacySignalRead()
{
    QMutexLocker lock(&m_legacySignalMutex);
    if(m_legacySignalToken||!legacySignalReadAvailable())return 0;
    if(++m_legacySignalSequence==0)++m_legacySignalSequence;
    m_legacySignalToken=m_legacySignalSequence;
    m_legacySignalCancelled=false;
    m_legacyStepperRequested=false;m_legacyTemperatureRequested=false;m_legacyOutput=0;
    m_legacyStepperLogPath.clear();
    return m_legacySignalToken;
}

quint64 MEMSInterface::requestLegacyStepperTest(const QString &logPath)
{
    QMutexLocker lock(&m_legacySignalMutex);
    if(m_legacySignalToken||!legacySignalReadAvailable())return 0;
    if(++m_legacySignalSequence==0)++m_legacySignalSequence;
    m_legacySignalToken=m_legacySignalSequence;
    m_legacySignalCancelled=false;
    m_legacyStepperRequested=true;m_legacyTemperatureRequested=false;m_legacyOutput=0;
    m_legacyStepperLogPath=logPath;
    return m_legacySignalToken;
}

quint64 MEMSInterface::requestLegacyTemperatureTest(const QString &logPath)
{
    QMutexLocker lock(&m_legacySignalMutex);
    if(m_legacySignalToken||logPath.isEmpty()||!legacySignalReadAvailable())return 0;
    if(++m_legacySignalSequence==0)++m_legacySignalSequence;
    m_legacySignalToken=m_legacySignalSequence;
    m_legacySignalCancelled=false;m_legacyStepperRequested=false;m_legacyTemperatureRequested=true;m_legacyOutput=0;
    m_legacyStepperLogPath=logPath;
    return m_legacySignalToken;
}

quint64 MEMSInterface::requestLegacyOutputTest(int output,const QString &logPath)
{
    QMutexLocker lock(&m_legacySignalMutex);
    if(m_legacySignalToken||logPath.isEmpty()||(!Mems222::legacyOutputCommands(output).on&&!Mems222::legacyHotCommand(output)&&!Mems222::legacyHotReadOnly(output)&&!Mems222::legacyHotAutomatic(output)&&!Mems222::legacyTrimExercise(output))||!legacySignalReadAvailable())return 0;
    if(++m_legacySignalSequence==0)++m_legacySignalSequence;
    m_legacySignalToken=m_legacySignalSequence;
    m_legacySignalCancelled=false;m_legacyStepperRequested=false;m_legacyTemperatureRequested=false;m_legacyOutput=0;
    m_legacyOutput=output;m_legacyStepperLogPath=logPath;
    return m_legacySignalToken;
}
void MEMSInterface::cancelLegacySignalRead(quint64 token)
{
    QMutexLocker lock(&m_legacySignalMutex);
    if(token&&m_legacySignalToken==token)m_legacySignalCancelled=true;
}

void MEMSInterface::serviceLegacySignalRead(bool engineStopped)
{
    quint64 token=0;
    bool stepper=false,temperature=false;
    int output=0;
    QString logPath;
    {
        QMutexLocker lock(&m_legacySignalMutex);
        token=m_legacySignalToken;
        stepper=m_legacyStepperRequested;temperature=m_legacyTemperatureRequested;
        logPath=m_legacyStepperLogPath;output=m_legacyOutput;
    }
    if(!token)return;
    const auto cancelled=[this,token](){
        if(m_shutdownThread||m_disconnectRequested.loadAcquire()!=0||
           m_shutdownRequested.loadAcquire()!=0)return true;
        QMutexLocker lock(&m_legacySignalMutex);
        return m_legacySignalToken!=token||m_legacySignalCancelled;
    };
    const auto family=ecuFamily();
    if(Mems222::legacyTrimExercise(output)){
        QVariantMap report{{QStringLiteral("output"),output}};
        bool attempted=false,received=false,changed=false,inverseAttempted=false,inverseReceived=false,restored=false,lost=false;
        unsigned before=0,after=0,finalValue=0;
        const auto available=[&](){return !m_stopPolling&&legacySignalReadAvailable()&&ecuFamily()==family&&
            m_mappedInjectionRequested.loadAcquire()==0&&!property("injectionRamTestRunning").toBool()&&!property("mappedInjectionModeActive").toBool();};
        const auto read=[&](unsigned &value,bool &stopped){
#ifdef MEMS_NATIVE_KLINE_19
            mems_raw_frames raw{};
            const bool kline=family==MemsEcuFamily::Mems19;
            if(!readIndependentOrdinary(&m_memsinfo,kline,kline&&m_kline19LocalEcho,raw))return false;
            if(raw.frame80[0]<=25||raw.frame7d[0]<=11)return false;
            stopped=raw.frame80[1]==0&&raw.frame80[2]==0&&raw.frame80[25]==0;
            value=raw.frame7d[11];
#else
            mems_data data{};
            if(!::mems_read(&m_memsinfo,&data))return false;
            stopped=data.engine_rpm==0&&data.uk3==0;value=data.long_term_fuel_trim;
#endif
            return true;
        };
        bool stopped=false;
        if(engineStopped&&!cancelled()&&available()){
            if(!read(before,stopped))lost=true;
            else{
                report.insert(QStringLiteral("before"),before);
                if(stopped&&!cancelled()&&available()){
                    const unsigned command=Mems222::legacyTrimDirection(before);
                    uint8_t reply=0xff;
                    attempted=true;report.insert(QStringLiteral("command"),command);
                    received=guardedMemsTestActuator(static_cast<actuator_cmd>(command),&reply);
                    if(received)report.insert(QStringLiteral("reply"),int(reply));else lost=true;
                    // If the operator cancels after transmission, still attempt a
                    // verified rollback while this same safe session remains available.
                    if(received&&available()){
                        if(!read(after,stopped))lost=true;
                        else{
                            report.insert(QStringLiteral("after"),after);
                            changed=after!=before;
                            if(changed&&stopped&&available()){
                                inverseAttempted=true;
                                const unsigned inverse=Mems222::legacyTrimInverse(command);
                                report.insert(QStringLiteral("inverse"),inverse);
                                uint8_t inverseReply=0xff;
                                inverseReceived=guardedMemsTestActuator(static_cast<actuator_cmd>(inverse),&inverseReply);
                                if(inverseReceived)report.insert(QStringLiteral("inverse_reply"),int(inverseReply));else lost=true;
                                if(inverseReceived&&available()){
                                    if(!read(finalValue,stopped))lost=true;
                                    else{
                                        report.insert(QStringLiteral("restored_value"),finalValue);
                                        restored=stopped&&Mems222::legacyTrimRestored(before,after,finalValue);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if(lost){
            m_stopPolling=true;m_connectedState.storeRelease(0);
            m_naSession.discardPair();
            QMutexLocker lock(&m_dataMutex);m_naSnapshot.discardPair();m_sampleAvailability.invalidate();
        }
        report.insert(QStringLiteral("attempted"),attempted);
        report.insert(QStringLiteral("received"),received);
        report.insert(QStringLiteral("changed"),changed);
        report.insert(QStringLiteral("inverse_attempted"),inverseAttempted);
        report.insert(QStringLiteral("inverse_received"),inverseReceived);
        report.insert(QStringLiteral("restored"),restored);
        report.insert(QStringLiteral("communication_lost"),lost);
        report.insert(QStringLiteral("interrupted"),cancelled()||!restored);
        {
            QMutexLocker lock(&m_legacySignalMutex);
            m_legacySignalToken=0;m_legacySignalCancelled=false;m_legacyOutput=0;m_legacyStepperLogPath.clear();
        }
        emit legacyOutputTestFinished(token,logPath,report);
        return;
    }
    if(Mems222::legacyHotCommand(output)||Mems222::legacyHotReadOnly(output)||Mems222::legacyHotAutomatic(output)){
        const bool automatic=Mems222::legacyHotAutomatic(output);
        const bool readOnly=Mems222::legacyHotReadOnly(output);
        const auto command=Mems222::legacyHotCommand(output);
        QVariantMap report{{QStringLiteral("output"),output},{QStringLiteral("command"),command}};
        bool attempted=false,received=false,readback=false,interrupted=false,lost=false;
        uint8_t reply=0xff;
        const auto stop=[&](){return cancelled()||m_stopPolling||!legacySignalReadAvailable()||
            ecuFamily()!=family||property("injectionRamTestRunning").toBool()||property("mappedInjectionModeActive").toBool();};
        const auto read=[&](Mems222::LegacyHotSample &sample){
#ifdef MEMS_NATIVE_KLINE_19
            uint8_t raw[255]={0};
            const bool kline=family==MemsEcuFamily::Mems19;
            if(!mems_lock(&m_memsinfo))return false;
            const auto rx=[&](uint8_t *p,uint16_t n){return mems_read_serial(&m_memsinfo,p,n);};
            const auto tx=[&](uint8_t c){
                if(!kline)return mems_send_command(&m_memsinfo,c);
                uint8_t echo=0;
                if(mems_write_serial(&m_memsinfo,&c,1)!=1)return false;
                if(m_kline19LocalEcho&&(rx(&echo,1)!=1||echo!=c))return false;
                return rx(&echo,1)==1&&echo==c;
            };
            const bool ok=MemsIndependent::packet(0x80,raw,tx,rx);
            mems_unlock(&m_memsinfo);
            if(!ok||!Mems222::decodeLegacyHotRaw(raw,raw[0],sample))return false;
#else
            mems_data d{};
            if(!::mems_read(&m_memsinfo,&d))return false;
            sample.rpm=d.engine_rpm;sample.coolant=d.coolant_temp;sample.contact=d.idle_switch;
            sample.dtc0=d.dtc0;sample.dtc1=d.dtc1;sample.hot=d.idle_hot;
            sample.position=d.iac_position;sample.positionKnown=true;
#endif
            sample.valid=true;
            return true;
        };
        const auto putPosition=[&](const QString &phase,const Mems222::LegacyHotSample &s){
            if(s.positionKnown)report.insert(phase+QStringLiteral("_position"),s.position);
            const auto relation=Mems222::legacyHotRelation(s);
            report.insert(phase+QStringLiteral("_relation"),int(relation));
            if(relation!=Mems222::LegacyHotRelation::Unavailable)
                report.insert(phase+QStringLiteral("_gap"),int(s.hot)-int(s.position));
        };
        Mems222::LegacyHotSample before,after;
        report.insert(QStringLiteral("read_only"),readOnly);
        report.insert(QStringLiteral("automatic"),automatic);
        if(stop())interrupted=true;
        else if(!read(before))lost=true;
        else{
            report.insert(QStringLiteral("before"),before.hot);
            report.insert(QStringLiteral("before_rpm"),before.rpm);
            if(Mems219::temperatureAvailable(before.coolant))
                report.insert(QStringLiteral("before_coolant_c"),Mems219::temperatureC(before.coolant));
            putPosition(QStringLiteral("before"),before);
            report.insert(QStringLiteral("conditions_before"),Mems222::legacyHotReady(before));
            if(stop())interrupted=true;
            else if(readOnly){readback=true;}
            else if(automatic){
                using Step=Mems222::LegacyHotAutoStep;
                const auto plan=Mems222::legacyHotAutoPlan(before);
                report.insert(QStringLiteral("auto_plan_valid"),plan.valid);
                bool reached=false,already=false;
                int count=0;
                if(plan.valid){
                    report.insert(QStringLiteral("auto_target"),plan.target);
                    report.insert(QStringLiteral("command"),plan.command);
                    if(!plan.command){already=true;readback=true;}
                    else{
                        QElapsedTimer clock;clock.start();
                        unsigned previous=before.hot;
                        // Bounded host adaptation, not the original tactic's timing.
                        while(count<50&&clock.elapsed()<15000&&!stop()&&m_mappedInjectionRequested.loadAcquire()==0){
                            attempted=true;++count;readback=false;
                            // Clear previous step evidence before issuing the next order.
                            for(const auto *key:{"reply","after","after_rpm","conditions_after","after_position","after_relation","after_gap","delta","stepper_delta","gap_reduction","reply_stepper_gap"})
                                report.remove(QString::fromLatin1(key));
                            received=guardedMemsTestActuator(static_cast<actuator_cmd>(plan.command),&reply);
                            if(!received){lost=true;break;}
                            report.insert(QStringLiteral("reply"),int(reply));
                            if(stop()){interrupted=true;break;}
                            readback=read(after);
                            if(!readback){lost=true;break;}
                            report.insert(QStringLiteral("after"),after.hot);
                            report.insert(QStringLiteral("after_rpm"),after.rpm);
                            report.insert(QStringLiteral("conditions_after"),Mems222::legacyHotReady(after));
                            putPosition(QStringLiteral("after"),after);
                            const auto movement=Mems222::legacyHotMovement(before,after);
                            if(movement.hotKnown)report.insert(QStringLiteral("delta"),movement.hotDelta);
                            if(movement.positionKnown)report.insert(QStringLiteral("stepper_delta"),movement.positionDelta);
                            if(movement.gapKnown)report.insert(QStringLiteral("gap_reduction"),movement.gapReduction);
                            int replyGap=0;
                            if(Mems222::legacyHotReplyGap(received,reply,after,replyGap))
                                report.insert(QStringLiteral("reply_stepper_gap"),replyGap);
                            const auto step=Mems222::legacyHotAutoStep(plan,previous,reply,after);
                            if(step==Step::Reached){reached=true;break;}
                            if(step==Step::Invalid||stop()){interrupted=true;break;}
                            previous=after.hot;
                        }
                        if(!reached)interrupted=true;
                    }
                }else interrupted=true;
                report.insert(QStringLiteral("auto_count"),count);
                report.insert(QStringLiteral("auto_reached"),reached);
                report.insert(QStringLiteral("auto_already"),already);
            }
            else if(!Mems222::legacyHotReady(before))interrupted=true;
            else{
                attempted=true;received=guardedMemsTestActuator(static_cast<actuator_cmd>(command),&reply);
                if(received){
                    report.insert(QStringLiteral("reply"),int(reply));
                    if(!stop()){
                        readback=read(after);
                        if(readback){
                            report.insert(QStringLiteral("after"),after.hot);
                            report.insert(QStringLiteral("after_rpm"),after.rpm);
                            const auto movement=Mems222::legacyHotMovement(before,after);
                            if(movement.hotKnown)report.insert(QStringLiteral("delta"),movement.hotDelta);
                            if(movement.positionKnown)report.insert(QStringLiteral("stepper_delta"),movement.positionDelta);
                            if(movement.gapKnown)report.insert(QStringLiteral("gap_reduction"),movement.gapReduction);
                            report.insert(QStringLiteral("conditions_after"),Mems222::legacyHotReady(after));
                            putPosition(QStringLiteral("after"),after);
                            int replyGap=0;
                            if(Mems222::legacyHotReplyGap(received,reply,after,replyGap))
                                report.insert(QStringLiteral("reply_stepper_gap"),replyGap);
                        }else lost=true;
                    }else interrupted=true;
                }else lost=true;
            }
        }
        // Manual adjustment remains single-shot. Automatic mode stops on
        // nonprogress, invalid readback, cancellation or its host limits; never save.
        if(lost||(attempted&&!readback)){
            m_stopPolling=true;m_connectedState.storeRelease(0);
            m_naSession.discardPair();
            QMutexLocker lock(&m_dataMutex);m_naSnapshot.discardPair();m_sampleAvailability.invalidate();
        }
        {
            QMutexLocker lock(&m_legacySignalMutex);
            if(m_legacySignalCancelled||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0)interrupted=true;
            m_legacySignalToken=0;m_legacySignalCancelled=false;m_legacyOutput=0;m_legacyStepperLogPath.clear();
        }
        report.insert(QStringLiteral("attempted"),attempted);
        report.insert(QStringLiteral("received"),received);
        report.insert(QStringLiteral("readback"),readback);
        report.insert(QStringLiteral("interrupted"),interrupted);
        report.insert(QStringLiteral("communication_lost"),lost);
        emit legacyOutputTestFinished(token,logPath,report);
        return;
    }
    if(output){
        const auto commands=Mems222::legacyOutputCommands(output);
        QVariantMap report{{QStringLiteral("output"),output}};
        bool attempted=false,received=false,offReceived=false,released=false,interrupted=false;
        uint8_t reply=0xff,offReply=0xff,releaseReply=0xff;
        const auto stop=[&](){return cancelled()||m_stopPolling||m_instrumentRequest.loadAcquire()!=0||
            m_mode4BenchRequest.loadAcquire()!=0||m_mappedInjectionRequested.loadAcquire()!=0||
            diagnosticMode()!=MemsDiagnosticMode::Normal||ecuFamily()!=family;};
        if(engineStopped&&commands.on&&legacySignalReadAvailable()&&!stop()&&
           !property("injectionRamTestRunning").toBool()&&!property("mappedInjectionModeActive").toBool()){
            attempted=true;
            received=guardedMemsTestActuator(static_cast<actuator_cmd>(commands.on),&reply);
            // Existing timed output convention: up to one second; no polling
            // and no event processing while the worker owns the transaction.
            // DAVP0003 checks a zero response for EF/DA/DB. Do not
            // retry automatically or treat a nonzero response as success.
            const bool injectorGroup=output>=8&&output<=10;
            if(received&&(!injectorGroup||reply==0)){
                QElapsedTimer hold;hold.start();
                while(hold.elapsed()<1000&&!stop())QThread::msleep(25);
            }
            interrupted=stop();
            if(commands.off!=0xf4)
                offReceived=guardedMemsTestActuator(static_cast<actuator_cmd>(commands.off),&offReply);
            // Always release even on cancellation or missing start response.
            // Admission required no pre-existing forced output.
            released=guardedMemsTestActuator(MEMS_AllActuatorsOff,&releaseReply)&&releaseReply==0;
            if(commands.off==0xf4){offReceived=released;offReply=releaseReply;}
            if(!received||!offReceived||!released){
                m_stopPolling=true;m_connectedState.storeRelease(0);
                m_naSession.discardPair();
                QMutexLocker lock(&m_dataMutex);m_naSnapshot.discardPair();m_sampleAvailability.invalidate();
            }
        }else interrupted=true;
        {
            QMutexLocker lock(&m_legacySignalMutex);
            if(m_legacySignalCancelled||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0)interrupted=true;
            m_legacySignalToken=0;m_legacySignalCancelled=false;m_legacyOutput=0;m_legacyStepperLogPath.clear();
        }
        report.insert(QStringLiteral("attempted"),attempted);
        report.insert(QStringLiteral("received"),received);
        report.insert(QStringLiteral("off_received"),offReceived);
        report.insert(QStringLiteral("released"),released);
        report.insert(QStringLiteral("response_accepted"),received&&((output<8||output>10)||reply==0));
        report.insert(QStringLiteral("interrupted"),interrupted);
        if(received)report.insert(QStringLiteral("reply"),int(reply));
        if(offReceived)report.insert(QStringLiteral("off_reply"),int(offReply));
        if(released)report.insert(QStringLiteral("release_reply"),int(releaseReply));
        emit legacyOutputTestFinished(token,logPath,report);
        return;
    }
    if(temperature){
        // DAVP0011 uses CC with zero reply, followed by 80/0D.
        // Operator-approved clear only; retain pre-clear evidence.
        QVariantMap report;
        bool attempted=false,acknowledged=false,complete=false,communicationLost=false,interrupted=false;
        QElapsedTimer clock;clock.start();
        const auto stop=[&](){return cancelled()||clock.elapsed()>30000||
            !legacySignalReadAvailable()||m_stopPolling||
            property("injectionRamTestRunning").toBool()||property("mappedInjectionModeActive").toBool();};
        const auto read=[&](bool baseline,unsigned &dtc,bool &stopped){
#ifdef MEMS_NATIVE_KLINE_19
            uint8_t a[255]={0},b[255]={0};
            const bool kline=family==MemsEcuFamily::Mems19;
            if(!mems_lock(&m_memsinfo))return false;
            const auto rx=[&](uint8_t *p,uint16_t n){return mems_read_serial(&m_memsinfo,p,n);};
            const auto tx=[&](uint8_t command){
                if(!kline)return mems_send_command(&m_memsinfo,command);
                uint8_t echo=0;
                if(mems_write_serial(&m_memsinfo,&command,1)!=1)return false;
                if(m_kline19LocalEcho&&(rx(&echo,1)!=1||echo!=command))return false;
                return rx(&echo,1)==1&&echo==command;
            };
            const bool ok=baseline?MemsIndependent::pair(a,b,tx,rx):MemsIndependent::packet(0x80,a,tx,rx);
            mems_unlock(&m_memsinfo);
            if(!ok||a[0]<=25)return false;
            stopped=a[1]==0&&a[2]==0&&a[25]==0;dtc=a[13];
            if(baseline){
                report.insert(QStringLiteral("before_80"),QString::fromLatin1(QByteArray(reinterpret_cast<const char*>(a),a[0]).toHex(' ')));
                report.insert(QStringLiteral("before_7d"),QString::fromLatin1(QByteArray(reinterpret_cast<const char*>(b),b[0]).toHex(' ')));
            }
#else
            mems_data data{};
            if(!::mems_read(&m_memsinfo,&data))return false;
            stopped=data.engine_rpm==0&&data.uk3==0;dtc=data.dtc0;
            if(baseline){
                QVariantList groups;
                groups<<unsigned(data.dtc0)<<unsigned(data.dtc1)<<unsigned(data.dtc2)<<unsigned(data.dtc3)<<unsigned(data.dtc4)<<unsigned(data.dtc5);
                report.insert(QStringLiteral("before_dtc_groups"),groups);
            }
#endif
            return true;
        };
        unsigned before=0,after=0;
        Mems222::LegacyTemperatureRecurrence recurrence;
        const auto *profile=m_naSession.readingProfile().documented;
        const bool fuelMaskQualified=profile&&
            Mems16Na::circuit(profile,Mems16Na::Group::Dtc0,0x20u)==Mems16Na::Circuit::FuelTemperatureSensor&&
            (Mems16Na::definition(profile,Mems16Na::Group::Dtc0).faultMask&0x20u)!=0u;
        report.insert(QStringLiteral("fuel_mask_qualified"),fuelMaskQualified);
        bool stopped=false;
        if(!engineStopped||stop())interrupted=true;
        else if(!read(true,before,stopped))communicationLost=true;
        else{
            recurrence.baseline(before);
            report.insert(QStringLiteral("before_dtc0"),before);
            if(!stopped||stop())interrupted=true;
            else{
                // Retain baseline in the communication journal before CC.
                emit resetCommandDiagnostic(QStringLiteral("DAVP0011_BEFORE ")+QString::fromUtf8(QJsonDocument::fromVariant(report).toJson(QJsonDocument::Compact)));
                if(stop())interrupted=true;
                else{
                    attempted=true;uint8_t reply=0xff;
#ifdef MEMS_NATIVE_KLINE_19
                    const bool received=family==MemsEcuFamily::Mems19?
                        ::mems_command_kline19(&m_memsinfo,0xcc,m_kline19LocalEcho,&reply):
                        ::mems_test_actuator(&m_memsinfo,static_cast<actuator_cmd>(0xcc),&reply);
#else
                    const bool received=::mems_test_actuator(&m_memsinfo,static_cast<actuator_cmd>(0xcc),&reply);
#endif
                    if(received)report.insert(QStringLiteral("clear_reply"),unsigned(reply));
                    acknowledged=received&&reply==0;
                    communicationLost=!received;
                    if(acknowledged){
                        QElapsedTimer observation;observation.start();
                        while(!stop()){
                            const bool finalSample=observation.elapsed()>=10000;
                            if(!read(false,after,stopped)){communicationLost=true;break;}
                            if(!stopped||stop()){interrupted=true;break;}
                            recurrence.add(after,observation.elapsed());
                            if(finalSample){complete=recurrence.complete();break;}
                            QThread::msleep(100);
                        }
                        if(!complete&&!communicationLost)interrupted=true;
                    }
                }
            }
        }
        // Never show a pre-clear sample as the post-clear state.
        if(attempted){
            m_naSession.discardPair();
            QMutexLocker lock(&m_dataMutex);m_naSnapshot.discardPair();m_sampleAvailability.invalidate();
        }
        if(communicationLost||(attempted&&!acknowledged)){
            m_stopPolling=true;m_connectedState.storeRelease(0);
        }
        {
            QMutexLocker lock(&m_legacySignalMutex);
            if(m_legacySignalCancelled||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0)interrupted=true;
            m_legacySignalToken=0;m_legacySignalCancelled=false;m_legacyTemperatureRequested=false;
            m_legacyStepperRequested=false;m_legacyStepperLogPath.clear();
        }
        report.insert(QStringLiteral("attempted"),attempted);
        report.insert(QStringLiteral("acknowledged"),acknowledged);
        report.insert(QStringLiteral("complete"),complete&&!interrupted&&!communicationLost);
        report.insert(QStringLiteral("interrupted"),interrupted);
        report.insert(QStringLiteral("communication_lost"),communicationLost);
        report.insert(QStringLiteral("samples"),recurrence.samples);
        if(recurrence.samples){
            report.insert(QStringLiteral("after_dtc0"),recurrence.after);
            report.insert(QStringLiteral("seen_dtc0"),recurrence.seen);
            report.insert(QStringLiteral("observation_ms"),qint64(recurrence.lastMs));
            QVariantList masks;
            for(unsigned i=0;i<4;++i){
                const unsigned mask=Mems222::LegacyTemperatureRecurrence::mask(i);
                QVariantMap item{{QStringLiteral("mask"),mask},
                    {QStringLiteral("before"),bool(recurrence.before&mask)},
                    {QStringLiteral("after"),bool(recurrence.after&mask)},
                    {QStringLiteral("hits"),recurrence.hits[i]}};
                if(recurrence.hits[i])item.insert(QStringLiteral("first_ms"),qint64(recurrence.firstMs[i]));
                masks.append(item);
            }
            report.insert(QStringLiteral("temperature_masks"),masks);
        }
        emit legacyTemperatureTestFinished(token,logPath,report);
        return;
    }
    if(stepper){
        Mems222::LegacyStepperCycle result;
        if(!cancelled()&&engineStopped&&legacySignalReadAvailable()&&!m_stopPolling&&
           !property("injectionRamTestRunning").toBool()&&!property("mappedInjectionModeActive").toBool()){
            QElapsedTimer clock;clock.start();
            const auto stop=[&](){return cancelled()||clock.elapsed()>30000||
                m_instrumentRequest.loadAcquire()!=0||m_mode4BenchRequest.loadAcquire()!=0||
                m_mappedInjectionRequested.loadAcquire()!=0||diagnosticMode()!=MemsDiagnosticMode::Normal;};
            const auto position=[&](unsigned &pos){
                uint8_t value=0xff;
                bool ok=false;
#ifdef MEMS_NATIVE_KLINE_19
                if(family==MemsEcuFamily::Mems19)ok=::mems_command_kline19(&m_memsinfo,MEMS_GetIACPosition,m_kline19LocalEcho,&value);
                else
#endif
                    ok=::mems_read_iac_position(&m_memsinfo,&value);
                if(ok)pos=value;
                return ok;
            };
            const auto sample=[&](Mems222::LegacyStepperSample &s){
                QElapsedTimer age;age.start();
#ifdef MEMS_NATIVE_KLINE_19
                // The interlock and TPS use only 80. Do not spend the
                // sample-age budget waiting for an unrelated 7D response.
                uint8_t raw[255]={0};
                const bool kline=family==MemsEcuFamily::Mems19;
                if(!mems_lock(&m_memsinfo))return false;
                const auto read=[&](uint8_t *p,uint16_t n){return mems_read_serial(&m_memsinfo,p,n);};
                const auto send=[&](uint8_t command){
                    if(!kline)return mems_send_command(&m_memsinfo,command);
                    uint8_t echo=0;
                    if(mems_write_serial(&m_memsinfo,&command,1)!=1)return false;
                    if(m_kline19LocalEcho&&(read(&echo,1)!=1||echo!=command))return false;
                    return read(&echo,1)==1&&echo==command;
                };
                const bool ok=MemsIndependent::packet(0x80,raw,send,read);
                mems_unlock(&m_memsinfo);
                if(!ok||raw[0]<=25)return false;
                s.stopped=raw[1]==0&&raw[2]==0&&raw[25]==0;
                s.tps=raw[9];
#else
                mems_data data{};
                if(!::mems_read(&m_memsinfo,&data))return false;
                s.stopped=data.engine_rpm==0&&data.uk3==0;
                s.tps=data.throttle_pot;
#endif
                // Same maximum acquisition age as the existing active instrument test.
                if(age.elapsed()>Mems218::instrumentMaximumSampleMs)s.stopped=false;
                return true;
            };
            result=Mems222::runLegacyStepperCycle(position,sample,
                [this](bool opening){uint8_t reply=0xff;return guardedMemsTestActuator(opening?MEMS_OpenIAC:MEMS_CloseIAC,&reply);},
                [this](){uint8_t reply=0xff;return guardedMemsTestActuator(MEMS_AllActuatorsOff,&reply)&&reply==0;},stop);
        }else result.interrupted=true;
        const bool uncertain=result.communicationLost||(result.attempted&&(!result.released||!result.positionRestored));
        if(uncertain){
            // Do not refresh an unconfirmed actuator state with more polling.
            m_stopPolling=true;m_connectedState.storeRelease(0);
            m_naSession.discardPair();
            QMutexLocker lock(&m_dataMutex);m_naSnapshot.discardPair();m_sampleAvailability.invalidate();
        }
        {
            QMutexLocker lock(&m_legacySignalMutex);
            if(m_legacySignalCancelled||m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0){
                result.interrupted=true;result.complete=false;
            }
            m_legacySignalToken=0;m_legacySignalCancelled=false;
            m_legacyStepperRequested=false;m_legacyStepperLogPath.clear();
        }
        QVariantMap report{{QStringLiteral("attempted"),result.attempted},{QStringLiteral("released"),result.released},
            {QStringLiteral("position_restored"),result.positionRestored},{QStringLiteral("complete"),result.complete},
            {QStringLiteral("interrupted"),result.interrupted},{QStringLiteral("communication_lost"),result.communicationLost},
            {QStringLiteral("initial"),result.initial},{QStringLiteral("target"),result.target},{QStringLiteral("last_position"),result.position},
            {QStringLiteral("outward_commands"),result.outward},{QStringLiteral("return_commands"),result.returning},
            {QStringLiteral("tps_count"),result.tps.count}};
        if(result.tps.count){report.insert(QStringLiteral("tps_min"),result.tps.low);report.insert(QStringLiteral("tps_max"),result.tps.high);}
        if(result.tpsInitial>=0)report.insert(QStringLiteral("tps_initial"),result.tpsInitial);
        if(result.tpsTarget>=0)report.insert(QStringLiteral("tps_target"),result.tpsTarget);
        if(result.tpsReturned>=0)report.insert(QStringLiteral("tps_returned"),result.tpsReturned);
        emit legacyStepperTestFinished(token,logPath,report);
        return;
    }
    QVariantMap report{{QStringLiteral("legacy_read"),true},
        {QStringLiteral("legacy_family_code"),static_cast<int>(family)},
        {QStringLiteral("legacy_family"),family==MemsEcuFamily::Mems19?QStringLiteral("MEMS 1.9"):QStringLiteral("MEMS 1.3 / 1.6")}};
    Mems19Protocol::SignalReadCycleResult observation;
    if(cancelled())observation.state=QStringLiteral("interrupted");
    else if(!legacySignalReadAvailable()||m_stopPolling||
            property("injectionRamTestRunning").toBool()||
            property("mappedInjectionModeActive").toBool())
        observation.state=QStringLiteral("not_performed");
    else if(!engineStopped)observation.state=QStringLiteral("engine_not_confirmed_stopped");
    else {
        QElapsedTimer clock;
        clock.start();
        observation=Mems19Protocol::observeSignalCycle(
            [this](QByteArray &reply){return sendRoscoReadCommand(0xD2u,&reply);},
            cancelled,[&clock](){return clock.elapsed();});
    }
    // A result does not prove that the ECU is ready for ordinary polling.
    // Once an exchange was attempted, close this transport via the existing
    // worker lifecycle. Its normal reconnect owner waits for disconnected().
    // No new diagnostic-mode or security-setting command is sent.
    if(observation.attempted){
        m_stopPolling=true;
        m_connectedState.storeRelease(0);
        setDiagnosticMode(MemsDiagnosticMode::Unknown);
        m_naSession.discardPair();
        QMutexLocker lock(&m_dataMutex);
        m_naSnapshot.discardPair();
        m_sampleAvailability.invalidate();
    }
    {
        QMutexLocker lock(&m_legacySignalMutex);
        if(m_legacySignalCancelled||m_disconnectRequested.loadAcquire()!=0||
           m_shutdownRequested.loadAcquire()!=0){
            observation.state=QStringLiteral("interrupted");
            observation.result=-1;
        }
        m_legacySignalToken=0;
        m_legacySignalCancelled=false;
    }
    report.insert(QStringLiteral("signal_test_state"),observation.state);
    report.insert(QStringLiteral("signal_test_pending_seen"),observation.pendingSeen);
    report.insert(QStringLiteral("legacy_exchange_attempted"),observation.attempted);
    if(observation.state==QStringLiteral("completed"))
        report.insert(QStringLiteral("signal_test_result"),observation.result);
    emit legacySignalReadFinished(token,report);
}

void MEMSInterface::discardLegacySignalRead()
{
    quint64 token=0;
    bool stepper=false,temperature=false;
    int output=0;
    QString logPath;
    {
        QMutexLocker lock(&m_legacySignalMutex);
        token=m_legacySignalToken;
        stepper=m_legacyStepperRequested;temperature=m_legacyTemperatureRequested;logPath=m_legacyStepperLogPath;output=m_legacyOutput;
        m_legacySignalToken=0;
        m_legacySignalCancelled=false;
        m_legacyStepperRequested=false;m_legacyTemperatureRequested=false;m_legacyOutput=0;m_legacyStepperLogPath.clear();
    }
    if(token&&output){emit legacyOutputTestFinished(token,logPath,QVariantMap{{QStringLiteral("output"),output},{QStringLiteral("interrupted"),true}});return;}
    if(token&&temperature){emit legacyTemperatureTestFinished(token,logPath,QVariantMap{{QStringLiteral("interrupted"),true}});return;}
    if(token&&stepper){emit legacyStepperTestFinished(token,logPath,QVariantMap{{QStringLiteral("interrupted"),true}});return;}
    if(token)emit legacySignalReadFinished(token,QVariantMap{
        {QStringLiteral("legacy_read"),true},
        {QStringLiteral("legacy_family"),ecuFamily()==MemsEcuFamily::Mems19?QStringLiteral("MEMS 1.9"):QStringLiteral("MEMS 1.3 / 1.6")},
        {QStringLiteral("signal_test_state"),QStringLiteral("interrupted")}});
}

void MEMSInterface::discardPending2JDiscreteTest()
{
    quint64 token=0;
    quint8 id=0;
    QString iacLogPath,immobiliserLogPath;
    {
        QMutexLocker lock(&m_discrete2JMutex);
        token=m_discrete2JToken;
        id=m_discrete2JId;
        if(token&&id==0xb2)iacLogPath=m_iac2JLogPath;
        if(token&&(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId()))
            immobiliserLogPath=m_immobiliser2JLogPath;
        m_iac2JLogPath.clear();
        m_immobiliser2JLogPath.clear();
        m_discrete2JToken=0;
        m_discrete2JCancelled=false;
        m_instrument2JCycleInterval=0;
        m_workshopSwitch2JClosed=false;m_workshopSwitch2JConfirmed=false;m_workshopSwitch2JTimed=false;m_workshopSwitch2JLinkOnly=false;
    }
    // Called only outside the active transaction, after admission is closed.
    if(token){
        QVariantMap report{{QStringLiteral("interrupted"),true},
                    {QStringLiteral("discarded_before_send"),true},
                    {QStringLiteral("electrical_confirmed"),false}};
        if(id==Mems2JProtocol::immobiliserAssociationId())report.insert(QStringLiteral("association"),true);
        if(id==0xb2)emit iac2JJournalReceipt(iacLogPath,report);
        if(id==Mems2JProtocol::immobiliserStatusObservationId()||id==Mems2JProtocol::immobiliserAssociationId())
            emit immobiliser2JJournalReceipt(immobiliserLogPath,report);
        emit discrete2JTestFinished(token,int(id),report);
    }
}

bool MEMSInterface::requestInstrumentTest(int action,bool resetOtherActuators)
{
    if(action<1||action>3||!instrumentNormalMode()||(instrumentOtherForced()&&!resetOtherActuators)||
       m_disconnectRequested.loadAcquire()!=0||m_shutdownRequested.loadAcquire()!=0||
       m_instrumentRequest.loadAcquire()!=0)return false;
    m_instrumentCancel.storeRelease(0);
    m_instrumentResetAuthorized.storeRelease(resetOtherActuators?1:0);
    return m_instrumentRequest.testAndSetOrdered(0,action);
}

bool MEMSInterface::instrumentFamilyMatches(Mems218::InstrumentAction action) const
{
    return action==Mems218::InstrumentAction::Tachometer
        ?ecuFamily()==MemsEcuFamily::Mems19
        :ecuFamily()==MemsEcuFamily::Rosco13_16;
}

bool MEMSInterface::finishInstrumentTest(int result)
{
    const int action=m_instrumentRequest.loadAcquire();
    if(!action)return true;
    bool restored=true;
    if(m_instrumentActive){
        uint8_t reply=0xff;
        // The global cancellation is only used within our exclusive test,
        // and only in the verified normal protocol context.
        restored=m_initComplete&&mems_is_connected(&m_memsinfo)&&
            diagnosticMode()==MemsDiagnosticMode::Normal&&
            guardedMemsTestActuator(static_cast<actuator_cmd>(Mems218::instrumentRestoreCommand),&reply)&&reply==0;
        if(!restored)result=4;
    }
    m_instrumentActive=false;
    m_instrumentResetAuthorized.storeRelease(0);
    m_instrumentRequest.storeRelease(0);
    emit instrumentTestResult(action,result);
    // No traffic may refresh the ECU watchdog after an unconfirmed restore.
    if(!restored)m_stopPolling=true;
    return restored;
}

bool MEMSInterface::serviceInstrumentTest(const mems_data *sample,qint64 sampleMs)
{
    const int request=m_instrumentRequest.loadAcquire();
    if(!request)return true;
    const auto action=static_cast<Mems218::InstrumentAction>(request);
    const bool safe=instrumentNormalMode()&&instrumentFamilyMatches(action)&&
        sampleMs<=Mems218::instrumentMaximumSampleMs&&
        (!sample||(sample->engine_rpm==0&&sample->uk3==0))&&
        Mems218::instrumentSafeSample(action,m_naSession,ecuFamily(),sample)&&
        m_disconnectRequested.loadAcquire()==0&&m_shutdownRequested.loadAcquire()==0&&
        m_instrumentCancel.loadAcquire()==0;
    if(m_instrumentActive){
        if(!safe||instrumentOtherForced())return finishInstrumentTest(2);
        if(m_instrumentTimer.elapsed()>=Mems218::instrumentDurationMs)
            return finishInstrumentTest(1);
        return true;
    }
    if(!safe)return finishInstrumentTest(3);
    if(instrumentOtherForced()){
        // The operator explicitly accepted resetting other forced outputs.
        // Do not start the instrument until a subsequent fresh normal pair.
        if(m_instrumentResetAuthorized.loadAcquire()==0)return finishInstrumentTest(3);
        m_instrumentResetAuthorized.storeRelease(0);
        uint8_t reply=0xff;
        if(!guardedMemsTestActuator(MEMS_AllActuatorsOff,&reply)||reply!=0||instrumentOtherForced()){
            finishInstrumentTest(4);
            m_stopPolling=true;
            return false;
        }
        emit allActuatorsOffAcknowledged();
        return true;
    }
    // Start only after a NEW pair containing every safety field, read by
    // this worker. Never use a cached GUI sample. One start, no repetition.
    const unsigned command=Mems218::instrumentCommand(action);
    if(command>255)return finishInstrumentTest(3);
    uint8_t reply=0xff;
    m_instrumentActive=true; // even an absent reply may mean the force was applied
    m_instrumentTimer.start();
    if(!guardedMemsTestActuator(static_cast<actuator_cmd>(command),&reply)||reply!=0){
        finishInstrumentTest(5);
        // A failed start may have desynchronised the byte stream.
        m_stopPolling=true;
        return false;
    }
    return true;
}

bool MEMSInterface::actuatorOnOffDelayTest(actuator_cmd onCmd, actuator_cmd offCmd)
{
  bool status = false;

  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    const bool onOk = guardedMemsTestActuator( onCmd, NULL);
    if (onOk)
      QThread::sleep(1);

    // Toujours demander OFF par sécurité, même si l'accusé de la commande ON
    // a échoué. Le test n'est réussi que si ON et OFF ont tous les deux réussi.
    const bool offOk = guardedMemsTestActuator( offCmd, NULL);
    status = onOk && offOk;

    if (!offOk)emit actuatorOffUnconfirmed(int(offCmd));
    if (!status)
    {
      emit errorSendingCommand();
    }
    // The UI may restore the stopped state only if OFF succeeded.
    return offOk;
  }
  else
  {
    emit notConnected();
  }

  return status;
}

void MEMSInterface::onFuelPumpTest()
{
  if(actuatorOnOffDelayTest(MEMS_FuelPumpOn, MEMS_FuelPumpOff))
    emit fuelPumpTestComplete();
}

void MEMSInterface::on_m_Purge_Valve_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_PurgeValveOn, MEMS_PurgeValveOff))
    emit PurgeValveTestComplete();
}

void MEMSInterface::onPTCRelayTest()
{
  if(actuatorOnOffDelayTest(MEMS_PTCRelayOn, MEMS_PTCRelayOff))
    emit ptcRelayTestComplete();
}

void MEMSInterface::onACRelayTest()
{
  if(actuatorOnOffDelayTest(MEMS_ACRelayOn, MEMS_ACRelayOff))
    emit acRelayTestComplete();
}

void MEMSInterface::on_m_O2Heater_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_O2HeaterOn, MEMS_O2HeaterOff))
    emit O2HeaterTestComplete();
}

void MEMSInterface::on_m_Boost_Valve_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_BoostValveOn, MEMS_BoostValveOff))
    emit BoostValveTestComplete();
}

void MEMSInterface::on_m_Fan1_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_Fan1On, MEMS_Fan1Off))
    emit Fan1TestComplete();
}

void MEMSInterface::on_m_Fan2_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_Fan2On, MEMS_Fan2Off))
    emit Fan2TestComplete();
}

void MEMSInterface::on_m_Fan3_TestButton_clicked()
{
  if(actuatorOnOffDelayTest(MEMS_Fan3On, MEMS_Fan3Off))
    emit Fan3TestComplete();
}

void MEMSInterface::onFuelPumpOn()
{
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    if (!guardedMemsTestActuator( MEMS_FuelPumpOn, NULL))
    {
      emit errorSendingCommand();
    }
  }
}

void MEMSInterface::onFuelPumpOff()
{
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_FuelPumpOff, nullptr))emit fuelPumpTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_FuelPumpOff));emit errorSendingCommand();}
    }else emit notConnected();
}

void MEMSInterface::onPTCRelayOn()
{
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    if (!guardedMemsTestActuator( MEMS_PTCRelayOn, NULL))
    {
      emit errorSendingCommand();
    }
  }
}

void MEMSInterface::onPTCRelayOff()
{
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_PTCRelayOff, nullptr))emit ptcRelayTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_PTCRelayOff));emit errorSendingCommand();}
    }else emit notConnected();
}

void MEMSInterface::onACRelayOn()
{
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    if (!guardedMemsTestActuator( MEMS_ACRelayOn, NULL))
    {
      emit errorSendingCommand();
    }
  }
}

void MEMSInterface::onACRelayOff()
{
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_ACRelayOff, nullptr))emit acRelayTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_ACRelayOff));emit errorSendingCommand();}
    }else emit notConnected();
}

void MEMSInterface::onIgnitionCoilTest()
{
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    uint8_t reply=0;
    const bool received=guardedMemsTestActuator(MEMS_FireCoil, &reply);
    emit actuatorTestReply(true,received,int(reply),QString::fromLatin1(m_naSession.firmwareName().data(),int(m_naSession.firmwareName().size())));
    if(!received)emit errorSendingCommand();
  }
}

void MEMSInterface::onFuelInjectorTest()
{
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
    uint8_t reply=0;
    const bool received=guardedMemsTestActuator(MEMS_TestInjectors, &reply);
    emit actuatorTestReply(false,received,int(reply),QString::fromLatin1(m_naSession.firmwareName().data(),int(m_naSession.firmwareName().size())));
    if(!received)emit errorSendingCommand();
  }
}
void MEMSInterface::adjustLearnedSetting2J(uint8_t id,int direction)
{
    using O=Mems2JProtocol::LearnedSettingOutcome;
    const auto cancelled=[this](){return m_shutdownRequested.loadAcquire()!=0||m_disconnectRequested.loadAcquire()!=0;};
    if(ecuFamily()!=MemsEcuFamily::Mems2J||!isConnected()||!m_mems2j||!m_mems2j->isOpen()||
       m_stopPolling||cancelled()||property("injectionRamTestRunning").toBool()||
       property("mappedInjectionModeActive").toBool()){
        if(!cancelled())emit settings2JResult(int(O::NotSent));
        return;
    }
    const auto prior=mems2jValues();
    const auto result=m_mems2j->adjustLearnedSetting(id,direction,cancelled);
    const auto after=m_mems2j->values();
    {QMutexLocker locker(&m_dataMutex);m_mems2jValues=after;m_mems2jFaults=m_mems2j->faults();}
    emit resetCommandDiagnostic(QStringLiteral("REGLAGE2J_31%1_ETAT=%2_CIBLE=%3_AVANT=%4_ACK=%5_APRES=%6")
        .arg(id,2,16,QLatin1Char('0')).arg(int(result.outcome)).arg(result.target)
        .arg(QString::fromLatin1(result.before.toHex()),QString::fromLatin1(result.ack.toHex()),QString::fromLatin1(result.after.toHex())));
    if(result.recoveryRequired||m_mems2j->manualReconnectRequiredAfterActuation())m_stopPolling=true;
    // dataReady alone no longer feeds the main window. Publish the immutable
    // receipt used by live displays, before the result message, without a new
    // serial request. Interrupted receipts remain historical evidence only.
    if(MemsStructuredSample::hasNewEvidence(after,prior)){
        if(cancelled()||m_stopPolling)publishTerminalEvidence(after,QStringLiteral("MEMS2J"));
        else{
            auto record=after;
            record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
            emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),m_mems2j->faults());
        }
    }
    if(!cancelled()){
        emit dataReady();
        emit settings2JResult(int(result.outcome));
    }
}

void MEMSInterface::manageLearnedSettings2J(bool reset)
{
    using O=Mems2JProtocol::LearnedSettingOutcome;
    using Operation=Mems2JProtocol::LearnedSettingsOperation;
    const auto cancelled=[this](){return m_shutdownRequested.loadAcquire()!=0||m_disconnectRequested.loadAcquire()!=0;};
    if(ecuFamily()!=MemsEcuFamily::Mems2J||!isConnected()||!m_mems2j||!m_mems2j->isOpen()||
       m_stopPolling||cancelled()||property("injectionRamTestRunning").toBool()||
       property("mappedInjectionModeActive").toBool()){
        if(!cancelled())emit settings2JResult(int(O::NotSent));
        return;
    }
    const auto prior=mems2jValues();
    const auto result=m_mems2j->adjustLearnedSetting(0,0,cancelled,
        reset?Operation::ResetCorrections:Operation::Save);
    const auto after=m_mems2j->values();
    {QMutexLocker locker(&m_dataMutex);m_mems2jValues=after;m_mems2jFaults=m_mems2j->faults();}
    const QString detail=QStringLiteral("REGLAGE2J_%1_ETAT=%2_AVANT=%3_ACK=%4_DERNIERE_RELECTURE=%5")
        .arg(reset?QStringLiteral("RESET_CORRECTIONS"):QStringLiteral("SAVE_REQUEST"))
        .arg(int(result.outcome)).arg(QString::fromLatin1(result.before.toHex()),
        QString::fromLatin1(result.ack.toHex()),QString::fromLatin1(result.after.toHex()));
    if(reset)emit resetCommandDiagnostic(detail);else emit adjustmentsSaveDiagnostic(detail);
    if(result.recoveryRequired||m_mems2j->manualReconnectRequiredAfterActuation())m_stopPolling=true;
    // dataReady alone no longer feeds the main window. Publish the immutable
    // receipt used by live displays, before the result message, without a new
    // serial request. Interrupted receipts remain historical evidence only.
    if(MemsStructuredSample::hasNewEvidence(after,prior)){
        if(cancelled()||m_stopPolling)publishTerminalEvidence(after,QStringLiteral("MEMS2J"));
        else{
            auto record=after;
            record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
            emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),m_mems2j->faults());
        }
    }
    if(!cancelled()){
        emit dataReady();
        emit settings2JResult(int(result.outcome));
    }
}

void MEMSInterface::on_m_fuel_trim_plusButton_clicked()
{
 if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xdb,+1);return;}
 if (m_initComplete && mems_is_connected(&m_memsinfo))
 {
     if (!guardedMemsTestActuator(MEMS_FuelTrimPlus,NULL))
     {
       emit errorSendingCommand();
     }
}

}

 void MEMSInterface::on_m_fuel_trim_minusButton_clicked()
 {
     if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xdb,-1);return;}
  if (m_initComplete && mems_is_connected(&m_memsinfo))
  {
      if (!guardedMemsTestActuator( MEMS_FuelTrimMinus, NULL))
      {
        emit errorSendingCommand();
      }
 }
 }

  void MEMSInterface::on_m_idle_decay_plusButton_clicked()
  {
   if (m_initComplete && mems_is_connected(&m_memsinfo))
   {
       if (!guardedMemsTestActuator(MEMS_IdleDecayPlus, NULL))
       {
         emit errorSendingCommand();
       }
  }
  }

    void MEMSInterface::on_m_idle_decay_minusButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_IdleDecayMinus, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }

    void MEMSInterface::on_m_idle_speed_plusButton_clicked()
    {
     if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xc6,+1);return;}
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_IdleSpeedPlus, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }

    void MEMSInterface::on_m_idle_speed_minusButton_clicked()
    {
     if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xc6,-1);return;}
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_IdleSpeedMinus, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
    void MEMSInterface::on_m_ignition_advance_plusButton_clicked()
    {
     if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xc5,+1);return;}
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_IgnitionAdvancePlus, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
    void MEMSInterface::on_m_ignition_advance_minusButton_clicked()
    {
     if(ecuFamily()==MemsEcuFamily::Mems2J){adjustLearnedSetting2J(0xc5,-1);return;}
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_IgnitionAdvanceMinus, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }

//mems_Purge_Valve_On(mems_info* info, uint8_t* data)
    void MEMSInterface::on_m_Purge_Valve_OnButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_PurgeValveOn, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
    void MEMSInterface::on_m_Purge_Valve_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_PurgeValveOff, nullptr))emit PurgeValveTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_PurgeValveOff));emit errorSendingCommand();}
    }else emit notConnected();
}
    void MEMSInterface::on_m_O2Heater_OnButton_clicked()
    {
		// void sleep();
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
		if (!guardedMemsTestActuator(MEMS_O2HeaterOn, NULL))
         {
           emit errorSendingCommand();
         }
		/*  else 
		 {
			 QThread::sleep(5);
			 emit turnO2HeaterOff();
		 } */
		 /* if (guardedMemsTestActuator(MEMS_O2HeaterOn, NULL))
		 {
			 QThread::sleep(2);
			 emit turnO2HeaterOff();
		 } */
		  
    }
    }
    void MEMSInterface::on_m_O2Heater_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_O2HeaterOff, nullptr))emit O2HeaterTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_O2HeaterOff));emit errorSendingCommand();}
    }else emit notConnected();
}
    void MEMSInterface::on_m_Boost_Valve_OnButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_BoostValveOn, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
	void MEMSInterface::on_m_Boost_Valve_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_BoostValveOff, nullptr))emit BoostValveTestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_BoostValveOff));emit errorSendingCommand();}
    }else emit notConnected();
}
    void MEMSInterface::on_m_Fan1_OnButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_Fan1On, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
    void MEMSInterface::on_m_Fan2_OnButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_Fan2On, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
	void MEMSInterface::on_m_Fan3_OnButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_Fan3On, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }

    void MEMSInterface::on_m_Fan1_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_Fan1Off, nullptr))emit Fan1TestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_Fan1Off));emit errorSendingCommand();}
    }else emit notConnected();
}
    void MEMSInterface::on_m_Fan2_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_Fan2Off, nullptr))emit Fan2TestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_Fan2Off));emit errorSendingCommand();}
    }else emit notConnected();
}
	void MEMSInterface::on_m_Fan3_OffButton_clicked()
    {
    if(m_initComplete && mems_is_connected(&m_memsinfo)){
      if(guardedMemsTestActuator(MEMS_Fan3Off, nullptr))emit Fan3TestComplete();
      else {emit actuatorOffUnconfirmed(int(MEMS_Fan3Off));emit errorSendingCommand();}
    }else emit notConnected();
}
	
	void MEMSInterface::on_m_IACMinusButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_CloseIAC, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
	void MEMSInterface::on_m_IACPlusButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         if (!guardedMemsTestActuator(MEMS_OpenIAC, NULL))
         {
           emit errorSendingCommand();
         }
    }
    }
	
	void MEMSInterface::on_m_AllActuatorsOffButton_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {
         uint8_t reply=0xff;
         if (!guardedMemsTestActuator(MEMS_AllActuatorsOff, &reply) || reply!=0)
         {
           emit errorSendingCommand();
         }
         else
         {
           emit allActuatorsOffAcknowledged();
         }
    }
    }

// This slot runs only on the serial worker, never inside a receive loop.
void MEMSInterface::onInteractive2JRequested(QByteArray request,bool secure,QString port,int confirmedTopology)
{
    const auto cancelled=[this](){return m_shutdownRequested.loadAcquire()!=0||
        m_disconnectRequested.loadAcquire()!=0;};
    const auto finish=[this,&request](int status,const QByteArray &reply=QByteArray(),const QByteArray &cleanup=QByteArray()){
        emit interactive2JFinished(status,request,reply,cleanup);
    };
    if(cancelled()){finish(0);return;}
    if(!Mems2JProtocol::interactiveSupportedRequest(request)){finish(7);return;}
    if(!secure&&Mems2JProtocol::interactiveMaintenanceRequest(request)){finish(8);return;}
    if(Mems2JProtocol::interactiveRequiresConfirmation(request)&&confirmedTopology==0){finish(0);return;}
    if(port.isEmpty()){
        if(!secure){finish(5);return;}
        if(!isConnected()||ecuFamily()!=MemsEcuFamily::Mems2J||
           !m_mems2j||!m_mems2j->isOpen()||m_stopPolling||
           diagnosticMode()!=MemsDiagnosticMode::Normal){finish(6);return;}
        {
            QMutexLocker lock(&m_discrete2JMutex);
            if(m_discrete2JToken!=0||m_instrumentRequest.loadAcquire()!=0){
                finish(0);return;
            }
        }
        QByteArray reply,cleanup;
        const int status=m_mems2j->interactiveRead(request,cancelled,&reply,confirmedTopology,&cleanup);
        if(status==3||status==10||m_mems2j->manualReconnectRequiredAfterActuation()||
           (request==QByteArray::fromHex("20")&&status==1))m_stopPolling=true;
        finish(status,reply,cleanup);
        return;
    }
    // A standalone session is permitted only while the normal worker is idle.
    if(m_connectionAttemptActive||m_serviceLoopRunning||isConnected()||cancelled()){
        finish(6);return;
    }
    Mems2JProtocol::Session session;
    if(!session.connectTo(port,cancelled,nullptr,{},secure,false)){
        finish(4);return;
    }
    QByteArray reply,cleanup;
    const int status=session.interactiveRead(request,cancelled,&reply,confirmedTopology,&cleanup);
    session.close();
    finish(status,reply,cleanup);
}

    void MEMSInterface::on_interactive_push_button_clicked()
    {
     if (m_initComplete && mems_is_connected(&m_memsinfo))
     {


           emit errorSendingCommand();

    }
    }



/**
 * Sends a single ROSCO command that is not otherwise exposed by librosco.
 *
 * This is deliberately limited to read/session commands.  Configuration
 * writes (for example D3) are not exposed here because their semantics are
 * not sufficiently documented for safe automatic use.
 */
bool MEMSInterface::sendRoscoReadCommand(quint8 command,QByteArray *captured)
{
  if(captured)captured->clear();
  if (m_shutdownRequested.loadAcquire() != 0 ||
      (captured&&m_disconnectRequested.loadAcquire()!=0))
    return false;

  if (!(m_initComplete && mems_is_connected(&m_memsinfo)))
  {
    if(!captured)emit notConnected();
    return false;
  }

  QByteArray response;

#ifdef WIN32
  HANDLE h = m_memsinfo.sd;
  if (h == INVALID_HANDLE_VALUE || h == NULL)
  {
    if(!captured)emit notConnected();
    return false;
  }

  COMMTIMEOUTS oldTimeouts;
  COMMTIMEOUTS timeouts;
  if (!GetCommTimeouts(h, &oldTimeouts))
  {
    if(!captured)emit errorSendingCommand();
    return false;
  }

  memset(&timeouts, 0, sizeof(timeouts));
  timeouts.ReadIntervalTimeout = 20;
  timeouts.ReadTotalTimeoutConstant = 120;
  timeouts.ReadTotalTimeoutMultiplier = 5;
  timeouts.WriteTotalTimeoutConstant = 120;
  timeouts.WriteTotalTimeoutMultiplier = 5;
  if (!SetCommTimeouts(h, &timeouts))
  {
    if(!captured)emit errorSendingCommand();
    return false;
  }

  PurgeComm(h, PURGE_RXCLEAR);

  DWORD written = 0;
  unsigned char tx = command;
  if (!ecu_trace_write_file(h, &tx, 1, &written, NULL) || written != 1)
  {
    if(!SetCommTimeouts(h, &oldTimeouts))
      m_stopPolling=true;
    if(!captured)emit errorSendingCommand();
    return false;
  }

  // Responses are short single-frame ROSCO replies. Read until the
  // inter-byte timeout expires, with a hard upper bound.
  QElapsedTimer timer;
  timer.start();
  QElapsedTimer hardLimit;
  hardLimit.start();
  while (timer.elapsed() < 350 && hardLimit.elapsed() < 750 &&
         m_shutdownRequested.loadAcquire() == 0 && m_disconnectRequested.loadAcquire() == 0)
  {
    unsigned char b = 0;
    DWORD n = 0;
    if (ecu_trace_read_file(h, &b, 1, &n, NULL) && n == 1)
    {
      response.append(char(b));
      timer.restart();
    }
    // No nested serial requests during any identification/status read.
    // Cancellation remains available through the atomic flags above.
    // The normal service loop dispatches queued requests after this transaction.
  }

  if (!SetCommTimeouts(h, &oldTimeouts))
  {
    // The original polling timings could not be restored. Do not continue
    // silently with the temporary read configuration.
    m_stopPolling=true;
    if(!captured)emit errorSendingCommand();
    return false;
  }

  // Remove only the extra cable-local echo. Preserve the ECU response
  // (command echo + payload) for D1, D2 and F0 and the existing test page.
  if (ecuFamily() == MemsEcuFamily::Mems19)
      response = Mems19Protocol::normalizedReply(response, command,
                                                m_kline19LocalEcho);
#else
  int fd = m_memsinfo.sd;
  if (fd < 0)
  {
    if(!captured)emit notConnected();
    return false;
  }

  unsigned char tx = command;
  if (write(fd, &tx, 1) != 1)
  {
    if(!captured)emit errorSendingCommand();
    return false;
  }

  QElapsedTimer timer;
  timer.start();
  QElapsedTimer hardLimit;
  hardLimit.start();
  while (timer.elapsed() < 350 && hardLimit.elapsed() < 750 &&
         m_shutdownRequested.loadAcquire() == 0 && m_disconnectRequested.loadAcquire() == 0)
  {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 30000;
    int ready = select(fd + 1, &set, NULL, NULL, &tv);
    if (ready > 0 && FD_ISSET(fd, &set))
    {
      unsigned char buf[64];
      ssize_t n = read(fd, buf, sizeof(buf));
      if (n > 0)
      {
        response.append(reinterpret_cast<const char*>(buf), int(n));
        timer.restart();
      }
    }
  }
#endif

  if (m_shutdownRequested.loadAcquire() == 0) {
    if ((ecuFamily()==MemsEcuFamily::Rosco13_16 || ecuFamily()==MemsEcuFamily::Mems19) && (command==0xD0 || command==0xD1)) {
      // Optional D1 silence or an unchanged identity cannot invalidate
      // already published measurements. A changed identity/profile still
      // requires a new sample and cannot reinterpret the previous one.
      if(m_naSession.applyIdentificationReply(command,
           std::vector<std::uint8_t>(response.begin(),response.end()))){
        QMutexLocker locker(&m_dataMutex);
        m_naSnapshot=m_naSession;
        m_sampleAvailability.invalidate();
      }
    }
    if(captured)*captured=response;
    emit protocolResponse(command, response);
    return m_disconnectRequested.loadAcquire()==0;
  }
  return false;
}
