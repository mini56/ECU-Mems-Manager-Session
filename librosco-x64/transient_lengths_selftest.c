#include "transient_injection.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do { ++checks; if(!(x)){ ++failures; if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); } } while(0)
int main(void)
{
    static uint8_t reply[65535];
    uint8_t record[12],out[12],battery; uint16_t rpm;
    for(unsigned i=0;i<12;++i)record[i]=(uint8_t)(i+0xD1u);
    for(unsigned value=0;value<256;++value){
        const uint8_t direct[]={0xF0,(uint8_t)value};
        const uint8_t echoed[]={0xF0,0xF0,(uint8_t)value};
        const uint8_t malformed[]={0xF0,0xEF,(uint8_t)value};
        uint8_t mode=0;
        CHECK(mems_manager_transient_parse_mode_reply(direct,2,&mode)&&mode==value);
        CHECK(mems_manager_transient_parse_mode_reply(echoed,3,&mode)&&mode==value);
        CHECK(!mems_manager_transient_parse_mode_reply(malformed,3,&mode)&&mode==value);
    }
    for(unsigned echo=0;echo<2;++echo){
        size_t start=echo+1u; reply[0]=reply[1]=0xD1;
        for(size_t n=1;start+n*12u<=sizeof(reply);++n){
            memcpy(reply+start+(n-1u)*12u,record,12);
            const uint16_t count=(uint16_t)(start+n*12u);
            CHECK(mems_manager_parse_d1_record(reply,count,out,sizeof(out)));
            CHECK(!memcmp(record,out,12));
        }
        reply[start+12u]^=1u;
        memset(out,0xCC,sizeof(out));
        CHECK(!mems_manager_parse_d1_record(reply,(uint16_t)(start+24u),out,sizeof(out)));
        CHECK(out[0]==0xCC);
        for(unsigned n=1;n<=255;++n){
            memset(reply,0,260);reply[0]=0x80;
            if(echo)reply[1]=0x80;
            reply[start]=(uint8_t)n; reply[start+1]=0x12; reply[start+2]=0x34; reply[start+8]=123;
            rpm=0xEEEE;battery=0xDD;
            const bool unambiguous=!(echo&&n==127u);
            const bool have_rpm=n>=3u&&unambiguous;
            const bool have_battery=n>=9u&&unambiguous;
            CHECK(mems_manager_transient_parse_data80(reply,(uint16_t)(start+n),&rpm,NULL)==have_rpm);
            CHECK(rpm==(have_rpm?0x1234:0xEEEE));
            rpm=0xEEEE;
            CHECK(mems_manager_transient_parse_data80(reply,(uint16_t)(start+n),&rpm,&battery)==have_battery);
            CHECK(rpm==(have_battery?0x1234:0xEEEE)&&battery==(have_battery?123:0xDD));
        }
    }
    /* 129 bytes could be either a length-128 direct packet or a length-127
     * echoed packet. The independent raw receiver remains available. */
    memset(reply,0,129);reply[0]=reply[1]=0x80;reply[2]=127;rpm=0xEEEE;
    CHECK(!mems_manager_transient_parse_data80(reply,129,&rpm,NULL)&&rpm==0xEEEE);
    printf("TRANSIENT_LENGTHS %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
