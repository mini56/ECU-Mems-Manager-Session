#ifndef MEMS19PROTOCOL_H
#define MEMS19PROTOCOL_H

#include <QByteArray>
#include <QString>
#include <QtGlobal>

// Pure MEMS 1.9 ISO 9141 wake-up helpers. No serial I/O, ECU lookup, or UI.
// Can be tested against synthetic replies without a physical calculator.
namespace Mems19Protocol
{
constexpr quint8 kAddress = 0x16u;
constexpr int kSlowBitCount = 10;
constexpr int kSlowBitDurationMs = 200;

// The reference slow-init keeps K-Line recessive for 2 seconds. In the
// successful 2026-11-30 20:52 reconnect, closure -> TX-5BAUD marker was
// 3117 ms and the marker preceded the idle period by 2000 ms. Removing
// the 2J/3 probes removed 2661 ms of this recovery interval. Round the
// observed 5117 ms interval up to 5200 ms, without sending other protocols.
// This is an empirical recovery interval, not a proven ECU timeout.
constexpr int kIdleBeforeSlowInitMs = 2000;
constexpr int kRecentCloseQuietMs = 5200;
inline int quietBeforeSlowInitMs(qint64 elapsedSinceClose)
{
    if(elapsedSinceClose<0||elapsedSinceClose>=kRecentCloseQuietMs)
        return kIdleBeforeSlowInitMs;
    return qMax(kIdleBeforeSlowInitMs,kRecentCloseQuietMs-int(elapsedSinceClose));
}

// Both failures mean the slow initialization was incomplete. A single
// retry is already budgeted for this recovery, never for a port error.
inline bool retryableWakeFailure(const QString &detail){
    return detail==QStringLiteral("no-iso9141-key-bytes")||
           detail==QStringLiteral("address-confirmation-missing");
}

// Start bit (0), eight LSB-first data bits, and stop bit (1).
inline bool slowBitHigh(int index)
{
    if (index == 0)
        return false;
    if (index == kSlowBitCount - 1)
        return true;
    if (index < 1 || index >= kSlowBitCount - 1)
        return false;
    return ((kAddress >> (index - 1)) & 1u) != 0u;
}

// Accept arbitrary ISO 9141 key bytes after 0x55; do not hardcode 0x76 0x83.
// An incomplete stream is not a successful handshake.
inline bool keyComplement(const QByteArray &stream, quint8 *complement)
{
    if (!complement)
        return false;
    for (int i = 0; i + 2 < stream.size(); ++i)
    {
        if (static_cast<quint8>(stream.at(i)) != 0x55u)
            continue;
        *complement = static_cast<quint8>(~static_cast<quint8>(stream.at(i + 2)));
        return true;
    }
    return false;
}

/* The K-Line cable can echo the transmitted command in addition to the ECU
 * response. Strip only this optional cable-local echo; never strip payload. */
inline QByteArray normalizedReply(const QByteArray &received, quint8 command,
                                  bool cableEcho)
{
    if (cableEcho && received.size() > 1 &&
        static_cast<quint8>(received.at(0)) == command &&
        static_cast<quint8>(received.at(1)) == command)
        return received.mid(1);
    return received;
}

// Offline decoder for the shared 1.6/1.9 diagnostic signal observation.
// Reference: SUIVI_LUCAS5AS_CONFIGURATION, lots 43, 44 and 48.
// This function receives an already normalized ECU reply. It does not send
// a request, change the diagnostic mode, or interpret the protection setting.
// Alternative reply shapes described by Portman remain unclassified.
enum class SignalReceipt { Missing, Malformed, Unrecognized, Pending, Terminal };
struct SignalObservation {
    SignalReceipt receipt;
    int result; // -1 unless a documented terminal result was received.
};

inline SignalObservation decodeSignalObservation(const QByteArray &reply)
{
    if(reply.isEmpty())return {SignalReceipt::Missing,-1};
    if(reply.size()!=3 || static_cast<quint8>(reply.at(0))!=0xD2u)
        return {SignalReceipt::Malformed,-1};
    if(static_cast<quint8>(reply.at(1))!=2u)
        return {SignalReceipt::Unrecognized,-1};
    const quint8 result=static_cast<quint8>(reply.at(2));
    if(result==7u)return {SignalReceipt::Pending,-1};
    if(result>6u)return {SignalReceipt::Unrecognized,-1};
    return {SignalReceipt::Terminal,int(result)};
}

// Bounded observation using the caller's existing read-only transport.
// No mode change, protection setting or reconnection is performed here.
struct SignalReadCycleResult {
    QString state;
    int result=-1;
    bool pendingSeen=false;
    bool attempted=false;
};
constexpr qint64 signalReadWindowMs=5000;
template<class Read,class Cancelled,class Elapsed>
SignalReadCycleResult observeSignalCycle(Read read,Cancelled cancelled,Elapsed elapsed)
{
    SignalReadCycleResult out;
    while(true){
        if(cancelled()){out.state=QStringLiteral("interrupted");return out;}
        if(elapsed()>=signalReadWindowMs){out.state=QStringLiteral("deadline");return out;}
        QByteArray reply;
        out.attempted=true;
        const bool received=read(reply);
        if(cancelled()){out.state=QStringLiteral("interrupted");return out;}
        if(!received){out.state=QStringLiteral("no_response");return out;}
        const auto observation=decodeSignalObservation(reply);
        switch(observation.receipt){
        case SignalReceipt::Missing:out.state=QStringLiteral("no_response");return out;
        case SignalReceipt::Malformed:out.state=QStringLiteral("malformed");return out;
        case SignalReceipt::Unrecognized:out.state=QStringLiteral("unknown_result");return out;
        case SignalReceipt::Pending:out.pendingSeen=true;break;
        case SignalReceipt::Terminal:
            out.state=QStringLiteral("completed");out.result=observation.result;return out;
        }
    }
}

// Journal-only interpretation of an existing read. Receipt, protection
// configuration and restoration of the acquisition session are independent.
inline QString signalObservationJournal(const QByteArray &reply)
{
    const auto observation=decodeSignalObservation(reply);
    const char *state="UNRECOGNIZED";
    switch(observation.receipt){
    case SignalReceipt::Missing:state="MISSING";break;
    case SignalReceipt::Malformed:state="MALFORMED";break;
    case SignalReceipt::Unrecognized:state="UNRECOGNIZED";break;
    case SignalReceipt::Pending:state="PENDING";break;
    case SignalReceipt::Terminal:state="TERMINAL";break;
    }
    QString line=QStringLiteral("ROSCO_SIGNAL_READ RECEIPT=%1").arg(QString::fromLatin1(state));
    if(observation.receipt==SignalReceipt::Terminal)
        line+=QStringLiteral(" RESULT=%1").arg(observation.result);
    return line+QStringLiteral(" PROTECTION=UNAVAILABLE RESUME=NOT_EVALUATED");
}

inline bool hasAddressConfirmation(const QByteArray &stream)
{
    const quint8 expected = static_cast<quint8>(~kAddress); // 0xE9
    for (const char byte : stream)
    {
        if (static_cast<quint8>(byte) == expected)
            return true;
    }
    return false;
}
}

#endif // MEMS19PROTOCOL_H
