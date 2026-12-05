#include "firmware_analysis.h"
#include <stdio.h>
#include <string.h>
#include <float.h>
#include <math.h>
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
    /* Product alone overflows, but the explicit affine result fits.
     * Exact power-of-two and DBL_MAX cancellations require no tolerance. */
    for(unsigned signs=0;signs<4u;++signs){
        const double raw=(signs&1u)?-DBL_MAX:DBL_MAX;
        const double scale=(signs&2u)?-2.0:2.0;
        const double target=(signs==1u||signs==2u)?-DBL_MAX:DBL_MAX;
        CHECK(mems_manager_scale_value(raw,scale,-target,&v)&&v==target);
        CHECK(mems_manager_scale_value(raw,scale*0.75,-target,&v)&&v==target*0.5);
        CHECK(!mems_manager_scale_value(raw,scale,0,&v)&&v==target*0.5);
        CHECK(!mems_manager_scale_value(raw,scale,target,&v)&&v==target*0.5);
    }
    {
        const double big=0x1p1023;
        CHECK(mems_manager_scale_value(big,2.0,-big,&v)&&v==big);
        CHECK(mems_manager_scale_value(-big,2.0,big,&v)&&v==-big);
        CHECK(!mems_manager_scale_value(INFINITY,0,0,&v)&&v==-big);
        CHECK(!mems_manager_scale_value(1,NAN,0,&v)&&v==-big);
        CHECK(!mems_manager_scale_value(1,1,-INFINITY,&v)&&v==-big);
        CHECK(!mems_manager_scale_value(1,1,1,NULL));
    }
    const char hex[]=":020000040001F9\r\n:03000200010203F5\n:00000001FF\n";
    uint8_t image[8],present[8];mems_hex_image m;
    CHECK(mems_manager_intel_hex_decode((const uint8_t*)hex,strlen(hex),0x10000,image,present,8,&m));
    CHECK(m.first_address==0x10002&&m.last_address==0x10004&&m.data_bytes==3);
    CHECK(image[0]==255&&image[2]==1&&image[4]==3&&present[0]==0&&present[2]==1&&present[5]==0);
    uint8_t saved[8];memcpy(saved,image,8);
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)hex,strlen(hex)-13,0x10000,image,present,8,&m));
    CHECK(!memcmp(saved,image,8));
    /* Empty data records outside the window must not erase a valid
     * in-window record. Checksums, EOF and actual data bounds still apply. */
    {
        const char empty_outside[]=":0000000000\n:020000040001F9\n:03000200010203F5\n:00FFFF0002\n:02000004FFFFFC\n:00FFFF0002\n:00000001FF\n";
        const char bad_empty[]=":020000040001F9\n:03000200010203F5\n:00FFFF0003\n:00000001FF\n";
        const char empty_only[]=":00FFFF0002\n:00000001FF\n";
        const char real_outside[]=":020000040001F9\n:03000200010203F5\n:01FFFF000100\n:00000001FF\n";
        uint64_t conflicts=999;mems_hex_image before;
        CHECK(mems_manager_intel_hex_decode((const uint8_t*)empty_outside,sizeof(empty_outside)-1,0x10000,image,present,8,&m));
        CHECK(m.data_bytes==3&&m.first_address==0x10002&&m.last_address==0x10004&&image[2]==1&&image[4]==3&&present[2]==1&&!present[7]);
        before=m;
        CHECK(!mems_manager_intel_hex_decode((const uint8_t*)bad_empty,sizeof(bad_empty)-1,0x10000,image,present,8,&m));
        CHECK(!memcmp(&before,&m,sizeof(m))&&image[2]==1&&present[2]==1);
        CHECK(!mems_manager_intel_hex_decode((const uint8_t*)real_outside,sizeof(real_outside)-1,0x10000,image,present,8,&m));
        CHECK(!memcmp(&before,&m,sizeof(m))&&image[2]==1&&present[2]==1);
        CHECK(!mems_manager_intel_hex_decode((const uint8_t*)empty_only,sizeof(empty_only)-1,0x10000,image,present,8,&m));
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)empty_only,sizeof(empty_only)-1,0x10000,image,present,8,&m,&conflicts));
        CHECK(!m.data_bytes&&!conflicts&&m.first_address==UINT32_MAX&&!present[2]);
    }
    /* The encoding marker does not enter any address or checksum
     * calculation. Both APIs still validate the complete record stream. */
    {
        const char bom[]="\xEF\xBB\xBF" ":020000040001F9\r\n:03000200010203F5\n:00000001FF\n";
        const char bad_bom[]="\xEF\xBB\xBF" ":020000040001F9\n:03000200010203F4\n:00000001FF\n";
        const char middle_bom[]=":020000040001F9\n" "\xEF\xBB\xBF" ":03000200010203F5\n:00000001FF\n";
        const char double_bom[]="\xEF\xBB\xBF\xEF\xBB\xBF" ":00000001FF\n";
        const char empty_bom[]="\xEF\xBB\xBF";
        for(unsigned windowed=0;windowed<2u;++windowed){
            uint64_t conflicts=999;mems_hex_image before;
            CHECK(windowed?mems_manager_intel_hex_decode_window((const uint8_t*)bom,sizeof(bom)-1,0x10000,image,present,8,&m,&conflicts):
                mems_manager_intel_hex_decode((const uint8_t*)bom,sizeof(bom)-1,0x10000,image,present,8,&m));
            CHECK(m.data_bytes==3&&m.first_address==0x10002&&m.last_address==0x10004&&image[2]==1&&image[4]==3&&present[2]==1&&!present[7]);
            CHECK(conflicts==(windowed?0u:999u));
            before=m;conflicts=999;
            const char* rejected[]={bad_bom,middle_bom,double_bom,empty_bom};
            for(unsigned k=0;k<sizeof(rejected)/sizeof(rejected[0]);++k){
                const size_t n=strlen(rejected[k]);
                CHECK(!(windowed?mems_manager_intel_hex_decode_window((const uint8_t*)rejected[k],n,0x10000,image,present,8,&m,&conflicts):
                    mems_manager_intel_hex_decode((const uint8_t*)rejected[k],n,0x10000,image,present,8,&m)));
                CHECK(!memcmp(&m,&before,sizeof(m))&&conflicts==999u&&image[2]==1&&present[2]==1);
            }
        }
    }
    const char bad[]=":0100000001FF\n:00000001FF\n";
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)bad,strlen(bad),0,image,present,8,&m));
    const char overlap[]=":0100000001FE\n:0100000001FE\n:00000001FF\n";
    CHECK(!mems_manager_intel_hex_decode((const uint8_t*)overlap,strlen(overlap),0,image,present,8,&m));
    {
        const char window[]=":020000040001F9\n:0400000010111213B6\n:030002001299143C\n:0100030013E9\n:020000040002F8\n:02000000AABB99\n:00000001FF\n";
        uint64_t conflicts=999;mems_hex_image report;
        memset(image,0xCD,sizeof(image));memset(present,0xCD,sizeof(present));
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)window,sizeof(window)-1,0x10001,image,present,4,&report,&conflicts));
        CHECK(report.first_address==0x10001&&report.last_address==0x10004&&report.data_bytes==3&&conflicts==1);
        CHECK(image[0]==0x11&&image[1]==0x12&&image[2]==0xFF&&image[3]==0x14);
        CHECK(present[0]==1&&present[1]==1&&present[2]==0&&present[3]==1&&image[4]==0xCD&&present[4]==0xCD);
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)window,sizeof(window)-1,0x20000,image,present,2,&report,&conflicts));
        CHECK(report.data_bytes==2&&report.first_address==0x20000&&conflicts==0&&image[0]==0xAA&&image[1]==0xBB);
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)window,sizeof(window)-1,0x30000,image,present,2,&report,&conflicts));
        CHECK(!report.data_bytes&&report.first_address==UINT32_MAX&&report.last_address==0&&!conflicts&&image[0]==0xFF&&!present[0]);
        CHECK(!mems_manager_intel_hex_decode((const uint8_t*)window,sizeof(window)-1,0x10001,image,present,4,&report));
        conflicts=999;image[0]=0xCD;present[0]=0xCD;
        CHECK(!mems_manager_intel_hex_decode_window((const uint8_t*)bad,sizeof(bad)-1,0,image,present,8,&report,&conflicts));
        CHECK(conflicts==999&&image[0]==0xCD&&present[0]==0xCD);
        CHECK(!mems_manager_intel_hex_decode_window((const uint8_t*)window,sizeof(window)-1-12,0x10001,image,present,4,&report,&conflicts));
        CHECK(conflicts==999&&image[0]==0xCD&&present[0]==0xCD);
    }
    {
        /* Large caller window, tiny affected span at the top of the
         * 32-bit address space. A conflict stays absent after a repeat. */
        static uint8_t large[65536],coverage[65536];
        const char top[]=":02000004FFFFFC\n:04FFFC001020304061\n:02FFFD00209949\n:01FFFE0030D2\n:00000001FF\n";
        uint64_t conflicts=999;mems_hex_image report;
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)top,sizeof(top)-1,
            0xFFFF0000u,large,coverage,sizeof(large),&report,&conflicts));
        CHECK(report.first_address==0xFFFFFFFCu&&report.last_address==UINT32_MAX&&report.data_bytes==3&&conflicts==1);
        for(size_t i=0;i<sizeof(large)-4u;++i)CHECK(large[i]==0xFFu&&coverage[i]==0);
        CHECK(large[65532]==0x10&&large[65533]==0x20&&large[65534]==0xFF&&large[65535]==0x40);
        CHECK(coverage[65532]==1&&coverage[65533]==1&&!coverage[65534]&&coverage[65535]==1);
        CHECK(mems_manager_intel_hex_decode_window((const uint8_t*)top,sizeof(top)-1,
            0,large,coverage,sizeof(large),&report,&conflicts));
        CHECK(!report.data_bytes&&report.first_address==UINT32_MAX&&report.last_address==0&&!conflicts);
        for(size_t i=0;i<sizeof(large);++i)CHECK(large[i]==0xFFu&&!coverage[i]);
        memset(large,0xCD,sizeof(large));memset(coverage,0xAB,sizeof(coverage));
        conflicts=999;mems_hex_image before=report;
        CHECK(!mems_manager_intel_hex_decode_window((const uint8_t*)top,sizeof(top)-1-12,
            0xFFFF0000u,large,coverage,sizeof(large),&report,&conflicts));
        CHECK(conflicts==999&&!memcmp(&before,&report,sizeof(report)));
        CHECK(!mems_manager_intel_hex_decode((const uint8_t*)top,sizeof(top)-1,
            0xFFFF0000u,large,coverage,sizeof(large),&report));
        CHECK(!memcmp(&before,&report,sizeof(report)));
        for(size_t i=0;i<sizeof(large);++i)CHECK(large[i]==0xCDu&&coverage[i]==0xABu);
        CHECK(!mems_manager_intel_hex_decode_window((const uint8_t*)top,sizeof(top)-1,
            0xFFFF0001u,large,coverage,sizeof(large),&report,&conflicts));
    }
    mems_firmware_header h={0};mems_fw_range range;h.format=MEMS_FW_XF1;h.present=MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE;h.tune_start=0x8700;h.tune_size=2304;
    CHECK(mems_manager_firmware_tune_range(&h,&range)&&range.start==0x8700&&range.end_exclusive==0x9000);
    h.tune_start=UINT32_MAX;CHECK(!mems_manager_firmware_tune_range(&h,&range));
    uint8_t a[]={1,2,3,4,5},z[]={1,8,9,4};mems_fw_diff_run run;
    CHECK(mems_manager_firmware_next_difference(a,5,z,4,0,&run)&&run.start==1&&run.end_exclusive==3);
    CHECK(mems_manager_firmware_next_difference(a,5,z,4,3,&run)&&run.start==4&&run.end_exclusive==5);
    CHECK(!mems_manager_firmware_next_difference(a,5,z,4,5,&run));
    /* Independent byte-by-byte oracle: every six-bit pattern, all
     * lengths 0..6 and every valid or past-end starting offset. */
    for(unsigned pa=0;pa<64u;++pa)for(unsigned pb=0;pb<64u;++pb){
        uint8_t left[6],right[6];
        for(unsigned k=0;k<6u;++k){left[k]=(uint8_t)((pa>>k)&1u);right[k]=(uint8_t)((pb>>k)&1u);}
        for(size_t na=0;na<=6u;++na)for(size_t nb=0;nb<=6u;++nb){
            const size_t extent=na>nb?na:nb;
            bool different[6]={0};
            for(size_t k=0;k<extent;++k)different[k]=k>=na||k>=nb||left[k]!=right[k];
            for(size_t begin=0;begin<=extent+1u;++begin){
                size_t first=begin,last;
                while(first<extent&&!different[first])++first;
                last=first;
                while(last<extent&&different[last])++last;
                mems_fw_diff_run got={UINT64_MAX,UINT64_MAX};
                const bool found=mems_manager_firmware_next_difference(na?left:NULL,na,nb?right:NULL,nb,begin,&got);
                CHECK(found==(first<extent));
                CHECK(first<extent?(got.start==first&&got.end_exclusive==last):
                    (got.start==UINT64_MAX&&got.end_exclusive==UINT64_MAX));
            }
        }
    }
    {
        mems_fw_diff_run untouched={UINT64_MAX,UINT64_MAX};
        CHECK(!mems_manager_firmware_next_difference(NULL,1,z,4,0,&untouched)&&
            untouched.start==UINT64_MAX&&untouched.end_exclusive==UINT64_MAX);
        CHECK(!mems_manager_firmware_next_difference(a,5,z,4,0,NULL));
    }
    CHECK(!mems_manager_firmware_verify_reference(SIZE_MAX,a,5));
    CHECK(!mems_manager_firmware_verify_reference(0,a,5));
    {
        static uint8_t rom[MEMS_FW_2J_ROM_BYTES];
        uint16_t sum=0x1234;bool match=true;
        CHECK(!mems_manager_mems2j_rom_checksum(rom,sizeof(rom)-1,&sum,&match)&&sum==0x1234&&match);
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
        {
            mems_mems19_checksum_report complete,partial;
            CHECK(mems_manager_mems19_rom_checksum(image,sizeof(image),0x4654u,&complete));
            for(unsigned byte=0;byte<256u;++byte){
                image[0x7FFEu]=(uint8_t)byte;
                CHECK(mems_manager_mems19_rom_checksum(image,0x7FFFu,0x4654u,&partial)&&
                    partial.calculated==complete.calculated&&!partial.stored_present&&!partial.matches&&!partial.stored);
            }
        }
        CHECK(!mems_manager_mems19_rom_checksum(NULL,0x8000u,0,&q)&&q.calculated==0x1234u);
        CHECK(!mems_manager_mems19_rom_checksum(image,0x8000u,0,NULL));
    }
    {
        /* Actual KBHBG009 code excerpt, table and parameter layout; rest
         * synthetic, not a purported executable ECU image. */
        static uint8_t rom[0x8000];
        static const uint8_t code[]={
            0x8b,0x41,0x20,0,0,0xdf,0x64,0x47,0x41,0x20,0,0xfc,0xf6,0xdb,7,
            0x8b,0x41,0x24,0,0xf6,0xd1,5,0xa3,0x41,0x24,0,0xf6,
            0xae,0xfd,0xf8,0xc3,1,0xc8,3,0xf8,0x94,0xfa,0xf8,0xac,0xfb,0xfa,0x11,0xf9,
            9,1,0xf8,0x87,0xf9,0x28,0x3e,0xfa,0x88,0xf6,0xfc,0xd3,0xe3,0x8b,0x41,0x24,
            0,0xfc,0xd3,0x22,0xc3,1,0xc6,3,0xfa,0x8b,1,0xfe,0x9f,0xfa,0xd7,5,
            0x71,0xbf,0x82,0x20,3,0x91,0x40,0x82,0x91,0x80,0x82,0xb1,0x4b,0xfb,0xb1,0x42,0xfa,0xa3,0x41,0x22,0,0xfc};
        const size_t off=0x8266u-0x2000u-27u,table=0x3e28u-0x2000u;
        const uint8_t load[]={0xA1,0,0x94,0x40},params[]={6,0,0,0x20,0xFE,0x9F};
        mems_mems19_checksum_contract q,old;
        memset(rom,0,sizeof(rom));
        memcpy(rom+off,code,sizeof(code));memcpy(rom+0x10B9u,load,sizeof(load));
        memcpy(rom+0x7420u,params,sizeof(params));
        for(unsigned i=0;i<256u;++i){
            uint16_t crc=(uint16_t)i;
            for(unsigned j=0;j<8u;++j)crc=(uint16_t)((crc>>1)^((crc&1u)?0xA001u:0u));
            rom[table+2*i]=(uint8_t)crc;rom[table+2*i+1]=(uint8_t)(crc>>8);
        }
        CHECK(mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q)&&q.routine_address==0x8266&&q.table_address==0x3e28&&q.parameter_base==0x9400&&q.seed==0x4b42&&q.first_address==0x2000&&q.stored_address==0x9ffe);
        CHECK(mems_manager_mems19_find_checksum_contract(rom,sizeof(rom)-2,&q));
        old=q;
        CHECK(mems_manager_mems19_find_checksum_contract(rom,sizeof(rom)-1,&q)&&!memcmp(&q,&old,sizeof(q)));
        {
            static uint8_t extended[0x8003u];
            memcpy(extended,rom,sizeof(rom));
            memset(extended+sizeof(rom),0xAE,sizeof(extended)-sizeof(rom));
            CHECK(mems_manager_mems19_find_checksum_contract(extended,sizeof(extended),&q)&&!memcmp(&q,&old,sizeof(q)));
        }
        for(unsigned i=0;i<512u;++i){
            rom[table+i]^=1;
            CHECK(!mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q)&&!memcmp(&q,&old,sizeof(q)));
            rom[table+i]^=1;
        }
        rom[0x7422u]^=1;
        CHECK(!mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q));rom[0x7422u]^=1;
        memcpy(rom+0x5000u,code,sizeof(code));
        CHECK(!mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q));memset(rom+0x5000u,0,sizeof(code));
        const uint8_t extra[]={0xA1,0,0x95,0x40};
        memcpy(rom+0x1000u,extra,sizeof(extra));memcpy(rom+0x7520u,params,sizeof(params));
        CHECK(!mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q));memset(rom+0x1000u,0,sizeof(extra));
        rom[off+27u+60u]=0x52;rom[off+27u+63u]=0x45;
        CHECK(mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q)&&q.seed==0x5245);
        /* Structural evidence ends at 0x9426 (offset 0x7426), before
         * the end of the arithmetic region. Every shorter capture that
         * omits a required byte fails; unrelated missing tail bytes do
         * not prevent recognition. The CRC API retains full coverage. */
        old=q;
        {
            const size_t cuts[]={0,1,0x10B9u,table+511u,off+sizeof(code)-1u,0x7422u,0x7425u};
            for(size_t k=0;k<sizeof(cuts)/sizeof(cuts[0]);++k)
                CHECK(!mems_manager_mems19_find_checksum_contract(rom,cuts[k],&q)&&!memcmp(&q,&old,sizeof(q)));
            for(size_t n=0x7426u;n<=0x742Au;++n)
                CHECK(mems_manager_mems19_find_checksum_contract(rom,n,&q)&&!memcmp(&q,&old,sizeof(q)));
            const size_t longer[]={0x7500u,0x7FFCu,0x7FFDu,0x7FFEu,0x7FFFu,0x8000u};
            for(size_t k=0;k<sizeof(longer)/sizeof(longer[0]);++k)
                CHECK(mems_manager_mems19_find_checksum_contract(rom,longer[k],&q)&&!memcmp(&q,&old,sizeof(q)));
            mems_mems19_checksum_report incomplete={0};
            incomplete.calculated=0x1234;
            CHECK(!mems_manager_mems19_rom_checksum(rom,0x7426u,q.seed,&incomplete)&&incomplete.calculated==0x1234);
            /* A second qualifying candidate observed in the capture
             * remains ambiguous. The result is not an assertion about
             * unseen bytes. */
            memcpy(rom+0x5000u,code,sizeof(code));
            CHECK(!mems_manager_mems19_find_checksum_contract(rom,0x7426u,&q)&&!memcmp(&q,&old,sizeof(q)));
            memset(rom+0x5000u,0,sizeof(code));
            CHECK(mems_manager_mems19_find_checksum_contract(rom,0x7426u,&q)&&!memcmp(&q,&old,sizeof(q)));
        }
        /* The original structural query remains compatible. The stronger
         * inspection requires independent initialization evidence. */
        static uint8_t mask[sizeof(rom)];
        mems_legacy_checksum_inspection inspect,previous;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
        /* A routine that has not passed the strict initialization check
         * cannot establish ambiguity, even if its parameters are ambiguous. */
        memcpy(rom+0x1000u,extra,sizeof(extra));
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
        CHECK(!mems_manager_mems19_find_checksum_contract(rom,sizeof(rom),&q));
        memset(rom+0x1000u,0,sizeof(extra));
        const uint8_t state_read[]={0xA3,1,0xE4,2,0xFC,0xA3,1,0xE6,2,0xFA};
        const uint8_t state_write[]={0xC3,1,0xE4,2,0xFC,0xC3,1,0xE6,2,0xFA};
        const uint8_t initialization[]={0xA3,0x41,0x22,0,0xFC,0xB1,0x4B,0xFB,
            0xB1,0x42,0xFA,0xC3,1,0xE4,2,0xFC,0xC3,1,0xE6,2,0xFA};
        const size_t init=0x42EFu-0x2000u,body=off+27u;
        memcpy(rom+off-10u,state_read,sizeof(state_read));
        memcpy(rom+body+70u,state_write,sizeof(state_write));
        memcpy(rom+init,initialization,sizeof(initialization));
        rom[body+60u]=0x4B;rom[body+63u]=0x42;
        /* A second, unqualified routine with different parameter offsets
         * and two plausible bases must not mask the real CRC contract.
         * All added bytes are synthetic adversarial test data. */
        const size_t decoy=0x5000u;
        const uint8_t extra2[]={0xA1,0,0x96,0x40};
        memcpy(rom+decoy,code,sizeof(code));
        rom[decoy+2]=rom[decoy+9]=0x30;
        rom[decoy+17]=rom[decoy+24]=rom[decoy+27+31]=0x34;
        rom[decoy+27+67]=0x32;
        memcpy(rom+0x1000u,extra,sizeof(extra));
        memcpy(rom+0x1004u,extra2,sizeof(extra2));
        memcpy(rom+0x7530u,params,sizeof(params));
        memcpy(rom+0x7630u,params,sizeof(params));
        mems_mems19_checksum_report checksum;
        /* The preexisting synthetic second parameter pair from the loose
         * recognizer test must not be used by the real routine. */
        memset(rom+0x7520u,0,sizeof(params));
        CHECK(mems_manager_mems19_rom_checksum(rom,sizeof(rom),0x4B42,&checksum));
        rom[0x7FFE]=(uint8_t)checksum.calculated;rom[0x7FFF]=(uint8_t)(checksum.calculated>>8);
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MATCH&&inspect.contract.parameter_base==0x9400);
        memset(rom+decoy,0,sizeof(code));memset(rom+0x1000u,0,8u);
        memset(rom+0x7530u,0,sizeof(params));memset(rom+0x7630u,0,sizeof(params));
        CHECK(mems_manager_mems19_rom_checksum(rom,sizeof(rom),0x4B42,&checksum));
        rom[0x7FFE]=(uint8_t)checksum.calculated;rom[0x7FFF]=(uint8_t)(checksum.calculated>>8);
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MATCH&&
            inspect.contract.seed==0x4B42&&inspect.initialization_address==0x42EF&&
            inspect.calculated_present&&inspect.stored_present&&inspect.calculated==checksum.calculated&&
            inspect.data_bytes_present==0x7FFE&&inspect.first_missing_data==UINT32_MAX);
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,0x7FFE,&inspect)&&inspect.status==MEMS_LEGACY_CSUM_STORED_MISSING&&inspect.calculated_present&&!inspect.stored_present);
        memset(mask,1,sizeof(mask));mask[0]=0;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_DATA_MISSING&&
            !inspect.calculated_present&&inspect.stored_present&&inspect.first_missing_data==0x2000&&inspect.data_bytes_present==0x7FFD);
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2001,rom+1,NULL,sizeof(rom)-1,&inspect)&&inspect.status==MEMS_LEGACY_CSUM_DATA_MISSING&&inspect.first_missing_data==0x2000);
        mask[0]=1;mask[0x7FFF]=0;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_STORED_MISSING&&inspect.calculated_present&&!inspect.stored_present);
        mask[0x7FFF]=1;
        const size_t evidence[]={body,body+21,body+60,body+63,off-10,body+70,table,init,0x10B9u,0x7422u};
        for(size_t i=0;i<sizeof(evidence)/sizeof(evidence[0]);++i){
            mask[evidence[i]]=0;
            CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED&&!inspect.calculated_present&&!inspect.stored_present);
            mask[evidence[i]]=1;
        }
        rom[0]^=1;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MISMATCH&&inspect.calculated_present&&inspect.stored_present);
        rom[0]^=1;
        rom[body+60]^=1;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
        rom[body+60]^=1;
        rom[body+72]^=1;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
        rom[body+72]^=1;
        memcpy(rom+0x1800u,initialization,sizeof(initialization));
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_AMBIGUOUS&&!inspect.calculated_present);
        memset(rom+0x1800u,0,sizeof(initialization));
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MATCH);
        /* Initialization evidence is independent of relative placement.
         * Keep the original routine, seed, RAM addresses and table.
         * These are synthetic relocation tests, not new ECU ROM claims. */
        {
            const size_t after[]={0x7000u,0x7FFEu-sizeof(initialization)};
            for(size_t j=0;j<sizeof(after)/sizeof(after[0]);++j){
                memcpy(rom+after[j],initialization,sizeof(initialization));
                CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_AMBIGUOUS&&!inspect.calculated_present);
                memset(rom+init,0,sizeof(initialization));
                CHECK(mems_manager_mems19_rom_checksum(rom,sizeof(rom),0x4B42,&checksum));
                rom[0x7FFE]=(uint8_t)checksum.calculated;rom[0x7FFF]=(uint8_t)(checksum.calculated>>8);
                CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MATCH&&
                    inspect.initialization_address==0x2000u+after[j]&&inspect.contract.seed==0x4B42&&inspect.contract.routine_address==0x8266);
                mask[after[j]]=0;
                CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
                mask[after[j]]=1;
                memset(rom+after[j],0,sizeof(initialization));
                memcpy(rom+init,initialization,sizeof(initialization));
                CHECK(mems_manager_mems19_rom_checksum(rom,sizeof(rom),0x4B42,&checksum));
                rom[0x7FFE]=(uint8_t)checksum.calculated;rom[0x7FFF]=(uint8_t)(checksum.calculated>>8);
            }
            CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_MATCH&&inspect.initialization_address==0x42EF);
        }
        /* Unqualified coverage values must behave exactly like a hole,
         * never as present, without suppressing a valid stored word. */
        previous=inspect;mask[0]=0;
        mems_legacy_checksum_inspection missing;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&missing));
        CHECK(missing.status==MEMS_LEGACY_CSUM_DATA_MISSING&&missing.stored_present&&!missing.calculated_present);
        for(unsigned v=2;v<256u;++v){
            mask[0]=(uint8_t)v;
            CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect));
            CHECK(inspect.status==missing.status&&inspect.first_missing_data==missing.first_missing_data&&
                inspect.data_bytes_present==missing.data_bytes_present&&inspect.stored_present&&
                inspect.stored==missing.stored&&!inspect.calculated_present);
        }
        mask[0]=1;mask[0x7FFF]=0xFF;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&
            inspect.status==MEMS_LEGACY_CSUM_STORED_MISSING&&inspect.calculated_present&&
            inspect.calculated==previous.calculated&&!inspect.stored_present);
        mask[0x7FFF]=1;
        mask[body]=2;
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,mask,sizeof(rom),&inspect)&&
            inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED&&!inspect.calculated_present);
        mask[body]=1;
        CHECK(!mems_manager_legacy_rom_checksum_inspect(UINT32_MAX,rom,NULL,sizeof(rom),&inspect));
        memset(rom,0xFF,sizeof(rom));
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,sizeof(rom),&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
        CHECK(mems_manager_legacy_rom_checksum_inspect(0x2000,rom,NULL,0x6FFE,&inspect)&&inspect.status==MEMS_LEGACY_CSUM_UNQUALIFIED);
    }
    {
        static uint8_t bytes[0x60010],mask[sizeof(bytes)];
        const uint32_t bases[]={0x2000,0x100000,0x110000,0x110000,0x13c000,0x170000};
        const size_t sizes[]={0x8000,0x20000,0x2a000,0x60000,0x4000,0x8000};
        const uint16_t expected[]={0,0xAA55,0xAA55,0xAA55,0xA5A5,0xC5A5};
        mems_fw_covered_checksum q,old;
        for(unsigned j=0;j<6u;++j){
            uint8_t kind=(uint8_t)(j+1);size_t n=sizes[j];uint32_t base=bases[j];
            memset(bytes,0,n+8);memset(mask,1,n+8);
            if(j==0){
                mems_mems19_checksum_report c;
                CHECK(mems_manager_mems19_rom_checksum(bytes,n,0x4B42,&c));
                bytes[n-2]=(uint8_t)c.calculated;bytes[n-1]=(uint8_t)(c.calculated>>8);
            }else if(j==1){
                bytes[n-2]=0xAA;bytes[n-1]=0x55;
            }else{
                size_t m=j<4?0x410:0x12;uint16_t word=(uint16_t)(expected[j]+1u);
                bytes[m]=bytes[m+1]=0xFF;bytes[n-2]=(uint8_t)(word>>8);bytes[n-1]=(uint8_t)word;
            }
            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&q.calculated&&q.comparison_available&&q.matches&&q.first_missing==UINT32_MAX&&q.present_bytes==n);
            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,NULL,n,0x4B42,&q)&&q.matches);
            /* The region really is followed by eight allocated bytes.
             * Check all six fixed layouts, odd/even capture lengths and
             * unrelated suffix values, on both matching and mismatching
             * images. The covered API is the independent addressed path. */
            {
                for(unsigned corrupt=0;corrupt<2u;++corrupt){
                    if(corrupt)bytes[0]^=1u;
                    mems_fw_covered_checksum baseline;
                    CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,NULL,n,0x4B42,&baseline));
                    CHECK(baseline.calculated&&baseline.comparison_available&&baseline.matches==!corrupt);
                    for(unsigned tail=0;tail<3u;++tail){
                        memset(bytes+n,tail==0u?0:tail==1u?0xFF:0xA5,8);
                        for(size_t extra=0;extra<=8u;++extra){
                            mems_fw_covered_checksum wide;
                            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,NULL,n+extra,0x4B42,&wide));
                            CHECK(!memcmp(&wide,&baseline,sizeof(wide)));
                            if(j==0u){
                                mems_mems19_checksum_report direct;
                                CHECK(mems_manager_mems19_rom_checksum(bytes,n+extra,0x4B42,&direct));
                                CHECK(direct.calculated==baseline.calculated_value&&direct.stored_present&&
                                      direct.stored==baseline.expected_or_stored&&direct.matches==baseline.matches);
                            }else if(j==1u){
                                uint16_t sum;bool match;
                                CHECK(mems_manager_mems2j_rom_checksum(bytes,n+extra,&sum,&match));
                                CHECK(sum==baseline.calculated_value&&match==baseline.matches);
                            }else{
                                mems_mems3_checksum_report direct;
                                CHECK(mems_manager_mems3_region_checksum((uint8_t)(j-1u),bytes,n+extra,&direct));
                                CHECK(direct.raw_sum==baseline.raw_sum&&direct.normalized_sum==baseline.calculated_value&&
                                      direct.expected_sum==baseline.expected_or_stored&&direct.verification_word==baseline.verification_word&&
                                      direct.marker_valid==baseline.marker_valid&&direct.matches==baseline.matches);
                            }
                        }
                    }
                    if(corrupt)bytes[0]^=1u;
                }
                /* The caller must still provide the entire arithmetic
                 * domain; an actual missing last data byte cannot pass. */
                if(j==0u){
                    mems_mems19_checksum_report direct={0};
                    CHECK(!mems_manager_mems19_rom_checksum(bytes,n-3u,0x4B42,&direct));
                    CHECK(mems_manager_mems19_rom_checksum(bytes,n-2u,0x4B42,&direct)&&!direct.stored_present&&!direct.matches);
                }else if(j==1u){
                    uint16_t sum=0x1234;bool match=true;
                    CHECK(!mems_manager_mems2j_rom_checksum(bytes,n-1u,&sum,&match)&&sum==0x1234&&match);
                }else{
                    mems_mems3_checksum_report direct={0};
                    CHECK(!mems_manager_mems3_region_checksum((uint8_t)(j-1u),bytes,n-1u,&direct));
                }
            }
            mask[0]=0;
            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&!q.calculated&&!q.matches&&q.first_missing==base&&q.present_bytes==n-1);
            CHECK(!q.comparison_available);
            if(j==0){
                CHECK(q.expected_or_stored==(uint16_t)(bytes[n-2]|((uint16_t)bytes[n-1]<<8)));
            }else{
                CHECK(q.expected_or_stored==expected[j]);
                if(j>=2){
                    size_t m=j<4?0x410u:0x12u;
                    CHECK(q.marker_valid&&q.verification_word==0xFFFFu);
                    bytes[m]=0x5A;bytes[m+1]=0xA5;
                    CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&!q.calculated&&!q.comparison_available&&q.marker_valid&&q.verification_word==0x5AA5u);
                    bytes[m]=0x12;bytes[m+1]=0x34;
                    CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&!q.calculated&&!q.comparison_available&&!q.marker_valid&&q.verification_word==0x1234u);
                    mask[m+1]=0;
                    CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&!q.calculated&&!q.marker_valid&&!q.verification_word&&q.expected_or_stored==expected[j]);
                    mask[m+1]=1;bytes[m]=bytes[m+1]=0xFF;
                }
            }
            mask[0]=1;mask[n-1]=0;
            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,mask,n,0x4B42,&q)&&q.calculated==(j==0)&&!q.comparison_available&&!q.matches&&q.first_missing==base+n-1);
            CHECK(mems_manager_firmware_check_covered_region(kind,base,bytes,NULL,n-2,0x4B42,&q)&&q.calculated==(j==0)&&!q.comparison_available&&!q.matches);
            CHECK(mems_manager_firmware_check_covered_region(kind,base+1,bytes+1,NULL,n-1,0x4B42,&q)&&!q.calculated&&q.first_missing==base);
            memmove(bytes+4,bytes,n);memset(mask,1,n+4);
            CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+4,0x4B42,&q)&&q.matches);
            bytes[4]^=1;
            CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+4,0x4B42,&q)&&q.calculated&&!q.matches);
            old=q;mask[0]=2;mask[n+4]=3;
            CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+5,0x4B42,&q)&&!memcmp(&q,&old,sizeof(q)));
            /* The same coverage report for an absent or malformed mask
             * byte in any family. The reference/marker survives if its
             * own coverage is valid. Test representatives of every
             * nonbinary value range; no full-mask scan is needed. */
            mask[4]=0;
            mems_fw_covered_checksum missing;
            CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+5,0x4B42,&missing));
            CHECK(!missing.calculated&&!missing.comparison_available&&missing.first_missing==base&&missing.present_bytes==n-1);
            const uint8_t invalid_masks[]={2,3,127,128,255};
            for(size_t k=0;k<sizeof(invalid_masks);++k){
                mask[4]=invalid_masks[k];
                CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+5,0x4B42,&q)&&!memcmp(&q,&missing,sizeof(q)));
            }
            mask[4]=1;
            mask[n+3]=255;
            CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+5,0x4B42,&q)&&
                q.calculated==(j==0)&&!q.comparison_available&&!q.matches&&q.first_missing==base+n-1);
            mask[n+3]=1;
            if(j>=2u){
                const size_t marker=4u+(j<4u?0x410u:0x12u);
                mask[marker]=2;
                CHECK(mems_manager_firmware_check_covered_region(kind,base-4,bytes,mask,n+5,0x4B42,&q)&&
                    !q.calculated&&!q.comparison_available&&!q.marker_valid&&q.expected_or_stored==expected[j]&&
                    q.first_missing==base+marker-4u);
                mask[marker]=1;
            }
            CHECK(!mems_manager_firmware_check_covered_region(kind,UINT32_MAX,bytes,NULL,n,0x4B42,&q));
        }
    }
    {
        /* Actual code excerpts and table operands from two 80196 variants;
         * only the named fixture bytes are real, the surrounding image
         * is deliberately synthetic. This test never accesses an ECU. */
        static uint8_t rom[0xA000u];
        static const uint8_t early_selector[]={
            0x99,0xDC,0x47,0xD7,0x0C,0x71,0xF7,0x9A,0xA0,0x48,0x3C,0xB0,0x46,0x4E,
            0xB1,0x31,0x46,0xF0,0x51,8,0x9A,0,0xDF,0x0E,0xC7,1,0x8B,0xC0,0x47,
            0xB0,0x4E,0x46,0xA0,0x48,0x3C,0x71,0xF7,0x9A,0xF0,0x51,8,0x9A};
        static const uint8_t early_word[]={
            0x99,0x7F,0x47,0xD9,0x2C,0xA0,0x48,0x3C,0x71,0xF7,0x9A,0x19,1,0x47,
            0xAC,0x47,0x4C,0xB3,1,0x8B,0xC0,0x3A,9,8,0x3A,0x64,0x4C,0x3A,
            0x89,0x20,0,0x3A,0xD3,0x0F,0xA2,0x3A,0x3A,0xB0,0x3A,0x1C,0xEF,
            0xCE,0,0x91,4,0x9A,0xB0,0x3B,0x4B,0xF0,0x51,8};
        const size_t se=0x2EE2u-0x2000u,we=0x2FBBu-0x2000u;
        mems_mode4_word_read_contract q,old;
        memset(rom,0,sizeof(rom));
        memcpy(rom+se,early_selector,sizeof(early_selector));memcpy(rom+we,early_word,sizeof(early_word));
        CHECK(mems_manager_mode4_find_word_read_contract(rom,sizeof(rom),&q)&&q.style==1&&q.selector_handler==0x2EE2&&q.selector_store==0x2EFA&&q.word_handler==0x2FBB&&q.block_storage==0xC08B&&q.minimum_word_address==0x20&&q.block_bytes==256&&q.selector_command==0xDC&&q.last_word_command==0x7F&&!q.command_row&&!q.state_row);
        old=q;
        for(size_t i=0;i<sizeof(early_selector);++i){
            rom[se+i]^=1;CHECK(!mems_manager_mode4_find_word_read_contract(rom,sizeof(rom),&q)&&!memcmp(&q,&old,sizeof(q)));rom[se+i]^=1;
        }
        for(size_t i=0;i<sizeof(early_word);++i){
            rom[we+i]^=1;CHECK(!mems_manager_mode4_find_word_read_contract(rom,sizeof(rom),&q));rom[we+i]^=1;
        }
        CHECK(!mems_manager_mode4_find_word_read_contract(rom,we+sizeof(early_word)-1,&q));
        memcpy(rom+se+0x1000u,early_selector,sizeof(early_selector));memcpy(rom+we+0x1000u,early_word,sizeof(early_word));
        CHECK(!mems_manager_mode4_find_word_read_contract(rom,sizeof(rom),&q));
        memset(rom,0,sizeof(rom));
        static const uint8_t word[]={1,2,0x81,0x82,0x40,0xC0,
            0x19,1,0x69,0xAC,0x69,0xFA,0xB3,1,0x63,1,0xFC,9,8,0xFC,0x64,0xFA,0xFC,
            0x89,0x1A,0,0xFC,0xD3,0x0C,0xA2,0xFC,0xF8,0x91,0x10,0x7A,0xB0,0xF9,
            0xE7,0xE7,0xB0,0xE9,0xF0};
        static const uint8_t selector[]={0xB1,8,0x67,0xB1,0x0D,0x9F,0xF0};
        static const uint8_t store[]={0x30,0x7D,0x0A,0x71,0xFE,0x7D,0xC7,1,0x63,1,0xE9};
        static const uint8_t state[]={8,8,0xBE,0x54,10,10,0xD5,0x54};
        static const uint8_t dispatch[]={0x7F,0,0x73,0x50,0xC7,0xC7,0x97,0x50,0xF2,0xF2,0xA3,0x50,0xDC,0xDC,0xB1,0x50};
        const size_t w=0x506Du-0x2000u,d=0x50B1u-0x2000u,s=0x54BEu-0x2000u,
            st=0x577Cu-0x2000u,dt=0x57A0u-0x2000u;
        memcpy(rom+w,word,sizeof(word));memcpy(rom+d,selector,sizeof(selector));
        memcpy(rom+s,store,sizeof(store));memcpy(rom+st,state,sizeof(state));memcpy(rom+dt,dispatch,sizeof(dispatch));
        CHECK(mems_manager_mode4_find_word_read_contract(rom,0x8000,&q)&&q.style==2&&q.word_handler==0x5073&&q.selector_handler==0x50B1&&q.selector_store==0x54BE&&q.block_storage==0x163&&q.command_row==0x57A0&&q.state_row==0x577C&&q.minimum_word_address==0x1A&&q.block_bytes==256);
        CHECK(mems_manager_mode4_find_word_read_contract(rom,0x7FFE,&q));
        old=q;
        const size_t corrupt[]={w,w+6,w+9,w+14,w+18,w+23,w+24,w+29,w+41,d,d+1,d+4,s+4,s+6,s+8,st,st+4,dt,dt+1,dt+8,dt+12};
        for(size_t i=0;i<sizeof(corrupt)/sizeof(corrupt[0]);++i){
            rom[corrupt[i]]^=1;CHECK(!mems_manager_mode4_find_word_read_contract(rom,0x8000,&q)&&!memcmp(&q,&old,sizeof(q)));rom[corrupt[i]]^=1;
        }
        CHECK(!mems_manager_mode4_find_word_read_contract(rom,dt+sizeof(dispatch)-1,&q));
        memcpy(rom+st-8,state,sizeof(state));CHECK(!mems_manager_mode4_find_word_read_contract(rom,0x8000,&q));memset(rom+st-8,0,sizeof(state));
        CHECK(mems_manager_mode4_find_word_read_contract(rom,0x8000,&q));
        {
            static uint8_t extended[0xE100u];
            memcpy(extended,rom,sizeof(rom));
            /* Valid-looking duplicate dispatch beyond the representable
             * address space must not produce ambiguity or wraparound. */
            memcpy(extended+0xE010u,dispatch,sizeof(dispatch));
            old=q;
            CHECK(mems_manager_mode4_find_word_read_contract(extended,0xE000u,&q)&&!memcmp(&q,&old,sizeof(q)));
            CHECK(mems_manager_mode4_find_word_read_contract(extended,sizeof(extended),&q)&&!memcmp(&q,&old,sizeof(q)));
        }
        CHECK(!mems_manager_mode4_find_word_read_contract(NULL,0x8000,&q));
    }
    {
        /* Real reset/register/RAM prefixes from two NA ROMs. Synthetic
         * surrounding image; no claim that an ECU executed these tests. */
        static uint8_t rom[0x8000],mask[sizeof(rom)];
        static const uint8_t reset[]={0xB1,0x1E,0x0A,0xB1,0xE1,0x0A,0xE7,0xCB,7};
        static const uint8_t na[]={0xA1,0x55,0x55,0x1A,0xA1,0xAA,0xAA,0x1C,0x89,0x55,0x55,0x1A,0xD7,0x3B,
            0x89,0xAA,0xAA,0x1C,0xD7,0x35,0xA1,0xAA,0xAA,0x1A,0xA1,0x55,0x55,0x1C,
            0x89,0xAA,0xAA,0x1A,0xD7,0x27,0x89,0x55,0x55,0x1C,0xD7,0x21,
            0xB1,0x55,0x1C,0xA1,0x1E,0,0x1A,0x89,0,2,0x1A,0xDF,5,0xC6,0x1B,0x1C,0x27,0xF5,
            0xA1,0x1E,0,0x1A,0x89,0,2,0x1A,0xDF,6,0x9A,0x1B,0x1C,0xDF,0xF5};
        const uint8_t sig[]={0x45,0x59,0x21,0x53};
        mems_legacy_startup_observation q,old;
        memcpy(rom+0x80,reset,sizeof(reset));memcpy(rom+0x854,na,sizeof(na));
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&q.reset_target==0x2854&&
            q.register_test_address==0x2854&&q.ram_test_address==0x287C&&q.ram_first==0x1E&&q.ram_end_exclusive==0x200&&
            q.flags==(MEMS_START_RESET_VECTOR|MEMS_START_SIGNATURE_PRESENT|MEMS_START_REGISTER_TEST_CODE|MEMS_START_RAM_TEST_CODE));
        rom[0x854+40+8]=0xFF;rom[0x854+40+9]=1;rom[0x854+40+23]=0xFF;rom[0x854+40+24]=1;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&q.ram_end_exclusive==0x1FF);
        rom[0x854+40+23]=0;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&!(q.flags&MEMS_START_RAM_TEST_CODE)&&(q.flags&MEMS_START_REGISTER_TEST_CODE));
        CHECK(mems_manager_legacy_startup_inspect(0x4000,sig,NULL,sizeof(sig),&q)&&q.flags==(MEMS_START_SIGNATURE_PRESENT|MEMS_START_SIGNATURE_MATCH)&&!memcmp(q.signature,sig,4));
        memset(mask,1,sizeof(mask));mask[0x80]=0;memcpy(rom+0x2000,sig,4);
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&q.flags==(MEMS_START_SIGNATURE_PRESENT|MEMS_START_SIGNATURE_MATCH));
        mask[0x2002]=0;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&q.flags==0);
        old=q;mask[0]=2;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&!memcmp(&q,&old,sizeof(q)));
        mask[0x2002]=1;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&q.flags==(MEMS_START_SIGNATURE_PRESENT|MEMS_START_SIGNATURE_MATCH));
        mask[0x80]=2;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&q.flags==(MEMS_START_SIGNATURE_PRESENT|MEMS_START_SIGNATURE_MATCH));
        mask[0x2002]=2;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,sizeof(rom),&q)&&q.flags==0);
        CHECK(!mems_manager_legacy_startup_inspect(UINT32_MAX,rom,NULL,sizeof(rom),&q));
    }
    {
        /* Actual instruction excerpts from archived 1.3 and Turbo ROMs;
         * only these excerpts are real. No ECU communication. */
        static uint8_t rom[0xC000],mask[sizeof(rom)];
        static const uint8_t reset13[]={0xB1,0x1E,0x0A,0xB1,0xE1,0x0A,0xE7,0x60,7};
        static const uint8_t prefix13[]={0xA1,0,1,0x18,0xB1,0x0E,0x1A,0xC7,1,0x80,2,0x1A,
        0xB1,0x0E,0x1A,0xC7,1,0x81,2,0x1A,0xB1,4,0x1A,0xC7,1,0x82,2,0x1A,
        0xB1,0x0B,0x1A,0xC7,1,0x83,2,0x1A,0xB1,0x30,0x1A,0xC7,1,0x84,2,0x1A,
        0xB1,0x3F,0x1A,0xC7,1,0x85,2,0x1A,0xEF,0x8B,3};
        static const uint8_t after13[]={0x51,1,0x98,0,0xDF,7,0xA3,1,4,0x40,0x1C,0xE3,0x1C};
        static const uint8_t code13[]={
        0xA1,0,0x40,0x1A,0xA2,0x1B,0x1C,0x89,0x45,0x59,0x1C,0xD7,0x0E,
        0xA2,0x1A,0x1C,0x89,0x21,0x53,0x1C,0xD7,5,0x91,1,0x98,0x20,3,0x71,0xFE,0x98,0xF0};
        static const uint8_t sig[]={0x45,0x59,0x21,0x53};
        mems_legacy_startup_observation q;
        memcpy(rom+0x80,reset13,sizeof(reset13));memcpy(rom+0x7E9,prefix13,sizeof(prefix13));
        memcpy(rom+0x820,after13,sizeof(after13));memcpy(rom+0xBAB,code13,sizeof(code13));
        memcpy(rom+0x2000,sig,sizeof(sig));
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,0xA000,&q)&&q.reset_target==0x27E9&&
            q.signature_check_address==0x2BAB&&q.flags==(MEMS_START_RESET_VECTOR|MEMS_START_SIGNATURE_PRESENT|MEMS_START_SIGNATURE_MATCH|MEMS_START_SIGNATURE_CHECK_CODE));
        rom[0x2000]^=1;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,0xA000,&q)&&
            (q.flags&MEMS_START_SIGNATURE_CHECK_CODE)&&!(q.flags&MEMS_START_SIGNATURE_MATCH));
        rom[0x2000]^=1;memset(mask,1,sizeof(mask));mask[0xBAB]=0;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,mask,0xA000,&q)&&
            (q.flags&MEMS_START_SIGNATURE_MATCH)&&!(q.flags&MEMS_START_SIGNATURE_CHECK_CODE));
        memset(rom,0,sizeof(rom));
        static const uint8_t reset_t[]={0xB1,0x1E,0x0A,0xB1,0xE1,0x0A,0xE7,0x5E,0x16};
        static const uint8_t start_t[]={0xA1,0,1,0x18,0xEF,0x74,0xF6};
        static const uint8_t dispatch_t[]={0xEF,0x13,0};
        static const uint8_t guard_t[]={0x99,0,8,0xDF,1,0xF0};
        static const uint8_t reg_t[]={
        0xA1,0x55,0x55,0x1A,0xA1,0xAA,0xAA,0x1C,0x89,0x55,0x55,0x1A,0xD7,0x48,
        0x89,0xAA,0xAA,0x1C,0xD7,0x42,0xA1,0xAA,0xAA,0x1A,0xA1,0x55,0x55,0x1C,
        0x89,0xAA,0xAA,0x1A,0xD7,0x34,0x89,0x55,0x55,0x1C,0xD7,0x2E};
        static const uint8_t ram_t[]={0xB1,0x55,0x1C,0xB1,0xAA,0x1D,0xA1,0x1E,0,0x1A,
        0xC6,0x1B,0x1C,0x89,0x24,0,0x1A,0xD7,0xF7,0xA1,0x1E,0,0x1A,
        0x9A,0x1B,0x1C,0xD7,0x12,0x89,0x24,0,0x1A,0xD7,0xF5};
        memcpy(rom+0x80,reset_t,sizeof(reset_t));memcpy(rom+0x16E7,start_t,sizeof(start_t));
        memcpy(rom+0xD62,dispatch_t,sizeof(dispatch_t));memcpy(rom+0xD78,guard_t,sizeof(guard_t));
        memcpy(rom+0xD7E,reg_t,sizeof(reg_t));memcpy(rom+0xDA6,ram_t,sizeof(ram_t));
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&q.reset_target==0x36E7&&
            q.register_test_address==0x2D7E&&q.ram_test_address==0x2DA6&&q.ram_first==0x1E&&q.ram_end_exclusive==0x24&&
            (q.flags&MEMS_START_RAM_TEST_CODE)&&(q.flags&MEMS_START_REGISTER_TEST_CODE));
        rom[0xD78]^=1;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&!(q.flags&MEMS_START_REGISTER_TEST_CODE)&&!(q.flags&MEMS_START_RAM_TEST_CODE));
        rom[0xD78]^=1;rom[0xDA6]^=1;
        CHECK(mems_manager_legacy_startup_inspect(0x2000,rom,NULL,sizeof(rom),&q)&&(q.flags&MEMS_START_REGISTER_TEST_CODE)&&!(q.flags&MEMS_START_RAM_TEST_CODE));
    }
    {
        /* Synthetic EEPROM words, not purported ECU dumps. Independent
         * expected residues are derived from the observed arithmetic. */
        uint16_t page[18]={0xFFFFu,0xAAAAu,0x1234u,0xFFFFu};
        page[17]=0x4323u;
        mems_legacy_eeprom_checksum_report q,old;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,page,18,&q)&&
            q.sum_without_stored==0xBCDDu&&q.calculated==0x4323u&&q.stored==0x4323u&&q.matches&&!q.raw_residue);
        page[0]=0;page[1]=0xFFFFu;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,page,18,&q)&&q.matches&&q.raw_residue==0x5555u);
        page[1]=0xAAAAu;page[2]^=1u;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,page,18,&q)&&!q.matches&&q.raw_residue==1u);
        uint16_t record[12]={0xA555u,0x1234u};
        record[11]=0x4877u;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_RECORD12,record,12,&q)&&
            q.sum_without_stored==0xB789u&&q.calculated==0x4877u&&q.matches&&!q.raw_residue);
        record[0]=0xAA55u;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_RECORD12,record,12,&q)&&
            !q.matches&&q.calculated==0x4377u&&q.raw_residue==0x0500u);
        record[11]=0x4377u;
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_RECORD12,record,12,&q)&&q.matches&&!q.raw_residue);
        old=q;
        CHECK(!mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_RECORD12,record,11,&q)&&!memcmp(&q,&old,sizeof(q)));
        CHECK(!mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,page,2,&q)&&!memcmp(&q,&old,sizeof(q)));
        CHECK(!mems_manager_legacy_eeprom_checksum(0,page,18,&q)&&!memcmp(&q,&old,sizeof(q)));
        CHECK(!mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,NULL,18,&q)&&!memcmp(&q,&old,sizeof(q)));
        CHECK(!mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,page,18,NULL));
        /* Modulo arithmetic, independent of firmware and all 16-bit
         * payload values; compare known additive inverse identities. */
        uint16_t minimal[3]={0,0xAAAAu,0x5556u};
        CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_PAGE_AAAA,minimal,3,&q)&&q.matches);
        for(unsigned v=0;v<=65535u;++v){
            record[0]=(uint16_t)v;record[1]=0;
            record[11]=(uint16_t)(65536u-v);
            CHECK(mems_manager_legacy_eeprom_checksum(MEMS_EEPROM_RECORD12,record,12,&q)&&q.matches&&!q.raw_residue);
        }
    }
    printf("FIRMWARE_ANALYSIS %u/%u\n",checks-failures,checks);return failures?1:0;
}
