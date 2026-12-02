#include "mems_mode4_word_reply.h"
#include <cassert>
#include <iostream>
int main(){
    assert(MemsMode4Reply::wireSize(false)==3u&&MemsMode4Reply::wireSize(true)==4u);
    for(unsigned c=0;c<256;++c){
        for(unsigned lo=0;lo<256;++lo){
            const std::uint8_t normal[]={std::uint8_t(c),std::uint8_t(lo),0x12};
            const std::uint8_t echoed[]={std::uint8_t(c),std::uint8_t(c),std::uint8_t(lo),0x12};
            std::uint16_t out=0xffff;
            assert(!MemsMode4Reply::decode(echoed,MemsMode4Reply::wireSize(true)-1,c,true,&out)&&out==0xffff);
            assert(MemsMode4Reply::decode(echoed,MemsMode4Reply::wireSize(true),c,true,&out)&&out==(0x1200u|lo));
            assert(MemsMode4Reply::decode(normal,MemsMode4Reply::wireSize(false),c,false,&out)&&out==(0x1200u|lo));
            assert(!MemsMode4Reply::decode(echoed,4,c,false,&out));
            assert(!MemsMode4Reply::decode(normal,2,c,false,&out));
        }
    }
    const std::uint8_t bad[]={0x27,0x28,0x34,0x12};
    std::uint16_t value=0xaaaa;
    assert(!MemsMode4Reply::decode(bad,4,0x27,true,&value)&&value==0xaaaa);
    std::cout<<"MODE4_WORD_REPLY_65536_CASES_PASS\n";
}
