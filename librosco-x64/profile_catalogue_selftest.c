#include "injection_profiles.h"
#include <stdio.h>
#include <string.h>
typedef struct expected_entry { char id[9]; mems_injection_profile profile; } expected_entry;
static const expected_entry expected[]={
#include "injection_profiles_data.inc"
};
static unsigned checks,failures;
#define CHECK(x) do {++checks;if(!(x)){++failures;if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static bool equal(const mems_injection_profile* a,const mems_injection_profile* b){
    return a->base_address==b->base_address&&a->source_address==b->source_address&&a->state_address==b->state_address&&a->kind==b->kind&&a->incremental==b->incremental&&a->base_ns==b->base_ns&&a->source_ns==b->source_ns;
}
int main(void){
    unsigned counts[7]={0};
    CHECK(sizeof(expected)/sizeof(expected[0])==296u);
    for(size_t i=0;i<sizeof(expected)/sizeof(expected[0]);++i){
        mems_injection_profile p,old;mems_injection_sample s;
        const expected_entry* e=&expected[i];
        CHECK(strlen(e->id)==8u);
        CHECK(mems_manager_injection_read_firmware_profile(e->id,8,&p));CHECK(equal(&p,&e->profile));
        CHECK(p.kind>=1&&p.kind<=6);if(p.kind>=1&&p.kind<=6)++counts[p.kind];
        CHECK(p.base_address!=0&&!(p.base_address&1u));
        CHECK(p.source_address==0||!(p.source_address&1u));
        CHECK(mems_manager_injection_calculate_sample(&p,1234,0x8001,p.kind==MEMS_INJ_CONDITIONAL?0x8000:1,true,0,&s));
        for(size_t j=0;j<i;++j)CHECK(memcmp(e->id,expected[j].id,8)!=0);
        char unknown[9];memcpy(unknown,e->id,9);unknown[0]='?';old=p;
        CHECK(!mems_manager_injection_read_firmware_profile(unknown,8,&p));CHECK(equal(&p,&old));
        CHECK(!mems_manager_injection_read_firmware_profile(e->id,7,&p));CHECK(equal(&p,&old));
    }
    const unsigned expected_counts[]={0,5,73,52,2,142,22};
    for(unsigned i=1;i<=6;++i)CHECK(counts[i]==expected_counts[i]);
    printf("PROFILE_CATALOGUE %u/%u\n",checks-failures,checks);return failures?1:0;
}
