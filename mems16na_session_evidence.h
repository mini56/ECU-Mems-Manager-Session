#pragma once
// Passive observation of existing ROSCO communications; no ECU I/O.
// V0.43 ch.47: never select a profile from numeric ID alone.
#include "mems16na_decoder.h"
#include "memsextendeddtc.h"
#include <array>
#include <cstdint>
#include <vector>
#include <string>
#include <algorithm>
#include <utility>

namespace Mems16Na {
class SessionEvidence {
public:
    // The verified live transport is independent of D0/D1 identity and is
    // used only for passive ordinary-frame interpretation, never commands.
    void setOrdinary19Transport(bool value) { ordinaryTransportKnown_=true;ordinary19Transport_=value; }
    bool ordinaryTransportKnown() const { return ordinaryTransportKnown_; }
    bool ordinary19Transport() const { return ordinary19Transport_; }
    // Match the same proven 1.9 identities used for the ordinary-frame decoder.
    bool equivalentOrdinary19() const {
        return haveIdentity_&&identity_[1]==0&&
            ((firmware_=="KBHBG009"&&identity_[0]==0x90&&identity_[2]==9)||
             (firmware_=="KBHBV002"&&identity_[0]==0xc2&&identity_[2]==2));
    }
    bool fieldCompatible010() const {
        // Independent field-level proof, not whole-ROM equivalence.
        return haveIdentity_&&firmware_=="KBHBG010"&&identity_[0]==0x90&&identity_[1]==0&&identity_[2]==0x10;
    }
    bool coolantFaultMappingQualified() const {
        // Common DTC0/01 is decoded by the historical ordinary-frame reader.
        // A received byte or recorded baseline must not be hidden by a catalogue.
        return haveCoolantBaseline_||(frame80().bytes&&frame80().size>13)||
            (profile_&&(definition(profile_,Group::Dtc0).faultMask&0x01u))||equivalentOrdinary19()||fieldCompatible010();
    }
    // A qualified received coolant bit does not require the NA catalogue.
    void observeCoolantFault(bool stored, std::int64_t timeMs) {
        if(!coolantFaultMappingQualified())return;
        recordCoolantFault(stored,timeMs);
    }
    void observeOrdinaryCoolantFault(unsigned dllDtc0,std::int64_t timeMs) {
        // Observe the received bit for every ordinary frame, regardless of
        // catalogue identity or length. Qualification remains a separate decision.
        if(extended80_.size()<=13||extended80_[0]!=extended80_.size()||extended80_[13]!=dllDtc0)return;
        recordCoolantFault((extended80_[13]&1)!=0,timeMs);
    }
    // The full decoded sample is itself a receipt; a supplementary trace
    // must not be required to record the historical raw DTC0 bit.
    void observeCompleteCoolantFault(unsigned dllDtc0,std::int64_t timeMs) {
        if(dllDtc0>255)return;
        // A genuine complete legacy receipt may have only a short optional
        // trace. Missing trace bytes do not invalidate its independent DTC.
        // A present contradictory byte remains an integrity failure.
        if(extended80_.size()>13){
            observeOrdinaryCoolantFault(dllDtc0,timeMs);
            return;
        }
        if(!extended80_.empty()&&extended80_[0]!=extended80_.size())return;
        recordCoolantFault((dllDtc0&1)!=0,timeMs);
    }
    bool coolantFaultObserved() const { return haveCoolantBaseline_; }
    bool coolantFaultAtFirstSample() const { return firstCoolantFault_; }
    std::int64_t coolantFaultSeenAt() const { return coolantFaultSeenAt_; }
    // Clear only the locally recorded appearance, retaining the current bit,
    // first-read evidence, raw frames, firmware and numerical identity.
    bool clearRecordedCoolantAnomaly() {
        const bool hadHistory=coolantFaultSeenAt_!=0;
        coolantFaultSeenAt_=0;
        return hadHistory;
    }

    void reset() {
        ordinaryTransportKnown_=ordinary19Transport_=false;
        clearCoolantHistory();
        lastVerifiedFirmware_.clear();
        identity_.fill(0); haveIdentity_=false; profile_=nullptr; firmware_.clear(); extended7d_.clear(); extended80_.clear();
        have80_=false; havePair_=false; extended7d_.clear(); extended80_.clear(); rawPairReceivedAt_=0; command_=-1; reply_.clear(); overflow_=false; d1RepeatOffset_=0;
    }
    // Only feed records from the current connection, with the original TX/RX direction.
    // A new TX closes the previous transaction. No serial command is generated.
    void tx(const std::vector<std::uint8_t>& bytes) {
        finish();
        command_=bytes.size()==1 ? int(bytes[0]) : -1;
        reply_.clear(); overflow_=false; d1RepeatOffset_=0;
        if(command_!=0x7D) have80_=false;
        if(command_==0xD0 || command_==0xD1) {
            // An optional D1 query is not a new ECU session. Neither an
            // anonymous first reading nor a failed D1 may erase its history.
            if(command_==0xD0){clearCoolantHistory();lastVerifiedFirmware_.clear();}
            havePair_=false; firmware_.clear(); extended7d_.clear(); extended80_.clear(); rawPairReceivedAt_=0;
        }
        if(command_==0xD0) { haveIdentity_=false; profile_=nullptr; }
        if(command_==0xD1) profile_=nullptr;
    }
    void rx(const std::vector<std::uint8_t>& bytes) {
        if(command_<0 || overflow_) return;
        // D1 is a sequence of identical 12-byte records after its echo.
        // Validate repeated bytes incrementally: storage stays bounded at
        // 13 bytes regardless of how many complete identical records arrive.
        if(command_==0xD1){
            for(const auto byte:bytes){
                if(reply_.size()<13u){reply_.push_back(byte);continue;}
                if(byte!=reply_[1u+d1RepeatOffset_]){
                    overflow_=true;reply_.clear();return;
                }
                d1RepeatOffset_=(d1RepeatOffset_+1u)%12u;
            }
            return;
        }
        // Ordinary replies carry an unsigned one-byte length plus the echo.
        // Do not discard a valid long reply merely because it exceeds the
        // identification response buffer size.
        const std::size_t limit=(command_==0x80||command_==0x7D)?256u:64u;
        if(bytes.size()>limit || reply_.size()>limit-bytes.size()) {
            overflow_=true; reply_.clear(); return;
        }
        reply_.insert(reply_.end(),bytes.begin(),bytes.end());
    }
    // At a known completed transaction boundary only (next TX or completed replay).
    void finish() {
        if(command_<0) return;
        const int c=command_; command_=-1;
        const bool echo=!overflow_ && !reply_.empty() && reply_[0]==c;
        if(c==0xD0) {
            haveIdentity_=echo && reply_.size()==5;
            profile_=nullptr;
            if(haveIdentity_) std::copy(reply_.begin()+1,reply_.end(),identity_.begin());
        } else if(c==0xD1) {
            profile_=nullptr;
            // SESSION 206 demonstrates identical repeated D1 records.
            // A complete first record and zero remainder are required.
            // All repetitions have already been compared in rx().
            if(echo && haveIdentity_ && reply_.size()==13u && d1RepeatOffset_==0u &&
               std::equal(identity_.begin(),identity_.end(),reply_.begin()+9)){
                const std::string name(reply_.begin()+1,reply_.begin()+9);
                // Only an exact documented identity selects specialised interpretation.
                const std::uint32_t id=(std::uint32_t(identity_[0])<<16)|
                    (std::uint32_t(identity_[1])<<8)|identity_[2];
                // Clear only when a different identity is actually established.
                if(!lastVerifiedFirmware_.empty()&&name!=lastVerifiedFirmware_)clearCoolantHistory();
                lastVerifiedFirmware_=name;
                firmware_=name;
                profile_=selectReadingProfile(true,name.c_str(),true,id).documented;
            }
        } else if(c==0x80) {
            have80_=echo && reply_.size()>=2 && reply_.size()<=256 && reply_[1]==reply_.size()-1;
            havePair_=false;
            extended80_.clear();extended7d_.clear();rawPairReceivedAt_=0;
            if(have80_)extended80_.assign(reply_.begin()+1,reply_.end());
        } else if(c==0x7D) {
            const bool ok=echo && reply_.size()>=2 && reply_.size()<=256 && reply_[1]==reply_.size()-1;
            havePair_=false;
            extended7d_.clear();
            if(ok)extended7d_.assign(reply_.begin()+1,reply_.end());
            havePair_=have80_&&ok; // Only the matching pair is a complete sample.
            if(!have80_)extended80_.clear();
            if(!havePair_)rawPairReceivedAt_=0;
            have80_=false;
        } else {
            have80_=false; havePair_=false;
            extended80_.clear();extended7d_.clear();rawPairReceivedAt_=0;
        }
        reply_.clear(); overflow_=false; d1RepeatOffset_=0;
    }
    // Identification and measurement publication are separate transactions.
    // Stage D1 so an unanswered or unchanged optional query does not erase
    // the already received sample. A genuine change of attribution still
    // requires a fresh acquisition before exposing a new interpretation.
    // Return true when the published sample must be invalidated.
    bool applyIdentificationReply(std::uint8_t command,const std::vector<std::uint8_t> &response) {
        if(command!=0xD0&&command!=0xD1)return false;
        // A silent optional D1 (including an echo without payload) supplies
        // no evidence against the already verified identity or sample.
        // A nonempty contradictory payload still follows the validation path.
        if(command==0xD1&&(response.empty()||(response.size()==1&&response.front()==0xD1)))
            return false;
        SessionEvidence next=*this;
        next.tx({command});
        next.rx(response);
        next.finish();
        if(command==0xD1&&next.haveIdentity_==haveIdentity_&&
           next.identity_==identity_&&next.firmware_==firmware_&&
           next.profile_==profile_)return false;
        *this=std::move(next);
        return true;
    }
    // Invalidate the last sample without losing the verified firmware identity.
    void discardPair() {
        // A cancelled optional identification read is not proof of a new ECU.
        have80_=false; havePair_=false; extended7d_.clear(); extended80_.clear(); rawPairReceivedAt_=0; command_=-1; reply_.clear(); overflow_=false; d1RepeatOffset_=0;
    }
    // Direct observation of the very same validated transport transaction,
    // independent of the optional communication journal.
    bool observeRawPair(const std::uint8_t* a, std::size_t na,
                        const std::uint8_t* b, std::size_t nb, std::int64_t receivedAt=0) {
        discardPair();
        const bool valid80=a&&na&&na<=255&&a[0]==na;
        const bool valid7d=b&&nb&&nb<=255&&b[0]==nb;
        if(valid80)extended80_.assign(a,a+na);
        if(valid7d)extended7d_.assign(b,b+nb);
        if(valid80||valid7d)rawPairReceivedAt_=receivedAt;
        havePair_=valid80&&valid7d;
        return havePair_; // Safety/complete-pair contract remains unchanged.
    }
    std::int64_t rawPairReceivedAt() const {return rawPairReceivedAt_;}
    // Transport validity is independent of the catalogue and exact profile size.
    bool rawPairValid() const {
        return !extended80_.empty() && extended80_.size()<=255 &&
               !extended7d_.empty() && extended7d_.size()<=255 &&
               extended80_[0]==extended80_.size() && extended7d_[0]==extended7d_.size();
    }
    bool hasReceivedFrame() const {return frame80().bytes||frame7d().bytes;}
    bool partialPair() const {
        return rawPairValid() &&
            (extended80_.size()<28u || extended7d_.size()<32u);
    }
    // Reject a fallback structure only when the actual receipt proves it
    // cannot be a complete sample. No optional raw capture is required
    // for an independently successful historical DLL read.
    bool incompleteReceipt() const {return hasReceivedFrame()&&(!rawPairValid()||partialPair());}
    const std::array<std::uint8_t,4>& identity() const { return identity_; }
    bool hasIdentity() const { return haveIdentity_; }
    // All consumers must see the same applicable interpretation. A
    // catalogue match cannot override a negotiated MEMS 1.9 transport.
    const Profile* identifiedProfile() const { return ordinary19Transport_?nullptr:profile_; }
    ReadingProfile readingProfile() const { return {identifiedProfile()}; }
    const std::string& firmwareName() const {return firmware_;}
    void setExtended7d(const std::vector<std::uint8_t>& b) {extended7d_=b;}
    void setExtended80(const std::vector<std::uint8_t>& b) {extended80_=b;}
    const std::vector<std::uint8_t>& extended80() const {return extended80_;}
    const std::vector<std::uint8_t>& extended7d() const {return extended7d_;}
    MemsExtendedDtc::Result extendedDtc(int group,int received=-1) const {
        const auto d=MemsExtendedDtc::decode(firmware_.c_str(),group,extended7d_.data(),extended7d_.size());
        if(d.status!=MemsExtendedDtc::Status::Missing||incompleteReceipt()||received<0||received>255)return d;
        return MemsExtendedDtc::decodeByte(firmware_.c_str(),group,unsigned(received));
    }
    // A coherent received pair is ready regardless of firmware identity or variant.
    bool ready() const { return havePair_ && rawPairValid(); }
    // A documented complete set of fields may have additional trailing bytes.
    // Short valid pairs remain ready, with individual field availability.
    bool qualifiedPair() const {
        return ready() && identifiedProfile() && frame80().size>=28 && frame7d().size>=32;
    }
    // Access to actually received frames is independent of identity and
    // of the availability of the specialised decoder.
    Frame frame80() const { return receivedFrame(extended80_); }
    Frame frame7d() const { return receivedFrame(extended7d_); }
    Measurements measurements() const { return decode(readingProfile().documented,frame80(),frame7d()); }
    // The enriched journal and IA must use the same extended decoder as the
    // ordinary diagnostic screen, not silently discard its positive bits.
    DtcResult dtc(Group g) const {
        const auto group=static_cast<unsigned>(g);
        const auto *p=readingProfile().documented;
        if(p||group<2||group>6){
            const auto d=decodeDtc(p,g,frame80(),frame7d());
            return d.availability==Availability::Missing?d:receivedDtcByte(g,d.raw);
        }
        return fromExtendedDtc(extendedDtc(int(group)));
    }
    DtcResult receivedDtcByte(Group g,std::uint8_t raw) const {
        const auto group=static_cast<unsigned>(g);
        const auto *p=readingProfile().documented;
        if(p||group<2||group>6){
            auto d=decodeDtcByte(p,g,raw);
            // The ordinary diagnostic screen already has ROM-backed
            // evidence for DTC0/04. Reuse it for each actual received
            // byte; do not require a complete pair or an NA profile.
            if(!p&&g==Group::Dtc0&&MemsExtendedDtc::pressurePipeFaultKnown(firmware_.c_str())){
                d.faultBits=static_cast<std::uint8_t>(d.faultBits|(raw&0x04u));
                d.unknownBits=static_cast<std::uint8_t>(d.unknownBits&~0x04u);
                if(!d.unknownBits)d.availability=Availability::Available;
            }
            return d;
        }
        return fromExtendedDtc(MemsExtendedDtc::decodeByte(firmware_.c_str(),int(group),raw));
    }
private:
    static DtcResult fromExtendedDtc(const MemsExtendedDtc::Result &d) {
        using Status=MemsExtendedDtc::Status;
        const auto a=d.status==Status::Missing?Availability::Missing:
            d.status==Status::NotUsed?Availability::NotUsed:
            d.status==Status::Decoded?Availability::Available:Availability::Unverified;
        return {a,static_cast<std::uint8_t>(d.raw),static_cast<std::uint8_t>(d.faults),
            static_cast<std::uint8_t>(d.states),static_cast<std::uint8_t>(d.indicators)};
    }
    static Frame receivedFrame(const std::vector<std::uint8_t> &bytes) {
        return !bytes.empty() && bytes.size()<=255 && bytes[0]==bytes.size()
            ? Frame{bytes.data(),bytes.size()} : Frame{nullptr,0};
    }
    bool haveCoolantBaseline_=false, firstCoolantFault_=false, lastCoolantFault_=false;
    std::int64_t coolantFaultSeenAt_=0;
    std::int64_t rawPairReceivedAt_=0;
    void recordCoolantFault(bool stored,std::int64_t timeMs) {
        if(!haveCoolantBaseline_) firstCoolantFault_=stored;
        else if(stored&&!lastCoolantFault_&&!coolantFaultSeenAt_)coolantFaultSeenAt_=timeMs;
        haveCoolantBaseline_=true;
        lastCoolantFault_=stored;
    }
    void clearCoolantHistory() {
        haveCoolantBaseline_=firstCoolantFault_=lastCoolantFault_=false;
        coolantFaultSeenAt_=0;
    }
    std::array<std::uint8_t,4> identity_{};
    bool haveIdentity_=false;
    bool ordinaryTransportKnown_=false,ordinary19Transport_=false;
    const Profile* profile_=nullptr;
    std::string firmware_,lastVerifiedFirmware_;
    std::vector<std::uint8_t> extended7d_,extended80_;
    bool have80_=false,havePair_=false;
    int command_=-1;
    std::vector<std::uint8_t> reply_;
    bool overflow_=false;
    std::size_t d1RepeatOffset_=0;
};
}
