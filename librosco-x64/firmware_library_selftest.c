#include "firmware_library.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<20)fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    size_t n=mems_manager_firmware_file_count(), idx;
    unsigned formats[7]={0},families[35]={0};
    mems_firmware_file r,q;
    CHECK(n==1326u);
    for(size_t i=0;i<n;++i){
        CHECK(mems_manager_firmware_file_at(i,&r));
        CHECK(r.bytes>0&&strlen(r.sha256)==64u&&strlen(r.reference)<=8u);
        CHECK(r.format>=1u&&r.format<=6u&&r.family<35u);
        if(r.format<=6u)++formats[r.format];
        if(r.family<35u)++families[r.family];
        CHECK(mems_manager_firmware_find_reference(r.reference,strlen(r.reference),r.family,r.format,i,&idx,&q));
        CHECK(idx==i&&!strcmp(r.relative_path,q.relative_path));
        CHECK(mems_manager_firmware_find_sha256(r.sha256,64u,i,&idx,&q));
        CHECK(idx==i&&!strcmp(r.relative_path,q.relative_path));
        CHECK(mems_manager_firmware_documented_capabilities(r.family,r.reference,strlen(r.reference),false,0)&MEMS_FW_EVIDENCE_ARCHIVE);
    }
    const unsigned expect[]={0,177,251,7,104,338,449};
    for(size_t i=1;i<=6;++i)CHECK(formats[i]==expect[i]);
    CHECK(families[13]==6&&families[16]==371&&families[17]==4&&families[19]==647&&families[20]==25&&families[33]==241&&families[34]==32);
    memset(&r,0xA5,sizeof(r));q=r;idx=9999u;
    CHECK(!mems_manager_firmware_file_at(n,&r));
    CHECK(!mems_manager_firmware_find_reference("?",1,0,0,0,&idx,&r));
    CHECK(!mems_manager_firmware_find_reference("ABCDEFGH",8,99,0,0,&idx,&r));
    CHECK(!mems_manager_firmware_find_sha256("0",1,0,&idx,&r));
    CHECK(!memcmp(&r,&q,sizeof(r))&&idx==9999u);
    CHECK(mems_manager_injection_profile_count()==296u);
    for(size_t i=0;i<296u;++i){mems_injection_catalogue_row p;mems_injection_profile v;
        CHECK(mems_manager_injection_profile_at(i,&p));
        CHECK(mems_manager_injection_read_firmware_profile(p.reference,8,&v));
        const uint32_t families_to_check[]={0,12,13,16,17,19,20,33,34,99};
        char lower[9];memcpy(lower,p.reference,9);for(size_t k=0;k<8;++k)if(lower[k]>='A'&&lower[k]<='Z')lower[k]+='a'-'A';
        CHECK(mems_manager_injection_read_firmware_profile(lower,8,&v));
        for(size_t j=0;j<sizeof(families_to_check)/sizeof(families_to_check[0]);++j)
            CHECK(mems_manager_firmware_documented_capabilities(families_to_check[j],p.reference,8,true,UINT32_MAX)&MEMS_FW_EVIDENCE_INJECTION_NAME);
        CHECK(p.profile.base_address==v.base_address&&p.profile.source_address==v.source_address&&p.profile.state_address==v.state_address&&p.profile.kind==v.kind&&p.profile.incremental==v.incremental&&p.profile.base_ns==v.base_ns&&p.profile.source_ns==v.source_ns);}
    CHECK(!mems_manager_injection_profile_at(296u,NULL));
    CHECK(mems_manager_dtc_profile_count()==123u);
    for(size_t i=0;i<123u;++i){mems_dtc_catalogue_row p,v;mems_rosco_dtc_profile d;
        CHECK(mems_manager_dtc_profile_at(i,&p));
        CHECK(mems_manager_rosco_get_dtc_profile(true,p.reference,8,true,p.identity,&d));
        CHECK(!memcmp(&p.profile,&d,sizeof(d)));
        char lower[9];memcpy(lower,p.reference,9);for(size_t k=0;k<8;++k)if(lower[k]>='A'&&lower[k]<='Z')lower[k]+='a'-'A';
        CHECK(mems_manager_rosco_get_dtc_profile(true,lower,8,true,p.identity,&d)&&!memcmp(&p.profile,&d,sizeof(d)));
        CHECK(mems_manager_dtc_find_identity(p.identity,i,&idx,&v)&&idx==i&&!strcmp(p.reference,v.reference));
        CHECK(mems_manager_firmware_documented_capabilities(MEMS_FW_16_NA,p.reference,8,true,p.identity)&MEMS_FW_EVIDENCE_DTC_NA_ID);
        CHECK(mems_manager_firmware_documented_capabilities(MEMS_FW_16_NA,p.reference,8,true,p.identity^1u)&MEMS_FW_EVIDENCE_DTC_ID_MISMATCH);
        CHECK(!(mems_manager_firmware_documented_capabilities(MEMS_FW_19,p.reference,8,true,p.identity)&MEMS_FW_EVIDENCE_DTC_NA_ID));
        CHECK(mems_manager_firmware_documented_capabilities(MEMS_FW_19,p.reference,8,true,p.identity)&MEMS_FW_EVIDENCE_DTC_NA_NAME);
        CHECK(mems_manager_firmware_documented_capabilities(0,p.reference,8,false,0)&MEMS_FW_EVIDENCE_DTC_NA_NAME);
        uint32_t bad=mems_manager_firmware_documented_capabilities(MEMS_FW_16_NA,p.reference,8,true,UINT32_MAX);
        CHECK((bad&MEMS_FW_EVIDENCE_DTC_NA_NAME)&&!(bad&(MEMS_FW_EVIDENCE_DTC_NA_ID|MEMS_FW_EVIDENCE_DTC_ID_MISMATCH)));}
    /* A missing or malformed name must not hide an independently
     * supplied identity. 123 rows include shared 24-bit identities. */
    {
        static const uint32_t families[]={0,12,13,16,17,19,20,33,34,99};
        static const struct {const char* name;size_t length;} refs[]={
            {NULL,0},{NULL,8},{"",0},{"?",1},{"TOOLONG99",9}
        };
        bool shared=false;
        for(size_t i=0;i<mems_manager_dtc_profile_count();++i){
            mems_dtc_catalogue_row p,q;
            CHECK(mems_manager_dtc_profile_at(i,&p));
            size_t start=0,found=0,count=0;
            while(mems_manager_dtc_find_identity(p.identity,start,&found,&q)){
                CHECK(q.identity==p.identity&&found>=start);
                ++count;start=found+1u;
            }
            CHECK(count>=1u);if(count>1u)shared=true;
            for(size_t j=0;j<sizeof(families)/sizeof(families[0]);++j){
                for(size_t k=0;k<sizeof(refs)/sizeof(refs[0]);++k){
                    CHECK(mems_manager_firmware_documented_capabilities(families[j],
                        refs[k].name,refs[k].length,true,p.identity)==MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE);
                    CHECK(!mems_manager_firmware_documented_capabilities(families[j],
                        refs[k].name,refs[k].length,false,p.identity));
                    CHECK(!mems_manager_firmware_documented_capabilities(families[j],
                        refs[k].name,refs[k].length,true,UINT32_MAX));
                }
                CHECK(mems_manager_firmware_documented_capabilities(families[j],
                    p.reference,8,true,p.identity)&MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE);
            }
            const uint32_t both=mems_manager_firmware_documented_capabilities(MEMS_FW_16_NA,
                p.reference,8,true,p.identity);
            CHECK((both&(MEMS_FW_EVIDENCE_DTC_NA_ID|MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE))==
                (MEMS_FW_EVIDENCE_DTC_NA_ID|MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE));
            uint32_t unknown=0;size_t unused;
            while(mems_manager_dtc_find_identity(unknown,0,&unused,&q))++unknown;
            CHECK(!mems_manager_firmware_documented_capabilities(MEMS_FW_16_NA,NULL,0,true,unknown));
        }
        CHECK(shared);
    }
    CHECK(!mems_manager_dtc_profile_at(123u,NULL));
    CHECK(!mems_manager_firmware_documented_capabilities(99,"ABCDEFGH",8,false,0));
    printf("FIRMWARE_LIBRARY %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
