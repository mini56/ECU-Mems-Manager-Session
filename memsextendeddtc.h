#pragma once
// Profile-specific DTC interpretation, from research v1.15 chapters 138, 158–166.
// No serial I/O, Qt, or assumptions about a missing byte.
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "mems19_field_facts.h"
namespace MemsExtendedDtc {
enum class Status { Missing, NotUsed, Unverified, Decoded };
struct Result {
    Status status;
    unsigned raw, faults, states, indicators;
};
inline bool eq(const char *a,const char *b) {return a&&std::strcmp(a,b)==0;}
// These two ROMs have identical diagnostic tables and variable definitions.
inline bool equivalent009(const char *f){return eq(f,"KBHBG009")||eq(f,"KBHBV002");}
inline bool turbo(const char *f) {return eq(f,"TCF7X005")||eq(f,"TCF8X005")||eq(f,"TFF8X000")||eq(f,"TFFSX000");}
inline bool short13(const char *f) {return eq(f,"ABEMR002")||eq(f,"KBE6R003")||eq(f,"MGE7R002");}
// V1.43 ch14–16: transmitted analogue value, not a physical unit.
inline bool analogue13Available(const char *f,const std::uint8_t *b,std::size_t n) {
    return short13(f)&&b&&n>3&&n<=255&&b[0]==n&&b[3]<=159;
}
inline bool fan(const char *f) {return eq(f,"REGI1224")||eq(f,"KLH3G015")||eq(f,"KLH3G018")||eq(f,"KLHCG002")||eq(f,"REGI1360")||eq(f,"REGI1365")||eq(f,"REGI1374")||eq(f,"REGI1384")||eq(f,"KLH3G020");}
inline bool hdc(const char *f) {return eq(f,"REGI1297")||eq(f,"REGI1330")||eq(f,"REGI1341")||eq(f,"KLH4G020")||eq(f,"KLQ4G007");}
inline bool cruise(const char *f) {return eq(f,"TAHHG013")||eq(f,"TAHHG019")||eq(f,"TAHHV006");}
inline bool sync19(const char *f) {return equivalent009(f)||eq(f,"REGI1224")||eq(f,"REGI1360")||eq(f,"TAHHG019")||eq(f,"TFHSG014");}
inline bool constant19(const char *f) {return eq(f,"TBP7F015")||eq(f,"SELFG007");}
inline bool da19(const char *f) {return eq(f,"KLH3G015")||eq(f,"TAH7G018")||eq(f,"REGI1224")||eq(f,"TFHSG014");}
// DTC0 bit 04: ROM table and matching Rover symbol m_pbu_fault_log.
inline bool pressurePipeFaultKnown(const char *f) {return eq(f,"KBHBG009")||eq(f,"KBHBG010")||eq(f,"KBHBV002")||eq(f,"KFHBG009")||eq(f,"KLH3G015")||eq(f,"REGI1224")||eq(f,"REGI1360")||eq(f,"REGI1417")||eq(f,"TAH7G018")||eq(f,"TAHHG019")||eq(f,"TFHSG014");}
// Label only: distinguish absent interpretation from a documented unused bit.
inline int pressurePipeLabelKey(const char *f,bool documentedUnused) {
    return pressurePipeFaultKnown(f)?29253:documentedUnused?29255:29254;
}
inline bool dtc2Known(const char *f) {return equivalent009(f);}
inline unsigned extraFaultMask(const char *f) {
    unsigned mask=0;
    if(equivalent009(f)||eq(f,"REGI1224"))mask|=6;
    if(fan(f))mask|=0x18;
    if(hdc(f))mask|=0x20;
    if(cruise(f))mask|=0x40;
    return mask;
}
inline unsigned offset(int group) {
    switch(group){case 2:return 5;case 3:return 14;case 4:return 17;case 5:return 22;case 6:return 16;default:return 256;}
}
// The received octet, rather than its storage container, determines the
// established bit interpretation. Zero length means a received complete
// legacy octet without separate capture, not a missing value.
inline Result decodeByte(const char *f,int group,unsigned r,std::size_t n=0) {
    if(offset(group)==256||r>255)return {Status::Missing,0,0,0,0};
    // Zero in a received DTC group has no asserted bit, irrespective of D1.
    // Known constant/reserved groups are handled below before this conclusion.
    if(Mems19FieldFacts::constantFF(f,0x7d,offset(group)))
        return {r==255?Status::NotUsed:Status::Unverified,r,0,0,r==255?0u:r};
    if(group==4&&equivalent009(f))return {r==0?Status::NotUsed:Status::Unverified,r,0,0,r};
    if((group>=3&&group<=5&&eq(f,"TBP7F015"))||(group==3&&eq(f,"SELFG007"))||(group==5&&turbo(f))||
       (group==6&&equivalent009(f)))
        return {r==255?Status::NotUsed:Status::Unverified,r,0,0,r==255?0u:r};
    if(group>=3&&group<=5&&short13(f))return {Status::Unverified,r,0,0,r};
    if(group>=2&&group<=5&&r==0)return {Status::Decoded,0,0,0,0};
    if(!f||!*f)return {Status::Unverified,r,0,0,r};
    unsigned faults=0,states=0,technical=0,possible=0;
    bool complete=false;
    if(group==2&&dtc2Known(f)){faults=0xB4;possible=0xF4;}
    // SESSION 224 documents the 7D/05 masks, not a dependency on later bytes.
    // The complete legacy fallback already contains the same received octet.
    if(group==2&&short13(f)&&(n==0||n>offset(group))){faults=3;possible=3;}
    if(group==3&&sync19(f)){faults=1;states=4;possible=5;complete=true;}
    if(group==3&&turbo(f)){technical=3;possible=3;}
    if(group==4&&turbo(f)){faults=3;possible=3;complete=true;}
    if(group==4&&da19(f)){technical=0x40;possible=0x40;}
    if(group==5&&equivalent009(f)){faults=6;possible=6;complete=true;}
    if(group==5&&fan(f)){faults=0x18;possible=0x1E; if(eq(f,"REGI1224")){faults|=6;complete=true;}}
    if(group==5&&hdc(f)){faults=0x20;possible=0x26;}
    if(group==5&&cruise(f)){faults=0x40;possible=0x46;}
    if(!possible || (r==255 && possible!=255))return {Status::Unverified,r,0,0,r};
    const unsigned unknown=r&~(faults|states);
    return {complete&&!(r&~possible)?Status::Decoded:Status::Unverified,r,r&faults,r&states,unknown|(r&technical)};
}
inline Result decode(const char *f,int group,const std::uint8_t *b,std::size_t n) {
    const unsigned pos=offset(group);
    if(!b||!n||b[0]!=n||pos>=n)return {Status::Missing,0,0,0,0};
    return decodeByte(f,group,b[pos],n);
}
// The caller supplies an actual complete legacy sample, not a padded tail.
inline Result diagnosticDtc2(const char *f,const std::uint8_t *b,std::size_t n,unsigned legacy) {
    const auto r=decode(f,2,b,n);
    return r.status==Status::Missing ? decodeByte(f,2,legacy):r;
}
}
