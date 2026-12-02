#include "mems16na_live_trace.h"
#include <cstdlib>
#include <cstdio>
using namespace MemsExtendedDtc;
static void require(bool b){if(!b){std::fprintf(stderr,"DTC regression\n");std::exit(1);}}
int main(){
    for(const char *f:{"KBHBG009","KBHBG010","KBHBV002","KFHBG009","KLH3G015","REGI1224","REGI1360","REGI1417","TAH7G018","TAHHG019","TFHSG014"})require(pressurePipeFaultKnown(f));
    for(const char *f:{"AANMP002","ABEMR002","TCF7X005","TBP7F015","SELFG007","UNKNOWN",""})require(!pressurePipeFaultKnown(f));
    require(!pressurePipeFaultKnown(nullptr));
    require(pressurePipeLabelKey("KBHBG009",false)==29253);
    require(pressurePipeLabelKey("AANMP002",true)==29255);
    require(pressurePipeLabelKey("UNKNOWN",false)==29254);
    require(pressurePipeLabelKey(nullptr,false)==29254);
    require(extraFaultMask("KBHBG009")==6);
    require(extraFaultMask("REGI1224")==0x1e);
    require(extraFaultMask("REGI1297")==0x20);
    require(extraFaultMask("TAHHG019")==0x40);
    require(extraFaultMask("AANMP002")==0);
    require(extraFaultMask("UNKNOWN")==0);
    std::uint8_t b[32]={32};
    for(unsigned r=0;r<256;++r){
        b[14]=static_cast<std::uint8_t>(r);
        const auto d=decode("KBHBG009",3,b,32);
        require(d.faults==(r==255?0:r&1));require(d.states==(r==255?0:r&4));
        if(r==4)require(d.status==Status::Decoded&&d.faults==0);
        b[17]=static_cast<std::uint8_t>(r);
        require(decode("TCF7X005",4,b,32).faults==(r==255?0:r&3));
        require(decode("UNKNOWN",4,b,32).faults==0);
        b[22]=static_cast<std::uint8_t>(r);
        require(decode("TCF7X005",5,b,32).status==(r==255?Status::NotUsed:Status::Unverified));
        require(decode("REGI1224",5,b,32).faults==(r==255?0:r&0x1e));
        require(decode("TAHHG019",5,b,32).faults==(r==255?0:r&0x40));
        require(decode("REGI1297",5,b,32).faults==(r==255?0:r&0x20));
        b[5]=static_cast<std::uint8_t>(r);require(decode("KBHBG009",2,b,32).faults==(r==255?0:r&0xB4));
    }
    // A received zero has no asserted bit; absence and FF stay distinct.
    for(const char *f:{"UNKNOWN","KLH4V010",""})for(int g=2;g<=5;++g){
        require(decodeByte(f,g,0).status==Status::Decoded);
        require(decodeByte(f,g,0).faults==0);
    }
    require(decodeByte(nullptr,2,0).status==Status::Decoded);
    require(decodeByte("UNKNOWN",2,0x80).status==Status::Unverified);
    require(decodeByte("KLH4V010",6,255).status==Status::NotUsed);
    require(decodeByte("UNKNOWN",6,255).status==Status::Unverified);
    require(Mems19FieldFacts::constantFF("KLH4V010",0x80,4));
    require(!Mems19FieldFacts::constantFF("KLH3G015",0x80,4));
    require(!Mems19FieldFacts::constantFF("TAH7G018",0x80,6));
    // Exhaustive raw-byte parity for the independently proven equivalent ROM.
    require(dtc2Known("KBHBV002")&&sync19("KBHBV002")&&extraFaultMask("KBHBV002")==6);
    for(int group=2;group<=6;++group){
        const unsigned pos=offset(group);
        for(unsigned raw=0;raw<256;++raw){
            b[pos]=static_cast<std::uint8_t>(raw);
            const auto x=decode("KBHBG009",group,b,32), y=decode("KBHBV002",group,b,32);
            require(x.status==y.status&&x.raw==y.raw&&x.faults==y.faults&&x.states==y.states&&x.indicators==y.indicators);
        }
    }
    std::uint8_t shortFrame[14]={14};
    for(unsigned r=0;r<256;++r){
        shortFrame[5]=static_cast<std::uint8_t>(r);
        for(const char *f:{"ABEMR002","KBE6R003","MGE7R002"}){
            const auto d=diagnosticDtc2(f,shortFrame,14,r);
            require(d.raw==r&&d.faults==(r==255?0:r&3)&&d.status==(r==0?Status::Decoded:Status::Unverified));
        }
        const auto unknown=diagnosticDtc2("UNKNOWN",shortFrame,14,r);
        require(unknown.raw==r&&unknown.faults==0&&unknown.indicators==r);
        const auto fallback=diagnosticDtc2("KBHBG009",nullptr,0,r);
        require(fallback.raw==r&&fallback.faults==(r==255?0:r&0xB4));
        const auto anonymous=diagnosticDtc2("UNKNOWN",nullptr,0,r);
        require(anonymous.raw==r&&anonymous.faults==0&&anonymous.indicators==r);
        const auto lengthUnknown=diagnosticDtc2("ABEMR002",nullptr,0,r);
        require(lengthUnknown.raw==r&&lengthUnknown.faults==(r==255?0:r&3));
        require(lengthUnknown.indicators==(r==255?255:r&~3u));
    }
    shortFrame[5]=0;
    for(const char *f:{"ABEMR002","KBE6R003","MGE7R002"}){
        for(unsigned value=0;value<256;++value){
            shortFrame[3]=static_cast<std::uint8_t>(value);
            require(analogue13Available(f,shortFrame,14)==(value<=159));
        }
    }
    // Same documented field offsets at every coherent container length.
    for(unsigned n=6;n<=255;++n){
        std::vector<std::uint8_t> extended(n,0);extended[0]=static_cast<std::uint8_t>(n);
        extended[3]=42;extended[5]=3;
        for(const char *f:{"ABEMR002","KBE6R003","MGE7R002"}){
            require(analogue13Available(f,extended.data(),n));
            require(decode(f,2,extended.data(),n).faults==3);
        }
        require(decode("UNKNOWN",2,extended.data(),n).faults==0);
    }
    shortFrame[3]=42;
    require(!analogue13Available("UNKNOWN",shortFrame,14));
    require(!analogue13Available("KBHBG009",shortFrame,14));
    require(!analogue13Available("ABEMR002",shortFrame,13));
    require(!analogue13Available("ABEMR002",nullptr,14));
    shortFrame[0]=13;require(!analogue13Available("ABEMR002",shortFrame,14));shortFrame[0]=14;
    require(decode("ABEMR002",3,shortFrame,14).status==Status::Missing);
    require(decode("KBHBG009",5,shortFrame,14).status==Status::Missing);
    b[14]=255;require(decode("TBP7F015",3,b,32).status==Status::NotUsed);
    b[17]=0;require(decode("KBHBG009",4,b,32).status==Status::NotUsed);
    b[17]=0x40;require(decode("KBHBG009",4,b,32).status==Status::Unverified);
    require(decode("REGI1224",4,b,32).faults==0);
    b[17]=255;require(decode("SELFG007",4,b,32).status==Status::Unverified);
    auto p=Mems16Na::byFirmware("AANMP002");require(p!=nullptr);
    std::uint8_t a[28]={28};b[5]=0x40;b[14]=255;b[17]=255;b[22]=255;
    auto na=Mems16Na::decodeDtc(p,Mems16Na::Group::Dtc2,{a,28},{b,32});
    require(na.faultBits==0&&na.stateBits==0x40);
    for(auto g:{Mems16Na::Group::Dtc3,Mems16Na::Group::Dtc4,Mems16Na::Group::Dtc5})
        require(Mems16Na::decodeDtc(p,g,{a,28},{b,32}).availability==Mems16Na::Availability::NotUsed);
    Mems16Na::SessionEvidence session;
    session.tx({0xD0});session.rx({0xD0,1,2,3,4});session.finish();
    session.tx({0xD1});session.rx({0xD1,'K','B','H','B','G','0','0','9',1,2,3,4});session.finish();
    require(session.firmwareName()=="KBHBG009");
    // Valid short pair: retain the RPM and DTC bytes from the historical test.
    const std::string trace="x | TX | 80\nx | RX | 80 0F 00 64 00 00 00 00 00 00 00 00 00 00 00 00\nx | TX | 7D\nx | RX | 7D 0E 00 00 00 00 04 00 00 00 00 00 00 00 00\n";
    const std::string minimalTrace="x | TX | 80\nx | RX | 80 03 00 64\nx | TX | 7D\nx | RX | 7D 06 00 00 00 00 04\n";
    require(Mems16Na::consumeExtendedPair(session,minimalTrace,false,100,4,0,0,0));
    require(session.partialPair()&&session.extendedDtc(2).faults==4);
    require(!Mems16Na::consumeExtendedPair(session,minimalTrace,false,101,4,0,0,0));
    const std::string invalidTrace="x | TX | 80\nx | RX | 80 04 00 64\nx | TX | 7D\nx | RX | 7D 06 00 00 00 00 04\n";
    require(!Mems16Na::consumeExtendedPair(session,invalidTrace,false,100,4,0,0,0));
    require(!session.partialPair());
    require(Mems16Na::consumeExtendedPair(session,trace,false,100,4,0,0,0));
    require(session.extendedDtc(2).faults==4);
    require(session.extendedDtc(3).status==Status::Missing);
    require(session.extendedDtc(3,1).status==Status::Missing);
    session.discardPair();require(session.extendedDtc(2).status==Status::Missing);
    require(session.extendedDtc(2,4).raw==4&&session.extendedDtc(2,4).faults==4);
    require(session.extendedDtc(3,1).faults==1);
    require(!Mems16Na::consumeExtendedPair(session,trace,false,101,4,0,0,0));
    session.reset();
    require(Mems16Na::consumeExtendedPair(session,trace,false,100,4,0,0,0));
    require(session.firmwareName().empty()&&!session.identifiedProfile());
    require(session.extendedDtc(2).status==Status::Unverified&&session.extendedDtc(2).faults==0);
    require(!Mems16Na::consumeExtendedPair(session,trace,false,101,4,0,0,0));
    require(session.extended7d().empty());
    return 0;
}
