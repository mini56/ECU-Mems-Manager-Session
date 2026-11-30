#include "fault_states.h"
#include <string.h>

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
        if(memcmp(firmware,rows[i].firmware,8u)!=0)continue;
        if(has_identity&&identity!=rows[i].identity)return false;
        *output=rows[i].profile;
        return true;
    }
    return false;
}
