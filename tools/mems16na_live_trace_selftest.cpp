#include "mems16na_live_trace.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace Mems16Na;
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<": "<<#x<<'\n';return 1;}}while(0)
int main(int argc,char **argv) {
    CHECK(argc==2);
    std::ifstream f(argv[1]);CHECK(f.good());
    SessionEvidence s;
    s.tx({0xD0});s.rx({0xD0,0x98,0,2,2});s.finish();
    s.tx({0xD1});s.rx({0xD1,'A','A','N','M','P','0','0','2',0x98,0,2,2});s.finish();
    CHECK(s.identifiedProfile());
    std::string line,trace;unsigned n=0;
    bool afterD1=false;
    auto checkPair=[&](){
        if(trace.empty())return true;
        if(!consumeLivePair(s,trace))return false;
        ++n;
        auto m=s.measurements();
        return m.idleHot.calculated==32 && m.throttleReference[1].calculated==31.75 &&
               s.dtc(Group::Dtc0).noFault() && s.dtc(Group::Dtc1).noFault();
    };
    while(std::getline(f,line)){
        if(line=="TX D1"){afterD1=true;continue;}
        if(!afterD1)continue;
        if(line=="TX 80"){CHECK(checkPair());trace.clear();}
        if(line=="TX 80" || !trace.empty()){
            if(line.size()<4)return 1;
            trace+="2026-11-24 00:00:00.000 | "+line.substr(0,2)+" | "+line.substr(3)+"\r\n";
        }
    }
    CHECK(checkPair());CHECK(n==30);
    CHECK(!consumeLivePair(s,trace.substr(0,trace.size()-1)));CHECK(!s.ready()&&s.identifiedProfile());
    CHECK(!consumeLivePair(s,trace+"2026-11-24 00:00:00.000 | TX | 91\n"));CHECK(!s.ready());
    CHECK(!consumeLivePair(s,"2026-11-24 00:00:00.000 | TX | 80\n"));CHECK(!s.ready());
    CHECK(consumeLivePair(s,trace,123456));CHECK(s.ready());
    CHECK(s.rawPairReceivedAt()==123456);
    CHECK(s.extended80().size()==28&&s.extended7d().size()==32);
    s.reset();CHECK(consumeLivePair(s,trace));CHECK(s.ready()&&!s.qualifiedPair());
    CHECK(s.extended80().size()==28&&s.extended7d().size()==32);
    // Short coherent packets are valid without absent fields being invented.
    const std::string shortTrace=
        "t | TX | 80\n"
        "t | RX | 80 03 00 00\n"
        "t | TX | 7D\n"
        "t | RX | 7D 06 00 00 00 00 00\n";
    CHECK(consumeExtendedPair(s,shortTrace,false,0,0,0,0,0));
    CHECK(s.ready()&&s.partialPair()&&s.extended80().size()==3&&s.extended7d().size()==6);
    const std::string partialTrace=
        "t | TX | 80\n"
        "t | RX | 80 0F 00 00 00 00 00 00 00 00 00 00 00 00 00 00\n"
        "t | TX | 7D\n"
        "t | RX | 7D 0E 00 00 00 00 00 00 00 00 00 00 00 00 00\n";
    CHECK(consumeExtendedPair(s,partialTrace,false,0,0,0,0,0,123457));
    CHECK(s.partialPair()&&s.rawPairReceivedAt()==123457);
    SessionEvidence known;
    known.tx({0xD0});known.rx({0xD0,0x98,0,2,2});known.finish();
    known.tx({0xD1});known.rx({0xD1,'A','A','N','M','P','0','0','2',0x98,0,2,2});known.finish();
    CHECK(known.identifiedProfile());
    CHECK(consumeExtendedPair(known,partialTrace,false,0,0,0,0,0));
    CHECK(known.partialPair()&&known.ready()&&!known.qualifiedPair());
    // A failed legacy transaction still has an independent historical receipt.
    const std::string firstOnly="t | TX | 80\nt | RX | 80 03 00 01\n";
    CHECK(consumeExtendedReceipt(s,firstOnly,false,123459));
    CHECK(s.frame80().size==3&&!s.frame7d().bytes&&!s.ready()&&s.rawPairReceivedAt()==123459);
    CHECK(!consumeExtendedPair(s,firstOnly,false,1,0,0,0,0)&&!s.ready());
    CHECK(!consumeLivePair(s,firstOnly,123459)&&s.frame80().size==3&&!s.ready());
    const std::string secondBroken=firstOnly+"t | TX | 7D\nt | RX | 7D 06 01\n";
    CHECK(consumeExtendedReceipt(s,secondBroken,false,123460));
    CHECK(s.frame80().size==3&&!s.frame7d().bytes&&!s.ready());
    CHECK(!consumeExtendedPair(s,secondBroken,false,1,0,0,0,0)&&!s.ready());
    const std::string firstEchoed="t | TX | 80\nt | RX | 80 80 03 00 01\n";
    CHECK(consumeExtendedReceipt(s,firstEchoed,true,123461)&&s.frame80().size==3&&!s.ready());
    std::string tooLong=firstOnly+"t | TX | 7D\nt | RX | 7D FF";
    for(unsigned i=0;i<255;++i)tooLong+=" 00";
    tooLong+='\n';
    CHECK(consumeExtendedReceipt(s,tooLong,false,123462)&&s.frame80().size==3&&!s.frame7d().bytes&&!s.ready());
    CHECK(!consumeExtendedPair(s,tooLong,false,1,0,0,0,0)&&!s.ready());
    // A real mismatch or malformed announced length still invalidates the pair.
    CHECK(!consumeExtendedPair(s,shortTrace,false,1,0,0,0,0));
    CHECK(!s.partialPair()&&s.rawPairReceivedAt()==0);
    std::string badLength=shortTrace;
    badLength.replace(badLength.find("80 03"),5,"80 04");
    CHECK(!consumeExtendedPair(s,badLength,false,0,0,0,0,0));
    CHECK(!s.ready());
    // Maximum-length packets with one byte per timestamped recorder line.
    auto fragmented=[](bool echo){
        std::string out;
        const std::string prefix="2026-12-02 00:00:00.000 | ";
        for(const auto cmd:{"80","7D"}){
            out+=prefix+"TX | "+cmd+"\r\n";
            if(echo)out+=prefix+"RX | "+cmd+"\r\n";
            out+=prefix+"RX | "+cmd+"\r\n";
            out+=prefix+"RX | FF\r\n";
            for(unsigned i=1;i<255;++i)out+=prefix+"RX | 00\r\n";
        }
        return out;
    };
    const auto normal=fragmented(false),kline=fragmented(true);
    CHECK(normal.size()>8192&&kline.size()==maxLiveTraceBytes);
    CHECK(consumeLivePair(s,normal,123458)&&s.ready());
    CHECK(s.extended80().size()==255&&s.extended7d().size()==255);
    CHECK(consumeExtendedPair(s,normal,false,0,0,0,0,0));
    CHECK(consumeExtendedPair(s,kline,true,0,0,0,0,0));
    CHECK(s.extended80().size()==255&&s.extended7d().size()==255);
    CHECK(!consumeExtendedPair(s,kline,false,0,0,0,0,0)&&!s.ready());
    CHECK(!consumeExtendedPair(s,kline+"t | RX | 00\n",true,0,0,0,0,0)&&!s.ready());
    std::string overlong=normal;
    const auto nextTx=overlong.find("2026-12-02 00:00:00.000 | TX | 7D");
    CHECK(nextTx!=std::string::npos);
    overlong.insert(nextTx,"t | RX | 00\n");
    CHECK(!consumeExtendedPair(s,overlong,false,0,0,0,0,0)&&!s.ready());
    std::cout<<"MEMS16NA_LIVE_TRACE_OK: 30 bounded real pairs; invalid and stale samples rejected; unclassified samples retained\n";
}
