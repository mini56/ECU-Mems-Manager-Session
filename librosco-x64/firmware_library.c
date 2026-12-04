#include "firmware_library.h"
#include <string.h>
static const mems_injection_catalogue_row injection_rows[]={
#include "injection_profiles_data.inc"
};
static const mems_dtc_catalogue_row dtc_rows[]={
#include "dtc_profiles_data.inc"
};
static const mems_firmware_file files[]={
#include "firmware_library_data.inc"
};
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
_Static_assert(COUNT(injection_rows)==296u,"injection count");
_Static_assert(COUNT(dtc_rows)==123u,"DTC count");
_Static_assert(COUNT(files)==1326u,"archive count");
static unsigned char upper(unsigned char c)
{return c>='a'&&c<='z'?(unsigned char)(c-'a'+'A'):c;}
static bool equal_ascii(const char* a,const char* b,size_t n)
{for(size_t i=0;i<n;++i)if(upper((unsigned char)a[i])!=upper((unsigned char)b[i]))return false;return true;}
static bool valid_ref(const char* s,size_t n)
{
    if(!s||!n||n>8u)return false;
    for(size_t i=0;i<n;++i){unsigned char c=upper((unsigned char)s[i]);
        if(!((c>='A'&&c<='Z')||(c>='0'&&c<='9')))return false;}
    return true;
}
static bool valid_family(uint32_t f)
{return f==0u||f==13u||f==16u||f==17u||f==19u||f==20u||f==33u||f==34u;}
size_t mems_manager_injection_profile_count(void){return COUNT(injection_rows);}
bool mems_manager_injection_profile_at(size_t index,mems_injection_catalogue_row* out)
{if(!out||index>=COUNT(injection_rows))return false;*out=injection_rows[index];return true;}
size_t mems_manager_dtc_profile_count(void){return COUNT(dtc_rows);}
bool mems_manager_dtc_profile_at(size_t index,mems_dtc_catalogue_row* out)
{if(!out||index>=COUNT(dtc_rows))return false;*out=dtc_rows[index];return true;}
bool mems_manager_dtc_find_identity(uint32_t identity,size_t start,size_t* found,mems_dtc_catalogue_row* out)
{
    if(!found||!out||identity>0xFFFFFFu)return false;
    for(size_t i=start;i<COUNT(dtc_rows);++i)if(dtc_rows[i].identity==identity){
        *out=dtc_rows[i];*found=i;return true;}
    return false;
}
uint32_t mems_manager_firmware_documented_capabilities(uint32_t family,
    const char* reference,size_t length,bool has_identity,uint32_t identity)
{
    uint32_t result=0;
    /* A numeric identity hit is independent documentary evidence. The
     * NA catalogue may contain several matching rows; never select a
     * profile or imply ECU identity from this flag alone. */
    if(has_identity&&identity<=0xFFFFFFu){
        for(size_t i=0;i<COUNT(dtc_rows);++i)if(dtc_rows[i].identity==identity){
            result|=MEMS_FW_EVIDENCE_DTC_ID_CANDIDATE;break;
        }
    }
    if(!valid_ref(reference,length))return result;
    /* An out-of-range identity does not invalidate independent file/name evidence. */
    for(size_t i=0;i<COUNT(files);++i)
        if((!family||files[i].family==family)&&strlen(files[i].reference)==length&&equal_ascii(reference,files[i].reference,length)){
            result|=MEMS_FW_EVIDENCE_ARCHIVE;break;}
    if(length!=8u)return result;
    /* Each source is independent: a name hit remains documentary evidence,
     * even if another archive/family/identity source does not match.
     * Only the identity-confirmed flag requires independently confirmed NA. */
    for(size_t i=0;i<COUNT(injection_rows);++i)if(equal_ascii(reference,injection_rows[i].reference,8u)){
        result|=MEMS_FW_EVIDENCE_INJECTION_NAME;break;}
    for(size_t i=0;i<COUNT(dtc_rows);++i)if(equal_ascii(reference,dtc_rows[i].reference,8u)){
        result|=MEMS_FW_EVIDENCE_DTC_NA_NAME;
        if(family==MEMS_FW_16_NA&&has_identity&&identity<=0xFFFFFFu)
            result|=identity==dtc_rows[i].identity?MEMS_FW_EVIDENCE_DTC_NA_ID:MEMS_FW_EVIDENCE_DTC_ID_MISMATCH;
        /* Multiple rows may share a name; examine every row. */
    }
    if(result&MEMS_FW_EVIDENCE_DTC_NA_ID)result&=~MEMS_FW_EVIDENCE_DTC_ID_MISMATCH;
    return result;
}
size_t mems_manager_firmware_file_count(void){return COUNT(files);}
bool mems_manager_firmware_file_at(size_t index,mems_firmware_file* out)
{if(!out||index>=COUNT(files))return false;*out=files[index];return true;}
bool mems_manager_firmware_find_reference(const char* reference,size_t length,
    uint32_t family,uint32_t format,size_t start,size_t* found,mems_firmware_file* out)
{
    if(!found||!out||!valid_ref(reference,length)||!valid_family(family)||format>MEMS_FW_ASM)return false;
    for(size_t i=start;i<COUNT(files);++i)
        if((!family||files[i].family==family)&&(!format||files[i].format==format)&&
           strlen(files[i].reference)==length&&equal_ascii(reference,files[i].reference,length)){
            *out=files[i];*found=i;return true;}
    return false;
}
bool mems_manager_firmware_find_sha256(const char* sha256,size_t length,size_t start,size_t* found,mems_firmware_file* out)
{
    if(!sha256||length!=64u||!found||!out)return false;
    for(size_t j=0;j<length;++j){unsigned char c=upper((unsigned char)sha256[j]);
        if(!((c>='0'&&c<='9')||(c>='A'&&c<='F')))return false;}
    for(size_t i=start;i<COUNT(files);++i)if(equal_ascii(sha256,files[i].sha256,64u)){
        *out=files[i];*found=i;return true;}
    return false;
}
