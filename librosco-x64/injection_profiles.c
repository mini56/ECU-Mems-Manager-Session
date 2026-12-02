#include "injection_profiles.h"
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
typedef struct entry { char id[9]; mems_injection_profile profile; } entry;
static const entry catalogue[]={
#include "injection_profiles_data.inc"
};
bool mems_manager_injection_read_firmware_profile(const char* id,size_t length,mems_injection_profile* output)
{
    if(!id||!output||length!=8u)return false;
    for(size_t i=0;i<sizeof(catalogue)/sizeof(catalogue[0]);++i)
        if(firmware_name_equal(id,catalogue[i].id)){*output=catalogue[i].profile;return true;}
    return false;
}
bool mems_manager_injection_calculate_sample(const mems_injection_profile* p,
    uint16_t base,uint16_t source,uint16_t state,bool have_previous,uint8_t previous,mems_injection_sample* output)
{
    mems_injection_sample s={0};
    int64_t width;
    if(!p||!output||!p->base_ns||p->incremental>1u)return false;
    s.base_ns=(uint64_t)base*p->base_ns;s.final_ns=s.base_ns;
    switch(p->kind){
    case MEMS_INJ_DIRECT:
        if(p->incremental||p->source_ns)return false;
        break;
    case MEMS_INJ_ADDITIVE:case MEMS_INJ_ASYNC:
        if(!p->source_ns||state>255u)return false;
        s.state_known=!p->incremental||have_previous;
        s.transient_active=s.state_known&&state!=0u&&(!p->incremental||state!=previous);
        if(s.transient_active){
            const uint32_t raw=p->kind==MEMS_INJ_ADDITIVE?((uint32_t)source*0xC001u)>>16:source;
            s.transient_ns=(int64_t)((uint64_t)raw*p->source_ns);
            if(p->kind==MEMS_INJ_ADDITIVE)s.final_ns+=(uint64_t)s.transient_ns;
        }
        break;
    case MEMS_INJ_CONDITIONAL:
        if(p->incremental||p->base_ns!=1000u||p->source_ns!=1000u)return false;
        s.state_known=1;s.transient_active=state==0x8000u;
        if(s.transient_active){
            uint16_t adjusted=(uint16_t)((uint32_t)base+source+0x8000u);
            if(adjusted&0x8000u)adjusted=0;
            s.final_ns=(uint64_t)adjusted*1000u;
            s.transient_ns=(int64_t)s.final_ns-(int64_t)s.base_ns;
        }
        break;
    case MEMS_INJ_SCHEDULED:case MEMS_INJ_DOUBLED:
        if(p->incremental||p->source_ns!=1000u||p->base_ns!=(p->kind==MEMS_INJ_DOUBLED?16000u:8000u))return false;
        width=(int64_t)base*8+(int64_t)source-0x8000;
        if(p->kind==MEMS_INJ_DOUBLED){
            if(width>0x7FFB){width=(int64_t)base*4+(int64_t)source-0x8000;if(width>0x7FFB)width=0x7FFB;}
            if(width<0)width=0;
            width*=2;
        }
        if(width<0)width=0;
        if(width>65535)width=65535;
        s.final_ns=(uint64_t)width*1000u;
        break;
    default:return false;
    }
    *output=s;return true;
}
