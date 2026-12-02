#include "firmware_analysis.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    uint8_t b[]={0x80,0,0,0,0,0,0,0};uint64_t u;int64_t s;double v;
    CHECK(mems_manager_decode_unsigned(b,2,2,&u)&&u==32768);
    CHECK(mems_manager_decode_unsigned(b,2,1,&u)&&u==128);
    CHECK(mems_manager_decode_signed(b,8,2,&s)&&s==INT64_MIN);
    CHECK(mems_manager_decode_signed(b,1,1,&s)&&s==-128);
    CHECK(!mems_manager_decode_signed(b,0,1,&s)&&s==-128);
    CHECK(mems_manager_scale_value(100,0.5,-40,&v)&&v==10);
    CHECK(!mems_manager_scale_value(DBL_MAX,2,0,&v)&&v==10);
    const char hex[]=":020000040001F9\r\n:03000200010203F5\n:00000001FF\n";
    uint8_t image[8],present[8];mems_hex_image m;
    CHECK(mems_manager_intel_hex_decode((const uint8_t*)hex,strlen(hex),0x10000,image,present,8,&m));
    CHECK(m.first_address==0x10002&&m.last_address==0x10004&&m.data_bytes==3);
    CHECK(image[0]==255&&image[2]==1&&image[4]==3&&present[0]==0&&present[2]==1&&present[5]==0);
    uint8_t saved[8];memcpy(saved,image,8);
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)hex,strlen(hex)-13,0x10000,image,present,8,&m));
    CHECK(!memcmp(saved,image,8));
    const char bad[]=":0100000001FF\n:00000001FF\n";
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)bad,strlen(bad),0,image,present,8,&m));
    const char overlap[]=":0100000001FE\n:0100000001FE\n:00000001FF\n";
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)overlap,strlen(overlap),0,image,present,8,&m));
    mems_firmware_header h={0};mems_fw_range range;h.format=MEMS_FW_XF1;h.present=MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE;h.tune_start=0x8700;h.tune_size=2304;
    CHECK(mems_manager_firmware_tune_range(&h,&range)&&range.start==0x8700&&range.end_exclusive==0x9000);
    h.tune_start=UINT32_MAX;CHECK(!mems_manager_firmware_tune_range(&h,&range));
    uint8_t a[]={1,2,3,4,5},z[]={1,8,9,4};mems_fw_diff_run run;
    CHECK(mems_manager_firmware_next_difference(a,5,z,4,0,&run)&&run.start==1&&run.end_exclusive==3);
    CHECK(mems_manager_firmware_next_difference(a,5,z,4,3,&run)&&run.start==4&&run.end_exclusive==5);
    CHECK(!mems_manager_firmware_next_difference(a,5,z,4,5,&run));
    CHECK(!mems_manager_firmware_verify_reference(SIZE_MAX,a,5));
    CHECK(!mems_manager_firmware_verify_reference(0,a,5));
    {
        static uint8_t rom[MEMS_FW_2J_ROM_BYTES];
        uint16_t sum=0x1234;bool match=true;
        CHECK(!mems_manager_mems2j_rom_checksum(rom,sizeof(rom)-1,&sum,&match)&&sum==0x1234&&match);
        CHECK(!mems_manager_mems2j_rom_checksum(rom,sizeof(rom)+1,&sum,&match)&&sum==0x1234&&match);
        CHECK(!mems_manager_mems2j_rom_checksum(NULL,sizeof(rom),&sum,&match)&&sum==0x1234&&match);
        CHECK(!mems_manager_mems2j_rom_checksum(rom,sizeof(rom),NULL,&match)&&match);
        CHECK(!mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,NULL)&&sum==0x1234);
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0&&!match);
        rom[0]=0xAA;rom[1]=0x55;
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0xAA55&&match);
        rom[2]=0xFF;rom[3]=0xFF;rom[sizeof(rom)-1]=1;
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0xAA55&&match);
        rom[sizeof(rom)-2]=1;
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0xAB55&&!match);
        memset(rom,0xFF,sizeof(rom));
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0&&!match);
        memset(rom,0,sizeof(rom));rom[sizeof(rom)-2]=0x55;rom[sizeof(rom)-1]=0xAA;
        CHECK(mems_manager_mems2j_rom_checksum(rom,sizeof(rom),&sum,&match)&&sum==0x55AA&&!match);
    }
    {
        static uint8_t region[0x60000u];
        const size_t sizes[]={0x2A000u,0x60000u,0x4000u,0x8000u};
        const size_t markers[]={0x410u,0x410u,0x12u,0x12u};
        const uint16_t expected[]={0xAA55u,0xAA55u,0xA5A5u,0xC5A5u};
        for(unsigned j=0;j<4;++j){
            const uint8_t kind=(uint8_t)(j+1);
            const size_t n=sizes[j],m=markers[j];
            const uint16_t correction=(uint16_t)(expected[j]+1u);
            mems_mems3_checksum_report q={0};
            memset(region,0,n);
            region[n-2]=(uint8_t)(correction>>8);region[n-1]=(uint8_t)correction;
            region[m]=region[m+1]=0xFFu;
            CHECK(mems_manager_mems3_region_checksum(kind,region,n,&q)&&q.matches&&q.marker_valid&&!q.marked_verified&&q.verification_word==0xFFFFu&&q.raw_sum==expected[j]&&q.normalized_sum==expected[j]&&q.expected_sum==expected[j]);
            region[m]=0x5Au;region[m+1]=0xA5u;
            CHECK(mems_manager_mems3_region_checksum(kind,region,n,&q)&&q.matches&&q.marker_valid&&q.marked_verified&&q.verification_word==0x5AA5u&&q.raw_sum==(uint16_t)(expected[j]+0x5AA6u)&&q.normalized_sum==expected[j]);
            region[n-1]^=1u;
            CHECK(mems_manager_mems3_region_checksum(kind,region,n,&q)&&!q.matches&&q.marker_valid&&q.marked_verified);
            region[n-1]^=1u;region[m]=0;region[m+1]=0;
            CHECK(mems_manager_mems3_region_checksum(kind,region,n,&q)&&q.normalized_sum==expected[j]&&!q.marker_valid&&!q.matches&&!q.marked_verified);
            q.expected_sum=0x1234;
            CHECK(!mems_manager_mems3_region_checksum(kind,region,n-1,&q)&&q.expected_sum==0x1234);
            CHECK(!mems_manager_mems3_region_checksum(kind,region,n+1,&q)&&q.expected_sum==0x1234);
            CHECK(!mems_manager_mems3_region_checksum(kind,NULL,n,&q)&&q.expected_sum==0x1234);
            CHECK(!mems_manager_mems3_region_checksum(kind,region,n,NULL));
            CHECK(!mems_manager_mems3_region_checksum(0,region,n,&q)&&q.expected_sum==0x1234);
            CHECK(!mems_manager_mems3_region_checksum(255,region,n,&q)&&q.expected_sum==0x1234);
        }
    }
    {
        static uint8_t image[0x8000u];
        mems_mems19_checksum_report q={0};
        CHECK(mems_manager_mems19_rom_checksum(image,0x7FFEu,0x4B42u,&q)&&q.calculated==0x42E4u&&!q.stored_present&&!q.matches);
        image[0x7FFEu]=0xE4u;image[0x7FFFu]=0x42u;
        CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4B42u,&q)&&q.calculated==0x42E4u&&q.stored==0x42E4u&&q.stored_present&&q.matches);
        image[0x7FFFu]^=1u;
        CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4B42u,&q)&&q.stored_present&&!q.matches&&q.calculated==0x42E4u);
        for(size_t i=0;i<0x7FFEu;++i)image[i]=(uint8_t)i;
        image[0x7FFEu]=0x5Cu;image[0x7FFFu]=0x4Fu;
        CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4654u,&q)&&q.matches&&q.calculated==0x4F5Cu);
        CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4B42u,&q)&&!q.matches);
        image[0x7FFDu]^=1u;
        CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4654u,&q)&&!q.matches);
        q.calculated=0x1234u;
        CHECK(!mems_manager_mems19_rom_checksum(image,0x7FFDu,0,&q)&&q.calculated==0x1234u);
        CHECK(!mems_manager_mems19_rom_checksum(image,0x7FFFu,0,&q)&&q.calculated==0x1234u);
        CHECK(!mems_manager_mems19_rom_checksum(image,0x8001u,0,&q)&&q.calculated==0x1234u);
        CHECK(!mems_manager_mems19_rom_checksum(NULL,0x8000u,0,&q)&&q.calculated==0x1234u);
        CHECK(!mems_manager_mems19_rom_checksum(image,0x8000u,0,NULL));
    }
    printf("FIRMWARE_ANALYSIS %u/%u\n",checks-failures,checks);return failures?1:0;
}
