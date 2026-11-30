#include "fault_states.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    uint8_t a[28]={28},b[32]={32},p[255]={0x61,0x19};
    mems_rosco_dtc_group g[7],saved[7];
    mems_rosco_dtc_profile profile={3,MEMS_DTC_PTC,MEMS_DTC_AC,MEMS_DTC_LAMBDA_HEATER};
    mems_2j_dtc_snapshot s,old;
    const uint8_t offsets[]={13,14,5,14,17,22,16};
    const uint8_t known[29]={[4]=0x75,[5]=0x97,[8]=0x75,[9]=0x97,[12]=0x70,[13]=0x97,[23]=15,[25]=15,[26]=0x33,[28]=0x13};
    for(unsigned mode=0;mode<3;++mode)for(unsigned val=0;val<256;++val){
        profile.dtc0_mask=mode==2?0x23:3;
        for(unsigned j=0;j<7;++j)(j<2?a:b)[offsets[j]]=(uint8_t)val;
        CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,mode?&profile:NULL,g,7));
        for(unsigned j=0;j<7;++j){
            const unsigned mask=j==0?profile.dtc0_mask:j==1?0xBE:j==2?0x14:0;
            const unsigned state=j==2?0x40:0;
            CHECK(g[j].raw==val);
            CHECK(g[j].availability==(!mode?MEMS_DTC_UNVERIFIED:j<3?MEMS_DTC_AVAILABLE:val==255?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED));
            CHECK(g[j].fault_bits==(mode?(val&mask):0));
            CHECK(g[j].state_bits==(mode?(val&state):0));
            CHECK(g[j].unknown_bits==(!mode?val:j<3?(val&~(mask|state)):val==255?0:val));
        }
        if(mode){CHECK(g[1].circuit[2]==MEMS_DTC_PTC&&g[1].circuit[3]==MEMS_DTC_AC);CHECK(g[2].circuit[6]==MEMS_DTC_THROTTLE_SWITCH);}
    }
    CHECK(mems_manager_rosco_decode_variant_dtc(NULL,0,b,32,&profile,g,7));CHECK(g[0].availability==MEMS_DTC_MISSING);
    a[0]=15;CHECK(mems_manager_rosco_decode_variant_dtc(a,15,NULL,0,&profile,g,7));CHECK(g[0].availability==MEMS_DTC_UNVERIFIED&&g[2].availability==MEMS_DTC_MISSING);
    memcpy(saved,g,sizeof(g));CHECK(!mems_manager_rosco_decode_variant_dtc(a,28,b,32,&profile,g,7));CHECK(!memcmp(g,saved,sizeof(g)));
    a[0]=28;CHECK(!mems_manager_rosco_decode_variant_dtc(a,28,b,32,&profile,g,6));CHECK(!memcmp(g,saved,sizeof(g)));
    for(unsigned n=2;n<=255;++n)for(unsigned bit=0;bit<8;++bit)for(unsigned qualify=0;qualify<2;++qualify){
        memset(p+2,1u<<bit,n-2);CHECK(mems_manager_mems2j_decode_fault_states(p,n,qualify!=0,&s));
        CHECK(s.length==n&&s.complete==(n>=29)&&s.qualified==qualify&&s.count==(qualify?44:0));
        CHECK(!memcmp(p,s.raw,n));
        for(unsigned i=2;i<n;++i)CHECK(s.unknown[i]==(uint8_t)(p[i]&~(qualify&&i<29?known[i]:0)));
        if(qualify)for(unsigned i=0;i<s.count;++i){const mems_2j_dtc_entry* e=&s.entries[i];CHECK(e->present==(e->offset<n));CHECK(e->active==(e->offset<n&&((1u<<bit)&e->mask)!=0));if(e->offset==12&&e->mask==4)CHECK(e->kind==MEMS_2J_DTC_AMBIGUOUS&&e->circuit==0);}
    }
    old=s;p[0]=0;CHECK(!mems_manager_mems2j_decode_fault_states(p,29,true,&s));CHECK(!memcmp(&old,&s,sizeof(s)));
    p[0]=0x61;CHECK(!mems_manager_mems2j_decode_fault_states(p,256,true,&s));CHECK(!mems_manager_mems2j_decode_fault_states(p,1,true,&s));CHECK(!memcmp(&old,&s,sizeof(s)));
    printf("FAULT_STATES %u/%u\n",checks-failures,checks);return failures?1:0;
}
