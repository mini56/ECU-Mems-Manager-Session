#pragma once
#include "mems16na_session_evidence.h"
#include <sstream>
#include <utility>
namespace Mems16Na {
// Two one-byte requests, two responses of at most 255 packet bytes plus
// ECU echo and optional adapter echo. ecucommunicationtraceio.h may log
// each byte on its own timestamped CRLF line. Bound the text by that
// worst-case actual recorder representation, not by an arbitrary 8 KiB.
static constexpr std::size_t maxLiveTraceBytes=
    (2u+2u*(255u+2u))*(sizeof("2000-01-01 00:00:00.000 | RX | FF\r\n")-1u);
// Consume exactly the TX/RX records bounded by one successful existing mems_read.
// A partial/malformed journal never becomes a valid sample.
inline bool consumeLivePair(SessionEvidence &s,const std::string &trace,std::int64_t receivedAt=0) {
    s.discardPair();
    if(trace.empty() || trace.size()>maxLiveTraceBytes || trace.back()!='\n') return false;
    SessionEvidence next=s;
    std::istringstream in(trace);
    std::string line;
    unsigned phase=0;
    while(std::getline(in,line)) {
        if(!line.empty() && line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        const auto first=line.find(" | ");
        if(first==std::string::npos)return false;
        const auto second=line.find(" | ",first+3);
        if(second==std::string::npos)return false;
        const auto direction=line.substr(first+3,second-first-3);
        if(direction=="INFO")continue;
        std::istringstream words(line.substr(second+3));
        std::string token;std::vector<std::uint8_t> bytes;
        while(words>>token) {
            if(token.size()!=2 || token.find_first_not_of("0123456789ABCDEFabcdef")!=std::string::npos)return false;
            bytes.push_back(static_cast<std::uint8_t>(std::stoul(token,nullptr,16)));
        }
        if(bytes.empty())return false;
        if(direction=="TX") {
            if(bytes.size()!=1 || phase>=2 || bytes[0]!=(phase==0?0x80:0x7D))return false;
            ++phase; next.tx(bytes);
        } else if(direction=="RX" && phase>0)next.rx(bytes);
        else return false;
    }
    if(!phase)return false;
    next.finish();
    const auto &a=next.extended80(),&b=next.extended7d();
    return s.observeRawPair(a.data(),a.size(),b.data(),b.size(),receivedAt);
}
}

namespace Mems16Na {
// Separate observer for non-NA frames. Uses the actual announced length, including
// optional K-line adapter echo; never reads a padded DLL tail as ECU data.
// Historical receipt reader: validate each frame independently. A failed
// transaction never authorizes a live sample or another command.
inline bool consumeExtendedReceipt(SessionEvidence &s,const std::string &trace,bool localEcho,
                                   std::int64_t receivedAt=0) {
    s.discardPair();
    // A complete ordinary frame may be observed even when D1 is unavailable.
    // Its raw bytes do not establish a firmware profile or a physical conversion.
    if(trace.empty()||trace.size()>maxLiveTraceBytes||trace.back()!='\n')return false;
    std::istringstream in(trace);std::string line;
    std::vector<std::uint8_t> rx[2];bool overflow[2]={false,false};unsigned phase=0;
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty())continue;
        auto a=line.find(" | ");if(a==std::string::npos)return false;
        auto b=line.find(" | ",a+3);if(b==std::string::npos)return false;
        const auto direction=line.substr(a+3,b-a-3);if(direction=="INFO")continue;
        std::istringstream words(line.substr(b+3));std::string token;std::vector<std::uint8_t> bytes;
        while(words>>token){if(token.size()!=2||token.find_first_not_of("0123456789ABCDEFabcdef")!=std::string::npos)return false;bytes.push_back(static_cast<std::uint8_t>(std::stoul(token,nullptr,16)));}
        if(bytes.empty())return false;
        if(direction=="TX"){if(phase>=2||bytes.size()!=1||bytes[0]!=(phase==0?0x80:0x7D))return false;++phase;}
        else if(direction=="RX"&&phase>0){
            auto &received=rx[phase-1];
            const std::size_t limit=255u+(localEcho?2u:1u);
            if(overflow[phase-1])continue;
            if(received.size()>limit||bytes.size()>limit-received.size()){
                overflow[phase-1]=true;received.clear();continue;
            }
            received.insert(received.end(),bytes.begin(),bytes.end());
        }
        else return false;
    }
    if(!phase)return false;
    const unsigned prefix=localEcho?2:1;
    for(unsigned i=0;i<2;++i){
        const unsigned cmd=i?0x7D:0x80;
        if(rx[i].size()<=prefix||rx[i][0]!=cmd||(localEcho&&rx[i][1]!=cmd)||rx[i][prefix]!=rx[i].size()-prefix){
            rx[i].clear();continue;
        }
        rx[i].erase(rx[i].begin(),rx[i].begin()+prefix);
    }
    s.observeRawPair(rx[0].data(),rx[0].size(),rx[1].data(),rx[1].size(),receivedAt);
    return s.hasReceivedFrame();
}
inline bool consumeExtendedPair(SessionEvidence &s,const std::string &trace,bool localEcho,
                                unsigned rpm,unsigned dtc2,unsigned dtc3,unsigned dtc4,unsigned dtc5,
                                std::int64_t receivedAt=0) {
    SessionEvidence receipt=s;
    s.discardPair();
    if(!consumeExtendedReceipt(receipt,trace,localEcho,receivedAt)||!receipt.rawPairValid())return false;
    const std::vector<std::uint8_t> rx[]={receipt.extended80(),receipt.extended7d()};
    // Compare the fields actually present with the complete legacy sample.
    // Missing octets do not establish mismatches or synthetic measurements.
    if((rx[0].size()>1&&rx[0][1]!=(rpm>>8))||
       (rx[0].size()>2&&rx[0][2]!=(rpm&255u))||
       (rx[1].size()>5&&rx[1][5]!=dtc2))return false;
    const std::pair<unsigned,unsigned> checks[]={{14,dtc3},{17,dtc4},{22,dtc5}};
    for(const auto &v:checks)
        if(v.first<rx[1].size()&&rx[1][v.first]!=v.second)return false;
    return s.observeRawPair(rx[0].data(),rx[0].size(),rx[1].data(),rx[1].size(),receivedAt);
}
}
