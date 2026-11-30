#include "fault_states.h"
#include <string.h>

static bool valid_frame(const uint8_t* frame,size_t n)
{
    return n ? frame && n<=255u && frame[0]==n : frame==NULL;
}

bool mems_manager_rosco_decode_variant_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const mems_rosco_dtc_profile* profile,
    mems_rosco_dtc_group* output,size_t capacity)
{
    static const uint8_t offsets[]={13,14,5,14,17,22,16};
    mems_rosco_dtc_group result[MEMS_ROSCO_DTC_GROUPS]={0};
    if(!output||capacity<MEMS_ROSCO_DTC_GROUPS||(!length80&&!length7d)||
       !valid_frame(frame80,length80)||!valid_frame(frame7d,length7d))return false;
    if(profile&&((profile->dtc0_mask!=0x03u&&profile->dtc0_mask!=0x23u)||
       profile->dtc1_bit04>MEMS_DTC_THROTTLE_SWITCH||profile->dtc1_bit08>MEMS_DTC_THROTTLE_SWITCH||
       profile->dtc2_bit04>MEMS_DTC_THROTTLE_SWITCH))return false;
    for(size_t i=0;i<MEMS_ROSCO_DTC_GROUPS;++i){
        const bool a=i<2u;
        const uint8_t* frame=a?frame80:frame7d;
        const size_t length=a?length80:length7d;
        mems_rosco_dtc_group* g=&result[i];
        uint8_t faults=0,states=0;
        if(offsets[i]>=length)continue;
        g->raw=frame[offsets[i]];
        g->availability=MEMS_DTC_UNVERIFIED;
        g->unknown_bits=g->raw;
        if(!profile||length!=(a?28u:32u))continue;
        if(i>=3u){
            if(g->raw==255u){g->availability=MEMS_DTC_NOT_USED;g->unknown_bits=0;}
            continue;
        }
        g->availability=MEMS_DTC_AVAILABLE;
        if(i==0u){
            faults=profile->dtc0_mask;
            g->circuit[0]=MEMS_DTC_COOLANT;g->circuit[1]=MEMS_DTC_INTAKE;
            if(faults&0x20u)g->circuit[5]=MEMS_DTC_FUEL_TEMP;
        }else if(i==1u){
            faults=0xBEu;
            g->circuit[1]=MEMS_DTC_FUEL_PUMP;g->circuit[2]=profile->dtc1_bit04;
            g->circuit[3]=profile->dtc1_bit08;g->circuit[4]=MEMS_DTC_CANISTER;
            g->circuit[5]=MEMS_DTC_MAP;g->circuit[7]=MEMS_DTC_THROTTLE;
        }else{
            faults=0x14u;states=0x40u;
            g->circuit[2]=profile->dtc2_bit04;g->circuit[4]=MEMS_DTC_SYNC;
            g->circuit[6]=MEMS_DTC_THROTTLE_SWITCH;
        }
        g->fault_bits=g->raw&faults;g->state_bits=g->raw&states;
        g->unknown_bits=g->raw&(uint8_t)~(faults|states);
    }
    memcpy(output,result,sizeof(result));return true;
}

/* Exact 44 documented locations from Session 298 mems2jprotocol.h.
 * Offset 12 mask 04 is deliberately ambiguous, not assigned to a circuit. */
typedef struct rule {uint8_t offset,mask,circuit,kind;} rule;
#define LOW MEMS_2J_DTC_LOW
#define HIGH MEMS_2J_DTC_HIGH
#define PRESENT MEMS_2J_DTC_PRESENT
#define HIST MEMS_2J_DTC_HISTORIC
static const rule mpi_rules[]={
    {4,0x40,MEMS_DTC_AMBIENT,LOW},{4,0x20,MEMS_DTC_SUPPLY,LOW},{4,0x10,MEMS_DTC_OIL,LOW},
    {4,0x04,MEMS_DTC_COOLANT,LOW},{4,0x01,MEMS_DTC_SYSTEM,LOW},
    {5,0x80,MEMS_DTC_BATTERY,LOW},{5,0x10,MEMS_DTC_LAMBDA,LOW},{5,0x04,MEMS_DTC_THROTTLE,LOW},
    {5,0x02,MEMS_DTC_INTAKE,LOW},{5,0x01,MEMS_DTC_MAP,LOW},
    {8,0x40,MEMS_DTC_AMBIENT,HIGH},{8,0x20,MEMS_DTC_SUPPLY,HIGH},{8,0x10,MEMS_DTC_OIL,HIGH},
    {8,0x04,MEMS_DTC_COOLANT,HIGH},{8,0x01,MEMS_DTC_SYSTEM,HIGH},
    {9,0x80,MEMS_DTC_BATTERY,HIGH},{9,0x10,MEMS_DTC_LAMBDA,HIGH},{9,0x04,MEMS_DTC_THROTTLE,HIGH},
    {9,0x02,MEMS_DTC_INTAKE,HIGH},{9,0x01,MEMS_DTC_MAP,HIGH},
    {12,0x40,MEMS_DTC_AMBIENT,PRESENT},{12,0x20,MEMS_DTC_SUPPLY,PRESENT},{12,0x10,MEMS_DTC_OIL,PRESENT},
    {12,0x04,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS},
    {13,0x80,MEMS_DTC_BATTERY,PRESENT},{13,0x10,MEMS_DTC_LAMBDA,PRESENT},
    {13,0x04,MEMS_DTC_THROTTLE,PRESENT},{13,0x02,MEMS_DTC_INTAKE,PRESENT},{13,0x01,MEMS_DTC_MAP,PRESENT},
    {23,0x08,MEMS_DTC_MAP,PRESENT},{23,0x04,MEMS_DTC_OIL,PRESENT},
    {23,0x02,MEMS_DTC_INTAKE,PRESENT},{23,0x01,MEMS_DTC_COOLANT,PRESENT},
    {25,0x08,MEMS_DTC_MAP,HIST},{25,0x04,MEMS_DTC_OIL,HIST},
    {25,0x02,MEMS_DTC_INTAKE,HIST},{25,0x01,MEMS_DTC_COOLANT,HIST},
    {26,0x01,MEMS_DTC_SPEED,PRESENT},{26,0x02,MEMS_DTC_GEARBOX,PRESENT},
    {26,0x10,MEMS_DTC_TRIM1,PRESENT},{26,0x20,MEMS_DTC_TRIM2,PRESENT},
    {28,0x01,MEMS_DTC_SPEED,HIST},{28,0x02,MEMS_DTC_GEARBOX,HIST},{28,0x10,MEMS_DTC_TRIM,HIST}
};
#undef LOW
#undef HIGH
#undef PRESENT
#undef HIST
_Static_assert(sizeof(mpi_rules)/sizeof(mpi_rules[0])==MEMS_2J_DTC_ENTRIES,"2J rule count");
bool mems_manager_mems2j_decode_fault_states(const uint8_t* payload,size_t length,
    bool confirmed_mpi,mems_2j_dtc_snapshot* output)
{
    mems_2j_dtc_snapshot result;
    if(!payload||!output||length<2u||length>MEMS_2J_DTC_MAX_BYTES||
       payload[0]!=0x61u||payload[1]!=0x19u)return false;
    memset(&result,0,sizeof(result));
    result.length=(uint16_t)length;result.complete=length>=29u;
    memcpy(result.raw,payload,length);memcpy(result.unknown+2,payload+2,length-2u);
    if(confirmed_mpi){
        result.qualified=1u;result.count=MEMS_2J_DTC_ENTRIES;
        for(size_t i=0;i<MEMS_2J_DTC_ENTRIES;++i){
            const rule* r=&mpi_rules[i];mems_2j_dtc_entry* e=&result.entries[i];
            e->offset=r->offset;e->mask=r->mask;e->circuit=r->circuit;e->kind=r->kind;
            if(r->offset<length){
                e->present=1u;e->active=(payload[r->offset]&r->mask)!=0;
                if(r->kind!=MEMS_2J_DTC_AMBIGUOUS)result.unknown[r->offset]&=(uint8_t)~r->mask;
            }
        }
    }
    *output=result;return true;
}
