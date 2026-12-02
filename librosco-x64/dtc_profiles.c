#include "fault_states.h"
#include <string.h>
static bool firmware_name_equal(const char* a,const char* b)
{
    for(size_t i=0;i<8u;++i){
        unsigned char x=(unsigned char)a[i],y=(unsigned char)b[i];
        if(x>='a'&&x<='z')x=(unsigned char)(x-'a'+'A');
        if(y>='a'&&y<='z')y=(unsigned char)(y-'a'+'A');
        if(x!=y)return false;
    }
    return true;
}

typedef struct dtc_profile_row {
    char firmware[9];
    uint32_t identity;
    mems_rosco_dtc_profile profile;
} dtc_profile_row;

/* Session 298: mems16na_profiles.inc, blob 2f83d9b2a08a33837306415c23c5e8ca4a912ed1. */
static const dtc_profile_row rows[]={
#include "dtc_profiles_data.inc"
};
_Static_assert(sizeof(rows)/sizeof(rows[0])==123u,"DTC profile count");

bool mems_manager_rosco_get_dtc_profile(bool confirmed_na,const char* firmware,size_t length,
    bool has_identity,uint32_t identity,mems_rosco_dtc_profile* output)
{
    if(!confirmed_na||!firmware||length!=8u||!output)return false;
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);++i){
        if(!firmware_name_equal(firmware,rows[i].firmware))continue;
        if(has_identity&&identity!=rows[i].identity)return false;
        *output=rows[i].profile;
        return true;
    }
    return false;
}
