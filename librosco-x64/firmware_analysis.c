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
    double v=raw*scale+offset;
    /* Preserve the ordinary historical result when finite. An
     * overflowing intermediate product does not prove that the affine
     * result overflows: an opposite offset can cancel it. C11 fma
     * computes the combined expression without intermediate overflow. */
    if(!isfinite(v))v=fma(raw,scale,offset);
    if(!isfinite(v))return false;
    *out=v;return true;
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
static bool intel_hex_decode_impl(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out,bool window,
    uint64_t* conflicts)
{
    uint8_t* data=NULL,*mask=NULL;bool ok=false;
    uint64_t conflict_count=0;
    size_t low=capacity,high=0,span=0;
    mems_hex_image r={UINT32_MAX,0,0};
    if(!text||!length||!image||!present||!out||!capacity||
       (uint64_t)capacity>UINT64_C(0x100000000)-base)return false;
    /* First validate the entire file and locate only the affected window
     * span. Second pass stages that span, not the entire caller capacity.
     * No output is touched until both passes and overlap checks succeed.
     * Text must remain unchanged throughout the synchronous call. */
    for(unsigned pass=0;pass<2u;++pass){
        uint64_t upper=0;size_t p=0;bool eof=false;
        /* A UTF-8 BOM is file-encoding metadata, not record content.
         * Accept exactly one at the beginning, on both validation passes.
         * A BOM elsewhere remains invalid record syntax. */
        if(length>=3u&&text[0]==0xEFu&&text[1]==0xBBu&&text[2]==0xBFu)p=3u;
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
                const uint64_t first=upper+addr,end=first+bytes,window_end=(uint64_t)base+capacity;
                if((unsigned)addr+bytes>65536u||end>UINT64_C(0x100000000))goto done;
                /* An empty, checksum-valid data record occupies no
                 * address. Its nominal address cannot invalidate other
                 * data in the requested region, even in strict mode. */
                if(!bytes)continue;
                if(!window&&(first<base||end>window_end))goto done;
                const uint64_t begin=first<base?base:first,finish=end>window_end?window_end:end;
                if(begin>=finish)continue;
                const size_t from=(size_t)(begin-base),to=(size_t)(finish-base);
                if(!pass){
                    if(from<low)low=from;
                    if(to>high)high=to;
                    continue;
                }
                if(from<low||to>high)goto done;
                for(uint64_t at=begin;at<finish;++at){
                    const size_t off=(size_t)(at-base)-low;
                    const uint8_t value=rec[4u+(size_t)(at-first)];
                    if(mask[off]){
                        if(!window)goto done;
                        /* Identical overlaps count once; contradictory
                         * values remain unqualified after later repeats. */
                        if(mask[off]==1u&&data[off]!=value){
                            mask[off]=2u;data[off]=0xFFu;++conflict_count;
                        }
                    }else{mask[off]=1;data[off]=value;}
                }
            }else if(type==1){if(bytes||addr)goto done;eof=true;}
            else if(type==2||type==4){if(bytes!=2||addr)goto done;upper=(uint64_t)(((unsigned)rec[4]<<8)|rec[5])<<(type==2?4:16);}
            else if(type==3||type==5){if(bytes!=4||addr)goto done;/* execution start metadata deliberately ignored */}
            else goto done;
        }
        if(!eof)goto done;
        if(!pass){
            if(high<=low){if(!window)goto done;break;}
            span=high-low;
            data=(uint8_t*)malloc(span);mask=(uint8_t*)calloc(span,1);
            if(!data||!mask)goto done;
            memset(data,0xFF,span);
        }
    }
    for(size_t i=0;i<span;++i){
        if(mask[i]==1u){
            const uint32_t at=(uint32_t)((uint64_t)base+low+i);
            if(!r.data_bytes)r.first_address=at;
            r.last_address=at;++r.data_bytes;
        }else if(mask[i]==2u)mask[i]=0; /* keep downstream presence ABI 0/1 */
    }
    if(!window&&!r.data_bytes)goto done;
    memset(image,0xFF,capacity);memset(present,0,capacity);
    if(span){memcpy(image+low,data,span);memcpy(present+low,mask,span);}
    *out=r;if(conflicts)*conflicts=conflict_count;
    ok=true;
done:
    free(data);free(mask);return ok;
}

bool mems_manager_intel_hex_decode(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out)
{
    return intel_hex_decode_impl(text,length,base,image,present,capacity,out,false,NULL);
}
bool mems_manager_intel_hex_decode_window(const uint8_t* text,size_t length,uint32_t base,
    uint8_t* image,uint8_t* present,size_t capacity,mems_hex_image* out,uint64_t* conflicts)
{
    if(!conflicts)return false;
    return intel_hex_decode_impl(text,length,base,image,present,capacity,out,true,conflicts);
}
bool mems_manager_firmware_tune_range(const mems_firmware_header* h,mems_fw_range* out)
{
    if(!h||!out||(h->format!=MEMS_FW_XF1&&h->format!=MEMS_FW_XF3)||
       (h->present&(MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE))!=(MEMS_FW_HDR_TUNE_START|MEMS_FW_HDR_TUNE_SIZE)||!h->tune_size)return false;
    uint64_t end=(uint64_t)h->tune_start+h->tune_size;
    if(end>UINT64_C(0x100000000))return false;
    mems_fw_range r={h->tune_start,end};*out=r;return true;
}
bool mems_manager_firmware_next_difference(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,size_t start,mems_fw_diff_run* out)
{
    const size_t common=na<nb?na:nb,extent=na>nb?na:nb;
    size_t i=start;
    if(!out||(!a&&na)||(!b&&nb)||start>=extent)return false;
    /* Only the shared extent needs byte comparisons. Every byte beyond
     * it is already known to differ, even on very large captures. */
    while(i<common&&a[i]==b[i])++i;
    if(i==extent)return false;
    mems_fw_diff_run r={i,0};
    while(i<common&&a[i]!=b[i])++i;
    r.end_exclusive=i>=common?extent:i;
    *out=r;return true;
}
bool mems_manager_firmware_verify_reference(size_t index,const uint8_t* bytes,size_t length)
{
    mems_firmware_file r;char digest[65];
    return mems_manager_firmware_file_at(index,&r)&&r.bytes==(uint64_t)length&&
        mems_manager_firmware_sha256(bytes,length,digest)&&!memcmp(digest,r.sha256,65);
}

/* The serial EEPROM read routines accumulate 16-bit words modulo 65536.
 * 1.3 page-format code initializes the sum with logical AAAA, while
 * 1.6 NA record-format code accumulates the observed marker itself.
 * Deliberately separate these from all program-ROM analysis. */
bool mems_manager_legacy_eeprom_checksum(uint8_t layout,
    const uint16_t* words,size_t count,mems_legacy_eeprom_checksum_report* out)
{
    mems_legacy_eeprom_checksum_report r={0};
    uint16_t sum=0,raw=0;
    size_t first;
    if(!words||!out)return false;
    switch(layout){
    case MEMS_EEPROM_PAGE_AAAA:
        if(count<3u||count>SIZE_MAX/sizeof(*words))return false;
        first=2u;sum=0xAAAAu;raw=words[1];break;
    case MEMS_EEPROM_RECORD12:
        if(count!=12u)return false;
        first=0;break;
    default:return false;
    }
    for(size_t i=first;i<count-1u;++i){
        sum=(uint16_t)(sum+words[i]);
        raw=(uint16_t)(raw+words[i]);
    }
    r.sum_without_stored=sum;r.calculated=(uint16_t)(0u-(unsigned)sum);
    r.stored=words[count-1u];r.raw_residue=(uint16_t)(raw+r.stored);
    r.matches=(uint8_t)(r.calculated==r.stored);
    *out=r;return true;
}

bool mems_manager_mems2j_rom_checksum(const uint8_t* image,size_t length,
    uint16_t* checksum,bool* matches)
{
    uint16_t sum=0;
    if(!image||!checksum||!matches||length<MEMS_FW_2J_ROM_BYTES)return false;
    /* The caller establishes the start of the fixed stock ROM region.
     * Additional captured bytes are not part of its checksum. */
    for(size_t i=0;i<MEMS_FW_2J_ROM_BYTES;i+=2u){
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
    if(!image||!out||length<size)return false;
    /* Only the selected, independently qualified region contributes. */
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
    /* The complete CRC input is independent of the two-byte comparison
     * word. A single observed byte of that word must not prevent calculation. */
    if(!image||!out||length<0x7FFEu)return false;
    for(size_t i=0;i<0x7FFEu;++i){
        crc^=image[i];
        for(unsigned j=0;j<8u;++j)
            crc=(uint16_t)((crc>>1)^((crc&1u)?0xA001u:0u));
    }
    r.calculated=crc;
    if(length>=0x8000u){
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
/* Addressed view of observed ROM bytes. No implicit FF fill. */
typedef struct crc_view {
    const uint8_t *image,*present;
    uint32_t base;
    size_t length;
} crc_view;
static const uint8_t* crc_span(const crc_view* v,uint32_t address,size_t need)
{
    if(address<v->base)return NULL;
    const uint64_t off=(uint64_t)address-v->base;
    if(off>v->length||need>v->length-(size_t)off)return NULL;
    if(v->present)for(size_t i=0;i<need;++i)if(v->present[(size_t)off+i]!=1u)return NULL;
    return v->image+(size_t)off;
}
static bool crc_table_matches(const crc_view* v,uint16_t address)
{
    if(address<0x2000u||address>0x9DFEu)return false;
    const uint8_t* table=crc_span(v,address,512u);
    if(!table)return false;
    for(unsigned i=0;i<256u;++i){
        uint16_t crc=(uint16_t)i;
        for(unsigned j=0;j<8u;++j)crc=(uint16_t)((crc>>1)^((crc&1u)?0xA001u:0u));
        if(crc_le16(table+2u*i)!=crc)return false;
    }
    return true;
}
/* Stronger structural proof: the RAM cursor and CRC accumulator read
 * immediately before the loop are the same two words written afterwards.
 * A separate initialization sequence must load the same start parameter,
 * same seed bytes and same RAM destinations. The reset at the end of the
 * CRC routine has a different instruction order and cannot satisfy it.
 * These relationships are demonstrated by the archived ASM and binaries.
 * Return 0=no matching initialization, 1=unique, 2=ambiguous. */
static unsigned crc_initialization(const crc_view* v,uint32_t address,uint16_t* init)
{
    if(address<0x2000u+37u||address+80u>0x9FFEu)return 0;
    const uint8_t* full=crc_span(v,address-37u,117u);
    if(!full)return 0;
    const uint8_t *p=full+37,*read=full,*write=p+70;
    if(read[0]!=0xA3u||read[1]!=1u||read[4]!=0xFCu||
       read[5]!=0xA3u||read[6]!=1u||read[9]!=0xFAu||
       write[0]!=0xC3u||write[1]!=1u||write[4]!=0xFCu||
       write[5]!=0xC3u||write[6]!=1u||write[9]!=0xFAu)return 0;
    const uint16_t cursor=crc_le16(read+2),accumulator=crc_le16(read+7);
    if((cursor&1u)||cursor>0xFFFCu||accumulator!=(uint16_t)(cursor+2u)||
       crc_le16(write+2)!=cursor||crc_le16(write+7)!=accumulator)return 0;
    uint8_t pattern[21];
    memcpy(pattern,p+65,5);memcpy(pattern+5,p+59,6);memcpy(pattern+11,write,10);
    unsigned count=0;
    /* The independent initialization has no required relative address
     * in this structural contract. Search all observed code-region
     * placements, excluding overlap with the recognized routine itself.
     * A second distinct matching sequence remains ambiguous. */
    for(uint32_t a=0x2000u;a+sizeof(pattern)<=0x9FFEu;++a){
        if(a<address+80u&&a+sizeof(pattern)>address-37u)continue;
        const uint8_t* first=crc_span(v,a,1);
        if(!first||*first!=pattern[0])continue;
        const uint8_t* q=crc_span(v,a,sizeof(pattern));
        if(!q||memcmp(q,pattern,sizeof(pattern)))continue;
        if(++count>1u)return 2;
        *init=(uint16_t)a;
    }
    return count;
}
/* The original API uses the initial 97-byte recognizer; the new integrated
 * inspector additionally verifies initialization and actual byte coverage.
 * Both require the table and range operands, not a firmware-name list.
 * Return 0=not established from supplied data, 1=unique, 2=ambiguous. */
static unsigned crc_find_contract(const crc_view* v,bool strict,
    mems_mems19_checksum_contract* out,uint16_t* init_address)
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
    uint16_t chosen_init=0;
    bool found=false;
    const uint32_t n=0x9FFEu;
    const size_t before_n=sizeof(before)/sizeof(before[0]);
    const size_t loop_n=sizeof(loop)/sizeof(loop[0]);
    for(uint32_t a=0x2000u+(uint32_t)before_n;a+loop_n<=n;++a){
        const uint8_t* first=crc_span(v,a,1);
        if(!first||*first!=0xAEu)continue;
        const uint8_t* b=crc_span(v,a-(uint32_t)before_n,before_n+loop_n);
        if(!b)continue;
        const uint8_t* p=b+before_n;
        if(!crc_shape(p,loop,loop_n)||!crc_shape(b,before,before_n))continue;
        const unsigned end=p[31];
        if(end<4u||b[2]!=end-4u||b[9]!=end-4u||b[17]!=end||b[24]!=end||p[67]!=end-2u)continue;
        const uint16_t table=crc_le16(p+21);
        if(!crc_table_matches(v,table))continue;
        /* Reject incomplete candidate routines before allowing their
         * parameter operands to influence the strict inspection. A
         * stray code-like sequence with multiple base candidates must
         * not make an otherwise qualified routine ambiguous. */
        uint16_t init=0;
        unsigned proof=1u;
        if(strict){
            proof=crc_initialization(v,a,&init);
            if(!proof)continue;
        }
        uint16_t qualified_base=0;
        for(uint32_t j=0x2000u;j+4u<=n;++j){
            const uint8_t* load=crc_span(v,j,4);
            if(!load||load[0]!=0xA1u||load[3]!=0x40u)continue;
            const uint16_t base=crc_le16(load+1);
            const uint32_t parameter=(uint32_t)base+end-2u;
            if(base<0x2000u||base>=0xA000u||parameter<0x2002u||parameter+4u>n)continue;
            const uint8_t* q=crc_span(v,parameter,4);
            if(!q||crc_le16(q)!=0x2000u||crc_le16(q+2)!=0x9FFEu)continue;
            if(qualified_base&&qualified_base!=base)return 2;
            qualified_base=base;
        }
        if(!qualified_base)continue;
        if(proof>1u||found)return 2;
        found=true;r.routine_address=(uint16_t)a;r.table_address=table;
        r.parameter_base=qualified_base;r.seed=(uint16_t)(((uint16_t)p[60]<<8)|p[63]);
        r.first_address=0x2000u;r.stored_address=0x9FFEu;chosen_init=init;
    }
    if(!found)return 0;
    *out=r;if(init_address)*init_address=chosen_init;return 1;
}
bool mems_manager_mems19_find_checksum_contract(const uint8_t* image,size_t length,
    mems_mems19_checksum_contract* out)
{
    if(!image||!out||!length)return false;
    /* Structural recognition requires the complete observed routine,
     * table and parameter evidence, not all unrelated CRC input bytes.
     * A partial capture can establish that evidence; it cannot establish
     * complete checksum coverage or exclude an unseen candidate.
     * Additional bytes outside the CRC region are still irrelevant. */
    const size_t observed=length<0x7FFEu?length:0x7FFEu;
    const crc_view v={image,NULL,0x2000u,observed};
    return crc_find_contract(&v,false,out,NULL)==1u;
}
bool mems_manager_legacy_rom_checksum_inspect(uint32_t base,const uint8_t* image,const uint8_t* present,
    size_t length,mems_legacy_checksum_inspection* out)
{
    mems_legacy_checksum_inspection r={0};
    if(!image||!length||!out||
       (uint64_t)length>UINT64_C(0x100000000)-base)return false;
    const crc_view v={image,present,base,length};
    /* crc_span qualifies only explicit 1 bytes. Invalid mask values
     * are unavailable evidence, never bytes eligible for recognition
     * or calculation. They cannot invalidate unrelated observed bytes. */
    const unsigned found=crc_find_contract(&v,true,&r.contract,&r.initialization_address);
    if(found!=1u){
        r.status=found==2u?MEMS_LEGACY_CSUM_AMBIGUOUS:MEMS_LEGACY_CSUM_UNQUALIFIED;
        *out=r;return true;
    }
    /* Only after establishing the code's own region, expose coverage and
     * evaluate the CRC. Other old layouts remain unqualified, not failed. */
    r.first_missing_data=UINT32_MAX;
    for(uint32_t a=r.contract.first_address;a<r.contract.stored_address;++a){
        if(crc_span(&v,a,1))++r.data_bytes_present;
        else if(r.first_missing_data==UINT32_MAX)r.first_missing_data=a;
    }
    const uint8_t* stored=crc_span(&v,r.contract.stored_address,2);
    if(stored){r.stored=crc_le16(stored);r.stored_present=1;}
    if(r.first_missing_data!=UINT32_MAX){
        r.status=MEMS_LEGACY_CSUM_DATA_MISSING;*out=r;return true;
    }
    const uint8_t* data=crc_span(&v,r.contract.first_address,0x7FFEu);
    mems_mems19_checksum_report q;
    if(!data||!mems_manager_mems19_rom_checksum(data,0x7FFEu,r.contract.seed,&q))return false;
    r.calculated=q.calculated;r.calculated_present=1;
    r.status=!r.stored_present?MEMS_LEGACY_CSUM_STORED_MISSING:
        r.stored==r.calculated?MEMS_LEGACY_CSUM_MATCH:MEMS_LEGACY_CSUM_MISMATCH;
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
    if(!out||!image||!length||
       (uint64_t)length>UINT64_C(0x100000000)-base)return false;
    const crc_view view={image,present,base,length};
    /* Count independently qualified bytes, excluding all mask values
     * other than 1. A bad marker cannot erase independent coverage. */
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
    /* Coverage of the calculation and availability of its documentary
     * reference are independent. Incomplete data cannot erase a stored
     * checksum or a marker which was actually captured. */
    if(kind==MEMS_FW_CHECK_19){
        const uint8_t* stored=crc_span(&view,r.region_start+r.required_bytes,2u);
        if(stored)r.expected_or_stored=crc_le16(stored);
    }else if(kind==MEMS_FW_CHECK_2J){
        r.expected_or_stored=0xAA55u;
    }else{
        const bool map=native_region==MEMS_FW_MEMS3_EU3_MAP||native_region==MEMS_FW_MEMS3_EU4_MAP;
        r.expected_or_stored=map?(native_region==MEMS_FW_MEMS3_EU3_MAP?0xA5A5u:0xC5A5u):0xAA55u;
        const uint8_t* marker=crc_span(&view,r.region_start+(map?0x12u:0x410u),2u);
        if(marker){
            r.verification_word=(uint16_t)(((uint16_t)marker[0]<<8)|marker[1]);
            r.marker_valid=(uint8_t)(r.verification_word==0xFFFFu||r.verification_word==0x5AA5u);
        }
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
    if(!image||!out||!length)return false;
    /* Only the 16-bit address space mapped from 0x2000 can contain this
     * contract. Extra bytes cannot invalidate independently observed code
     * in that space or be wrapped into a 16-bit address. */
    if(length>0xE000u)length=0xE000u;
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

/* 80196 relative long branch/call, next instruction is PC+3. */
static uint16_t startup_target(uint32_t pc,const uint8_t* op)
{
    return (uint16_t)(pc+3u+crc_le16(op+1));
}
static bool startup_bytes(const crc_view* v,uint32_t addr,const uint8_t* expected,size_t n)
{
    const uint8_t* p=crc_span(v,addr,n);
    return p&&memcmp(p,expected,n)==0;
}
bool mems_manager_legacy_startup_inspect(uint32_t base,const uint8_t* image,const uint8_t* present,
    size_t length,mems_legacy_startup_observation* out)
{
    static const uint8_t magic[]={0x45,0x59,0x21,0x53};
    static const uint8_t reset[]={0xB1,0x1E,0x0A,0xB1,0xE1,0x0A,0xE7};
    static const uint8_t signature_check[]={
        0xA1,0,0x40,0x1A,0xA2,0x1B,0x1C,0x89,0x45,0x59,0x1C,0xD7,0x0E,
        0xA2,0x1A,0x1C,0x89,0x21,0x53,0x1C,0xD7,5,0x91,1,0x98,0x20,3,0x71,0xFE,0x98,0xF0};
    static const uint8_t registers_na[]={
        0xA1,0x55,0x55,0x1A,0xA1,0xAA,0xAA,0x1C,0x89,0x55,0x55,0x1A,0xD7,0x3B,
        0x89,0xAA,0xAA,0x1C,0xD7,0x35,0xA1,0xAA,0xAA,0x1A,0xA1,0x55,0x55,0x1C,
        0x89,0xAA,0xAA,0x1A,0xD7,0x27,0x89,0x55,0x55,0x1C,0xD7,0x21};
    static const uint8_t registers_turbo[]={
        0xA1,0x55,0x55,0x1A,0xA1,0xAA,0xAA,0x1C,0x89,0x55,0x55,0x1A,0xD7,0x48,
        0x89,0xAA,0xAA,0x1C,0xD7,0x42,0xA1,0xAA,0xAA,0x1A,0xA1,0x55,0x55,0x1C,
        0x89,0xAA,0xAA,0x1A,0xD7,0x34,0x89,0x55,0x55,0x1C,0xD7,0x2E};
    static const int16_t ram_na[]={0xB1,0x55,0x1C,0xA1,0x1E,0,0x1A,0x89,-1,-1,0x1A,
        0xDF,5,0xC6,0x1B,0x1C,0x27,0xF5,0xA1,0x1E,0,0x1A,0x89,-1,-1,0x1A,
        0xDF,6,0x9A,0x1B,0x1C,0xDF,0xF5};
    static const uint8_t ram_turbo[]={0xB1,0x55,0x1C,0xB1,0xAA,0x1D,0xA1,0x1E,0,0x1A,
        0xC6,0x1B,0x1C,0x89,0x24,0,0x1A,0xD7,0xF7,0xA1,0x1E,0,0x1A,
        0x9A,0x1B,0x1C,0xD7,0x12,0x89,0x24,0,0x1A,0xD7,0xF5};
    mems_legacy_startup_observation r={0};
    if(!image||!length||!out||
       (uint64_t)length>UINT64_C(0x100000000)-base)return false;
    const crc_view v={image,present,base,length};
    /* Only these two independently observed spans and the code they refer
     * to are relevant. crc_span requires exactly 1 for every consumed byte.
     * An unrelated invalid mask byte must not erase a valid signature. */
    const uint8_t* sig=crc_span(&v,0x4000u,4);
    if(sig){
        memcpy(r.signature,sig,4);r.flags|=MEMS_START_SIGNATURE_PRESENT;
        if(!memcmp(sig,magic,4))r.flags|=MEMS_START_SIGNATURE_MATCH;
    }
    const uint8_t* p=crc_span(&v,0x2080u,9);
    if(!p||memcmp(p,reset,sizeof(reset))){*out=r;return true;}
    const uint16_t target=startup_target(0x2086u,p+6);
    r.reset_target=target;r.flags|=MEMS_START_RESET_VECTOR;
    /* 1.3: call after stack/peripheral setup, then conditional indirect
     * transfer through 4004. Both the call and full checking code required. */
    static const uint8_t prefix13[]={0xA1,0,1,0x18,0xB1,0x0E,0x1A,0xC7,1,0x80,2,0x1A,
        0xB1,0x0E,0x1A,0xC7,1,0x81,2,0x1A,0xB1,4,0x1A,0xC7,1,0x82,2,0x1A,
        0xB1,0x0B,0x1A,0xC7,1,0x83,2,0x1A,0xB1,0x30,0x1A,0xC7,1,0x84,2,0x1A,
        0xB1,0x3F,0x1A,0xC7,1,0x85,2,0x1A,0xEF};
    static const uint8_t after13[]={0x51,1,0x98,0,0xDF,7,0xA3,1,4,0x40,0x1C,0xE3,0x1C};
    const uint8_t* call=crc_span(&v,(uint32_t)target+52u,3);
    if(call&&startup_bytes(&v,target,prefix13,sizeof(prefix13))&&
       startup_bytes(&v,(uint32_t)target+55u,after13,sizeof(after13))){
        uint16_t check=startup_target((uint32_t)target+52u,call);
        if(startup_bytes(&v,check,signature_check,sizeof(signature_check))){
            r.signature_check_address=check;r.flags|=MEMS_START_SIGNATURE_CHECK_CODE;
        }
    }
    /* 1.6 NA: register test directly at reset destination. */
    if(startup_bytes(&v,target,registers_na,sizeof(registers_na))){
        r.register_test_address=target;r.flags|=MEMS_START_REGISTER_TEST_CODE;
        uint32_t at=(uint32_t)target+sizeof(registers_na);
        const uint8_t* q=crc_span(&v,at,sizeof(ram_na)/sizeof(ram_na[0]));
        if(q&&crc_shape(q,ram_na,sizeof(ram_na)/sizeof(ram_na[0]))){
            uint16_t end=crc_le16(q+8);
            if(end>0x1Eu&&end==crc_le16(q+23)){
                r.ram_test_address=(uint16_t)at;r.ram_first=0x1E;
                r.ram_end_exclusive=end;r.flags|=MEMS_START_RAM_TEST_CODE;
            }
        }
    }
    /* Turbo: reset -> first call -> register test call. */
    static const uint8_t prefix_turbo[]={0xA1,0,1,0x18,0xEF};
    const uint8_t* first=crc_span(&v,(uint32_t)target+4u,3);
    if(first&&startup_bytes(&v,target,prefix_turbo,sizeof(prefix_turbo))){
        uint16_t dispatcher=startup_target((uint32_t)target+4u,first);
        const uint8_t* d=crc_span(&v,dispatcher,3);
        if(d&&d[0]==0xEFu){
            /* The call enters a six-byte interrupt-mask guard before
             * the actual register test (both Turbo code variants). */
            static const uint8_t guard[]={0x99,0,8,0xDF,1,0xF0};
            uint16_t entry=startup_target(dispatcher,d);
            uint32_t check=(uint32_t)entry+sizeof(guard);
            if(startup_bytes(&v,entry,guard,sizeof(guard))&&
               check<=UINT16_MAX&&startup_bytes(&v,check,registers_turbo,sizeof(registers_turbo))){
                r.register_test_address=(uint16_t)check;r.flags|=MEMS_START_REGISTER_TEST_CODE;
                uint32_t at=(uint32_t)check+sizeof(registers_turbo);
                if(startup_bytes(&v,at,ram_turbo,sizeof(ram_turbo))){
                    r.ram_test_address=(uint16_t)at;r.ram_first=0x1E;
                    r.ram_end_exclusive=0x24;r.flags|=MEMS_START_RAM_TEST_CODE;
                }
            }
        }
    }
    *out=r;return true;
}
