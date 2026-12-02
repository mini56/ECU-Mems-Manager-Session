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
