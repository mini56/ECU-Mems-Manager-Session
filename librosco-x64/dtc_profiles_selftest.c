#include "fault_states.h"
#include <stdio.h>
#include <string.h>
typedef struct expected_row {char name[9];uint32_t id;mems_rosco_dtc_profile p;} expected_row;
static const expected_row expected[]={
#include "dtc_profiles_data.inc"
};
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"Failure at %d: %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    const mems_rosco_dtc_profile sentinel={0xAA,0xBB,0xCC,0xDD};
    for(size_t i=0;i<sizeof(expected)/sizeof(expected[0]);++i){
        const expected_row* r=&expected[i];
        mems_rosco_dtc_profile out=sentinel;
        CHECK(strlen(r->name)==8u);
        CHECK(mems_manager_rosco_get_dtc_profile(true,r->name,8,true,r->id,&out));
        CHECK(memcmp(&out,&r->p,sizeof(out))==0);
        CHECK(mems_manager_rosco_get_dtc_profile(true,r->name,8,false,0,&out));
        CHECK(memcmp(&out,&r->p,sizeof(out))==0);
        for(size_t j=0;j<sizeof(expected)/sizeof(expected[0]);++j){
            out=sentinel;
            const bool match=r->id==expected[j].id;
            CHECK(mems_manager_rosco_get_dtc_profile(true,r->name,8,true,expected[j].id,&out)==match);
            CHECK(memcmp(&out,match?&r->p:&sentinel,sizeof(out))==0);
        }
        for(unsigned bit=0;bit<32;++bit){
            out=sentinel;
            CHECK(!mems_manager_rosco_get_dtc_profile(true,r->name,8,true,r->id^(UINT32_C(1)<<bit),&out));
            CHECK(memcmp(&out,&sentinel,sizeof(out))==0);
        }
        out=sentinel;
        CHECK(!mems_manager_rosco_get_dtc_profile(false,r->name,8,true,r->id,&out));
        CHECK(!mems_manager_rosco_get_dtc_profile(true,r->name,7,true,r->id,&out));
        CHECK(!mems_manager_rosco_get_dtc_profile(true,r->name,9,true,r->id,&out));
        CHECK(!mems_manager_rosco_get_dtc_profile(true,r->name,8,true,r->id,NULL));
        CHECK(memcmp(&out,&sentinel,sizeof(out))==0);
        char unknown[8];memcpy(unknown,r->name,8);unknown[0]='?';
        CHECK(!mems_manager_rosco_get_dtc_profile(true,unknown,8,true,r->id,&out));
        CHECK(memcmp(&out,&sentinel,sizeof(out))==0);
    }
    mems_rosco_dtc_profile out=sentinel;
    CHECK(!mems_manager_rosco_get_dtc_profile(true,NULL,8,true,0,&out));
    CHECK(memcmp(&out,&sentinel,sizeof(out))==0);
    printf("DTC_PROFILES %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
