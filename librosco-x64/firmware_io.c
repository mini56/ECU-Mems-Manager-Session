#include "firmware_io.h"
#include <bcrypt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool mems_manager_firmware_read_file(const wchar_t* path,uint8_t* out,size_t capacity,size_t* length)
{
    FILE* fp=NULL;int64_t end;size_t n=0;uint8_t* temporary=NULL;bool ok=false;
    if(!path||!*path||!length||(!out&&capacity))return false;
    if(_wfopen_s(&fp,path,L"rb")!=0||!fp)return false;
    if(_fseeki64(fp,0,SEEK_END)!=0||(end=_ftelli64(fp))<0||
       (uint64_t)end>SIZE_MAX||_fseeki64(fp,0,SEEK_SET)!=0)goto done;
    n=(size_t)end;
    if(!out){ok=true;goto done;}
    if(n>capacity)goto done;
    if(n){
        temporary=(uint8_t*)malloc(n);
        if(!temporary||fread(temporary,1,n,fp)!=n)goto done;
    }
    if(fgetc(fp)!=EOF||ferror(fp))goto done;
    ok=true;
done:
    if(fclose(fp)!=0)ok=false;
    if(ok){if(out&&n)memcpy(out,temporary,n);*length=n;}
    free(temporary);return ok;
}

bool mems_manager_firmware_sha256(const uint8_t* data,size_t length,char out[65])
{
    static const char digits[]="0123456789abcdef";
    BCRYPT_ALG_HANDLE alg=NULL;BCRYPT_HASH_HANDLE hash=NULL;
    uint8_t digest[32];char result[65];bool ok=false;
    DWORD object_length=0,actual=0,hash_length=0;
    uint8_t* object=NULL;
    if(!out||(!data&&length))return false;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,NULL,0)<0)goto done;
    if(BCryptGetProperty(alg,BCRYPT_OBJECT_LENGTH,(PUCHAR)&object_length,sizeof(object_length),&actual,0)<0||
       actual!=sizeof(object_length)||!object_length)goto done;
    if(BCryptGetProperty(alg,BCRYPT_HASH_LENGTH,(PUCHAR)&hash_length,sizeof(hash_length),&actual,0)<0||
       actual!=sizeof(hash_length)||hash_length!=sizeof(digest))goto done;
    object=(uint8_t*)malloc(object_length);
    if(!object)goto done;
    if(BCryptCreateHash(alg,&hash,object,object_length,NULL,0,0)<0)goto done;
    while(length){
        const ULONG chunk=(ULONG)(length>1048576u?1048576u:length);
        if(BCryptHashData(hash,(PUCHAR)data,chunk,0)<0)goto done;
        data+=chunk;length-=chunk;
    }
    if(BCryptFinishHash(hash,digest,sizeof(digest),0)<0)goto done;
    for(size_t i=0;i<sizeof(digest);++i){
        result[2*i]=digits[digest[i]>>4];result[2*i+1]=digits[digest[i]&15u];}
    result[64]='\0';ok=true;
done:
    if(hash)BCryptDestroyHash(hash);
    free(object);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    if(ok)memcpy(out,result,sizeof(result));
    return ok;
}

bool mems_manager_firmware_identify_bytes(const uint8_t* data,size_t length,
    size_t start,size_t* found,mems_firmware_file* out)
{
    char digest[65];mems_firmware_file file;size_t index;
    if(!found||!out||(!data&&length)||start>=mems_manager_firmware_file_count())return false;
    if(!mems_manager_firmware_sha256(data,length,digest))return false;
    while(mems_manager_firmware_find_sha256(digest,64,start,&index,&file)){
        if(file.bytes==(uint64_t)length){*found=index;*out=file;return true;}
        start=index+1u;
    }
    return false;
}

bool mems_manager_firmware_compare_bytes(const uint8_t* a,size_t na,const uint8_t* b,size_t nb,
    mems_firmware_difference* out)
{
    mems_firmware_difference r={0};
    const size_t common=na<nb?na:nb,extent=na>nb?na:nb;
    if(!out||(!a&&na)||(!b&&nb))return false;
    r.size_a=na;r.size_b=nb;r.first_difference=UINT64_MAX;r.last_difference=UINT64_MAX;
    for(size_t i=0;i<common;++i)if(a[i]!=b[i]){
        if(!r.different_bytes)r.first_difference=i;
        r.last_difference=i;++r.different_bytes;
    }
    if(na!=nb){
        if(!r.different_bytes)r.first_difference=common;
        r.last_difference=extent-1u;r.different_bytes+=extent-common;
    }
    r.identical=r.different_bytes==0;
    r.common_prefix=r.identical?common:r.first_difference;
    if(!r.identical&&na==nb)r.common_suffix=common-1u-r.last_difference;
    *out=r;return true;
}

typedef struct span {const uint8_t* p;size_t n;} span;
static unsigned char up(unsigned char c)
{return c>='a'&&c<='z'?(unsigned char)(c-'a'+'A'):c;}
static bool space(unsigned char c){return c==' '||c=='\t';}
static span trim(span s)
{
    while(s.n&&space(s.p[0])){++s.p;--s.n;}
    while(s.n&&space(s.p[s.n-1]))--s.n;
    return s;
}
static bool starts(span s,const char* key)
{
    size_t n=strlen(key);if(s.n<n)return false;
    for(size_t i=0;i<n;++i)if(up(s.p[i])!=up((unsigned char)key[i]))return false;
    return true;
}
static bool equal(span s,const char* key){return s.n==strlen(key)&&starts(s,key);}
static bool contains(span s,const char* key)
{
    const size_t n=strlen(key);
    for(size_t i=0;n<=s.n&&i<=s.n-n;++i)
        if(starts((span){s.p+i,s.n-i},key))return true;
    return false;
}
static bool missing(span s)
{return !s.n||equal(s,"NULL")||(s.n>=2u&&s.p[0]=='<'&&s.p[s.n-1]=='>');}
static bool number(span s,unsigned base,uint32_t* out)
{
    uint32_t v=0;s=trim(s);
    if(base==16u&&s.n>2u&&s.p[0]=='0'&&up(s.p[1])=='X'){s.p+=2;s.n-=2;}
    if(!s.n)return false;
    for(size_t i=0;i<s.n;++i){unsigned c=up(s.p[i]);unsigned d;
        if(c>='0'&&c<='9')d=c-'0';
        else if(c>='A'&&c<='F')d=c-'A'+10u;else return false;
        if(d>=base||v>(UINT32_MAX-d)/base)return false;
        v=v*base+d;
    }
    *out=v;return true;
}
static bool set_number(mems_firmware_header* h,uint32_t flag,uint32_t* dest,span s,unsigned base)
{
    uint32_t v;s=trim(s);
    if(missing(s))return true;
    if((h->present&flag)||!number(s,base,&v))return false;
    *dest=v;h->present|=flag;return true;
}
static bool set_reference(mems_firmware_header* h,span s)
{
    s=trim(s);if(missing(s))return true;
    if((h->present&MEMS_FW_HDR_REFERENCE)||s.n>8u)return false;
    for(size_t i=0;i<s.n;++i)
        if(s.p[i]<32u||s.p[i]==127u)return false;
    for(size_t i=0;i<s.n;++i)h->reference[i]=(char)up(s.p[i]);
    h->present|=MEMS_FW_HDR_REFERENCE;return true;
}
static bool identity(mems_firmware_header* h,span s,bool comma)
{
    uint32_t value=0;
    if(h->present&MEMS_FW_HDR_ID)return false;
    for(unsigned i=0;i<3u;++i){
        uint32_t byte;s=trim(s);
        /* Parse the entire numeric token, not two characters including
         * a possible separator. One hex digit and zero padding express
         * the same byte; the actual numeric range is the bound. */
        size_t n=0;
        while(n<s.n&&(comma?s.p[n]!=',':!space(s.p[n])))++n;
        if(!number((span){s.p,n},16u,&byte)||byte>UINT8_MAX)return false;
        value=(value<<8)|byte;s.p+=n;s.n-=n;
        if(i<2u){
            if(comma){if(!s.n||s.p[0]!=',')return false;++s.p;--s.n;}
            else if(!s.n||!space(s.p[0]))return false;
        }
    }
    if(trim(s).n)return false;
    h->identity=value;h->present|=MEMS_FW_HDR_ID;return true;
}
static bool copy_field(mems_firmware_header* h,uint32_t flag,char* dest,size_t capacity,span s)
{
    s=trim(s);if(missing(s))return true;
    if((h->present&flag)||s.n>=capacity)return false;
    for(size_t i=0;i<s.n;++i)if(s.p[i]<32u||s.p[i]==127u)return false;
    memcpy(dest,s.p,s.n);dest[s.n]='\0';h->present|=flag;return true;
}
static bool xf3_field(mems_firmware_header* h,span line)
{
    size_t p=0;while(p<line.n&&line.p[p]!='=')++p;
    if(p==line.n)return true;
    span k=trim((span){line.p,p}),v=trim((span){line.p+p+1,line.n-p-1});
    if(equal(k,"CODE SIZE"))return set_number(h,MEMS_FW_HDR_CODE_SIZE,&h->code_size,v,16);
    if(equal(k,"TUNE AREA START ADDRESS"))return set_number(h,MEMS_FW_HDR_TUNE_START,&h->tune_start,v,16);
    if(equal(k,"TUNE AREA SIZE"))return set_number(h,MEMS_FW_HDR_TUNE_SIZE,&h->tune_size,v,16);
    if(equal(k,"DOWNLOAD ADDRESS"))return set_number(h,MEMS_FW_HDR_DOWNLOAD,&h->download_address,v,16);
    if(equal(k,"PHYSICAL LAYER"))return copy_field(h,MEMS_FW_HDR_PHYSICAL,h->physical_layer,sizeof(h->physical_layer),v);
    if(equal(k,"ECU TYPE"))return copy_field(h,MEMS_FW_HDR_ECU_TYPE,h->ecu_type,sizeof(h->ecu_type),v);
    if(equal(k,"ENDIAN")){
        if(missing(v))return true;
        if(h->present&MEMS_FW_HDR_ENDIAN)return false;
        if(equal(v,"LITTLE"))h->endian=1;
        else if(equal(v,"BIG"))h->endian=2;else return false;
        h->present|=MEMS_FW_HDR_ENDIAN;return true;
    }
    if(equal(k,"ECU IDENTIFICATION")){
        size_t i=0;while(i<v.n&&v.p[i]!=',')++i;
        if(!set_reference(h,(span){v.p,i}))return false;
        return i==v.n||identity(h,(span){v.p+i+1,v.n-i-1},true);
    }
    return true; /* unknown header keys intentionally ignored */
}
static bool source_reference(mems_firmware_header* h,span line)
{
    const char* marker="from file ";const size_t n=strlen(marker);
    for(size_t i=0;n<=line.n&&i<=line.n-n;++i)if(starts((span){line.p+i,line.n-i},marker)){
        span tail=trim((span){line.p+i+n,line.n-i-n});
        size_t j=0;while(j<tail.n&&tail.p[j]!='.'&&!space(tail.p[j]))++j;
        if(j&&j<tail.n&&starts((span){tail.p+j,tail.n-j},".rcp"))
            return set_reference(h,(span){tail.p,j});
        break;
    }
    return true;
}
/* Strict existing entry points retain their all-or-nothing contract. The
 * evidence entry point explicitly reports malformed lines / missing section
 * while retaining other independently parsed fields. */
static bool parse_header(const uint8_t* data,size_t length,uint32_t format,
    mems_firmware_header* out,size_t* issues_out,bool* section_out)
{
    mems_firmware_header h={0};size_t p=0,issues=0;unsigned pending=0;
    bool marker=false,section=false;
    const bool partial=issues_out!=NULL;
    if(!data||!length||!out||(format!=MEMS_FW_XF1&&format!=MEMS_FW_XF3))return false;
    h.format=format;
    if(length>=3u&&data[0]==0xEFu&&data[1]==0xBBu&&data[2]==0xBFu)p=3;
    while(p<length){
        size_t start=p;bool ascii=true;
        while(p<length&&data[p]!='\r'&&data[p]!='\n'){
            if((data[p]<32u&&data[p]!='\t')||data[p]>126u)ascii=false;
            ++p;
        }
        span line=trim((span){data+start,p-start});
        while(p<length&&(data[p]=='\r'||data[p]=='\n'))++p;
        if(!ascii){
            if(!partial)return false;
            ++issues;
            /* Evidence mode validates each field separately. In particular,
             * a textual XF3 field can contain non-ASCII bytes without
             * invalidating its label or another independently parsed field.
             * Numeric parsers still reject nonnumeric bytes; textual
             * parsers reject controls and enforce their actual capacity. */
        }
        if(!line.n)continue;
        if(!marker){
            /* Only an explicit format marker qualifies the document.
             * A preamble is not a reason to discard a later valid header
             * in evidence mode; do not parse fields before that marker. */
            const bool recognized=starts(line,";*")&&
                contains(line,format==MEMS_FW_XF1?"PETA transfer file":"PETA3 TRANSFER FILE HEADER");
            if(!recognized){
                if(!partial)return false;
                if(ascii)++issues; /* non-ASCII line already counted */
                continue;
            }
            if(format==MEMS_FW_XF1&&!source_reference(&h,line)){
                if(!partial)return false;
                ++issues;
            }
            marker=true;continue;
        }
        if(contains(line,"TUNE CONSTANT INDEX")&&starts(line,";*")){
            section=true;break;
        }
        if(format==MEMS_FW_XF3){
            /* The identifier and identity bytes are independently parseable. */
            size_t k=0;
            while(k<line.n&&line.p[k]!='=')++k;
            if(partial&&k<line.n&&equal(trim((span){line.p,k}),"ECU IDENTIFICATION")){
                span v=trim((span){line.p+k+1,line.n-k-1});size_t i=0;
                while(i<v.n&&v.p[i]!=',')++i;
                if(!set_reference(&h,(span){v.p,i}))++issues;
                if(i<v.n&&!identity(&h,(span){v.p+i+1,v.n-i-1},true))++issues;
            }else{
                mems_firmware_header candidate=h;
                if(xf3_field(&candidate,line))h=candidate;
                else{if(!partial)return false;++issues;}
            }
            continue;
        }
        if(pending&&(starts(line,";*")||
            (partial&&(starts(line,"IDENT ")||starts(line,"IDENT\t"))))){
            /* Missing numeric value must not consume the next independent
             * identification record. Leave the old field absent. */
            if(!partial)return false;
            ++issues;pending=0;
        }
        if(pending){
            if(line.p[0]==';'){++line.p;--line.n;}
            bool ok=pending==MEMS_FW_HDR_CODE_SIZE?set_number(&h,pending,&h.code_size,line,16):
                pending==MEMS_FW_HDR_TUNE_START?set_number(&h,pending,&h.tune_start,line,16):
                set_number(&h,pending,&h.tune_size,line,10);
            if(!ok){if(!partial)return false;++issues;}
            pending=0;continue;
        }
        if(starts(line,";*")){
            if(contains(line,"Code Size"))pending=MEMS_FW_HDR_CODE_SIZE;
            else if(contains(line,"Tune Area Start"))pending=MEMS_FW_HDR_TUNE_START;
            else if(contains(line,"Tune Area Size"))pending=MEMS_FW_HDR_TUNE_SIZE;
        }else if(starts(line,"IDENT ")||starts(line,"IDENT\t")){
            if(!identity(&h,(span){line.p+5,line.n-5},false)){if(!partial)return false;++issues;}
        }
    }
    if(!marker)return false;
    if(!partial&&(!section||pending||
       !(h.present&(MEMS_FW_HDR_REFERENCE|MEMS_FW_HDR_ID|MEMS_FW_HDR_CODE_SIZE))))return false;
    if(partial){
        if(pending)++issues;
        if(!section)++issues;
        *issues_out=issues;*section_out=section;
    }
    *out=h;return true;
}
bool mems_manager_firmware_parse_xf1(const uint8_t* data,size_t length,mems_firmware_header* out)
{return parse_header(data,length,MEMS_FW_XF1,out,NULL,NULL);}
bool mems_manager_firmware_parse_xf3(const uint8_t* data,size_t length,mems_firmware_header* out)
{return parse_header(data,length,MEMS_FW_XF3,out,NULL,NULL);}
bool mems_manager_firmware_parse_header_partial(const uint8_t* data,size_t length,uint32_t format,
    mems_firmware_header* out,size_t* issues,bool* section_found)
{
    if(!issues||!section_found)return false;
    return parse_header(data,length,format,out,issues,section_found);
}
