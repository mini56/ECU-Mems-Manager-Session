#include "firmware_analysis.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
bool mems_manager_decode_unsigned(const uint8_t* bytes,size_t width,uint8_t endian,uint64_t* out)
{
    uint64_t v=0;
    if(!bytes||!out||!width||width>8||(endian!=1&&endian!=2))return false;
    for(size_t i=0;i<width;++i)v=(v<<8)|bytes[endian==2?i:width-1-i];
    *out=v;return true;
}
bool mems_manager_decode_signed(const uint8_t* bytes,size_t width,uint8_t endian,int64_t* out)
{
    uint64_t v,mask,sign;int64_t result;
    if(!out||!mems_manager_decode_unsigned(bytes,width,endian,&v))return false;
    sign=UINT64_C(1)<<(width*8-1);
    mask=width==8?UINT64_MAX:(UINT64_C(1)<<(width*8))-1;
    if(v&sign)result=-1-(int64_t)((~v)&mask);
    else result=(int64_t)v;
    *out=result;return true;
}
bool mems_manager_scale_value(double raw,double scale,double offset,double* out)
{
    if(!out||!isfinite(raw)||!isfinite(scale)||!isfinite(offset))return false;
    double v=raw*scale+offset;if(!isfinite(v))return false;*out=v;return true;
}
static int nibble(uint8_t c)
{
    if(c>='0'&&c<='9')return c-'0';
    if(c>='A'&&c<='F')return c-'A'+10;
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
static bool hexbyte(const uint8_t* p,uint8_t* out)
{
    int a=nibble(p[0]),b=nibble(p[1]);if(a<0||b<0)return false;*out=(uint8_t)(a*16+b);return true;
}
bool mems_manager_intel_hex_decode(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out)
{
    uint8_t* data=NULL,*mask=NULL;bool ok=false,eof=false;
    uint64_t upper=0;size_t p=0;mems_hex_image r={UINT32_MAX,0,0};
    if(!text||!length||!image||!present||!out||!capacity||capacity>MEMS_FW_MAX_FILE_BYTES||
       (uint64_t)base+capacity>UINT64_C(0x100000000))return false;
    data=(uint8_t*)malloc(capacity);mask=(uint8_t*)calloc(capacity,1);
    if(!data||!mask)goto done;
    memset(data,0xFF,capacity);
    while(p<length){
        size_t start=p;uint8_t rec[260],sum=0;
        while(p<length&&text[p]!='\r'&&text[p]!='\n')++p;
        size_t n=p-start;
        if(p<length&&text[p]=='\r')++p;
        if(p<length&&text[p]=='\n')++p;
        if(!n)continue;
        if(eof||text[start]!=':'||n<11||n>521||!(n&1))goto done;
        size_t count=(n-1)/2;
        for(size_t i=0;i<count;++i){if(!hexbyte(text+start+1+2*i,&rec[i]))goto done;sum=(uint8_t)(sum+rec[i]);}
        unsigned bytes=rec[0],addr=((unsigned)rec[1]<<8)|rec[2],type=rec[3];
        if(count!=bytes+5u||sum)goto done;
        if(type==0){
            uint64_t first=upper+addr,end=first+bytes;
            if((unsigned)addr+bytes>65536u||end>UINT64_C(0x100000000)||first<base||end>(uint64_t)base+capacity)goto done;
            for(unsigned i=0;i<bytes;++i){size_t off=(size_t)(first-base+i);if(mask[off])goto done;mask[off]=1;data[off]=rec[4+i];}
            if(bytes){if(first<r.first_address)r.first_address=(uint32_t)first;if(end-1>r.last_address)r.last_address=(uint32_t)(end-1);r.data_bytes+=bytes;}
        }else if(type==1){if(bytes||addr)goto done;eof=true;}
        else if(type==2||type==4){if(bytes!=2||addr)goto done;upper=(uint64_t)(((unsigned)rec[4]<<8)|rec[5])<<(type==2?4:16);}
        else if(type==3||type==5){if(bytes!=4||addr)goto done;/* execution start metadata deliberately ignored */}
        else goto done;
    }
    if(!eof||!r.data_bytes)goto done;
    memcpy(image,data,capacity);memcpy(present,mask,capacity);*out=r;ok=true;
done:
    free(data);free(mask);return ok;
}
bool mems_manager_firmware_tune_range(const mems_firmware_header* h,mems_fw_range* out)
{
    if(!h||!out||(h->format!=MEMS_FW_XF1&&h->format!=MEMS_FW_XF3)||
       (h->present&(MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE))!=(MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE)||!h->tune_size)return false;
    uint64_t end=(uint64_t)h->tune_start+h->tune_size;
    if(end>UINT64_C(0x100000000))return false;
    mems_fw_range r={h->tune_start,end};*out=r;return true;
}
static bool differs(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,size_t i)
{return i>=na||i>=nb||a[i]!=b[i];}
bool mems_manager_firmware_next_difference(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,size_t start,mems_fw_diff_run* out)
{
    size_t extent=na>nb?na:nb,i=start;
    if(!out||(!a&&na)||(!b&&nb)||start>=extent)return false;
    while(i<extent&&!differs(a,na,b,nb,i))++i;
    if(i==extent)return false;
    mems_fw_diff_run r={i,0};
    while(i<extent&&differs(a,na,b,nb,i))++i;
    r.end_exclusive=i;*out=r;return true;
}
bool mems_manager_firmware_verify_reference(size_t index,const uint8_t* bytes,size_t length)
{
    mems_firmware_file r;char digest[65];
    return mems_manager_firmware_file_at(index,&r)&&r.bytes==(uint64_t)length&&
        mems_manager_firmware_sha256(bytes,length,digest)&&!memcmp(digest,r.sha256,65);
}

bool mems_manager_mems2j_rom_checksum(const uint8_t* image,size_t length,
    uint16_t* checksum,bool* matches)
{
    uint16_t sum=0;
    if(!image||!checksum||!matches||length!=MEMS_FW_2J_ROM_BYTES)return false;
    for(size_t i=0;i<length;i+=2u){
        const uint16_t word=(uint16_t)(((uint16_t)image[i]<<8)|image[i+1]);
        sum=(uint16_t)(sum+word);
    }
    *checksum=sum;*matches=sum==0xAA55u;
    return true;
}

bool mems_manager_mems3_region_checksum(uint8_t region,const uint8_t* image,size_t length,
    mems_mems3_checksum_report* out)
{
    size_t size,marker;
    uint16_t expected;
    mems_mems3_checksum_report r={0};
    switch(region){
    case MEMS_FW_MEMS3_EU3_FIRMWARE: size=0x2A000u;marker=0x410u;expected=0xAA55u;break;
    case MEMS_FW_MEMS3_EU4_FIRMWARE: size=0x60000u;marker=0x410u;expected=0xAA55u;break;
    case MEMS_FW_MEMS3_EU3_MAP: size=0x4000u;marker=0x12u;expected=0xA5A5u;break;
    case MEMS_FW_MEMS3_EU4_MAP: size=0x8000u;marker=0x12u;expected=0xC5A5u;break;
    default:return false;
    }
    if(!image||!out||length!=size)return false;
    for(size_t i=0;i<size;i+=2u){
        const uint16_t word=(uint16_t)(((uint16_t)image[i]<<8)|image[i+1]);
        r.raw_sum=(uint16_t)(r.raw_sum+word);
    }
    r.verification_word=(uint16_t)(((uint16_t)image[marker]<<8)|image[marker+1]);
    r.expected_sum=expected;
    r.normalized_sum=(uint16_t)((uint32_t)r.raw_sum+0xFFFFu-r.verification_word);
    r.marker_valid=r.verification_word==0xFFFFu||r.verification_word==0x5AA5u;
    r.matches=r.marker_valid&&r.normalized_sum==expected;
    r.marked_verified=r.verification_word==0x5AA5u;
    *out=r;
    return true;
}

bool mems_manager_mems19_rom_checksum(const uint8_t* image,size_t length,uint16_t qualified_seed,
    mems_mems19_checksum_report* out)
{
    mems_mems19_checksum_report r={0};
    uint16_t crc=qualified_seed;
    if(!image||!out||(length!=0x7FFEu&&length!=0x8000u))return false;
    for(size_t i=0;i<0x7FFEu;++i){
        crc^=image[i];
        for(unsigned j=0;j<8u;++j)
            crc=(uint16_t)((crc>>1)^((crc&1u)?0xA001u:0u));
    }
    r.calculated=crc;
    if(length==0x8000u){
        r.stored_present=true;
        r.stored=(uint16_t)(image[0x7FFEu]|((uint16_t)image[0x7FFFu]<<8));
        r.matches=r.stored==crc;
    }
    *out=r;
    return true;
}

/* The exact 97-byte code shape is grounded in the archived 80196 ASM and
 * binaries. Only operands with independently observed variation are masked.
 * The loop uses a 512-byte little-endian CRC table at the embedded address. */
static bool crc_shape(const uint8_t* p,const int16_t* pattern,size_t n)
{
    for(size_t i=0;i<n;++i)if(pattern[i]>=0&&p[i]!=(uint8_t)pattern[i])return false;
    return true;
}
static uint16_t crc_le16(const uint8_t* p)
{return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static bool crc_table_matches(const uint8_t* image,uint16_t address)
{
    if(address<0x2000u||address>0x9DFEu)return false;
    const uint8_t* table=image+(address-0x2000u);
    for(unsigned i=0;i<256u;++i){
        uint16_t crc=(uint16_t)i;
        for(unsigned j=0;j<8u;++j)crc=(uint16_t)((crc>>1)^((crc&1u)?0xA001u:0u));
        if(crc_le16(table+2u*i)!=crc)return false;
    }
    return true;
}
bool mems_manager_mems19_find_checksum_contract(const uint8_t* image,size_t length,
    mems_mems19_checksum_contract* out)
{
    static const int16_t loop[]={
        0xae,0xfd,0xf8,0xc3,1,0xc8,3,0xf8,0x94,0xfa,0xf8,0xac,0xfb,0xfa,0x11,0xf9,
        9,1,0xf8,0x87,0xf9,-1,-1,0xfa,0x88,0xf6,0xfc,0xd3,0xe3,0x8b,0x41,-1,
        0,0xfc,0xd3,0x22,0xc3,1,0xc6,3,0xfa,0x8b,1,0xfe,0x9f,0xfa,0xd7,5,
        0x71,-1,-1,0x20,3,0x91,-1,-1,0x91,-1,-1,0xb1,-1,0xfb,0xb1,-1,0xfa,0xa3,0x41,-1,0,0xfc};
    static const int16_t before[]={
        0x8b,0x41,-1,0,0,0xdf,0x64,0x47,0x41,-1,0,0xfc,0xf6,0xdb,7,
        0x8b,0x41,-1,0,0xf6,0xd1,5,0xa3,0x41,-1,0,0xf6};
    mems_mems19_checksum_contract r={0};
    bool found=false;
    if(!image||!out||(length!=0x7FFEu&&length!=0x8000u))return false;
    /* Do not inspect the stored CRC as if it were code or parameters. */
    const size_t n=0x7FFEu;
    for(size_t i=sizeof(before)/sizeof(before[0]);i+sizeof(loop)/sizeof(loop[0])<=n;++i){
        const uint8_t* p=image+i,*b=p-(sizeof(before)/sizeof(before[0]));
        if(!crc_shape(p,loop,sizeof(loop)/sizeof(loop[0]))||
           !crc_shape(b,before,sizeof(before)/sizeof(before[0])))continue;
        const unsigned end=p[31];
        if(end<4u||b[2]!=end-4u||b[9]!=end-4u||b[17]!=end||b[24]!=end||p[67]!=end-2u)continue;
        const uint16_t table=crc_le16(p+21);
        if(!crc_table_matches(image,table))continue;
        uint16_t qualified_base=0;
        /* Match LD R40,#base in the supplied image. Require a consistent
         * parameter pair at that base and reject distinct candidates.
         * This is structural recognition, not control-flow emulation. */
        for(size_t j=0;j+4u<=n;++j){
            if(image[j]!=0xA1u||image[j+3]!=0x40u)continue;
            const uint16_t base=crc_le16(image+j+1);
            const uint32_t parameter=(uint32_t)base+end-2u;
            if(base<0x2000u||base>=0xA000u||parameter<0x2002u||parameter+4u>0x9FFEu)continue;
            const uint8_t* q=image+(parameter-0x2000u);
            if(crc_le16(q)!=0x2000u||crc_le16(q+2)!=0x9FFEu)continue;
            if(qualified_base&&qualified_base!=base)return false;
            qualified_base=base;
        }
        if(!qualified_base)continue;
        if(found)return false;
        found=true;r.routine_address=(uint16_t)(0x2000u+i);r.table_address=table;
        r.parameter_base=qualified_base;r.seed=(uint16_t)(((uint16_t)p[60]<<8)|p[63]);
        r.first_address=0x2000u;r.stored_address=0x9FFEu;
    }
    if(!found)return false;
    *out=r;return true;
}
bool mems_manager_firmware_check_covered_region(uint8_t kind,uint32_t base,
    const uint8_t* image,const uint8_t* present,size_t length,
    uint16_t qualified_seed,mems_fw_covered_checksum* out)
{
    mems_fw_covered_checksum r={0};
    uint8_t native_region=0;
    switch(kind){
    case MEMS_FW_CHECK_19:r.region_start=0x2000u;r.region_bytes=0x8000u;r.required_bytes=0x7FFEu;break;
    case MEMS_FW_CHECK_2J:r.region_start=0x100000u;r.region_bytes=0x20000u;break;
    case MEMS_FW_CHECK_3_EU3_FIRMWARE:r.region_start=0x110000u;r.region_bytes=0x2A000u;native_region=MEMS_FW_MEMS3_EU3_FIRMWARE;break;
    case MEMS_FW_CHECK_3_EU4_FIRMWARE:r.region_start=0x110000u;r.region_bytes=0x60000u;native_region=MEMS_FW_MEMS3_EU4_FIRMWARE;break;
    case MEMS_FW_CHECK_3_EU3_MAP:r.region_start=0x13C000u;r.region_bytes=0x4000u;native_region=MEMS_FW_MEMS3_EU3_MAP;break;
    case MEMS_FW_CHECK_3_EU4_MAP:r.region_start=0x170000u;r.region_bytes=0x8000u;native_region=MEMS_FW_MEMS3_EU4_MAP;break;
    default:return false;
    }
    if(!out||!image||!length||length>MEMS_FW_MAX_FILE_BYTES||
       (uint64_t)base+length>UINT64_C(0x100000000))return false;
    if(present)for(size_t i=0;i<length;++i)if(present[i]>1u)return false;
    if(!r.required_bytes)r.required_bytes=r.region_bytes;
    r.first_missing=UINT32_MAX;
    uint32_t required_present=0;
    for(uint32_t i=0;i<r.region_bytes;++i){
        uint32_t addr=r.region_start+i;
        bool available=addr>=base&&(uint64_t)addr-base<length&&
            (!present||present[addr-base]==1u);
        if(available){++r.present_bytes;if(i<r.required_bytes)++required_present;}
        else if(r.first_missing==UINT32_MAX)r.first_missing=addr;
    }
    if(required_present!=r.required_bytes){*out=r;return true;}
    /* All required bytes were individually proven present, so the complete
     * contiguous range is now safe to pass to the existing algorithms. */
    const uint8_t* bytes=image+(r.region_start-base);
    if(kind==MEMS_FW_CHECK_19){
        mems_mems19_checksum_report q;
        bool full=r.present_bytes==r.region_bytes;
        if(!mems_manager_mems19_rom_checksum(bytes,full?r.region_bytes:r.required_bytes,qualified_seed,&q))return false;
        r.calculated_value=q.calculated;r.raw_sum=q.calculated;
        r.expected_or_stored=q.stored;r.comparison_available=(uint8_t)q.stored_present;r.matches=(uint8_t)q.matches;
    }else if(kind==MEMS_FW_CHECK_2J){
        uint16_t sum;bool match;
        if(!mems_manager_mems2j_rom_checksum(bytes,r.region_bytes,&sum,&match))return false;
        r.calculated_value=sum;r.raw_sum=sum;r.expected_or_stored=0xAA55u;
        r.comparison_available=1;r.matches=(uint8_t)match;
    }else{
        mems_mems3_checksum_report q;
        if(!mems_manager_mems3_region_checksum(native_region,bytes,r.region_bytes,&q))return false;
        r.calculated_value=q.normalized_sum;r.raw_sum=q.raw_sum;r.expected_or_stored=q.expected_sum;
        r.verification_word=q.verification_word;r.marker_valid=(uint8_t)q.marker_valid;
        r.comparison_available=1;r.matches=(uint8_t)q.matches;
    }
    r.calculated=1;*out=r;return true;
}

/* Check address operands before using them as image offsets. The supplied
 * image must be independently mapped at 0x2000, not Intel HEX text. */
static const uint8_t* mapped_80196(const uint8_t* image,size_t length,uint16_t address,size_t need)
{
    if(address<0x2000u)return NULL;
    const size_t offset=(size_t)(address-0x2000u);
    return offset<=length&&need<=length-offset?image+offset:NULL;
}
static bool mode4_table_word(const uint8_t* p)
{
    /* Register relationships are checked rather than fixing the register
     * numbers of a particular variant. */
    return p[0]==0x19&&p[1]==1&&p[3]==0xAC&&p[4]==p[2]&&
        p[6]==0xB3&&p[7]==1&&p[11]==9&&p[12]==8&&p[13]==p[10]&&
        p[14]==0x64&&p[15]==p[5]&&p[16]==p[10]&&p[17]==0x89&&
        p[18]==0x1A&&p[19]==0&&p[20]==p[10]&&p[21]==0xD3&&
        p[22]==0x0C&&p[23]==0xA2&&p[24]==p[10]&&p[26]==0x91&&
        p[27]&&!(p[27]&(p[27]-1u))&&p[29]==0xB0&&
        p[30]==(unsigned)p[25]+1u&&p[32]==0xE7&&p[35]==0xF0;
}
static bool mode4_table_store(const uint8_t* p,uint16_t block)
{
    return p[0]>=0x30&&p[0]<=0x37&&p[2]==0x0A&&p[3]==0x71&&
        p[4]==(uint8_t)~(1u<<(p[0]&7u))&&p[5]==p[1]&&
        p[6]==0xC7&&p[7]==1&&crc_le16(p+8)==block;
}
bool mems_manager_mode4_find_word_read_contract(const uint8_t* image,size_t length,mems_mode4_word_read_contract* out)
{
    static const uint8_t early_selector[]={
        0x99,0xDC,0x47,0xD7,0x0C,0x71,0xF7,0x9A,0xA0,0x48,0x3C,0xB0,0x46,0x4E,
        0xB1,0x31,0x46,0xF0,0x51,8,0x9A,0,0xDF,0x0E,0xC7,1,0x8B,0xC0,0x47,
        0xB0,0x4E,0x46,0xA0,0x48,0x3C,0x71,0xF7,0x9A,0xF0,0x51,8,0x9A};
    static const uint8_t early_word[]={
        0x99,0x7F,0x47,0xD9,0x2C,0xA0,0x48,0x3C,0x71,0xF7,0x9A,0x19,1,0x47,
        0xAC,0x47,0x4C,0xB3,1,0x8B,0xC0,0x3A,9,8,0x3A,0x64,0x4C,0x3A,
        0x89,0x20,0,0x3A,0xD3,0x0F,0xA2,0x3A,0x3A,0xB0,0x3A,0x1C,0xEF,
        0xCE,0,0x91,4,0x9A,0xB0,0x3B,0x4B,0xF0,0x51,8};
    static const uint8_t table_prefix[]={1,2,0x81,0x82,0x40,0xC0};
    mems_mode4_word_read_contract r={0};
    bool found=false;
    if(!image||!out||!length||length>0xE000u)return false;
    for(size_t i=0;i+0xD9u+sizeof(early_word)<=length;++i){
        if(memcmp(image+i,early_selector,sizeof(early_selector))||
           memcmp(image+i+0xD9u,early_word,sizeof(early_word)))continue;
        if(found)return false;
        found=true;r.style=1;r.selector_handler=(uint16_t)(0x2000u+i);
        r.selector_store=(uint16_t)(r.selector_handler+24u);
        r.word_handler=(uint16_t)(r.selector_handler+0xD9u);
        r.block_storage=0xC08Bu;r.minimum_word_address=0x20u;
    }
    for(size_t i=0;i+12u<=length;++i){
        if(image[i]!=0x7Fu||image[i+1]!=0)continue;
        const uint16_t word=crc_le16(image+i+2);
        const uint8_t* p=mapped_80196(image,length,word,36);
        if(!p||word<0x2006u||memcmp(p-6,table_prefix,sizeof(table_prefix))||!mode4_table_word(p))continue;
        size_t j=i+4u;
        if(image[j]==0xC7u&&image[j+1]==0xC7u)j+=4u;
        if(j+8u>length||image[j]!=0xF2u||image[j+1]!=0xF2u||
           image[j+4]!=0xDCu||image[j+5]!=0xDCu)continue;
        const uint16_t selector=crc_le16(image+j+6);
        const uint8_t* d=mapped_80196(image,length,selector,7);
        if(!d||d[0]!=0xB1u||d[1]!=8u||d[3]!=0xB1u||d[4]!=0x0Du||d[6]!=0xF0u)continue;
        const uint16_t block=crc_le16(p+8);
        /* Internal state 08 stores the block argument. Require an
         * aligned preceding state row from the same table neighborhood. */
        for(size_t distance=4;distance<=128u&&distance<=i;distance+=4u){
            const size_t k=i-distance;
            if(image[k]!=8u||image[k+1]!=8u||image[k+4]!=10u||image[k+5]!=10u)continue;
            const uint16_t store=crc_le16(image+k+2);
            const uint8_t* q=mapped_80196(image,length,store,11);
            if(!q||!mode4_table_store(q,block))continue;
            if(found)return false;
            found=true;r.style=2;r.word_handler=word;r.selector_handler=selector;
            r.selector_store=store;r.block_storage=block;
            r.command_row=(uint16_t)(0x2000u+i);r.state_row=(uint16_t)(0x2000u+k);
            r.minimum_word_address=0x1Au;
        }
    }
    if(!found)return false;
    r.block_bytes=256u;r.selector_command=0xDCu;r.last_word_command=0x7Fu;
    *out=r;return true;
}
