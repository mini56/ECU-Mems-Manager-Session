// MEMS protocol dispatcher: mode/family negotiation and guarded commands.
// The low-level transport is compiled independently from memsinterface.cpp.
#include "memsinterface.h"
#include "ecucommunicationtraceapp.h"

#include <QElapsedTimer>
#include <QDateTime>
#include <QDebug>
#include <QThread>
#include <QVariant>
#include <QSerialPort>
#ifdef __APPLE__
#include <sys/ioctl.h>
#include <termios.h>
#endif
#include "serialadapterdetector.h"
#include "mems19protocol.h"
#include "mems2jprotocol.h"
#include "mems3protocol.h"
#include "mems_structured_sample_qt.h"

MemsEcuFamily MEMSInterface::ecuFamily() const
{
    return static_cast<MemsEcuFamily>(m_ecuFamily.loadAcquire());
}

MemsDiagnosticMode MEMSInterface::diagnosticMode() const
{
    return static_cast<MemsDiagnosticMode>(m_diagnosticMode.loadAcquire());
}

void MEMSInterface::setEcuFamily(MemsEcuFamily family)
{
    m_ecuFamily.storeRelease(static_cast<int>(family));
}

void MEMSInterface::setDiagnosticMode(MemsDiagnosticMode mode)
{
    m_diagnosticMode.storeRelease(static_cast<int>(mode));
}

void MEMSInterface::resetProtocolContext()
{
    setDiagnosticMode(MemsDiagnosticMode::Unknown);
    setEcuFamily(MemsEcuFamily::Unknown);
}

bool MEMSInterface::guardedMemsTestActuator(actuator_cmd cmd, uint8_t *data)
{
    // Les commandes historiques utilisent le dialogue normal; aucune liste
    // de firmwares ni recherche dans une base n'est un prerequis.
    if (!m_initComplete || !mems_is_connected(&m_memsinfo) ||
        diagnosticMode()!=MemsDiagnosticMode::Normal){
        emit actuatorExchangeFinished(int(cmd),false,0);
        return false;
    }
    // An earlier actuator command might have left a forced output active.
    // Be conservative even on a missing acknowledgement; only an acknowledged
    // general cancellation clears the marker. Adjustment commands are excluded.
    switch(quint8(cmd)){
    case 0x11:case 0x01:case 0x12:case 0x02:case 0x13:case 0x03:
    case 0x18:case 0x08:case 0x19:case 0x09:case 0x1b:case 0x0b:
    case 0x1d:case 0x0d:case 0x1e:case 0x0e:case 0x6f:case 0x67:
    case 0xf7:case 0xef:case 0xf8:case 0xfd:case 0xfe:
    case 0xda:case 0xdb:case 0x30:case 0x20:
        m_instrumentOtherForced.storeRelease(1);break;
    default:break;
    }
    uint8_t observedReply=0xff;
    uint8_t *reply=&observedReply;
    bool ok;
#ifdef MEMS_NATIVE_KLINE_19
    if (ecuFamily() == MemsEcuFamily::Mems19)
        ok=::mems_command_kline19(&m_memsinfo,quint8(cmd),m_kline19LocalEcho,reply);
    else
#endif
        ok=::mems_test_actuator(&m_memsinfo,cmd,reply);
    if(ok&&data)*data=observedReply;
    if(quint8(cmd)==0xf4&&ok&&observedReply==0&&diagnosticMode()==MemsDiagnosticMode::Normal)
        m_instrumentOtherForced.storeRelease(0);
    emit actuatorExchangeFinished(int(cmd),ok,int(observedReply));
    return ok;
}

bool MEMSInterface::guardedMemsMoveIac(uint8_t desiredPos)
{
    if (!m_initComplete || !mems_is_connected(&m_memsinfo) ||
        diagnosticMode()!=MemsDiagnosticMode::Normal)
        return false;
    m_instrumentOtherForced.storeRelease(1);
#ifdef MEMS_NATIVE_KLINE_19
    if (ecuFamily() == MemsEcuFamily::Mems19)
        return ::mems_move_iac_kline19(&m_memsinfo, desiredPos,
                                        m_kline19LocalEcho);
#endif
    return ::mems_move_iac(&m_memsinfo, desiredPos);
}

bool MEMSInterface::guardedClearFaults()
{
    if (property("injectionRamTestRunning").toBool() ||
        property("mappedInjectionModeActive").toBool())
        return false;
    const auto cancelled=[this]() {
        return m_shutdownRequested.loadAcquire()!=0 ||
               m_disconnectRequested.loadAcquire()!=0;
    };
    // KWP-like MEMS 2J and MEMS 3 have their own framed clear-DTC service,
    // never pass them to the one-byte historical ROSCO implementation.
    const auto family=ecuFamily();
    if(family==MemsEcuFamily::Mems2J&&(m_stopPolling||cancelled()))return false;
    if (family==MemsEcuFamily::Mems2J || family==MemsEcuFamily::Mems3) {
        const QVariantMap prior=family==MemsEcuFamily::Mems2J
            ? (m_mems2j?m_mems2j->values():QVariantMap())
            : (m_mems3?m_mems3->values():QVariantMap());
        // Capture the qualified pre-clear snapshot before changing the ECU.
        const QByteArray beforeFaults=family==MemsEcuFamily::Mems2J&&
            Mems2JProtocol::faultReportReceipt(prior,QDateTime::currentMSecsSinceEpoch()).current?
            MemsStructuredSample::diagnosticPayload(prior.value(QStringLiteral("faults_raw"))):QByteArray();
        QByteArray acknowledgement;
        using Status=Mems2JProtocol::ReplyStatus;
        Status receipt=Status::Timeout;
        bool sent=false;
        const bool ok=family==MemsEcuFamily::Mems2J
            ? (m_mems2j && m_mems2j->clearFaults(cancelled,&acknowledgement,&receipt,&sent))
            : (m_mems3 && m_mems3->clearFaults(cancelled,&acknowledgement));
        // A 2J clear exchange can also receive late 21/23 frames. Preserve
        // new evidence before the successful-clear cache update, or before
        // cancellation bypasses the next polling cycle. Never publish it live.
        if(family==MemsEcuFamily::Mems2J&&m_mems2j){
            if(m_mems2j->manualReconnectRequiredAfterActuation()||receipt==Status::StoppedPositive||receipt==Status::StoppedNegative)m_stopPolling=true;
            if(!ok)emit resetCommandDiagnostic(Mems2JProtocol::mutationRefused(receipt,acknowledgement)?
                QStringLiteral("CLEAR2J_CB_REFUS_TERMINAL"):sent?
                QStringLiteral("CLEAR2J_CB_EMISSION_INCERTAINE"):QStringLiteral("CLEAR2J_CB_NON_EMIS"));
            const auto after=m_mems2j->values();
            if(MemsStructuredSample::hasNewEvidence(after,prior))
                publishTerminalEvidence(after,QStringLiteral("MEMS2J"));
        }
        if(ok){
            // Preserve the acknowledged event even without a prior DTC read.
            const auto evidence=MemsStructuredSample::clearAcknowledgementEvidence(
                prior,acknowledgement,QDateTime::currentMSecsSinceEpoch());
            if(!evidence.isEmpty())
                publishTerminalEvidence(evidence,family==MemsEcuFamily::Mems3?QStringLiteral("MEMS3"):QStringLiteral("MEMS2J"));
            if(family==MemsEcuFamily::Mems2J){
                // Record ACK first, then perform one distinct readback.
                // Keep the existing user-facing ACK message (it explicitly
                // says the result must be confirmed by a new reading).
                const auto beforeRead=m_mems2j->values();
                bool interrupted=false;
                const auto result=m_mems2j->readFaultsAfterClear([&](){return m_stopPolling||cancelled();},&interrupted);
                if(interrupted)m_stopPolling=true;
                const auto afterRead=m_mems2j->values();
                const auto faults=m_mems2j->faults();
                {
                    QMutexLocker locker(&m_dataMutex);
                    m_mems2jValues=afterRead;m_mems2jFaults=faults;
                }
                if(MemsStructuredSample::hasNewEvidence(afterRead,beforeRead)){
                    if(interrupted||cancelled())publishTerminalEvidence(afterRead,QStringLiteral("MEMS2J"));
                    else{
                        auto record=afterRead;
                        record.insert(QStringLiteral("_cycle_received_at"),QDateTime::currentMSecsSinceEpoch());
                        emit structuredDiagnosticReceipt(record,QStringLiteral("MEMS2J"),faults);
                    }
                }
                using Result=Mems2JProtocol::FaultClearReadback;
                emit resetCommandDiagnostic(result==Result::HistoriesCleared?
                    QStringLiteral("CLEAR2J_CB_ACK_RELECTURE_5_HISTORIQUES_ZERO"):
                    result==Result::HistoriesRemain?
                    QStringLiteral("CLEAR2J_CB_ACK_RELECTURE_HISTORIQUES_NON_NULS"):
                    QStringLiteral("CLEAR2J_CB_ACK_RELECTURE_NON_CONCLUANTE"));
                // A failed/partial read cannot turn an old stored bit into a
                // cleared bit. Journal the component-specific observations
                // without a second command or a new interpretation of CB.
                const bool fresh=!interrupted&&!cancelled()&&
                    Mems2JProtocol::faultReportReceipt(afterRead,QDateTime::currentMSecsSinceEpoch()).current;
                const auto afterFaults=fresh?
                    MemsStructuredSample::diagnosticPayload(afterRead.value(QStringLiteral("faults_raw"))):QByteArray();
                const auto comparison=Mems2JProtocol::compareFaultsAfterClear(beforeFaults,afterFaults);
                const auto logList=[&](const QString &category,const QStringList &items){
                    for(const auto &item:items)emit resetCommandDiagnostic(
                        QStringLiteral("CLEAR2J_COMPARAISON_%1 : %2").arg(category,item));
                };
                if(beforeFaults.isEmpty())emit resetCommandDiagnostic(QStringLiteral("CLEAR2J_COMPARAISON_AVANT_INDISPONIBLE"));
                if(afterFaults.isEmpty())emit resetCommandDiagnostic(QStringLiteral("CLEAR2J_COMPARAISON_APRES_INDISPONIBLE"));
                logList(QStringLiteral("HISTORIQUE_DISPARU"),comparison.clearedHistories);
                logList(QStringLiteral("HISTORIQUE_ENCORE_SIGNALE"),comparison.remainingHistories);
                logList(QStringLiteral("HISTORIQUE_NOUVELLEMENT_OBSERVE"),comparison.newlyObservedHistories);
                logList(QStringLiteral("DEFAUT_PRESENT_APRES"),comparison.presentAfter);
                logList(QStringLiteral("DEFAUT_DETECTE_APRES"),comparison.detectedAfter);
                logList(QStringLiteral("HISTORIQUE_NON_VERIFIABLE"),comparison.unavailableHistories);
                logList(QStringLiteral("BITS_NON_INTERPRETES_AVANT"),Mems2JProtocol::unassignedFaultBits(beforeFaults));
                logList(QStringLiteral("BITS_NON_INTERPRETES_APRES"),Mems2JProtocol::unassignedFaultBits(afterFaults));
                // Immutable receipt from this exact transaction, not a
                // later poll or the mutable current GUI measurement cache.
                emit faultClear2JComparisonReady(QVariantMap{
                    {QStringLiteral("before_available"),!beforeFaults.isEmpty()},
                    {QStringLiteral("before_complete"),Mems2JProtocol::faultReadComplete(beforeFaults)},
                    {QStringLiteral("after_available"),!afterFaults.isEmpty()},
                    {QStringLiteral("after_complete"),Mems2JProtocol::faultReadComplete(afterFaults)},
                    {QStringLiteral("cleared"),comparison.clearedHistories},
                    {QStringLiteral("remaining"),comparison.remainingHistories},
                    {QStringLiteral("newly_observed"),comparison.newlyObservedHistories},
                    {QStringLiteral("present"),comparison.presentAfter},
                    {QStringLiteral("detected"),comparison.detectedAfter},
                    {QStringLiteral("unavailable"),comparison.unavailableHistories},
                    {QStringLiteral("unknown"),!Mems2JProtocol::unassignedFaultBits(afterFaults).isEmpty()}});
                // No claim about nonvolatile persistence or physical repair.
                return true; // ACK only; exact result is supplied separately
            }
            QMutexLocker locker(&m_dataMutex);
            m_mems2jValues=m_mems3->values();
            m_mems2jFaults=m_mems3->faults();
        }
        return ok;
    }
    if (!MemsProtocolSafety::allowsMutation(ecuFamily(), diagnosticMode(), 0xCCu))
        return false;
    #ifdef MEMS_NATIVE_KLINE_19
    if (ecuFamily() == MemsEcuFamily::Mems19)
        return ::mems_command_kline19(&m_memsinfo, 0xCCu,
                                       m_kline19LocalEcho, nullptr);
#endif
    return ::mems_clear_faults(&m_memsinfo);
}

bool MEMSInterface::guardedResetCommand(uint8_t command, uint8_t *reply)
{
    if (command!=0x0Fu && command!=0xFAu)
        return false;
    if (property("injectionRamTestRunning").toBool() ||
        property("mappedInjectionModeActive").toBool())
        return false;
    if (!MemsProtocolSafety::allowsMutation(ecuFamily(), diagnosticMode(), command))
        return false;
    // Both existing transport primitives check the command echo and read
    // one reply byte. Unlike the named reset wrappers, they expose that byte.
#ifdef MEMS_NATIVE_KLINE_19
    if (ecuFamily() == MemsEcuFamily::Mems19)
        return ::mems_command_kline19(&m_memsinfo,command,m_kline19LocalEcho,reply);
#endif
    return ::mems_test_actuator(&m_memsinfo,static_cast<actuator_cmd>(command),reply);
}

void MEMSInterface::onProtocolCommandRequested(quint8 command)
{
    if (m_shutdownRequested.loadAcquire() != 0)
        return;

    if (!(m_initComplete && mems_is_connected(&m_memsinfo)))
    {
        emit notConnected();
        return;
    }

    // The dedicated RAM readers own the serial session while they are active.
    // No generic ECU/ROSCO byte is allowed to interleave with their controlled
    // Mode-4 transition/read/restore transaction.
    if (property("injectionRamTestRunning").toBool() ||
        property("mappedInjectionModeActive").toBool())
    {
        emit errorSendingCommand();
        return;
    }

    if (!MemsProtocolSafety::allowsGenericCommand(ecuFamily(), diagnosticMode(), command))
    {
        emit errorSendingCommand();
        return;
    }

    sendRoscoReadCommand(command);
}

bool MEMSInterface::tryRoscoConnect(const QString &devicePath)
{
    const auto cancelled=[this]() {
        return m_shutdownRequested.loadAcquire()!=0 || m_disconnectRequested.loadAcquire()!=0;
    };
    if (cancelled())
        return false;

    if (m_initComplete && mems_is_connected(&m_memsinfo))
    {
        mems_disconnect(&m_memsinfo);
        m_connectedState.storeRelease(0);
    }

    resetProtocolContext();
    m_deviceName = devicePath;
    const bool connected=openRoscoTransport();
    if (connected && cancelled())
    {
        if (m_initComplete && mems_is_connected(&m_memsinfo))
            mems_disconnect(&m_memsinfo);
        m_connectedState.storeRelease(0);
        resetProtocolContext();
        return false;
    }
    return connected;
}

// Keep recovery timing in the transport shared by the toolbar and the
// guided test, rather than adding an unrelated delay in the test page.
static QString mems19RecoveryPortKey(const QString &path)
{
    const QString port=SerialAdapterDetector::stripWindowsDevicePrefix(path);
#ifdef Q_OS_WIN
    return port.toUpper();
#else
    return port;
#endif
}
// Worker thread only, after polling/Mode 4 transactions have returned.
// F6 closes the normal MEMS 1.9 diagnostic session. No firmware catalogue,
// D1 identity, ECU reference or cable model is a prerequisite.
void MEMSInterface::closeRoscoSession(bool orderly)
{
    const bool mems19=ecuFamily()==MemsEcuFamily::Mems19;
    if (mems19 && orderly && m_initComplete && mems_is_connected(&m_memsinfo) &&
        diagnosticMode()==MemsDiagnosticMode::Normal)
    {
        uint8_t reply=0xff;
        constexpr uint8_t command=0xF6u;
#ifdef MEMS_NATIVE_KLINE_19
        const bool received=::mems_command_kline19(&m_memsinfo,command,m_kline19LocalEcho,&reply);
#else
        const bool received=::mems_test_actuator(&m_memsinfo,static_cast<actuator_cmd>(command),&reply);
#endif
        // The native exchange verifies the ECU echo (and consumes any local
        // cable echo); only the additional 00 byte acknowledges closure.
        const bool acknowledged=received && reply==0x00u;
        qInfo("MEMS 1.9 F6 close: %s",acknowledged ? "acknowledged" : "not acknowledged");
        // No further commands or retries, even when the acknowledgement is lost.
        setDiagnosticMode(MemsDiagnosticMode::Unknown);
    }
    mems_disconnect(&m_memsinfo);
    if (mems19)
        noteMems19Closure(m_deviceName);
}

void MEMSInterface::noteMems19Closure(const QString &devicePath)
{
    m_mems19ClosedAt[mems19RecoveryPortKey(devicePath)].start();
}
bool MEMSInterface::waitMems19QuietLine(const QString &devicePath)
{
    const auto it=m_mems19ClosedAt.constFind(mems19RecoveryPortKey(devicePath));
    const qint64 elapsed=it==m_mems19ClosedAt.cend()?-1:it.value().elapsed();
    const int wait=Mems19Protocol::quietBeforeSlowInitMs(elapsed);
    QElapsedTimer quiet;quiet.start();
    while(quiet.elapsed()<wait){
        if(m_shutdownRequested.loadAcquire()!=0||m_disconnectRequested.loadAcquire()!=0)
            return false;
        const qint64 remaining=wait-quiet.elapsed();
        if(remaining>0)QThread::msleep(static_cast<unsigned long>(qMin<qint64>(50,remaining)));
    }
    return m_shutdownRequested.loadAcquire()==0&&m_disconnectRequested.loadAcquire()==0;
}

bool MEMSInterface::performMems19Wakeup(const QString &devicePath, QString *detail)
{
#ifdef MEMS_NATIVE_KLINE_19
    if (detail) detail->clear();
    m_kline19LocalEcho = false;
    const auto cancelled=[this]() {
        return m_shutdownRequested.loadAcquire()!=0 || m_disconnectRequested.loadAcquire()!=0;
    };
    if (cancelled() || !m_initComplete)
    {
        if (detail) *detail = QStringLiteral("connection-cancelled");
        return false;
    }

    // Open once via librosco, and retain this SAME handle after ISO 9141.
    // Closing/reopening the COM port between E9 and CA can reset the K-Line
    // interface and discard the ECU's newly initialized diagnostic session.
    if (!mems_connect(&m_memsinfo, devicePath.toLocal8Bit().constData()))
    {
        if (detail) *detail = QStringLiteral("port-open-failed");
        return false;
    }
#ifdef __APPLE__
    const int handle = m_memsinfo.sd;
    const auto setLineHigh=[handle](bool high) {
        return ioctl(handle, high ? TIOCCBRK : TIOCSBRK, 0) == 0;
    };
    const auto readByte=[this](unsigned char &byte) {
        return mems_read_serial(&m_memsinfo, &byte, 1) == 1;
    };
    const auto writeByte=[this](unsigned char byte) {
        return mems_write_serial(&m_memsinfo, &byte, 1) == 1;
    };
#else
    const HANDLE handle = m_memsinfo.sd;
    const auto setLineHigh=[handle](bool high) {
        return (high ? ClearCommBreak(handle) : SetCommBreak(handle)) != FALSE;
    };
    const auto readByte=[handle](unsigned char &byte) {
        DWORD count = 0;
        return ecu_trace_read_file(handle, &byte, 1, &count, NULL) && count == 1;
    };
    const auto writeByte=[handle](unsigned char byte) {
        DWORD written = 0;
        return ecu_trace_write_file(handle, &byte, 1, &written, NULL) && written == 1;
    };
#endif
    const auto fail=[this, &setLineHigh, detail](const QString &reason) -> bool {
        setLineHigh(true);
        mems_disconnect(&m_memsinfo);
        m_connectedState.storeRelease(0);
        if (detail) *detail = reason;
        return false;
    };

#ifdef __APPLE__
    if (tcflush(handle, TCIOFLUSH) != 0)
        return fail(QStringLiteral("port-purge-failed"));
#else
    PurgeComm(handle, PURGE_RXCLEAR | PURGE_TXCLEAR);
#endif
    if (!setLineHigh(true))
        return fail(QStringLiteral("break-control-unavailable"));

    // Keep the actual line idle after opening. For a recently closed 1.9
    // session, also preserve the recovery interval measured in the old logs.
    // No KWP/MEMS3 traffic or extra ECU command is used for this.
    if(!waitMems19QuietLine(devicePath))
        return fail(QStringLiteral("connection-cancelled"));
    // The marker now denotes the start of the actual slow waveform, not
    // the beginning of the preceding idle period.
    { const uint8_t addr=0x16; ecu_trace_bytes("TX-5BAUD",&addr,1); }

    QElapsedTimer bitClock;
    bitClock.start();
    for (int bit = 0; bit < Mems19Protocol::kSlowBitCount; ++bit)
    {
        if (cancelled())
            return fail(QStringLiteral("connection-cancelled"));
        if (!setLineHigh(Mems19Protocol::slowBitHigh(bit)))
            return fail(QStringLiteral("slow-init-break-control-failed"));

        const qint64 deadline =
            (bit + 1) * qint64(Mems19Protocol::kSlowBitDurationMs);
        const qint64 remaining = deadline - bitClock.elapsed();
        if (remaining > 0)
            QThread::msleep(static_cast<unsigned long>(remaining));
    }
    if (!setLineHigh(true))
        return fail(QStringLiteral("break-clear-failed"));

    // Read sync 55 + two key bytes, accepting partial USB delivery.
    QByteArray reply;
    QElapsedTimer timer;
    timer.start();
    quint8 invertedKey = 0;
    bool gotKeys = false;
    while (timer.elapsed() < 2000 && !gotKeys && !cancelled())
    {
        unsigned char byte = 0;
        if (readByte(byte))
        {
            reply.append(char(byte));
            gotKeys = Mems19Protocol::keyComplement(reply, &invertedKey);
        }
    }
    if (cancelled())
        return fail(QStringLiteral("connection-cancelled"));
    if (!gotKeys)
        return fail(QStringLiteral("no-iso9141-key-bytes"));

    QThread::msleep(50);
    const unsigned char ack = invertedKey;
    if (!writeByte(ack))
        return fail(QStringLiteral("key-ack-write-failed"));

    QByteArray confirmation;
    timer.restart();
    bool confirmed = false;
    while (timer.elapsed() < 1600 && !confirmed && !cancelled())
    {
        unsigned char byte = 0;
        if (readByte(byte))
        {
            confirmation.append(char(byte));
            confirmed = Mems19Protocol::hasAddressConfirmation(confirmation);
        }
    }
    if (cancelled())
        return fail(QStringLiteral("connection-cancelled"));
    if (!confirmed)
        return fail(QStringLiteral("address-confirmation-missing"));

    // If 0x7C is echoed before ECU confirmation E9, this KKL transceiver
    // echoes local transmissions; every later diagnostic command will yield
    // this extra byte before the ECU reply.
    m_kline19LocalEcho = confirmation.contains(char(ack));
    if (detail)
        *detail = m_kline19LocalEcho
            ? QStringLiteral("iso9141-mems19-wakeup-ok-echo")
            : QStringLiteral("iso9141-mems19-wakeup-ok");
    return true;
#else
    // Compatibility fallback for builds using an external legacy DLL.
    if (detail) detail->clear();

    const auto cancelled=[this]() {
        return m_shutdownRequested.loadAcquire()!=0 || m_disconnectRequested.loadAcquire()!=0;
    };
    const auto cancelReason=[this]() {
        return m_shutdownRequested.loadAcquire()!=0
            ? QStringLiteral("shutdown-requested")
            : QStringLiteral("disconnect-requested");
    };

    if (cancelled())
    {
        if (detail) *detail = cancelReason();
        return false;
    }

    QSerialPort port;
    port.setPortName(SerialAdapterDetector::stripWindowsDevicePrefix(devicePath));
    port.setBaudRate(QSerialPort::Baud9600);
    port.setDataBits(QSerialPort::Data8);
    port.setParity(QSerialPort::NoParity);
    port.setStopBits(QSerialPort::OneStop);
    port.setFlowControl(QSerialPort::NoFlowControl);

    if (!port.open(QIODevice::ReadWrite))
    {
        if (detail) *detail = QStringLiteral("port-open-failed");
        return false;
    }

    port.clear(QSerialPort::AllDirections);
    if (!port.setBreakEnabled(false))
    {
        if (detail) *detail = QStringLiteral("break-control-unavailable");
        port.close();
        return false;
    }

    // ISO 9141 slow initialisation for Rover MEMS 1.9.
    // ECU address is 0x16, sent at 5 baud: start bit, 8 data bits LSB first,
    // then stop bit. 5 baud == 200 ms per bit. Break drives K-line active-low
    // through a KKL transceiver; no direct TTL-to-K-line connection is assumed.
    if (!waitMems19QuietLine(devicePath))
    {
        if (detail) *detail = cancelReason();
        port.close();
        return false;
    }
    { const uint8_t addr=0x16; ecu_trace_bytes("TX-5BAUD",&addr,1); }
    // Schedule all ten slow-init bits from one monotonic clock. Sleeping
    // 200 ms independently after each USB BREAK call adds driver overhead
    // to every bit and can cause cumulative timing drift on Windows.
    QElapsedTimer bitClock;
    bitClock.start();
    const auto sendSlowBit=[&port, &cancelled, &bitClock](int index) -> bool {
        if (cancelled())
            return false;
        if (!port.setBreakEnabled(!Mems19Protocol::slowBitHigh(index)))
            return false;
        const qint64 target =
            (index + 1) * qint64(Mems19Protocol::kSlowBitDurationMs);
        const qint64 remaining = target - bitClock.elapsed();
        if (remaining > 0)
            QThread::msleep(static_cast<unsigned long>(remaining));
        return !cancelled();
    };

    for (int index = 0; index < Mems19Protocol::kSlowBitCount; ++index)
    {
        if (sendSlowBit(index))
            continue;
        if (detail)
            *detail = cancelled() ? cancelReason() :
                QStringLiteral("slow-init-break-control-failed");
        port.setBreakEnabled(false);
        port.close();
        return false;
    }
    port.setBreakEnabled(false);

    // ECU reply is ISO 9141 sync + two key bytes. Typical MEMS 1.9 is
    // 55 76 83. Do not hard-code the key bytes: accept the 0x55 sync and
    // complement key byte 2, which is the ISO 9141 handshake operation.
    QByteArray wakeReply;
    QElapsedTimer timer;
    timer.start();
    quint8 complementedKey = 0;
    bool receivedKeys = false;
    while (timer.elapsed() < 1600 && !receivedKeys && !cancelled())
    {
        if (port.waitForReadyRead(120))
            { const QByteArray rx=port.readAll(); ecu_trace_bytes("RX",(const uint8_t*)rx.constData(),(size_t)rx.size()); wakeReply += rx; }
        else
            { const QByteArray rx=port.readAll(); ecu_trace_bytes("RX",(const uint8_t*)rx.constData(),(size_t)rx.size()); wakeReply += rx; }
        receivedKeys = Mems19Protocol::keyComplement(wakeReply,
                                                    &complementedKey);
    }

    if (cancelled())
    {
        if (detail) *detail = cancelReason();
        port.close();
        return false;
    }

    if (!receivedKeys)
    {
        if (detail) *detail = QStringLiteral("no-iso9141-key-bytes");
        port.close();
        return false;
    }

    const char invertedKey = char(complementedKey);
    if (cancelled())
    {
        if (detail) *detail = cancelReason();
        port.close();
        return false;
    }
    const qint64 keyWritten=port.write(&invertedKey,1);
    if(keyWritten>0)ecu_trace_bytes("TX",(const uint8_t*)&invertedKey,(size_t)keyWritten);
    if(keyWritten!=1 || !port.waitForBytesWritten(400))
    {
        if (detail) *detail = cancelled() ? cancelReason() : QStringLiteral("key-ack-write-failed");
        port.close();
        return false;
    }

    // K-line echoes our own byte. The ECU then returns the complement of
    // address 0x16, i.e. 0xE9. Search the received stream rather than assuming
    // a fixed position so interfaces with or without echo are both tolerated.
    QByteArray confirmation;
    timer.restart();
    bool confirmed = false;
    while (timer.elapsed() < 1200 && !confirmed && !cancelled())
    {
        if (port.waitForReadyRead(100))
            { const QByteArray rx=port.readAll(); ecu_trace_bytes("RX",(const uint8_t*)rx.constData(),(size_t)rx.size()); confirmation += rx; }
        else
            { const QByteArray rx=port.readAll(); ecu_trace_bytes("RX",(const uint8_t*)rx.constData(),(size_t)rx.size()); confirmation += rx; }

        confirmed = Mems19Protocol::hasAddressConfirmation(confirmation);
    }

    port.close();
    if (cancelled())
    {
        if (detail) *detail = cancelReason();
        return false;
    }
    if (!confirmed)
    {
        if (detail) *detail = QStringLiteral("address-confirmation-missing");
        return false;
    }

    if (detail)
        *detail = QStringLiteral("iso9141-mems19-wakeup-ok");
    return true;
#endif
}

bool MEMSInterface::connectToECU()
{
    const auto cancelled=[this]() {
        return m_shutdownRequested.loadAcquire()!=0 || m_disconnectRequested.loadAcquire()!=0;
    };
    if (cancelled())
        return false;

    if(m_ramRecoveryManualReset.testAndSetOrdered(1,0))clearRamResumeHint();
    const QString configuredDevice = m_deviceName;
    const QList<DetectedSerialAdapter> adapters =
        SerialAdapterDetector::availableAdapters(configuredDevice);
    QStringList attemptedPorts;

    const auto resetFailedTransport=[this]() {
        if (m_mems2j)
        {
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
        if (m_initComplete && mems_is_connected(&m_memsinfo))
            mems_disconnect(&m_memsinfo);
        m_connectedState.storeRelease(0);
        m_naSession.reset();
        {
            QMutexLocker locker(&m_dataMutex);
            m_naSnapshot.reset();
            m_sampleAvailability.invalidate();
            m_mems2jValues.clear();
            m_mems2jFaults.clear();
        }
        resetProtocolContext();
    };

    // Do not change the historical ROSCO handshake or its ECU data path.
    const auto connectRosco=[this, &cancelled, &resetFailedTransport](
        const DetectedSerialAdapter &adapter) -> bool {
        if (!tryRoscoConnect(adapter.devicePath))
        {
            resetFailedTransport();
            return false;
        }
        if (cancelled())
        {
            resetFailedTransport();
            return false;
        }

        // The successful CA/75/F4/D0 dialogue proves the legacy ROSCO
        // protocol family, even when its exact 1.2/1.3/1.6 subtype is unknown.
        // Keeping Unknown here made existing fault/reset buttons unusable.
        setEcuFamily(MemsEcuFamily::Rosco13_16);
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit serialInterfaceDetected(adapter.portName,
                                     adapter.adapterFamily,
                                     QStringLiteral("ROSCO 1.3/1.6"));
        clearRamResumeHint();
        return true;
    };

    const auto connectMems19=[this, &cancelled, &resetFailedTransport](
        const DetectedSerialAdapter &adapter) -> bool {
        QString detail;
        bool linked = false;
        // One shared retry budget for the complete handshake on this adapter.
        // Retry the observed missing-key or ECU-link failure, not cancellation,
        // port-open errors or hardware-control failures. No firmware filter.
        for (int attempt = 0; attempt < 2 && !cancelled(); ++attempt)
        {
            const bool awake = performMems19Wakeup(adapter.devicePath, &detail);
            emit mems19WakeupDiagnostic(adapter.portName, detail);
            if (cancelled()) { resetFailedTransport(); return false; }
            if (!awake)
            {
                resetFailedTransport();
                // A failed slow handshake can itself leave initialization
                // incomplete. Give its retry the same quiet recovery.
                const bool recoverable=Mems19Protocol::retryableWakeFailure(detail);
                if(recoverable)noteMems19Closure(adapter.devicePath);
                if (attempt == 0 && recoverable && !cancelled())
                {
                    emit mems19WakeupDiagnostic(adapter.portName, QStringLiteral("iso9141-wakeup-retry"));
                    continue;
                }
                return false;
            }
#ifdef MEMS_NATIVE_KLINE_19
            // Retain the same handle between the successful wake-up and CA.
            if (!mems_init_link_kline19(&m_memsinfo, m_d0_response_buffer, m_kline19LocalEcho))
            {
                emit mems19WakeupDiagnostic(adapter.portName, QStringLiteral("kline-ecu-init-failed"));
                resetFailedTransport();
                noteMems19Closure(adapter.devicePath);
                if (attempt == 0 && !cancelled())
                {
                    emit mems19WakeupDiagnostic(adapter.portName, QStringLiteral("kline-ecu-init-retry"));
                    continue;
                }
                return false;
            }
#endif
            linked = true;
            break;
        }
        if (!linked || cancelled()) { resetFailedTransport(); return false; }
#ifdef MEMS_NATIVE_KLINE_19
        m_connectedState.storeRelease(1);
        m_deviceName = adapter.devicePath;
        m_naSession.reset();
        m_naSession.tx({0xD0});
        m_naSession.rx({0xD0,m_d0_response_buffer[0],m_d0_response_buffer[1],m_d0_response_buffer[2],m_d0_response_buffer[3]});
        m_naSession.finish();
        { QMutexLocker locker(&m_dataMutex); m_naSnapshot.reset();m_sampleAvailability.invalidate(); }
        emit gotEcuId(QByteArray(reinterpret_cast<const char*>(m_d0_response_buffer),4));
#else
        if (!tryRoscoConnect(adapter.devicePath))
        {
            emit mems19WakeupDiagnostic(adapter.portName,
                                       QStringLiteral("rosco-init-after-wakeup-failed"));
            resetFailedTransport();
            return false;
        }
#endif
        if (cancelled())
        {
            resetFailedTransport();
            return false;
        }
        emit mems19WakeupDiagnostic(adapter.portName,
                                   QStringLiteral("iso9141-and-ecu-1x-link-ok"));

        setEcuFamily(MemsEcuFamily::Mems19);
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit serialInterfaceDetected(adapter.portName,
                                     adapter.adapterFamily,
                                     QStringLiteral("MEMS 1.9 K-Line"));
        clearRamResumeHint();
        return true;
    };

    // 2J is an independent K-Line/KWP2000 session, identified by a real ECU
    // diagnostic dialogue; 21 09 is optional, never a firmware/capability gate.
    const auto connectMems2J=[this, &cancelled](
        const DetectedSerialAdapter &adapter) -> bool {
        Mems2JProtocol::Session *session = new Mems2JProtocol::Session;
        QVariantMap initialReceipt;
        const auto report=[this,&adapter](const QString &detail){
            emit mems2jWakeupDiagnostic(adapter.portName,detail);
        };
        if (!session->connectTo(adapter.qtPortName, cancelled,&initialReceipt,report) || cancelled())
        {
            if(MemsStructuredSample::latestJournalEvidence(initialReceipt)>0)
                publishTerminalEvidence(initialReceipt,QStringLiteral("MEMS2J"));
            session->close();
            delete session;
            return false;
        }
        // Only a new confirmed 2J session on the same port may receive
        // the old scheduling hint; it never receives old measurements.
        if(m_ramResumePort==adapter.devicePath)session->setRamRecoveryResumeHint(m_ramResumeHint);
        clearRamResumeHint();
        m_mems2j=session;
        m_deviceName=adapter.devicePath;
        {
            QMutexLocker locker(&m_dataMutex);
            m_mems2jValues=session->values();
            m_mems2jFaults=session->faults();
        }
        m_connectedState.storeRelease(1);
        setEcuFamily(MemsEcuFamily::Mems2J);
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit ecuIdentityDetected(QStringLiteral("MEMS 2J"));
        emit serialInterfaceDetected(adapter.portName,
                                     adapter.adapterFamily,
                                     QStringLiteral("MEMS 2J K-Line"));
        return true;
    };

    // MEMS 3 is not MEMS 2J: 9600 baud, 8E1 and B8/13/F7 XOR packets.
    // Only its acknowledged diagnostic handshake identifies this family.
    const auto connectMems3=[this, &cancelled](
        const DetectedSerialAdapter &adapter) -> bool {
        Mems3Protocol::Session *session=new Mems3Protocol::Session;
        if (!session->connectTo(adapter.qtPortName,cancelled) || cancelled())
        {
            session->close();
            delete session;
            return false;
        }
        m_mems3=session;
        m_deviceName=adapter.devicePath;
        {
            QMutexLocker locker(&m_dataMutex);
            m_mems2jValues=session->values();
            m_mems2jFaults=session->faults();
        }
        m_connectedState.storeRelease(1);
        setEcuFamily(MemsEcuFamily::Mems3);
        setDiagnosticMode(MemsDiagnosticMode::Normal);
        emit ecuIdentityDetected(QStringLiteral("MEMS 3"));
        emit serialInterfaceDetected(adapter.portName,
                                     adapter.adapterFamily,
                                     QStringLiteral("MEMS 3 K-Line"));
        clearRamResumeHint();
        return true;
    };

    // Choose the first protocol attempt per physical USB cable rather than
    // trying ROSCO on every port before attempting MEMS 1.9 on any port.
    // VID:PID 1A86:7523 corresponds to the user's known CH340 KKL cable.
    // USB chip identifiers alone are not a universal connector identity:
    // keep the other protocol as a fallback for ambiguous cable identities.
    // An explicitly described K-Line interface uses only the three K-Line
    // handshakes; the historical ROSCO interface retains its priority.
    for (const DetectedSerialAdapter &adapter : adapters)
    {
        if (cancelled())
            break;

        // Record the actual candidates attempted, not just the configured port.
        attemptedPorts.append(adapter.portName);

        // The dedicated test explicitly requests only MEMS 2J. The normal
        // toolbar reuses that same handshake and retains automatic fallback.
        if(m_directMems2J.loadAcquire()!=0){
            if(connectMems2J(adapter))return true;
            continue;
        }
        const bool preferKLine = SerialAdapterDetector::prefersKLineFirst(adapter);

        if (preferKLine)
        {
            // Use the same independent 2J initialization as Test ECU 2J,
            // before any 1.9 slow wakeup can disturb the K-Line. The
            // confirmed protocol alone selects the ECU; all fallbacks
            // remain available and no default ECU or firmware is required.
            if (connectMems2J(adapter))
                return true;
            if (cancelled())
                break;
            if (connectMems19(adapter))
                return true;
            if (cancelled())
                break;
            if (connectMems3(adapter))
                return true;
            if (cancelled())
                break;
            if (SerialAdapterDetector::explicitlyKLine(adapter))
                continue;
            if (connectRosco(adapter))
                return true;
        }
        else
        {
            if (connectRosco(adapter))
                return true;
            if (cancelled())
                break;
            if (connectMems19(adapter))
                return true;
            if (cancelled())
                break;
            if (connectMems2J(adapter))
                return true;
            if (cancelled())
                break;
            if (connectMems3(adapter))
                return true;
        }
    }

    if(!cancelled())
        emit connectionDetectionFailed(SerialAdapterDetector::stripWindowsDevicePrefix(configuredDevice),
                                       attemptedPorts);
    m_deviceName = configuredDevice;
    m_connectedState.storeRelease(0);
    resetProtocolContext();
    return false;
}

// Per-instance tracking is connected exactly once during construction.
void MEMSInterface::bindProtocolContextTracking()
{
    QObject::connect(this, &MEMSInterface::protocolResponse, this,
                     [this](quint8 command, const QByteArray &response) {
        if(command!=quint8(0xF0))return;
        const auto family=ecuFamily();
        if(family!=MemsEcuFamily::Rosco13_16&&family!=MemsEcuFamily::Mems19)return;
        const auto mode=MemsProtocolSafety::modeFromNormalizedReply(
            reinterpret_cast<const std::uint8_t*>(response.constData()),
            static_cast<std::size_t>(response.size()));
        setDiagnosticMode(mode);
        // A generic query is not a mode-restoration transaction. Never
        // resume the normal polling loop with an unconfirmed normal mode.
        if(m_serviceLoopRunning&&mode!=MemsDiagnosticMode::Normal)m_stopPolling=true;
    }, Qt::DirectConnection);
    QObject::connect(this, &MEMSInterface::readModeChanged, this,
                     [this](const QString &mode) {
        if (mode == QStringLiteral("diagnostic"))
            setDiagnosticMode(MemsDiagnosticMode::Normal);
        else if (mode == QStringLiteral("injection"))
            setDiagnosticMode(MemsDiagnosticMode::Mode4);
        else if (mode == QStringLiteral("mode3"))
            setDiagnosticMode(MemsDiagnosticMode::Mode3);
        else if (mode == QStringLiteral("transition"))
            setDiagnosticMode(MemsDiagnosticMode::Transition);
    }, Qt::DirectConnection);
}

void MEMSInterface::onStartPollingRequest()
{
    if (m_shutdownRequested.loadAcquire() != 0)
    {
        resetProtocolContext();
        QThread::currentThread()->quit();
        return;
    }

    // Prevent a second queued connection request from entering while a slow
    // MEMS 1.9 initialisation or the service loop is already active.
    if (m_connectionAttemptActive || m_serviceLoopRunning)
        return;

    // Cancellation can arrive before the queued request reaches this thread.
    // Only the GUI's accepted new request may clear that cancellation flag.
    if(m_disconnectRequested.loadAcquire()!=0) {
        m_disconnectRequested.storeRelease(0);
        emit disconnected();
        return;
    }
    m_connectionAttemptActive = true;
    m_stopPolling = false;
    m_shutdownThread = false;
    resetProtocolContext();

    if (connectToECU())
    {
        const bool shutdown=m_shutdownRequested.loadAcquire()!=0;
        const bool disconnect=m_disconnectRequested.loadAcquire()!=0;
        if (shutdown || disconnect)
        {
            // Cancellation after a successful handshake must not erase the
            // initial measurement before the polling loop has published it.
            if (m_mems2j)
            {
                const auto initial=m_mems2j->values();
                if(MemsStructuredSample::latestJournalEvidence(initial)>0)
                    publishTerminalEvidence(initial,QStringLiteral("MEMS2J"));
                m_mems2j->close();
                delete m_mems2j;
                m_mems2j=nullptr;
            }
            if (m_mems3)
            {
                const auto initial=m_mems3->values();
                if(MemsStructuredSample::latestJournalEvidence(initial)>0)
                    publishTerminalEvidence(initial,QStringLiteral("MEMS3"));
                m_mems3->close();
                delete m_mems3;
                m_mems3=nullptr;
            }
            if (m_initComplete && mems_is_connected(&m_memsinfo)){
                // The handshake completed; the service loop has not started.
                closeRoscoSession(true);
            }
            m_connectedState.storeRelease(0);
            resetProtocolContext();
            m_connectionAttemptActive = false;
            if (shutdown)
                QThread::currentThread()->quit();
            else
            {
                m_disconnectRequested.storeRelease(0);
                emit disconnected();
            }
            return;
        }

        emit connected();
        runServiceLoop();
        resetProtocolContext();
        m_connectionAttemptActive = false;
        return;
    }

    m_connectionAttemptActive = false;
    resetProtocolContext();
    if (m_shutdownRequested.loadAcquire() != 0)
    {
        QThread::currentThread()->quit();
        return;
    }
    if (m_disconnectRequested.loadAcquire() != 0)
    {
        m_connectedState.storeRelease(0);
        m_disconnectRequested.storeRelease(0);
        emit disconnected();
        return;
    }

#ifdef WIN32
    QString simpleDeviceName = m_deviceName;
    if (simpleDeviceName.indexOf(QStringLiteral("\\\\.\\")) == 0)
        simpleDeviceName.remove(0, 4);
    emit failedToConnect(simpleDeviceName);
#else
    emit failedToConnect(m_deviceName);
#endif
}
