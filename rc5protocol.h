#ifndef RC5PROTOCOL_H
#define RC5PROTOCOL_H

// RC5/EC5 Airbag SRS, independent of engine MEMS and ROSCO.
// Reference: archived RoverMEMS i386 ecu-rc5.go, James Portman (GPLv3).
#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QSerialPort>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QtGlobal>
#include <atomic>
#include <functional>
#include <memory>
#include <utility>

namespace Rc5Protocol {
inline quint8 byte(const QByteArray &p,int i)
{ return quint8(static_cast<unsigned char>(p.at(i))); }

// Header: 0x80/0xC0 + length-1. The sum of all bytes, including checksum,
// is 0xFF modulo 256. This is NOT the MEMS3 XOR frame.
inline int packetLength(quint8 header)
{
    if((header&0xC0u)!=0x80u && (header&0xC0u)!=0xC0u)return -1;
    const int n=int(header&0x3Fu)+1;
    return n>=3 && n<=64 ? n : -1;
}
inline bool validPacket(const QByteArray &p)
{
    if(p.isEmpty() || packetLength(byte(p,0))!=p.size())return false;
    unsigned int sum=0;
    for(char c:p)sum+=quint8(static_cast<unsigned char>(c));
    return (sum&0xFFu)==0xFFu;
}
inline QByteArray request(quint8 command)
{
    QByteArray p;
    p.append(char(0x82));
    p.append(char(command));
    p.append(char((0xFFu-0x82u-command)&0xFFu));
    return p;
}
inline QString hexBytes(const QByteArray &bytes)
{
    return QString::fromLatin1(bytes.toHex(' ').toUpper());
}
inline int descriptionKey(quint16 code,int variant=0)
{
    const quint16 normal=(code>=0x2000u && code<=0x2FFFu)
        ? quint16(code-0x1000u) : code;
    static const quint16 ids[]={
        0x150A,0x150B,0x150C,0x150D,0x150E,
        0x1512,0x1513,0x1514,0x1515,0x1516,
        0x151A,0x151B,0x151C,0x151D,0x151E,
        0x1524,0x1525,0x1526,0x152C,0x152D,0x152E,
        0x160C,0x160D,0x160E
    };
    for(int i=0;i<int(sizeof(ids)/sizeof(ids[0]));++i)
        if(normal==ids[i])return 16840+i;
    // TestBook DAVI0021, data segment 0x0490, records 31..55.
    switch(normal){
    case 0x1D13:return 297763100;
    case 0x1D14:return 297763101;
    case 0x1D09:return 297763102;
    case 0x1D1E:return 297763103;
    case 0x1109:return variant==1?297763118:(variant==2?297763119:297763104);
    case 0x110A:return 297763105;
    case 0x110B:return variant==1?297763120:(variant==2?297763121:297763106);
    case 0x1209:return 297763107;
    case 0x130A:return 297763108;
    case 0x1A0C:return 297763109;
    case 0x1A09:return 297763110;
    case 0x190A:return 297763111;
    case 0x1909:return 297763112;
    case 0x1A0A:return 297763113;
    case 0x1A0B:return 297763114;
    case 0x120A:return 297763115;
    case 0x190C:return 297763116;
    default:return 16880;
    }
}
// Match a validated ECU reply, never a request or a local echo.
inline bool isReply(const QByteArray &p,quint8 command)
{
    return validPacket(p)&&(byte(p,0)&0xC0u)==0xC0u&&p.size()>=3&&byte(p,1)==command;
}
// DAVI0021 copies 15 identification bytes after EE.
// DAVI0022 formats Ident10..13; Ident9 encodes the declared squib configuration.
// DDJHCOMM PROCESSIDENT uses Ident8: 0x12=EC5, 0x13/0x23=RC5.
// Ident8=0 requires vehicle context, so it remains unknown here.
// Preserve all validated bytes even if a field is not available.
inline bool decodeIdentification(const QByteArray &p,QVariantMap *identity)
{
    if(!identity||!isReply(p,0xEE))return false;
    const QByteArray payload=p.mid(2,p.size()-3);
    QVariantMap result;
    result.insert(QStringLiteral("payload"),payload);
    if(payload.size()>=8){
        const quint8 id=byte(payload,7);
        result.insert(QStringLiteral("variant"),id==0x12?1:((id==0x13||id==0x23)?2:0));
    }
    if(payload.size()>=9){
        const quint8 cfg=byte(payload,8);
        result.insert(QStringLiteral("configuration"),int(cfg));
        // DAVI0022: >= E0 bit mask; legacy 01 = driver + both pretensioners.
        // Other legacy values are reported as "all squibs" by TestBook.
        result.insert(QStringLiteral("circuits"),int(cfg>=0xE0?(cfg&0x1F):(cfg==1?0x19:0x1F)));
    }
    if(payload.size()>=13)
        result.insert(QStringLiteral("barcode"),QString::fromLatin1(payload.mid(9,4).toHex().toUpper()));
    *identity=result;
    return true;
}
// One fully validated frame only: don't decode the trailing checksum as a DTC.
inline bool isFaultReceipt(const QByteArray &p){
    return isReply(p,0x33);
}
inline bool decodeFaultPacket(const QByteArray &p,QVariantList *faults,bool *complete=nullptr,int variant=0)
{
    if(complete)*complete=false;
    if(!faults||!isFaultReceipt(p))return false;
    const bool allRecords=(p.size()-3)%2==0;
    if(!allRecords&&!complete)return false; // Preserve the strict historical API.
    if(complete)*complete=allRecords;
    QVariantList result;
    for(int i=2;i+1<p.size()-1;i+=2){
        const quint16 id=quint16((quint16(byte(p,i))<<8)|byte(p,i+1));
        QVariantMap f;
        f.insert(QStringLiteral("code"),int(id));
        const int key=descriptionKey(id,variant);
        f.insert(QStringLiteral("historical"),id>=0x2000u && id<=0x2FFFu);
        f.insert(QStringLiteral("known"),key!=16880);
        f.insert(QStringLiteral("descriptionKey"),key);
        result.append(f);
    }
    *faults=result;
    return true;
}

// DAVI0021 code 0x209..0x277: each 3C pair is an unsigned big-endian
// word associated by its position in the preceding 33 response.
// Its physical meaning and units are not demonstrated. Never infer them.
// Only associate a complete, validated reply with an equal record count.
// A missing, malformed or mismatched 3C must not change any primary DTC.
inline bool attachSupplementaryFaultValues(const QByteArray &p,QVariantList *faults)
{
    if(!faults||!isReply(p,0x3C)||(p.size()-3)%2!=0
       ||(p.size()-3)/2!=faults->size())return false;
    for(int i=0;i<faults->size();++i){
        const int offset=2+2*i;
        const quint16 value=quint16((quint16(byte(p,offset))<<8)|byte(p,offset+1));
        QVariantMap fault=faults->at(i).toMap();
        fault.insert(QStringLiteral("supplementaryValue"),int(value));
        (*faults)[i]=fault;
    }
    return true;
}

class Session
{
public:
    using Cancelled=std::function<bool()>;
    using Trace=std::function<void(const QString &)>;
    explicit Session(Trace trace=Trace()):m_trace(std::move(trace)){}
    ~Session(){close();}
    bool connectTo(const QString &port,const Cancelled &cancelled)
    {
        close();
        m_serial.setPortName(port);
        if(!m_serial.setBaudRate(2400) ||
           !m_serial.setDataBits(QSerialPort::Data8) ||
           !m_serial.setParity(QSerialPort::NoParity) ||
           !m_serial.setStopBits(QSerialPort::OneStop) ||
           !m_serial.setFlowControl(QSerialPort::NoFlowControl) ||
           !m_serial.open(QIODevice::ReadWrite)){
            log(QStringLiteral("SERIAL OPEN FAILED (%1): %2")
                .arg(int(m_serial.error())).arg(m_serial.errorString()));
            close();return false;
        }
        m_serial.clear(QSerialPort::AllDirections);
        // RC5 wake, as used by archived RoverMEMS i386.
        const bool levels[]={false,true,false,true,false,true,false};
        const unsigned long times[]={2000,200,400,400,400,400,200};
        for(int i=0;i<7;++i){
            if(cancelled() || !m_serial.setBreakEnabled(levels[i]) ||
               !pause(times[i],cancelled)){
                log(cancelled()?QStringLiteral("WAKE CANCELLED"):
                    QStringLiteral("WAKE BREAK FAILED: %1").arg(m_serial.errorString()));
                close();return false;
            }
        }
        if(!waitWake(1100,cancelled) || !pause(700,cancelled)){
            close();return false;
        }
        if(!ping(cancelled)){close();return false;}
        m_ready=true; // Confirmed by ECU response, never just COM presence.
        return true;
    }
    bool ping(const Cancelled &cancelled,bool logSuccess=true)
    {
        return exchange(request(0x00),QByteArray::fromHex("c2003d"),
                        -1,1100,cancelled,nullptr,logSuccess);
    }
    bool readIdentification(QVariantMap *identity,QString *raw,const Cancelled &cancelled)
    {
        if(!isOpen() || cancelled())return false;
        QByteArray rx;
        if(!exchange(request(0xEE),QByteArray(),0xEE,1300,cancelled,&rx))return false;
        QVariantMap decoded;
        if(!decodeIdentification(rx,&decoded))return false;
        m_variant=decoded.value(QStringLiteral("variant")).toInt();
        if(identity)*identity=decoded;
        if(raw)*raw=hexBytes(rx);
        return true;
    }
    bool readFaults(QVariantList *faults,QString *raw,const Cancelled &cancelled)
    {
        if(!isOpen() || cancelled())return false;
        QByteArray rx;
        if(!exchange(request(0x33),QByteArray(),0x33,1300,cancelled,&rx))
            return false;
        // A validated raw reply remains evidence even when its record
        // sequence is incomplete. Never report incomplete as zero faults.
        if(raw)*raw=hexBytes(rx);
        QVariantList decoded;bool complete=false;
        if(!decodeFaultPacket(rx,&decoded,&complete,m_variant))return false;
        // TestBook follows 33 by 3C for supplementary fault values.
        // Preserve the raw reply, even if its record count does not match.
        // Never turn a missing 3C into a missing or cleared primary DTC.
        if(complete && !decoded.isEmpty() && !cancelled()){
            QByteArray details;
            if(exchange(request(0x3C),QByteArray(),0x3C,1300,cancelled,&details)){
                if(raw)*raw+=QStringLiteral("\n3C: %1").arg(hexBytes(details));
                if(!attachSupplementaryFaultValues(details,&decoded))
                    log(QStringLiteral("3C RECORD COUNT OR STRUCTURE MISMATCH"));
            }
        }
        if(faults)*faults=decoded;
        return complete;
    }
    // Only called by explicit Airbag "Effacer les défauts" action.
    bool clearFaults(const Cancelled &cancelled)
    {
        if(!isOpen() || cancelled())return false;
        return exchange(request(0xC3),QByteArray::fromHex("c2c37a"),
                        -1,1300,cancelled,nullptr);
    }
    bool isOpen()const{return m_ready && serialAvailable();}
    void close()
    {
        m_ready=false;
        m_variant=0;
        m_lastReply.invalidate();
        if(m_serial.isOpen()){
            m_serial.setBreakEnabled(false);
            m_serial.close();
        }
        m_rx.clear();
    }
private:
    void log(const QString &line)const
    {
        if(m_trace)m_trace(line);
    }
    bool serialAvailable()const
    {
        return m_serial.isOpen() && m_serial.error()!=QSerialPort::ResourceError &&
            m_serial.error()!=QSerialPort::DeviceNotFoundError;
    }
    bool pause(unsigned long ms,const Cancelled &cancelled)
    {
        unsigned long done=0;
        while(done<ms && !cancelled()){
            const unsigned long step=qMin(30ul,ms-done);
            QThread::msleep(step);
            done+=step;
        }
        return !cancelled();
    }
    bool waitWake(int timeout,const Cancelled &cancelled)
    {
        const QByteArray wake=QByteArray::fromHex("55063b");
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<timeout && !cancelled()){
            m_rx.append(m_serial.readAll());
            const int at=m_rx.indexOf(wake);
            if(at>=0){
                log(QStringLiteral("WAKE RX %1").arg(hexBytes(wake)));
                m_rx.remove(0,at+wake.size());
                return true;
            }
            if(m_rx.size()>96)m_rx.remove(0,m_rx.size()-96);
            const int left=timeout-int(timer.elapsed());
            if(left<=0)break;
            m_serial.waitForReadyRead(qMin(60,left));
            if(!serialAvailable())break;
        }
        log(QStringLiteral("WAKE UNCONFIRMED | RX [%1]").arg(hexBytes(m_rx)));
        return false;
    }
    bool exchange(const QByteArray &sent,const QByteArray &expect,
                  int replyCommand,int timeout,const Cancelled &cancelled,
                  QByteArray *response,bool logSuccess=true)
    {
        // The RC5 reference leaves 200 ms between a reply and the next request.
        const qint64 remaining=m_lastReply.isValid()?200-m_lastReply.elapsed():0;
        if(remaining>0 && !pause(static_cast<unsigned long>(remaining),cancelled))return false;
        if(cancelled() || !serialAvailable() || !validPacket(sent))return false;
        m_rx.clear();
        m_serial.readAll(); // Bytes buffered before the request cannot acknowledge it.
        if(!writeRequest(sent,cancelled)){
            log(QStringLiteral("TX [%1] UNCONFIRMED: %2").arg(hexBytes(sent),m_serial.errorString()));
            close();
            return false;
        }
        QByteArray received;
        const bool ok=readResponse(sent,expect,replyCommand,timeout,cancelled,response,received);
        if(ok)m_lastReply.start();
        if(logSuccess || !ok)
            log(QStringLiteral("TX [%1] | RX [%2] | %3")
                .arg(hexBytes(sent),hexBytes(received),ok?QStringLiteral("OK"):QStringLiteral("UNCONFIRMED")));
        return ok;
    }
    bool writeRequest(const QByteArray &request,const Cancelled &cancelled)
    {
        if(m_serial.write(request)!=request.size())return false;
        QElapsedTimer timer;timer.start();
        while(m_serial.bytesToWrite()>0){
            const int remaining=400-int(timer.elapsed());
            if(cancelled() || remaining<=0 || !m_serial.waitForBytesWritten(remaining))return false;
        }
        return true;
    }
    bool readResponse(const QByteArray &sent,const QByteArray &expect,
                      int replyCommand,int timeout,const Cancelled &cancelled,
                      QByteArray *response,QByteArray &received)
    {
        QElapsedTimer timer;timer.start();
        while(timer.elapsed()<timeout && !cancelled()){
            const QByteArray bytes=m_serial.readAll();
            received.append(bytes.left(512-received.size()));
            m_rx.append(bytes);
            while(!m_rx.isEmpty()){
                if(m_rx.startsWith(sent)){m_rx.remove(0,sent.size());continue;}
                if(sent.startsWith(m_rx))break; // Partial local cable echo.
                const int n=packetLength(byte(m_rx,0));
                if(n<0){m_rx.remove(0,1);continue;}
                if(m_rx.size()<n)break;
                const QByteArray p=m_rx.left(n);
                if(!validPacket(p)){m_rx.remove(0,1);continue;}
                m_rx.remove(0,n);
                if(p==sent || (byte(p,0)&0xC0u)!=0xC0u)continue;
                if(replyCommand>=0){
                    if(isReply(p,quint8(replyCommand))){
                        if(response)*response=p;
                        return true;
                    }
                }else if(p==expect){
                    if(response)*response=p;
                    return true;
                }
            }
            const int left=timeout-int(timer.elapsed());
            if(left<=0)break;
            m_serial.waitForReadyRead(qMin(60,left));
            if(!serialAvailable())return false;
        }
        return false;
    }
    QSerialPort m_serial; // Session instantiated on worker thread.
    QByteArray m_rx;
    QElapsedTimer m_lastReply;
    Trace m_trace;
    bool m_ready=false;
    int m_variant=0;
};
} // namespace Rc5Protocol

// The Airbag worker serializes wake, diagnostic requests and idle pings.
class Rc5Worker final : public QObject
{
    Q_OBJECT
public:
    explicit Rc5Worker(QObject *parent=nullptr):QObject(parent),m_keepAlive(new QTimer(this))
    {
        m_keepAlive->setSingleShot(true);
        m_keepAlive->setInterval(500);
        connect(m_keepAlive,&QTimer::timeout,this,&Rc5Worker::checkLink);
    }
    void allowRequests(){m_cancel.store(false,std::memory_order_relaxed);}
    void requestCancel(){m_cancel.store(true,std::memory_order_relaxed);}
public slots:
    void connectCandidates(const QStringList &ports)
    {
        closeSession();
        for(const QString &port:ports){
            if(cancelled())break;
            emit probingPort(port);
            emit diagnosticTrace(QStringLiteral("PORT %1").arg(port));
            std::unique_ptr<Rc5Protocol::Session> candidate(
                new Rc5Protocol::Session([this](const QString &line){emit diagnosticTrace(line);}));
            if(!candidate->connectTo(port,[this](){return cancelled();}))continue;
            if(cancelled())break;
            m_session=std::move(candidate);
            emit connectionChanged(true,port);
            // Identification is optional for connection and DTC reception.
            m_session->readIdentification(nullptr,nullptr,[this](){return cancelled();});
            readFaults();
            return;
        }
        closeSession();
        emit connectionChanged(false,QString());
    }
    void disconnectModule()
    {
        requestCancel();
        closeSession();
        emit diagnosticTrace(QStringLiteral("DISCONNECTED"));
        emit disconnectFinished();
    }
    void readIdentification()
    {
        if(!m_session || cancelled())return;
        m_keepAlive->stop();
        QVariantMap identity;
        QString raw;
        const bool ok=m_session->readIdentification(&identity,&raw,[this](){return cancelled();});
        if(cancelled())return;
        if(ok)m_missedPings=0;
        emit identificationRead(ok,identity,raw);
        continueMonitoring();
    }
    void readFaults()
    {
        if(!m_session || cancelled())return;
        m_keepAlive->stop();
        QVariantList faults;
        QString raw;
        const bool complete=m_session->readFaults(&faults,&raw,[this](){return cancelled();});
        if(cancelled())return;
        if(!raw.isEmpty())m_missedPings=0;
        emit faultsRead(complete,faults,raw);
        continueMonitoring();
    }
    void clearFaults()
    {
        if(!m_session || cancelled())return;
        m_keepAlive->stop();
        const bool success=m_session->clearFaults([this](){return cancelled();});
        if(cancelled())return;
        emit faultsCleared(success);
        if(success){
            m_missedPings=0;
            readFaults();
        }else{
            continueMonitoring();
        }
    }
signals:
    void probingPort(const QString &port);
    void connectionChanged(bool connected,const QString &port);
    void disconnectFinished();
    void identificationRead(bool success,const QVariantMap &identity,const QString &raw);
    void faultsRead(bool success,const QVariantList &faults,const QString &raw);
    void faultsCleared(bool success);
    void diagnosticTrace(const QString &line);
private:
    bool cancelled()const{return m_cancel.load(std::memory_order_relaxed);}
    void checkLink()
    {
        if(!m_session || cancelled())return;
        const bool ok=m_session->isOpen() && m_session->ping([this](){return cancelled();},false);
        m_missedPings=ok?0:m_missedPings+1;
        continueMonitoring();
    }
    void continueMonitoring()
    {
        if(cancelled())return;
        if(!m_session->isOpen() || m_missedPings>=2){
            emit diagnosticTrace(QStringLiteral("LINK LOST"));
            closeSession();
            emit connectionChanged(false,QString());
        }else{
            m_keepAlive->start();
        }
    }
    void closeSession()
    {
        m_keepAlive->stop();
        m_missedPings=0;
        m_session.reset();
    }
    QTimer *const m_keepAlive;
    std::unique_ptr<Rc5Protocol::Session> m_session;
    int m_missedPings=0;
    std::atomic<bool> m_cancel{false};
};
#endif // RC5PROTOCOL_H
