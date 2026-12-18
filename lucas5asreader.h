#ifndef LUCAS5ASREADER_H
#define LUCAS5ASREADER_H

// Independent Lucas 5AS diagnostics, output tests and confirmed PLIP learning.
// The 5AS uses a separate adapted KKL interface (OBD 3 TX / OBD 1 RX).
// Normal diagnostic transport unchanged. Lot 05 adds a separate read-only
// transaction for six named settings, with verified normal reconnection.
// Lot 13 adds explicit, verified writes of the same named settings.
// No raw memory API, EEPROM-image writes, ECU pairing or motor/RC5 commands.
#include "lucas5asprotocol.h"
#include "lucas5asconfiguration.h"
#include <QFile>
#include <QFileInfo>

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QSerialPort>
#include <QString>
#include <QStringList>
#include <QThread>
#include <QVariantMap>
#include <atomic>
#include <functional>
#include <memory>

namespace Lucas5AsReader {

class Session
{
public:
    using Cancelled=std::function<bool()>;
    ~Session(){close();}
    bool isOpen() const {return m_ready && portUsable();}
    bool learningActive() const {return m_learning.possiblyActive();}
    int activeLockOutput() const {return m_lockOutput.possiblyActiveOutput();}
    void close()
    {
        // Attempt the corresponding STOP before closing the port.
        if(activeLockOutput()>=0 && m_port.isOpen())stopLockOutput(nullptr);
        m_lockOutput.forgetAfterPortClosed();
        // On disconnect retry 6F even if START or STOP was uncertain.
        // The transport can report transmission, never ECU acceptance.
        if(m_learning.possiblyActive() && m_port.isOpen())
            m_learning.finish([this](quint8 code){
                return transmitLearningCommand(code,nullptr);
            });
        m_learning.forgetAfterPortClosed();
        m_ready=false;
        if(m_port.isOpen()){
            m_port.setBreakEnabled(false);
            m_port.close();
        }
        m_received.clear();
    }

    bool connectTo(const QString &port, const Cancelled &cancelled,
                   Lucas5AsProtocol::StatusPacket *initial,
                   QString *trace,QString *failureStage=nullptr,int *serialError=nullptr)
    {
        if(failureStage)failureStage->clear();
        if(serialError)*serialError=0;
        close();
        // Keep the failure before close() can clear the serial API error.
        const auto fail=[&](const char *stage){
            if(failureStage)*failureStage=cancelled()?QStringLiteral("cancelled"):QString::fromLatin1(stage);
            if(serialError)*serialError=static_cast<int>(m_port.error());
            close();
            return false;
        };
        if(cancelled())return fail("cancelled");
        m_port.setPortName(port);
        if(!m_port.setBaudRate(Lucas5AsProtocol::kNormalBaud) ||
           !m_port.setDataBits(QSerialPort::Data8) ||
           !m_port.setParity(QSerialPort::NoParity) ||
           !m_port.setStopBits(QSerialPort::OneStop) ||
           !m_port.setFlowControl(QSerialPort::NoFlowControl))
            return fail("serial_parameters");
        if(!m_port.open(QIODevice::ReadWrite))
            return fail("port_open");
        m_port.clear(QSerialPort::AllDirections);
        if(!m_port.setBreakEnabled(false) || !pause(300,cancelled)){
            return fail("serial_initialisation");
        }

        // Reuse only the *transport principle* from MEMS 1.9: BREAK low
        // for logical zero, each ten-bit frame cell scheduled to one clock.
        // The Lucas address is different: 0x1C, not the engine's 0x16.
        // An actual 5AS response is still mandatory.
        QElapsedTimer bitClock;
        bitClock.start();
        for(int bit=0;bit<Lucas5AsProtocol::kSlowBitCount;++bit){
            if(cancelled() ||
               !m_port.setBreakEnabled(!Lucas5AsProtocol::slowBitHigh(bit))){
                return fail("serial_initialisation");
            }
            const qint64 deadline=qint64(bit+1)*
                Lucas5AsProtocol::kSlowBitDurationMs;
            if(!pauseUntil(bitClock,deadline,cancelled)){
                return fail("serial_initialisation");
            }
        }
        if(!m_port.setBreakEnabled(false))return fail("serial_initialisation");
        if(trace)
            *trace=QStringLiteral("TX @5Bd 1C (10 bits, 200 ms/bit)\n");

        // The Lucas 5AS normal wake is 55 83 76. Do not transmit a
        // hypothetical ISO9141 key-byte ACK: the Andrew Revill binary
        // analysis shows no such ACK in its normal-mode SlowInit routine.
        if(!waitForWake(2200,cancelled))
            return fail("wake_not_confirmed");
        if(trace)trace->append(QStringLiteral("RX @9600 55 83 76\n"));

        Lucas5AsProtocol::StatusPacket packet;
        if(!requestStatus(&packet,cancelled,trace))
            return fail("status_not_confirmed");
        m_ready=true; // Actual wake AND a length-framed status from an ECU.
        if(initial)*initial=packet;
        return true;
    }

    bool readStatus(Lucas5AsProtocol::StatusPacket *result,
                    const Cancelled &cancelled,QString *trace)
    {
        if(!isOpen() || cancelled() || m_learning.possiblyActive() || activeLockOutput()>=0)return false;
        return requestStatus(result,cancelled,trace);
    }

    // Read only the six named configuration settings. Never publish raw
    // memory, and never enter configuration mode during PLIP learning.
    // Success requires two agreeing reads AND a fresh normal status reply.
    bool readLiveSettings(Lucas5AsConfiguration::Settings *out,
                          const Cancelled &cancelled,
                          Lucas5AsProtocol::StatusPacket *normalStatus,
                          QString *trace,QVariantMap *diagnostics=nullptr)
    {
        if(diagnostics)diagnostics->clear();
        if(!out || !normalStatus || !isOpen() || cancelled() ||
           m_learning.possiblyActive() || activeLockOutput()>=0)return false;
        const QString port=m_port.portName();
        // Portman documents the normal diagnostic session termination.
        // Transmission is not treated as an acknowledgement.
        const bool ended=sendConfigurationTransportByte(
            Lucas5AsProtocol::kEndSessionCommand,cancelled);
        close();
        bool verified=false;
        Lucas5AsConfiguration::Settings candidate;
        QVariantMap diagnosticCandidate;
        if(ended && !cancelled() && openConfigurationMode(port,cancelled)){
            const auto read=[this,&cancelled](Lucas5AsConfiguration::NamedField field,quint8 *value){
                return readNamedSetting(field,value,cancelled);
            };
            verified=Lucas5AsConfiguration::readVerifiedSettings(read,&candidate);
            // Only the explicit live configuration read requests these
            // optional read-only fields. Backup, verification and writes
            // retain the original six-setting transaction.
            if(verified && diagnostics && !cancelled()){
                const auto readDiagnostic=[this,&cancelled](
                        Lucas5AsConfiguration::DiagnosticField field,quint8 *value){
                    unsigned address=0;
                    return Lucas5AsConfiguration::diagnosticAddress(field,&address) &&
                        readConfigurationByte(address,value,cancelled);
                };
                diagnosticCandidate=Lucas5AsConfiguration::readLiveDiagnostics(readDiagnostic);
            }
        }
        // The configuration-mode exit is not established by the sources.
        // Do not guess an exit command. Close the transport and try the
        // existing normal initialization; require a genuine status reply.
        close();
        QString normalTrace;
        const bool restored=!cancelled() &&
            connectTo(port,cancelled,normalStatus,&normalTrace);
        if(trace){
            trace->append(verified?QStringLiteral("5AS named settings: double read agrees.\n"):
                                   QStringLiteral("5AS named settings: read not verified.\n"));
            trace->append(restored?QStringLiteral("5AS normal diagnostic session recovered.\n"):
                                   QStringLiteral("5AS normal diagnostic session not recovered; reconnect required.\n"));
        }
        if(!verified || !restored)return false;
        *out=candidate;
        if(diagnostics)*diagnostics=diagnosticCandidate;
        return true;
    }

    // The operator supplies a verified original reference and a named
    // target. No automatic replay, raw image, or arbitrary memory command.
    Lucas5AsConfiguration::ApplyResult applyLiveSettings(
        const Lucas5AsConfiguration::Settings &expected,
        const Lucas5AsConfiguration::Settings &target,
        const Cancelled &cancelled,Lucas5AsProtocol::StatusPacket *normalStatus)
    {
        using namespace Lucas5AsConfiguration;
        ApplyResult result;
        if(!normalStatus || !isOpen() || cancelled() || m_learning.possiblyActive() || activeLockOutput()>=0)
            return result;
        const QString port=m_port.portName();
        const bool ended=sendConfigurationTransportByte(
            Lucas5AsProtocol::kEndSessionCommand,cancelled);
        close();
        if(ended && !cancelled() && openConfigurationMode(port,cancelled)){
            const NamedRead read=[this,&cancelled](NamedField field,quint8 *value){
                return readNamedSetting(field,value,cancelled);
            };
            const NamedWrite write=[this,&cancelled](NamedField field,quint8 value){
                return writeNamedSetting(field,value,cancelled);
            };
            result=applyNamedSettings(expected,target,read,write);
        }
        close();
        QString normalTrace;
        if(cancelled() || !connectTo(port,cancelled,normalStatus,&normalTrace))
            result.state=ApplyState::NormalModeNotRecovered;
        return result;
    }

    // Existing horn, LED and hazards test behaviour is unchanged.
    // Lock outputs are deliberately separate manual START/STOP operations.
    bool pulseOutput(int output,const Cancelled &cancelled,QString *trace)
    {
        quint8 start=0,stop=0;
        if(!isOpen() || cancelled() || m_learning.possiblyActive() ||
           activeLockOutput()>=0 || Lucas5AsProtocol::isLockOutput(output) ||
           !Lucas5AsProtocol::outputTestCommands(output,&start,&stop))
            return false;
        const bool started=transmitOutputCommand(start,trace);
        const bool completed=started && pause(900,cancelled);
        const bool stopped=transmitOutputCommand(stop,trace);
        return started && completed && stopped;
    }

    bool startLockOutput(int output,const Cancelled &cancelled,QString *trace)
    {
        if(!isOpen() || cancelled() || m_learning.possiblyActive() ||
           activeLockOutput()>=0 || !Lucas5AsProtocol::isLockOutput(output))return false;
        const bool started=m_lockOutput.begin(output,[this,trace](quint8 command){
            return transmitOutputCommand(command,trace);
        });
        // On a failed or cancelled START, immediately attempt STOP.
        // If STOP fails, retain the possibly active output for manual retry.
        if(!started || cancelled()){
            if(activeLockOutput()>=0)stopLockOutput(trace);
            return false;
        }
        return true;
    }

    bool stopLockOutput(QString *trace)
    {
        // STOP is never suppressed by the cancellation flag.
        return m_lockOutput.finish([this,trace](quint8 command){
            return transmitOutputCommand(command,trace);
        });
    }

    // Only after a full authenticated normal-mode connection, i.e.
    // 55 83 76 handshake AND a valid 83 length-framed data reply.
    // No acknowledgement of the 5F/6F operation has been established:
    // return true solely when the USB serial transmission completed.
    bool startFobLearning(QString *trace)
    {
        if(!isOpen() || activeLockOutput()>=0)return false;
        return m_learning.begin([this,trace](quint8 code){
            return transmitLearningCommand(code,trace);
        });
    }
    bool stopFobLearning(QString *trace)
    {
        if(!m_port.isOpen())return false;
        return m_learning.finish([this,trace](quint8 code){
            return transmitLearningCommand(code,trace);
        });
    }

private:
    // Only the private named-field transaction uses this transport.
    bool sendConfigurationTransportByte(quint8 value,const Cancelled &cancelled)
    {
        if(cancelled() || !portUsable())return false;
        const char byte=char(value);
        if(m_port.write(&byte,1)!=1)return false;
        QElapsedTimer timer;timer.start();
        while(m_port.bytesToWrite()>0 && timer.elapsed()<500 && !cancelled()){
            m_port.waitForBytesWritten(20);
            if(!portUsable())return false;
        }
        return !cancelled() && portUsable() && m_port.bytesToWrite()==0;
    }
    bool readConfigurationReply(int expected,QByteArray *reply,
                                const Cancelled &cancelled,int timeout=500)
    {
        if(!reply || expected<1 || expected>3)return false;
        QByteArray received;
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<timeout && !cancelled() && portUsable()){
            received+=m_port.readAll();
            if(received.size()>expected)return false;
            if(received.size()==expected){
                *reply=received;
                return !cancelled() && portUsable();
            }
            m_port.waitForReadyRead(qMin(20,qMax(1,timeout-int(timer.elapsed()))));
        }
        return false;
    }
    bool openConfigurationMode(const QString &port,const Cancelled &cancelled)
    {
        if(cancelled())return false;
        m_port.setPortName(port);
        if(!m_port.setBaudRate(Lucas5AsProtocol::kNormalBaud) ||
           !m_port.setDataBits(QSerialPort::Data8) ||
           !m_port.setParity(QSerialPort::NoParity) ||
           !m_port.setStopBits(QSerialPort::OneStop) ||
           !m_port.setFlowControl(QSerialPort::NoFlowControl) ||
           !m_port.open(QIODevice::ReadWrite))return false;
        if(!m_port.clear(QSerialPort::AllDirections) ||
           !m_port.setBreakEnabled(false) || !pause(300,cancelled))return false;
        QElapsedTimer clock;clock.start();
        constexpr quint8 configurationAddress=0x9du;
        for(int bit=0;bit<Lucas5AsProtocol::kSlowBitCount;++bit){
            const bool high=bit==9 || (bit>0 && bit<9 &&
                    (configurationAddress&(1u<<(bit-1)))!=0);
            if(cancelled() || !m_port.setBreakEnabled(!high) ||
               !pauseUntil(clock,qint64(bit+1)*Lucas5AsProtocol::kSlowBitDurationMs,cancelled))
                return false;
        }
        if(!m_port.setBreakEnabled(false))return false;
        QByteArray reply;
        return readConfigurationReply(3,&reply,cancelled,2200) &&
               reply==QByteArray::fromHex("5583f7");
    }
    // All physical operations share the same private fixed-field mapping.
    static bool namedSettingAddress(Lucas5AsConfiguration::NamedField field,unsigned *address)
    {
        if(!address)return false;
        using Field=Lucas5AsConfiguration::NamedField;
        switch(field){
        case Field::AlarmIndicators:*address=0x136;return true;
        case Field::LowBattery:*address=0x138;return true;
        case Field::Bonnet:*address=0x13e;return true;
        case Field::LedDisarmed:*address=0x189;return true;
        case Field::LedArmed:*address=0x190;return true;
        default:return false;
        }
    }
    // Fixed named fields only. Separate K/L wiring: expect device echo.
    bool readNamedSetting(Lucas5AsConfiguration::NamedField field,quint8 *value,
                          const Cancelled &cancelled)
    {
        unsigned address=0;
        if(!namedSettingAddress(field,&address))return false;
        return readConfigurationByte(address,value,cancelled);
    }
    // Private read-only transport, called only after resolution of a named
    // setting or diagnostic field; no generic read or write exposed.
    bool readConfigurationByte(unsigned address,quint8 *value,
                               const Cancelled &cancelled)
    {
        if(!value || !portUsable() || cancelled() || address<0x100u || address>0x1ffu)
            return false;
        const quint8 request[]={quint8(0x40u|(address&1u)),quint8(address>>1),0u,0xaau};
        for(int i=0;i<4;++i){
            if(m_port.bytesAvailable()!=0 ||
               !sendConfigurationTransportByte(request[i],cancelled))return false;
            QByteArray reply;
            if(!readConfigurationReply(i==3?2:1,&reply,cancelled) ||
               quint8(reply.at(0))!=request[i])return false;
            if(i==3)*value=quint8(reply.at(1));
        }
        return true;
    }

    // Both supplied WriteEeprom routines and Portman's documentation
    // establish four sequential transmissions with a one-byte echo each.
    // The caller preserves unrelated bits and verifies fresh readback;
    // echo alone is never reported as a successful physical change.
    bool writeNamedSetting(Lucas5AsConfiguration::NamedField field,quint8 value,
                           const Cancelled &cancelled)
    {
        unsigned address=0;
        if(!portUsable() || cancelled() || !namedSettingAddress(field,&address))return false;
        const quint8 request[]={quint8(0x60u|(address&1u)),quint8(address>>1),value,0xaau};
        for(int i=0;i<4;++i){
            if(m_port.bytesAvailable()!=0 ||
               !sendConfigurationTransportByte(request[i],cancelled))return false;
            QByteArray reply;
            if(!readConfigurationReply(1,&reply,cancelled) ||
               quint8(reply.at(0))!=request[i])return false;
        }
        return true;
    }

    bool transmitOutputCommand(quint8 command,QString *trace)
    {
        if(!m_port.isOpen())return false;
        const char octet=char(command);
        const bool sent=m_port.write(&octet,1)==1 && m_port.waitForBytesWritten(500);
        if(trace)
            trace->append(QStringLiteral("TX @9600 %1 (%2)\n")
                .arg(qulonglong(command),2,16,QLatin1Char('0'))
                .arg(sent?QStringLiteral("sent"):QStringLiteral("error")));
        return sent;
    }

    bool transmitLearningCommand(quint8 command,QString *trace)
    {
        if(!m_port.isOpen() ||
           (command!=Lucas5AsProtocol::kStartFobLearning &&
            command!=Lucas5AsProtocol::kStopFobLearning))return false;
        const char byte=char(command);
        const bool sent=m_port.write(&byte,1)==1 &&
                        m_port.waitForBytesWritten(500);
        if(trace)
            trace->append(QStringLiteral("TX @9600 %1 PLIP (%2)\n")
                .arg(qulonglong(command),2,16,QLatin1Char('0'))
                .arg(sent?QStringLiteral("sent"):QStringLiteral("error")));
        return sent;
    }

    bool pause(int milliseconds,const Cancelled &cancelled)
    {
        int elapsed=0;
        while(elapsed<milliseconds && !cancelled()){
            const int delay=qMin(25,milliseconds-elapsed);
            QThread::msleep(static_cast<unsigned long>(delay));
            elapsed+=delay;
        }
        return !cancelled();
    }
    bool pauseUntil(const QElapsedTimer &clock,qint64 deadline,
                    const Cancelled &cancelled)
    {
        while(clock.elapsed()<deadline && !cancelled()){
            const qint64 left=deadline-clock.elapsed();
            if(left>0)
                QThread::msleep(static_cast<unsigned long>(qMin(qint64(20),left)));
        }
        return !cancelled();
    }
    bool portUsable() const
    {
        return m_port.isOpen() &&
            m_port.error()!=QSerialPort::ResourceError &&
            m_port.error()!=QSerialPort::DeviceNotFoundError;
    }
    bool waitForWake(int timeout,const Cancelled &cancelled)
    {
        QByteArray wake;
        QElapsedTimer timer;
        timer.start();
        while(timer.elapsed()<timeout && !cancelled()){
            wake+=m_port.readAll();
            if(Lucas5AsProtocol::hasNormalWakeReply(wake)){
                // Preserve any bytes already delivered after the handshake.
                const int offset=wake.indexOf(Lucas5AsProtocol::normalWakeReply());
                m_received=wake.mid(offset+3);
                return true;
            }
            if(wake.size()>48)
                wake.remove(0,wake.size()-48);
            const int remaining=timeout-int(timer.elapsed());
            if(remaining<=0)break;
            m_port.waitForReadyRead(qMin(50,remaining));
            if(!portUsable())return false;
        }
        return false;
    }
    bool requestStatus(Lucas5AsProtocol::StatusPacket *result,
                       const Cancelled &cancelled,QString *trace)
    {
        if(!result || cancelled() || !m_port.isOpen())return false;
        const char command=char(Lucas5AsProtocol::kReadStatusCommand);
        // Discard any leftover handshake bytes before a new normal read.
        m_received.clear();
        m_port.readAll();
        if(m_port.write(&command,1)!=1 ||
           !m_port.waitForBytesWritten(500))
            return false;
        if(trace)trace->append(QStringLiteral("TX @9600 83\n"));

        QElapsedTimer timer;
        timer.start();
        const auto retainWire=[&](){
            if(trace&&!m_received.isEmpty())trace->append(QStringLiteral("RX @9600 %1\n")
                .arg(QString::fromLatin1(m_received.toHex(' ').toUpper())));
        };
        while(timer.elapsed()<2000 && !cancelled()){
            m_received+=m_port.readAll();
            if(Lucas5AsProtocol::extractStatus(m_received,result)){
                retainWire();
                m_received.clear();
                return true;
            }
            // The complete wire receipt is retained even on malformed or
            // oversized input. Do not treat it as a valid status packet.
            if(m_received.size()>Lucas5AsProtocol::kMaxPacketBytes+2){retainWire();return false;}
            const int remaining=2000-int(timer.elapsed());
            if(remaining<=0)break;
            m_port.waitForReadyRead(qMin(50,remaining));
            if(!portUsable()){retainWire();return false;}
        }
        // Only a finished, non-cancelled transaction resolves an ambiguous
        // 83 echo/length boundary; the original wire bytes remain logged.
        const bool complete=!cancelled()&&portUsable()&&Lucas5AsProtocol::extractStatus(m_received,result,nullptr,true);
        retainWire();
        if(complete)m_received.clear();
        return complete;
    }
    QSerialPort m_port; // Created and used exclusively on worker thread.
    QByteArray m_received;
    bool m_ready=false;
    Lucas5AsProtocol::FobLearningCycle m_learning;
    Lucas5AsProtocol::LockOutputCycle m_lockOutput;
};

inline QVariantMap packetValues(const Lucas5AsProtocol::StatusPacket &p)
{
    QVariantMap data;
    const auto rawBit=[](const Lucas5AsProtocol::SwitchField &field){
        return field.available
            ? QStringLiteral("0x%1")
                  .arg(qulonglong(field.bit7High?0x80:0x00),2,16,
                       QLatin1Char('0'))
            : QString();
    };
    data.insert(QStringLiteral("bonnet"),rawBit(p.bonnet));
    data.insert(QStringLiteral("ignition"),rawBit(p.ignition));
    data.insert(QStringLiteral("doors"),rawBit(p.doors));
    data.insert(QStringLiteral("possibleBoot"),rawBit(p.possibleBoot));
    data.insert(QStringLiteral("model"),p.unitDescription);
    // Descriptor-derived levels are kept separately from existing fields.
    data.insert(QStringLiteral("revillInputLevels"),p.revillInputLevels);
    data.insert(QStringLiteral("serial"),QString::fromLatin1(
        p.serialLittleEndian.toHex(' ').toUpper()));
    for(int n=0;n<4;++n)
        data.insert(QStringLiteral("plip%1").arg(n+1),
            n<p.fobCountersRaw.size()
                ?QStringLiteral("0x%1")
                    .arg(qulonglong(p.fobCountersRaw.at(n)),2,16,
                         QLatin1Char('0'))
                :QString());
    return data;
}

} // namespace Lucas5AsReader

class Lucas5AsWorker final : public QObject
{
    Q_OBJECT
public:
    explicit Lucas5AsWorker(QObject *parent=nullptr):QObject(parent){}
    void allowRequests(){m_cancel.store(false,std::memory_order_relaxed);}
    void requestCancel(){m_cancel.store(true,std::memory_order_relaxed);}

public slots:
    void connectCandidates(const QStringList &ports)
    {
        closeSession();
        const auto cancelled=[this](){
            return m_cancel.load(std::memory_order_relaxed);
        };
        for(const QString &port:ports){
            if(cancelled())break;
            emit probingPort(port);
            std::unique_ptr<Lucas5AsReader::Session> candidate(
                new Lucas5AsReader::Session);
            Lucas5AsProtocol::StatusPacket status;
            QString trace,failureStage;
            int serialError=0;
            if(!candidate->connectTo(port,cancelled,&status,&trace,&failureStage,&serialError)){
                emit candidateRejected(port,failureStage,serialError,trace);
                continue;
            }
            if(cancelled())break;
            m_session=std::move(candidate);
            emit connectionChanged(true,port);
            emit statusRead(true,Lucas5AsReader::packetValues(status),trace);
            return;
        }
        closeSession();
        emit connectionChanged(false,QString());
    }
    void disconnectModule()
    {
        requestCancel();
        closeSession();
        emit connectionChanged(false,QString());
        emit disconnectFinished();
    }
    void readStatus()
    {
        if(!m_session || !m_session->isOpen()){
            closeSession();
            emit connectionChanged(false,QString());
            return;
        }
        const auto cancelled=[this](){
            return m_cancel.load(std::memory_order_relaxed);
        };
        Lucas5AsProtocol::StatusPacket status;
        QString trace;
        const bool ok=m_session->readStatus(&status,cancelled,&trace);
        // Keep isolated invalid replies separate from confirmed port loss.
        if(!m_session->isOpen()){
            emit statusRead(false,QVariantMap(),trace);
            closeSession();
            emit connectionChanged(false,QString());
        }else if(ok)
            emit statusRead(true,Lucas5AsReader::packetValues(status),trace);
        else emit statusRead(false,QVariantMap(),trace);
    }
    // Explicit invocation only. The existing screen does not call this
    // slot until the separate configuration interface is authorized.
    void readLiveConfiguration()
    {
        Lucas5AsConfiguration::Settings settings;
        QString trace;
        QVariantMap diagnostics,fields;
        const bool ok=readFreshLiveSettings(&settings,&trace,&diagnostics);
        if(ok){
            fields=configurationPresentation(settings);
            for(auto it=diagnostics.cbegin();it!=diagnostics.cend();++it)
                fields.insert(it.key(),it.value());
        }
        emit liveConfigurationRead(ok,fields,trace);
    }
    // Independent verification of a named reference against the connected
    // module. The result covers the six settings only; no controller write.
    void verifyLiveConfigurationFile(const QString &reference)
    {
        using namespace Lucas5AsConfiguration;
        Settings expected;
        QString trace;
        if(!loadNamedSettings(reference,&expected)){
            emit liveConfigurationVerified(false,false,QVariantMap(),QString());
            return;
        }
        const auto result=verifyReference(expected,[this,&trace](Settings *actual){
            return readFreshLiveSettings(actual,&trace);
        });
        emit liveConfigurationVerified(result.status!=VerificationStatus::Unavailable,
                                      result.status==VerificationStatus::Match,
                                      result.changes,trace);
    }
    // Read-only recovery assessment. Both references must be valid before
    // touching the serial connection. No automatic replay or restoration.
    void inspectLiveConfigurationRecovery(const QString &originalPath,const QString &targetPath)
    {
        using namespace Lucas5AsConfiguration;
        Settings original,target;
        QString trace;
        if(!loadNamedSettings(originalPath,&original) || !loadNamedSettings(targetPath,&target)){
            emit liveConfigurationRecoveryInspected(false,int(RecoveryState::Unavailable),QVariantMap());
            return;
        }
        const auto result=inspectRecovery(original,target,[this,&trace](Settings *actual){
            return readFreshLiveSettings(actual,&trace);
        });
        emit liveConfigurationRecoveryInspected(true,int(result.state),result.fields);
    }
    // Called only after an operator confirms the displayed named changes.
    // Values are passed, not reloaded from possibly changed files.
    void applyLiveConfiguration(const QVariantMap &original,const QVariantMap &target)
    {
        using namespace Lucas5AsConfiguration;
        Settings expected,desired;
        if(!settingsFromFields(original,&expected) || !settingsFromFields(target,&desired)){
            emit liveConfigurationApplied(int(ApplyState::InvalidReferences),false,QVariantMap());
            return;
        }
        ApplyResult result;
        if(m_session && m_session->isOpen() && !m_session->learningActive() &&
           !m_cancel.load(std::memory_order_relaxed)){
            const auto cancelled=[this](){return m_cancel.load(std::memory_order_relaxed);};
            Lucas5AsProtocol::StatusPacket freshStatus;
            result=m_session->applyLiveSettings(expected,desired,cancelled,&freshStatus);
            if(m_session->isOpen()){
                if(!freshStatus.raw.isEmpty())
                    emit statusRead(true,Lucas5AsReader::packetValues(freshStatus),QString());
            }else{
                m_session.reset();
                emit connectionChanged(false,QString());
            }
        }
        emit liveConfigurationApplied(int(result.state),result.writeAttempted,
                                      verifiedAppliedFields(result,desired));
    }
    // Save a fresh verified six-setting reading, without exporting an
    // EEPROM image or overwriting an existing file.
    void saveLiveNamedConfiguration(const QString &destination)
    {
        using namespace Lucas5AsConfiguration;
        Settings actual;
        QString trace;
        bool ok=!destination.isEmpty() && !QFileInfo(destination).exists() &&
                !QFileInfo(destination).isSymLink() &&
                readFreshLiveSettings(&actual,&trace);
        if(ok)ok=saveNewNamedSettingsFile(destination,actual);
        emit liveNamedConfigurationSaved(ok,destination,trace);
    }
    // Independent, bounded local operations; the cancellation flag for a
    // serial disconnect must not disable later offline file analysis.
    // Caller selects a known 5AS image. No raw image returned or logged.
    void readConfigurationImage(const QString &path)
    {
        QFile file(path);
        Lucas5AsConfiguration::Settings settings;
        QVariantMap fields,identity;
        bool ok=false;
        if(file.open(QIODevice::ReadOnly) && file.size()==256){
            const QByteArray image=file.read(257);
            ok=Lucas5AsConfiguration::decode5AsImage(image,&settings) &&
               Lucas5AsConfiguration::identification(image,&identity);
            if(ok){
                fields=configurationPresentation(settings);
                const int count=Lucas5AsConfiguration::registeredRemoteCount(image);
                if(count>=0)identity.insert(QStringLiteral("registeredRemoteCount"),count);
                fields.insert(QStringLiteral("identification"),identity);
                fields.insert(QStringLiteral("timerDiagnostics"),Lucas5AsConfiguration::timerDiagnostics(image));
                fields.insert(QStringLiteral("superlockingDiagnostics"),Lucas5AsConfiguration::superlockingDiagnostics(image));
            }
        }
        emit configurationImageRead(ok,fields);
    }
    // Save a named-settings snapshot, not an EEPROM backup. Never replace
    // the source image, nor silently overwrite an existing destination.
    void saveNamedConfiguration(const QString &imagePath,const QString &destination)
    {
        QFile file(imagePath);
        Lucas5AsConfiguration::Settings settings;
        const QFileInfo target(destination);
        bool ok=!destination.isEmpty() && !target.exists() && !target.isSymLink() &&
            target.absoluteFilePath()!=QFileInfo(imagePath).absoluteFilePath() &&
            file.open(QIODevice::ReadOnly) && file.size()==256 &&
            Lucas5AsConfiguration::decode5AsImage(file.read(257),&settings);
        if(ok)ok=Lucas5AsConfiguration::saveNewNamedSettingsFile(destination,settings);
        emit namedConfigurationSaved(ok,destination);
    }
    void readNamedConfiguration(const QString &path)
    {
        Lucas5AsConfiguration::Settings settings;
        const bool ok=loadNamedSettings(path,&settings);
        emit namedConfigurationRead(ok,ok?configurationPresentation(settings):QVariantMap());
    }
    // Preview a named-settings document edit. Source stays untouched.
    // The returned result is a local proposal, not a controller state.
    void previewNamedConfigurationEdit(const QString &source,const QJsonObject &patch)
    {
        Lucas5AsConfiguration::Settings original,edited;
        QVariantMap changes;
        const bool ok=loadNamedSettings(source,&original) &&
            Lucas5AsConfiguration::previewLocalSettingsEdit(original,patch,&edited,&changes);
        emit namedConfigurationEditPreview(ok,
            ok?configurationPresentation(edited):QVariantMap(),
            ok?changes:QVariantMap());
    }
    // Save a validated edited JSON copy, not an EEPROM image.
    // The shared helper verifies a temporary file before publishing it.
    void saveEditedNamedConfiguration(const QString &source,const QJsonObject &patch,
                                      const QString &destination)
    {
        Lucas5AsConfiguration::Settings original,edited;
        QVariantMap changes;
        bool ok=loadNamedSettings(source,&original) &&
            Lucas5AsConfiguration::previewLocalSettingsEdit(original,patch,&edited,&changes) &&
            !changes.isEmpty() && !destination.isEmpty() &&
            !QFileInfo(destination).isSymLink() &&
            QFileInfo(source).absoluteFilePath()!=QFileInfo(destination).absoluteFilePath();
        if(ok)ok=Lucas5AsConfiguration::saveNewNamedSettingsFile(destination,edited);
        emit editedNamedConfigurationSaved(ok,destination,ok?changes:QVariantMap());
    }
    // Compare two previously saved named configurations, without opening
    // the serial port or exposing raw EEPROM / identity information.
    void compareNamedConfigurations(const QString &beforePath,const QString &afterPath)
    {
        Lucas5AsConfiguration::Settings before,after;
        const bool ok=loadNamedSettings(beforePath,&before) &&
                      loadNamedSettings(afterPath,&after);
        emit namedConfigurationsCompared(ok,ok?Lucas5AsConfiguration::differences(before,after):QVariantMap());
    }
    void pulseOutput(int output)
    {
        QString trace;
        const auto cancelled=[this](){
            return m_cancel.load(std::memory_order_relaxed);
        };
        const bool ok=m_session && m_session->isOpen() &&
            m_session->pulseOutput(output,cancelled,&trace);
        emit outputTested(ok,output,trace);
    }
    void startLockOutput(int output)
    {
        QString trace;
        const auto cancelled=[this](){return m_cancel.load(std::memory_order_relaxed);};
        const bool ok=m_session && m_session->startLockOutput(output,cancelled,&trace);
        emit lockOutputChanged(true,ok,m_session?m_session->activeLockOutput():-1,trace);
    }
    void stopLockOutput()
    {
        QString trace;
        const bool ok=m_session && m_session->stopLockOutput(&trace);
        emit lockOutputChanged(false,ok,m_session?m_session->activeLockOutput():-1,trace);
    }
    void startFobLearning()
    {
        QString trace;
        const bool ok=!m_cancel.load(std::memory_order_relaxed) &&
            m_session && m_session->startFobLearning(&trace);
        emit fobLearningChanged(m_session && m_session->learningActive(),
                                ok,trace);
    }
    void finishFobLearning()
    {
        QString trace;
        const bool ok=m_session && m_session->stopFobLearning(&trace);
        emit fobLearningChanged(m_session && m_session->learningActive(),
                                ok,trace);
    }

signals:
    void probingPort(const QString &port);
    void candidateRejected(const QString &port,const QString &stage,int serialError,const QString &trace);
    void connectionChanged(bool connected,const QString &port);
    void disconnectFinished();
    void statusRead(bool ok,const QVariantMap &fields,const QString &trace);
    void outputTested(bool ok,int output,const QString &trace);
    void lockOutputChanged(bool starting,bool sent,int possiblyActive,const QString &trace);
    void configurationImageRead(bool ok,const QVariantMap &fields);
    void liveConfigurationRead(bool ok,const QVariantMap &fields,const QString &trace);
    void liveConfigurationVerified(bool readOk,bool matches,const QVariantMap &differences,const QString &trace);
    void liveConfigurationRecoveryInspected(bool referencesOk,int state,const QVariantMap &fields);
    void liveConfigurationApplied(int state,bool writeAttempted,const QVariantMap &verifiedFields);
    void liveNamedConfigurationSaved(bool ok,const QString &path,const QString &trace);
    void namedConfigurationSaved(bool ok,const QString &path);
    void namedConfigurationRead(bool ok,const QVariantMap &fields);
    void namedConfigurationsCompared(bool ok,const QVariantMap &differences);
    void namedConfigurationEditPreview(bool ok,const QVariantMap &proposed,const QVariantMap &differences);
    void editedNamedConfigurationSaved(bool ok,const QString &path,const QVariantMap &differences);
    void fobLearningChanged(bool active,bool commandSent,
                            const QString &trace);

private:
    // Reuse the same serial path and recovery semantics as lot 05.
    bool readFreshLiveSettings(Lucas5AsConfiguration::Settings *settings,QString *trace,
                               QVariantMap *diagnostics=nullptr)
    {
        if(diagnostics)diagnostics->clear();
        if(!settings || !m_session || !m_session->isOpen() ||
           m_session->learningActive() || m_cancel.load(std::memory_order_relaxed))
            return false;
        const auto cancelled=[this](){return m_cancel.load(std::memory_order_relaxed);};
        Lucas5AsProtocol::StatusPacket freshStatus;
        const bool ok=m_session->readLiveSettings(settings,cancelled,&freshStatus,trace,diagnostics);
        if(m_session->isOpen()){
            if(!freshStatus.raw.isEmpty())
                emit statusRead(true,Lucas5AsReader::packetValues(freshStatus),QString());
        }else{
            m_session.reset();
            emit connectionChanged(false,QString());
        }
        return ok;
    }
    static bool loadNamedSettings(const QString &path,Lucas5AsConfiguration::Settings *settings)
    {
        return Lucas5AsConfiguration::loadNamedSettingsFile(path,settings);
    }
    static QVariantMap configurationPresentation(const Lucas5AsConfiguration::Settings &settings)
    {
        QVariantMap fields=Lucas5AsConfiguration::values(settings);
        fields.insert(QStringLiteral("ledTimingDisarmed"),Lucas5AsConfiguration::ledTiming(settings.ledPatternDisarmed));
        fields.insert(QStringLiteral("ledTimingArmed"),Lucas5AsConfiguration::ledTiming(settings.ledPatternArmed));
        return fields;
    }
    void closeSession()
    {
        if(m_session){
            if(m_session->activeLockOutput()>=0){
                QString trace;
                const bool stopped=m_session->stopLockOutput(&trace);
                emit lockOutputChanged(false,stopped,m_session->activeLockOutput(),trace);
            }
            if(m_session->learningActive()){
                QString trace;
                const bool stopped=m_session->stopFobLearning(&trace);
                emit fobLearningChanged(m_session->learningActive(),
                                        stopped,trace);
            }
            m_session->close(); // If STOP failed, retry once before closing.
            m_session.reset();
        }
    }
    std::unique_ptr<Lucas5AsReader::Session> m_session;
    std::atomic<bool> m_cancel{false};
};

#endif // LUCAS5ASREADER_H
