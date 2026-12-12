#ifndef LUCAS5ASPROTOCOL_H
#define LUCAS5ASPROTOCOL_H

// Lucas 5AS normal diagnostics, output tests and confirmed PLIP learning.
// Source: James Portman, rover-mems-documentation,
// Immobiliser/5AS/diagnostics and configuring.md (SHA 79290af8887cdc1f069d4d86e6f613ccc9e4a978).
// Pure protocol constants: no serial I/O, EEPROM or immobiliser writing.
// Learning is never started automatically: the UI requires confirmation.
#include <QByteArray>
#include <QString>
#include <QVariantMap>
#include <QVector>
#include <QtGlobal>
#include <functional>

namespace Lucas5AsProtocol {

// GUI receives probe/read results and explicit closure acknowledgements
// asynchronously. A cancelled probe must not unlock a new connection
// while the explicitly queued close is still pending.
inline bool acceptConnectionEvent(bool cancelling,bool explicitClosure)
{
    return cancelling==explicitClosure;
}

constexpr quint8 kNormalWakeAddress = 0x1Cu;
constexpr int kSlowBitCount = 10;
constexpr int kSlowBitDurationMs = 200;
constexpr int kNormalBaud = 9600;
constexpr quint8 kReadStatusCommand = 0x83u;
constexpr quint8 kEndSessionCommand = 0xF6u;
// RoverMEMS documented normal-mode remote learning procedure.
constexpr quint8 kStartFobLearning = 0x5Fu;
constexpr quint8 kStopFobLearning = 0x6Fu;

// Pure, testable PLIP-learning state machine. A failed serial write/timeout
// may still have delivered a byte to the 5AS: NEVER assume learning is off.
// "StartSent" means only that the host serial transmission completed; it
// is not a confirmation from the immobiliser.
class FobLearningCycle
{
public:
    enum class Phase { Idle, StartSent, Uncertain };
    Phase phase() const {return m_phase;}
    bool possiblyActive() const {return m_phase!=Phase::Idle;}

    bool begin(const std::function<bool(quint8)> &transmit)
    {
        if(possiblyActive())return false;
        m_phase=Phase::Uncertain; // Set before I/O: failure is ambiguous.
        if(!transmit(kStartFobLearning))return false;
        m_phase=Phase::StartSent;
        return true;
    }
    bool finish(const std::function<bool(quint8)> &transmit)
    {
        if(!possiblyActive())return false;
        if(!transmit(kStopFobLearning)){
            m_phase=Phase::Uncertain; // Keep STOP available for retry.
            return false;
        }
        m_phase=Phase::Idle;
        return true;
    }
    void forgetAfterPortClosed() {m_phase=Phase::Idle;}

private:
    Phase m_phase=Phase::Idle;
};

// Normal-mode output tests: the original three are documented by
// RoverMEMS. Lot 14 identifies three further 5AS motor-output tests
// in both Revill executables (5AS-specific branches, not 10AS).
// The same diagnostic command pairs apply on bench and on equipped vehicles.
// A forced output does not establish a safe motor energisation duration.
enum class KnownOutput : quint8 {
    DoorUnlock=1, DoorLock=3, Superlock=7,
    Horn=8, ImmobiliserLed=9, Hazards=13
};
inline bool isLockOutput(int output)
{
    return output==int(KnownOutput::DoorUnlock) ||
           output==int(KnownOutput::DoorLock) ||
           output==int(KnownOutput::Superlock);
}
inline bool outputTestCommands(int output,quint8 *start,quint8 *stop)
{
    if(!start || !stop || (!isLockOutput(output) && output!=8 && output!=9 && output!=13))
        return false;
    *start=static_cast<quint8>(0x30u|quint8(output));
    *stop=static_cast<quint8>(0x20u|quint8(output));
    return true;
}
// Lock outputs use distinct manual START/STOP commands. No software
// pulse duration is inferred from the manufacturer's command pair.
// Retain a possibly active output when transmission is uncertain.
class LockOutputCycle
{
public:
    int possiblyActiveOutput() const {return m_output;}
    bool begin(int output,const std::function<bool(quint8)> &send)
    {
        quint8 start=0,stop=0;
        if(m_output>=0 || !send || !isLockOutput(output) ||
           !outputTestCommands(output,&start,&stop))return false;
        m_output=output;
        return send(start);
    }
    bool finish(const std::function<bool(quint8)> &send)
    {
        quint8 start=0,stop=0;
        if(m_output<0 || !send || !outputTestCommands(m_output,&start,&stop))
            return false;
        if(!send(stop))return false;
        m_output=-1;
        return true;
    }
    void forgetAfterPortClosed(){m_output=-1;}
private:
    int m_output=-1;
};

// The unsigned length octet represents up to 255 bytes. This is a
// framing capacity, not a claim that every length occurs on hardware.
constexpr int kMaxPacketBytes = 255;
constexpr int kMaxDocumentedPacketBytes = 127; // Historical documentation extent only.

// Ten ISO-style asynchronous bits, start=0, LSB-first data, stop=1.
// The actual USB KKL BREAK timing and 5AS handshake remain subject to
// hardware testing; these helpers do not claim a successful connection.
inline bool slowBitHigh(int index)
{
    if(index == 0) return false;
    if(index == kSlowBitCount - 1) return true;
    if(index < 1 || index > 8) return false;
    return ((kNormalWakeAddress >> (index - 1)) & 1u) != 0u;
}
inline QByteArray normalWakeReply()
{
    return QByteArray::fromHex("558376");
}
inline bool hasNormalWakeReply(const QByteArray &data)
{
    return data.indexOf(normalWakeReply()) >= 0;
}

// Source documents 0x55 0x83 0x76, but does NOT document the subsequent
// challenge/complement timing or mandatory confirmation for every 5AS.
// Do not infer transport success solely from this three-byte prefix.

struct SwitchField {
    bool available = false;
    bool bit7High = false;
};

struct StatusPacket {
    QByteArray raw;
    SwitchField bonnet;
    SwitchField ignition;
    SwitchField doors;
    SwitchField possibleBoot;  // Portman explicitly marks boot(?) uncertain.
    QVector<quint8> fobCountersRaw; // Momentary values, not lifetime counts.
    QByteArray serialLittleEndian;  // Only when bytes 20-22 are available.
    QString unitDescription;        // ASCII from 35 onward when available.
    QVariantMap revillInputLevels; // Additional descriptor-derived electrical levels; bench pending.
};

inline quint8 octet(const QByteArray &p, int offset)
{
    return static_cast<quint8>(static_cast<unsigned char>(p.at(offset)));
}
inline SwitchField switchAt(const QByteArray &p, int offset)
{
    SwitchField field;
    if(offset >= 0 && offset < p.size()){
        field.available = true;
        field.bit7High = (octet(p,offset)&0x80u) != 0u;
    }
    return field;
}

// Type 0A live-input descriptors in both supplied Revill executables.
// Lot 17: ReadParameters in both binaries reconstructs a buffer with
// the length byte at index 0 before extracting the descriptor's bit.
// Both 5AS descriptor position columns agree. These indices are therefore
// supported by the reference software, but physical polarity remains
// to be validated. Do not infer open/closed or mechanical latch states.
// Keep the original Portman fields separate; no new serial commands.
inline QVariantMap decodeRevillInputLevels(const QByteArray &packet)
{
    struct Input { const char *name; int offset; int bit; };
    static const Input inputs[]={
        {"ignitionSwitchInput",14,0},
        {"lockBarrelInput",14,1},
        {"driverDoorSwitchInput",14,3},
        {"passengerDoorSwitchInput",14,7},
        {"driverSillUpInput",15,1},
        {"driverSillDownInput",15,3},
        {"passengerSillUpInput",15,5},
        {"bonnetSwitchInput",15,0},
        {"bootSwitchInput",14,5},
        {"inertiaSwitchInput",14,6},
        {"volumetricSensorInput",15,7} // Lot 07: matching type 0A descriptors; bench pending.
    };
    QVariantMap fields;
    if(packet.size()<2 || packet.size()>kMaxPacketBytes ||
       octet(packet,0)!=packet.size())return fields;
    for(const auto &input:inputs)
        if(input.offset<packet.size())
            fields.insert(QString::fromLatin1(input.name),
                          (octet(packet,input.offset)&(1u<<input.bit))!=0);
    return fields;
}

// The first response byte is the length INCLUDING that length byte.
// No general checksum has been established for this packet in the source.
// Preserve the exact raw bytes; never invent a checksum or field meaning.
inline bool decodeStatus(const QByteArray &packet,StatusPacket *out)
{
    if(!out || packet.size() < 2 || packet.size() > kMaxPacketBytes)
        return false;
    if(octet(packet,0) != packet.size())
        return false;
    StatusPacket decoded;
    decoded.raw=packet;
    decoded.bonnet=switchAt(packet,1);
    decoded.ignition=switchAt(packet,6);
    decoded.doors=switchAt(packet,9);
    decoded.possibleBoot=switchAt(packet,11);
    decoded.revillInputLevels=decodeRevillInputLevels(packet);
    // Counters occupy independent octets. Do not lose earlier counters
    // when a coherent shorter packet lacks one of the later counters.
    for(int i=16;i<=19&&i<packet.size();++i)
        decoded.fobCountersRaw.append(octet(packet,i));
    if(packet.size() > 22)
        decoded.serialLittleEndian=packet.mid(20,3);
    if(packet.size() > 35){
        QByteArray description;
        // The only fully documented example contains 14 ASCII bytes at
        // offsets 35..48. Do not consume unknown trailing payload/check bytes.
        const int end = qMin(packet.size(),49);
        for(int i=35;i<end;++i){
            const quint8 v=octet(packet,i);
            if(v<0x20u || v>0x7Eu)break;
            description.append(char(v));
        }
        decoded.unitDescription=QString::fromLatin1(description);
    }
    *out=decoded;
    return true;
}

// Recover one complete length-framed reply after a limited, explicitly
// recognised KKL command echo (0x83) or a zero lead-in. Do NOT scan arbitrary
// payload bytes looking for a small fake "length": a truncated real packet
// may contain such bytes at indices 16..19 (PLIP counters).
inline bool extractStatus(const QByteArray &received,StatusPacket *out,
                          int *frameOffset=nullptr,bool transactionEnded=false)
{
    if(!out)return false;
    int offset=0;
    while(offset<received.size()&&octet(received,offset)==0)++offset;
    // A long reply beginning with 83 is ambiguous with the command echo.
    // Wait for the end of the transaction and require a unique candidate
    // consuming the remaining bytes. Keep the existing short-reply path.
    if(offset<received.size()&&octet(received,offset)==kReadStatusCommand){
        int next=offset+1;
        while(next<received.size()&&(octet(received,next)==0||octet(received,next)==kReadStatusCommand))++next;
        const bool longCandidate=received.size()-offset>=131||
            (next<received.size()&&octet(received,next)>=128);
        if(longCandidate){
            if(!transactionEnded)return false;
            int match=-1;
            for(int i=offset;i<received.size();++i){
                const int n=octet(received,i);
                if(n>=2&&received.size()-i==n){
                    if(match>=0)return false; // Two equally coherent boundaries.
                    match=i;
                }
                if(n!=0&&n!=kReadStatusCommand)break;
            }
            if(match<0)return false;
            StatusPacket candidate;
            if(!decodeStatus(received.mid(match),&candidate))return false;
            if(frameOffset)*frameOffset=match;
            *out=candidate;return true;
        }
    }
    while(offset<received.size() &&
          (octet(received,offset)==0x00u ||
           octet(received,offset)==kReadStatusCommand))
        ++offset;
    if(offset>=received.size())return false;
    const int n=octet(received,offset);
    if(n<2 || n>kMaxPacketBytes ||
       received.size()-offset<n)
        return false;
    StatusPacket candidate;
    if(!decodeStatus(received.mid(offset,n),&candidate))
        return false;
    if(frameOffset)*frameOffset=offset;
    *out=candidate;
    return true;
}

} // namespace Lucas5AsProtocol
#endif // LUCAS5ASPROTOCOL_H
