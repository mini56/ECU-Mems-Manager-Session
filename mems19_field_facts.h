#pragma once
// Documentary constant fields, not an ECU eligibility list. Unknown variants
// retain their received values; a constant is never inferred from FF alone.
// Source: ROM diagnostic rows 30 00 FF 00 (research/mems-firmwares-20261126).
#include <cstdint>
#include <cstring>
namespace Mems19FieldFacts {
struct ConstantFields { const char *name; std::uint32_t ff80,ff7d; };
constexpr std::uint32_t bit(unsigned n){return std::uint32_t(1)<<n;}
// ROM descriptor 30 00 00 00 at 80/1A; metadata only, never an eligibility gate.
inline bool constantZero(const char *firmware,unsigned command,unsigned offset){
    if(!firmware||command!=0x80||offset!=0x1a)return false;
    static const char *const verified[]={"KLH4V010","KBHBG009","KBHBV001","KBHBV002",
        "KLH3G015","TAH7G018","TFHSV006","TBP7F015","SELFG007","REGI1224","KFHBG009"};
    for(const auto *name:verified)if(std::strcmp(name,firmware)==0)return true;
    return false;
}
// Verified port initialization and paired bit changes in the disassembly.
// This qualifies the *meaning* of the displayed state, not access to a byte.
inline bool pnAcPolarityKnown(const char *firmware){
    return firmware&&(std::strcmp(firmware,"KLH4V010")==0||
        std::strcmp(firmware,"KBHBG009")==0||std::strcmp(firmware,"KBHBV002")==0);
}
// Documentary meaning of 7D/20, not a condition for retaining the byte.
// These ROMs have a 0x21-byte response and descriptor 50 08 1B 00.
// TBP7F015 has a 0x20-byte response, without that descriptor.
inline bool fanRequestDocumented(const char *firmware){
    if(!firmware)return false;
    static const char *const verified[]={"KLH4V010","KBHBG009","KBHBV001","KBHBV002",
        "KLH3G015","TAH7G018","TFHSV006","SELFG007","REGI1224","KFHBG009",
        "FTST0152","KFACG001","KIH6G010","KJH6G008","KLQ4G007","KRHBG015",
        "KTHBG010","KUHHG000","REGI0872","REGI1417","TAHHG019","TBH7G016"};
    for(const auto *name:verified)if(std::strcmp(name,firmware)==0)return true;
    return false;
}
inline bool constantFF(const char *firmware,unsigned command,unsigned offset){
    if(!firmware||offset>=32)return false;
    constexpr std::uint32_t common7d=bit(3)|bit(7)|bit(8)|bit(16);
    static const ConstantFields verified[]={
        {"KBHBG009",bit(4)|bit(6),common7d},
        {"KLH4V010",bit(4)|bit(6),common7d},
        {"KLH3G015",bit(6),common7d},
        {"TAH7G018",bit(4),common7d},
        {"TFHSV006",bit(4),common7d},
        {"TBP7F015",bit(4),common7d|bit(14)|bit(17)|bit(22)},
        {"SELFG007",bit(4),common7d|bit(14)}
    };
    for(const auto &v:verified)if(std::strcmp(v.name,firmware)==0)
        return ((command==0x80?v.ff80:command==0x7d?v.ff7d:0u)&bit(offset))!=0;
    return false;
}
}
