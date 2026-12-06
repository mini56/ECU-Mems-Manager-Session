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
    if(!output||capacity<MEMS_ROSCO_DTC_GROUPS)return false;
    /* Each frame is independent evidence; never read the malformed side. */
    if(!valid_frame(frame80,length80)){frame80=NULL;length80=0;}
    if(!valid_frame(frame7d,length7d)){frame7d=NULL;length7d=0;}
    if(!length80&&!length7d)return false;
    /* A malformed description of one group must not invalidate an
     * independent, caller-qualified description of another group. */
    const bool qualified0=profile&&(profile->dtc0_mask==0x03u||profile->dtc0_mask==0x23u);
    /* Zero is MEMS_DTC_UNKNOWN, not a qualified circuit. Do not remove
     * its bit from the raw unknown mask or claim a complete mapping. */
    const bool qualified04=profile&&profile->dtc1_bit04!=MEMS_DTC_UNKNOWN&&profile->dtc1_bit04<=MEMS_DTC_THROTTLE_SWITCH;
    const bool qualified08=profile&&profile->dtc1_bit08!=MEMS_DTC_UNKNOWN&&profile->dtc1_bit08<=MEMS_DTC_THROTTLE_SWITCH;
    const bool qualified1=qualified04&&qualified08;
    const bool qualified2=profile&&profile->dtc2_bit04!=MEMS_DTC_UNKNOWN&&profile->dtc2_bit04<=MEMS_DTC_THROTTLE_SWITCH;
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
        /* The caller's independently established NA layout documents FF
         * in groups 3..6. Any contradictory byte remains unclassified. */
        if(profile&&i>=3u){
            if(g->raw==255u){g->availability=MEMS_DTC_NOT_USED;g->unknown_bits=0;}
            continue;
        }
        const bool qualified=i==0u?qualified0:i==1u?qualified1:i==2u?qualified2:false;
        if(!qualified){
            /* Common ordinary-frame masks from the active program. Partial
             * semantics never imply that the remaining indicators are clear. */
            if(i==0u){faults=0x03u;g->circuit[0]=MEMS_DTC_COOLANT;g->circuit[1]=MEMS_DTC_INTAKE;}
            else if(i==1u){faults=0xA2u;g->circuit[1]=MEMS_DTC_FUEL_PUMP;
                g->circuit[5]=MEMS_DTC_MAP;g->circuit[7]=MEMS_DTC_THROTTLE;
                /* Preserve each independently supplied valid bit mapping.
                 * The group remains unverified, and the invalid bit is raw. */
                if(qualified04){faults|=0x04u;g->circuit[2]=profile->dtc1_bit04;}
                if(qualified08){faults|=0x08u;g->circuit[3]=profile->dtc1_bit08;}
                /* A supplied NA profile asserts the layout independently
                 * of the two variant-specific circuit labels. */
                if(profile){faults|=0x10u;g->circuit[4]=MEMS_DTC_CANISTER;}
            }else if(i==2u&&profile){
                /* Only 04 depends on the variable circuit mapping. */
                faults=0x10u;states=0x40u;
                g->circuit[4]=MEMS_DTC_SYNC;g->circuit[6]=MEMS_DTC_THROTTLE_SWITCH;
            }
            g->fault_bits=g->raw&faults;
            g->state_bits=g->raw&states;
            g->unknown_bits=g->raw&(uint8_t)~(faults|states);
            /* Only the common ordinary groups can be fully interpreted
             * without a profile, and only if no unclassified bit is set.
             * A malformed supplied profile remains independently unverified. */
            if(!profile&&i<2u&&!g->unknown_bits)g->availability=MEMS_DTC_AVAILABLE;
            continue;
        }
        /* FF alone does not establish that an entire group is unused. */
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

/* Compact historical 44-slot order, revised against the nine-ROM
 * research and current common 61/19 decoder. The five unconfirmed
 * candidate bits remain visible as raw, not as qualified circuits. */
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
    {12,0x04,MEMS_DTC_COOLANT,PRESENT},
    {13,0x80,MEMS_DTC_BATTERY,PRESENT},{13,0x10,MEMS_DTC_LAMBDA,PRESENT},
    {13,0x04,MEMS_DTC_THROTTLE,PRESENT},{13,0x02,MEMS_DTC_INTAKE,PRESENT},{13,0x01,MEMS_DTC_MAP,PRESENT},
    {23,0x08,MEMS_DTC_MAP,PRESENT},{23,0x04,MEMS_DTC_OIL,PRESENT},
    {23,0x02,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS},{23,0x01,MEMS_DTC_COOLANT,PRESENT},
    {25,0x08,MEMS_DTC_MAP,HIST},{25,0x04,MEMS_DTC_OIL,HIST},
    {25,0x02,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS},{25,0x01,MEMS_DTC_COOLANT,HIST},
    {26,0x01,MEMS_DTC_SPEED,PRESENT},{26,0x02,MEMS_DTC_GEARBOX,PRESENT},
    {26,0x10,MEMS_DTC_TRIM1,PRESENT},{26,0x20,MEMS_DTC_TRIM2,PRESENT},
    {28,0x01,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS},{28,0x02,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS},{28,0x10,MEMS_DTC_UNKNOWN,MEMS_2J_DTC_AMBIGUOUS}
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
    result.length=(uint16_t)length;result.complete=length>=28u;
    memcpy(result.raw,payload,length);memcpy(result.unknown+2,payload+2,length-2u);
    /* The historical flag records the caller's independent MPI evidence.
     * It no longer gates common decoding or the availability of any slot. */
    result.qualified=(uint8_t)confirmed_mpi;result.count=MEMS_2J_DTC_ENTRIES;
    for(size_t i=0;i<MEMS_2J_DTC_ENTRIES;++i){
        const rule* r=&mpi_rules[i];mems_2j_dtc_entry* e=&result.entries[i];
        e->offset=r->offset;e->mask=r->mask;e->circuit=r->circuit;e->kind=r->kind;
        if(r->offset<length){
            e->present=1u;e->active=(payload[r->offset]&r->mask)!=0;
            if(r->kind!=MEMS_2J_DTC_AMBIGUOUS)result.unknown[r->offset]&=(uint8_t)~r->mask;
        }
    }
    *output=result;return true;
}

/* Tables transcribed from the 21/19 row of the service 21 descriptor
 * table reached by the ASM dispatch in each pinned firmware. Every row
 * contains nine RAM blocks (selector 0) in lengths 4,4,4,4,4,2,2,1,1.
 * See LOT75_2J_FIRMWARE_DTC_20261202.md for immutable blob references.
 * These are passive descriptions, never used as memory read permissions. */
typedef struct table19_profile {
    char reference[9];
    uint32_t rom_table_row;
    uint16_t ram[9];
    bool described;
} table19_profile;
static const table19_profile table19_profiles[]={
    {"ADJMP002",0x1118c6u,{0x58cu,0x588u,0x14u,0x228u,0x590u,0x36au,0x5a8u,0x509u,0x5b0u},true},
    {"ADJMP003",0x1119b8u,{0x594u,0x590u,0x14u,0x228u,0x598u,0x374u,0x5b0u,0x513u,0x5b8u},true},
    {"KMJ7P003",0x112cfeu,{0x660u,0x65cu,0x14u,0x2a8u,0x664u,0x412u,0x67cu,0x5d3u,0x686u},true},
    {"KMJ7V001",0x113648u,{0x668u,0x664u,0x14u,0x2b8u,0x66cu,0x422u,0x684u,0x5e0u,0x68eu},true},
    {"KSJ3P008",0x112194u,{0x5b0u,0x5acu,0x14u,0x248u,0x5b4u,0x382u,0x5ccu,0x52cu,0x5d4u},false},
    {"KSJ3P010",0x112076u,{0x5acu,0x5a8u,0x14u,0x240u,0x5b0u,0x382u,0x5c8u,0x52au,0x5d0u},false},
    {"KSJBI009",0x111c64u,{0x5f0u,0x5ecu,0x68u,0x288u,0x5f4u,0x3c8u,0x60cu,0x56du,0x614u},true},
    {"KSJBP005",0x111c1cu,{0x59cu,0x598u,0x14u,0x234u,0x5a0u,0x374u,0x5b8u,0x519u,0x5c0u},true},
    {"KSJBP007",0x111c7au,{0x59cu,0x598u,0x14u,0x234u,0x5a0u,0x374u,0x5b8u,0x519u,0x5c0u},true},
};
typedef struct table19_flag {uint8_t offset,mask;char symbol[48];} table19_flag;
static const table19_flag table19_flags[]={
    {3u,0x1u,"ai_vis_1_diag_log_low"},
    {4u,0x4u,"ai_coolant_temp_log_low"},
    {4u,0x8u,"ai_fuel_temp_log_low"},
    {4u,0x10u,"ai_oil_temp_log_low"},
    {4u,0x20u,"ai_sensor_supply_vlt_log_low"},
    {4u,0x40u,"ai_ambient_air_temp_log_low"},
    {4u,0x80u,"ai_purge_diag_log_low"},
    {5u,0x1u,"ai_man_abs_pres_1_log_low"},
    {5u,0x2u,"ai_inlet_air_temp_log_low"},
    {5u,0x4u,"ai_throttle_pot_vlt_log_low"},
    {5u,0x8u,"ai_knock_voltage_log_low"},
    {5u,0x10u,"ai_o2_sense_1_log_low"},
    {5u,0x20u,"ai_o2_sense_2_log_low"},
    {5u,0x40u,"ai_egr_pot_log_low"},
    {5u,0x80u,"ai_battery_voltage_log_low"},
    {7u,0x1u,"ai_vis_1_diag_log_hi"},
    {8u,0x4u,"ai_coolant_temp_log_hi"},
    {8u,0x8u,"ai_fuel_temp_log_hi"},
    {8u,0x10u,"ai_oil_temp_log_hi"},
    {8u,0x20u,"ai_sensor_supply_vlt_log_hi"},
    {8u,0x40u,"ai_ambient_air_temp_log_hi"},
    {8u,0x80u,"ai_purge_diag_log_hi"},
    {9u,0x1u,"ai_man_abs_pres_1_log_hi"},
    {9u,0x2u,"ai_inlet_air_temp_log_hi"},
    {9u,0x4u,"ai_throttle_pot_vlt_log_hi"},
    {9u,0x8u,"ai_knock_voltage_log_hi"},
    {9u,0x10u,"ai_o2_sense_1_log_hi"},
    {9u,0x20u,"ai_o2_sense_2_log_hi"},
    {9u,0x40u,"ai_egr_pot_log_hi"},
    {9u,0x80u,"ai_battery_voltage_log_hi"},
    {13u,0x1u,"ai_man_abs_pres_1_flt_actv"},
    {13u,0x2u,"ai_inlet_air_temp_flt_actv"},
    {13u,0x4u,"ai_throttle_pot_flt_active"},
    {13u,0x80u,"ai_battery_voltage_flt_actv"},
    {24u,0x2u,"cr_sync_loss_log"},
    {26u,0x1u,"vs_sensor_fault"},
    {26u,0x2u,"jl_link_failure"},
    {27u,0x1u,"vs_sensor_fault_log"},
    {27u,0x2u,"jl_link_failure_log"},
};
_Static_assert(sizeof(table19_flags)/sizeof(table19_flags[0])==MEMS_2J_TABLE_FLAG_COUNT,"2J documented flag count");
static bool table19_equal(const char* ref,const char* known,size_t n)
{
    if(n!=8u||!ref)return false;
    for(size_t i=0;i<n;++i){
        unsigned char c=(unsigned char)ref[i];
        if(c>='a'&&c<='z')c=(unsigned char)(c-'a'+'A');
        if(c!=(unsigned char)known[i])return false;
    }
    return true;
}
bool mems_manager_mems2j_decode_firmware_faults(const uint8_t* payload,size_t length,
    const char* reference,size_t reference_length,mems_2j_firmware_dtc* out)
{
    static const uint8_t block_size[]={4,4,4,4,4,2,2,1,1};
    mems_2j_firmware_dtc r;
    const table19_profile* p=NULL;
    if(!payload||!out||length<2u||length>MEMS_2J_DTC_MAX_BYTES||
       payload[0]!=0x61u||payload[1]!=0x19u)return false;
    memset(&r,0,sizeof(r));
    r.length=(uint16_t)length;memcpy(r.raw,payload,length);
    /* Presence describes the actual wire prefix, not whether its RAM
     * source is known. A longer packet also contains these wire bytes. */
    for(size_t i=0;i<MEMS_2J_TABLE_DATA_BYTES;++i)
        r.present[i]=(uint8_t)(i+2u<length);
    for(size_t i=0;i<sizeof(table19_profiles)/sizeof(table19_profiles[0]);++i)
        if(table19_equal(reference,table19_profiles[i].reference,reference_length)){p=&table19_profiles[i];break;}
    if(p){
        r.layout_known=1;r.rom_table_row=p->rom_table_row;
        r.documented_flags=(uint8_t)p->described;
        r.length_matches=length==MEMS_2J_TABLE_PAYLOAD_BYTES;
        /* An oversized reply contradicts this exact RAM table. Do not
         * assign addresses, but the independent common wire labels below
         * remain available. */
        if(length<=MEMS_2J_TABLE_PAYLOAD_BYTES){
            size_t pos=0;
            for(size_t i=0;i<sizeof(block_size)/sizeof(block_size[0]);++i)
                for(unsigned j=0;j<block_size[i];++j){
                    r.ram_address[pos++]=(uint16_t)(p->ram[i]+j);
                }
        }
    }
    /* Every one of these 39 wire offset/mask pairs is independently
     * DOCUMENTED in common19_labels. The seven XF3 descriptions give
     * their canonical symbols, not an eligibility list. Publish the
     * common wire evidence without requiring a name or RAM address.
     * Only an exact described table can attribute the symbol to RAM. */
    r.flag_count=MEMS_2J_TABLE_FLAG_COUNT;
    for(size_t i=0;i<MEMS_2J_TABLE_FLAG_COUNT;++i){
        const table19_flag* source=&table19_flags[i];mems_2j_table_flag* dest=&r.flags[i];
        dest->offset=source->offset;dest->mask=source->mask;
        if(p&&p->described&&length<=MEMS_2J_TABLE_PAYLOAD_BYTES)
            dest->ram_address=r.ram_address[source->offset-2u];
        memcpy(dest->symbol,source->symbol,sizeof(dest->symbol));
        if(source->offset<length){
            dest->present=1;dest->bit_set=(uint8_t)((payload[source->offset]&source->mask)!=0);
            r.described_mask[source->offset]|=source->mask;
        }
    }
    *out=r;return true;
}

bool mems_manager_rosco_decode_qualified_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const mems_rosco_dtc_layout* layouts,
    size_t layout_count,mems_rosco_dtc_evidence* out)
{
    static const uint8_t offsets[]={13,14,5,14,17,22,16};
    mems_rosco_dtc_evidence r={0};
    if(!out)return false;
    if(!valid_frame(frame80,length80)){frame80=NULL;length80=0;}
    if(!valid_frame(frame7d,length7d)){frame7d=NULL;length7d=0;}
    if(!length80&&!length7d)return false;
    /* Each of the seven ABI groups has a fixed index. Additional
     * descriptors have no defined projection in this output, but cannot
     * invalidate the independently qualified prefix. Never access them. */
    if(!layouts)layout_count=0;
    else if(layout_count>MEMS_ROSCO_DTC_GROUPS)layout_count=MEMS_ROSCO_DTC_GROUPS;
    r.length80=(uint8_t)length80;r.length7d=(uint8_t)length7d;
    if(length80)memcpy(r.raw80,frame80,length80);
    if(length7d)memcpy(r.raw7d,frame7d,length7d);
    /* The established ordinary masks need neither an identity nor an
     * exact-layout descriptor. Use the same common engine as the other
     * legacy DTC entry points, not an additional firmware selector. */
    mems_rosco_dtc_group common[MEMS_ROSCO_DTC_GROUPS];
    if(!mems_manager_rosco_decode_variant_dtc(frame80,length80,frame7d,length7d,NULL,
        common,MEMS_ROSCO_DTC_GROUPS))return false;
    for(size_t i=0;i<MEMS_ROSCO_DTC_GROUPS;++i){
        const mems_rosco_dtc_layout* p=i<layout_count?&layouts[i]:NULL;
        mems_rosco_dtc_group* g=&r.groups[i];
        uint8_t frame=i<2u?0x80u:0x7Du,offset=offsets[i];
        bool qualified=p&&p->frame;
        uint8_t usable_faults=0,usable_states=0;
        bool incomplete_mapping=false;
        if(p){
            const uint8_t known=(uint8_t)(p->fault_mask|p->state_mask);
            bool valid=true;
            if(!qualified){
                if(p->exact_length||p->offset||known||p->active_low_mask||p->not_used)valid=false;
            }else{
                if((p->frame!=0x80u&&p->frame!=0x7Du)||!p->offset||
                   p->offset>=p->exact_length||p->not_used>1u||
                   (p->not_used&&(known||p->active_low_mask)))valid=false;
            }
            /* Frame/location and a contradictory whole-group NOT_USED
             * declaration are structural. Mask overlap, polarity and
             * circuit-label errors affect individual bits only. Keep the
             * conflicting bit raw and the entire group unverified; preserve
             * other mappings whose independent requirements are met. */
            for(unsigned bit=0;bit<8u;++bit){
                const uint8_t mask=(uint8_t)(1u<<bit);
                const bool classified=(known&mask)!=0;
                const bool conflict=((p->fault_mask&p->state_mask&mask)!=0)||
                    ((p->active_low_mask&mask)!=0&&!(p->fault_mask&mask));
                if(conflict||(classified?(!p->circuit[bit]||p->circuit[bit]>MEMS_DTC_CRUISE_OUTPUT):p->circuit[bit]!=0)){
                    incomplete_mapping=true;
                    if(!qualified||p->not_used)valid=false;
                }else if(classified){
                    usable_faults|=(uint8_t)(p->fault_mask&mask);
                    usable_states|=(uint8_t)(p->state_mask&mask);
                }
            }
            /* An explicitly empty, valid descriptor means there is no
             * specialised mapping; it cannot erase the ordinary mapping.
             * Invalid/contradictory or alternate layouts are not inferred. */
            if(!p->frame&&valid&&!incomplete_mapping){*g=common[i];continue;}
            qualified=qualified&&valid;
            if(qualified){frame=p->frame;offset=p->offset;}
        }else{*g=common[i];continue;}
        const size_t n=frame==0x80u?length80:length7d;
        const uint8_t* raw=frame==0x80u?r.raw80:r.raw7d;
        if(offset>=n)continue;
        g->raw=raw[offset];g->unknown_bits=g->raw;
        g->availability=MEMS_DTC_UNVERIFIED;
        if(!qualified||n!=p->exact_length)continue;
        if(p->not_used){
            g->availability=MEMS_DTC_NOT_USED;g->unknown_bits=0;
        }else if(usable_faults||usable_states){
            if(!incomplete_mapping)g->availability=MEMS_DTC_AVAILABLE;
            g->fault_bits=(uint8_t)((g->raw^p->active_low_mask)&usable_faults);
            g->state_bits=(uint8_t)(g->raw&usable_states);
            g->unknown_bits=(uint8_t)(g->raw&~(usable_faults|usable_states));
            for(unsigned bit=0;bit<8u;++bit)
                if((usable_faults|usable_states)&(1u<<bit))g->circuit[bit]=p->circuit[bit];
        }
    }
    *out=r;return true;
}

/* Resolve the existing independently established NA catalogue, then use
 * the same variant decoder as the caller-supplied NA path. */
bool mems_manager_rosco_decode_catalogued_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,bool confirmed_na,
    const char* firmware,size_t firmware_length,bool has_identity,uint32_t identity,
    mems_rosco_dtc_evidence* out)
{
    mems_rosco_dtc_profile p;
    mems_rosco_dtc_evidence evidence;
    if(!out||!mems_manager_rosco_decode_qualified_dtc(frame80,length80,frame7d,length7d,NULL,0,&evidence))return false;
    const bool known=mems_manager_rosco_get_dtc_profile(confirmed_na,firmware,firmware_length,
                                                        has_identity,identity,&p);
    /* One NA interpretation engine for both caller and catalogue profiles.
     * Raw frames are copied first, and the optional lookup never gates them.
     * The separate caller-defined exact-layout API is unchanged. */
    if(!mems_manager_rosco_decode_variant_dtc(evidence.raw80,evidence.length80,
        evidence.raw7d,evidence.length7d,known?&p:NULL,evidence.groups,MEMS_ROSCO_DTC_GROUPS))return false;
    /* Optional caller-established NA interpretation only. ROSCO 1.x
     * transport does NOT establish NA; no internal detection may set
     * this flag from a successful link, frame length or missing name.
     * Ordinary common decoding above runs regardless of this flag.
     * These three additional meanings are not proven universal across
     * 1.2/1.3, Turbo and 1.9; do not promote them on an unknown subtype. */
    if(confirmed_na&&!known){
        mems_rosco_dtc_group* g=&evidence.groups[1];
        if(g->availability!=MEMS_DTC_MISSING){
            g->circuit[4]=MEMS_DTC_CANISTER;
            g->fault_bits|=g->raw&0x10u;
            g->unknown_bits&=(uint8_t)~0x10u;
        }
        g=&evidence.groups[2];
        if(g->availability!=MEMS_DTC_MISSING){
            g->circuit[4]=MEMS_DTC_SYNC;
            g->circuit[6]=MEMS_DTC_THROTTLE_SWITCH;
            g->fault_bits|=g->raw&0x10u;
            g->state_bits|=g->raw&0x40u;
            g->unknown_bits&=(uint8_t)~0x50u;
        }
    }
    *out=evidence;return true;
}

/* Extended ordinary-frame meanings: memsextendeddtc.h (88a72f9e),
 * mems19_field_facts.h (c6381f9f), memsextendeddtc_presentation.h
 * (da57e524). Passive rules, never eligibility conditions. */
static bool ext_list(const char* ref,size_t n,const char* const* names,size_t count)
{
    for(size_t i=0;i<count;++i)if(table19_equal(ref,names[i],n))return true;
    return false;
}
static void ext_bit(mems_rosco_dtc_group* g,unsigned bit,uint8_t circuit,bool state)
{
    const uint8_t mask=(uint8_t)(1u<<bit);
    g->circuit[bit]=circuit;
    if(state)g->state_bits|=g->raw&mask;else g->fault_bits|=g->raw&mask;
    g->unknown_bits&=(uint8_t)~mask;
}
static void ext_constant(mems_rosco_dtc_group* g,uint8_t expected)
{
    if(g->raw==expected){g->availability=MEMS_DTC_NOT_USED;g->unknown_bits=0;}
}
bool mems_manager_rosco_decode_extended_dtc(const uint8_t* frame80,size_t length80,
    const uint8_t* frame7d,size_t length7d,const char* ref,size_t n,mems_rosco_dtc_evidence* out)
{
    static const char* const eq009[]={"KBHBG009","KBHBV002"};
    static const char* const turbo[]={"TCF7X005","TCF8X005","TFF8X000","TFFSX000"};
    static const char* const short13[]={"ABEMR002","KBE6R003","MGE7R002"};
    static const char* const fan[]={"REGI1224","KLH3G015","KLH3G018","KLHCG002","REGI1360","REGI1365","REGI1374","REGI1384","KLH3G020"};
    static const char* const hdc[]={"REGI1297","REGI1330","REGI1341","KLH4G020","KLQ4G007"};
    static const char* const cruise[]={"TAHHG013","TAHHG019","TAHHV006"};
    static const char* const sync[]={"KBHBG009","KBHBV002","REGI1224","REGI1360","TAHHG019","TFHSG014"};
    static const char* const pressure[]={"KBHBG009","KBHBG010","KBHBV002","KFHBG009","KLH3G015","REGI1224","REGI1360","REGI1417","TAH7G018","TAHHG019","TFHSG014"};
    /* common7d explicitly includes bit(16); all seven ROM rows plus
     * the separately established equivalent009 KBHBV002. */
    static const char* const indirect_ff[]={"KBHBG009","KLH4V010","KLH3G015","TAH7G018","TFHSV006","TBP7F015","SELFG007","KBHBV002"};
    mems_rosco_dtc_evidence r;
    if(!out||!mems_manager_rosco_decode_qualified_dtc(frame80,length80,frame7d,length7d,NULL,0,&r)||
       !mems_manager_rosco_decode_variant_dtc(frame80,length80,frame7d,length7d,NULL,r.groups,MEMS_ROSCO_DTC_GROUPS))return false;
#define HAS(list) ext_list(ref,n,list,sizeof(list)/sizeof((list)[0]))
    const bool e=HAS(eq009),t=HAS(turbo),s=HAS(short13);
    const bool reg=table19_equal(ref,"REGI1224",n),tbp=table19_equal(ref,"TBP7F015",n),self=table19_equal(ref,"SELFG007",n);
    for(unsigned i=0;i<MEMS_ROSCO_DTC_GROUPS;++i){
        mems_rosco_dtc_group* g=&r.groups[i];
        if(g->availability==MEMS_DTC_MISSING)continue;
        if(i<2u){
            if(i==0u&&HAS(pressure))ext_bit(g,2,MEMS_DTC_PRESSURE_PIPE,false);
            if(!g->unknown_bits)g->availability=MEMS_DTC_AVAILABLE;
            continue;
        }
        if((i==6u&&HAS(indirect_ff))||(tbp&&i>=3u&&i<=5u)||
           (self&&i==3u)||(t&&i==5u)){ext_constant(g,255);continue;}
        if(i==4u&&e){ext_constant(g,0);continue;}
        if(s&&i>=3u&&i<=5u)continue;
        if(i==6u)continue;
        if(!g->raw)g->availability=MEMS_DTC_AVAILABLE;
        /* FF contradicts each documented dynamic mask below. */
        if(g->raw==255u)continue;
        bool complete=false;uint8_t possible=0;
        if(i==2u&&e){
            ext_bit(g,2,MEMS_DTC_LAMBDA_HEATER,false);ext_bit(g,4,MEMS_DTC_SYNC,false);
            ext_bit(g,5,MEMS_DTC_OUTPUT_BD,false);ext_bit(g,7,MEMS_DTC_OUTPUT_AD,false);
            possible=0xF4u;
        }
        if(i==2u&&s){ext_bit(g,0,MEMS_DTC_THROTTLE_SUPPLY,false);ext_bit(g,1,MEMS_DTC_ANALOG_RANGE,false);possible=3;}
        if(i==3u&&HAS(sync)){ext_bit(g,0,MEMS_DTC_SYNC,false);ext_bit(g,2,MEMS_DTC_CRANK_TOOTH_STATE,true);possible=5;complete=true;}
        if(i==4u&&t){ext_bit(g,0,MEMS_DTC_INTERNAL_34,false);ext_bit(g,1,MEMS_DTC_INTERNAL_29,false);possible=3;complete=true;}
        if(i==5u){
            if(e||reg){ext_bit(g,1,MEMS_DTC_INJECTION_AA,false);ext_bit(g,2,MEMS_DTC_INJECTION_AB,false);possible|=6;complete=true;}
            if(HAS(fan)){ext_bit(g,3,MEMS_DTC_ENGINE_BAY_TEMP_LAMP,false);ext_bit(g,4,MEMS_DTC_ENGINE_BAY_FAN,false);possible|=0x1Eu;}
            if(HAS(hdc)){ext_bit(g,5,MEMS_DTC_HDC_SIGNAL,false);possible|=0x26u;}
            if(HAS(cruise)){ext_bit(g,6,MEMS_DTC_CRUISE_OUTPUT,false);possible|=0x46u;}
        }
        if(complete&&!(g->raw&~possible))g->availability=MEMS_DTC_AVAILABLE;
    }
#undef HAS
    *out=r;return true;
}

/* Application table pinned in the follow-up register. Evidence levels
 * distinguish historical candidates, variant-specific VIS/VVT and common
 * documentary mappings. Octal UTF-8 bytes avoid compiler codepage changes. */
typedef struct common19_label {uint8_t offset,mask,evidence;char label[96];} common19_label;
static const common19_label common19_labels[]={
    {4u,0x40u,1u,"Temp\303\251rature ext\303\251rieure : tension basse"},
    {4u,0x20u,1u,"Alimentation : tension basse"},
    {4u,0x10u,1u,"Temp\303\251rature huile : tension basse"},
    {4u,0x04u,1u,"Temp\303\251rature liquide : tension basse"},
    {4u,0x02u,1u,"Pression atmosph\303\251rique : tension basse"},
    {4u,0x08u,1u,"Temp\303\251rature carburant : tension basse"},
    {4u,0x80u,1u,"Purge : tension basse"},
    {3u,0x01u,1u,"VIS 1 : tension basse"},
    {4u,0x01u,1u,"Syst\303\250me : tension basse"},
    {5u,0x80u,1u,"Batterie : tension basse"},
    {5u,0x10u,1u,"Lambda banc 1 : tension basse"},
    {5u,0x08u,1u,"Cliquetis : tension basse"},
    {5u,0x20u,1u,"Lambda banc 2 : tension basse"},
    {5u,0x40u,1u,"Potentiom\303\250tre EGR : tension basse"},
    {5u,0x04u,1u,"Papillon : tension basse"},
    {5u,0x02u,1u,"Air admission : tension basse"},
    {5u,0x01u,1u,"MAP : tension basse"},
    {8u,0x40u,1u,"Temp\303\251rature ext\303\251rieure : tension haute"},
    {8u,0x20u,1u,"Alimentation : tension haute"},
    {8u,0x10u,1u,"Temp\303\251rature huile : tension haute"},
    {8u,0x04u,1u,"Temp\303\251rature liquide : tension haute"},
    {8u,0x02u,1u,"Pression atmosph\303\251rique : tension haute"},
    {8u,0x08u,1u,"Temp\303\251rature carburant : tension haute"},
    {8u,0x80u,1u,"Purge : tension haute"},
    {7u,0x01u,1u,"VIS 1 : tension haute"},
    {8u,0x01u,1u,"Syst\303\250me : tension haute"},
    {9u,0x80u,1u,"Batterie : tension haute"},
    {9u,0x10u,1u,"Lambda banc 1 : tension haute"},
    {9u,0x08u,1u,"Cliquetis : tension haute"},
    {9u,0x20u,1u,"Lambda banc 2 : tension haute"},
    {9u,0x40u,1u,"Potentiom\303\250tre EGR : tension haute"},
    {9u,0x04u,1u,"Papillon : tension haute"},
    {9u,0x02u,1u,"Air admission : tension haute"},
    {9u,0x01u,1u,"MAP : tension haute"},
    {11u,0x01u,1u,"VIS 1 : pr\303\251sent"},
    {12u,0x80u,1u,"Purge : pr\303\251sent"},
    {12u,0x40u,1u,"Temp\303\251rature ext\303\251rieure : pr\303\251sent"},
    {12u,0x20u,1u,"Alimentation : pr\303\251sent"},
    {12u,0x10u,1u,"Temp\303\251rature huile : pr\303\251sent"},
    {12u,0x08u,1u,"Temp\303\251rature carburant : pr\303\251sent"},
    {12u,0x04u,1u,"Temp\303\251rature liquide : pr\303\251sent"},
    {12u,0x02u,1u,"Pression atmosph\303\251rique : pr\303\251sent"},
    {12u,0x01u,1u,"Syst\303\250me : pr\303\251sent"},
    {13u,0x80u,1u,"Batterie : pr\303\251sent"},
    {13u,0x40u,1u,"Potentiom\303\250tre EGR : pr\303\251sent"},
    {13u,0x20u,1u,"Lambda banc 2 : pr\303\251sent"},
    {13u,0x10u,1u,"Lambda banc 1 : pr\303\251sent"},
    {13u,0x08u,1u,"Cliquetis : pr\303\251sent"},
    {13u,0x04u,1u,"Papillon : pr\303\251sent"},
    {13u,0x02u,1u,"Air admission : pr\303\251sent"},
    {13u,0x01u,1u,"MAP : pr\303\251sent"},
    {15u,0x01u,2u,"VIS/VVT : incoh\303\251rence d\303\251tect\303\251e"},
    {15u,0x02u,1u,"\303\211tage de commande : d\303\251clenchement d\303\251tect\303\251 (bit 1)"},
    {15u,0x04u,1u,"\303\211tage de commande groupe A : d\303\251clenchement d\303\251tect\303\251"},
    {15u,0x08u,1u,"\303\211tage de commande groupe B : d\303\251clenchement d\303\251tect\303\251"},
    {15u,0x10u,1u,"\303\211tage de commande groupe C : d\303\251clenchement d\303\251tect\303\251"},
    {19u,0x01u,2u,"VIS/VVT : historique (incoh\303\251rence)"},
    {19u,0x02u,1u,"\303\211tage de commande : historique (bit 1)"},
    {19u,0x04u,1u,"\303\211tage de commande : historique (bit 2)"},
    {19u,0x08u,1u,"\303\211tage de commande : historique (bit 3)"},
    {19u,0x10u,1u,"\303\211tage de commande : historique (bit 4)"},
    {23u,0x08u,1u,"MAP : pr\303\251sent (second groupe)"},
    {23u,0x04u,1u,"Temp\303\251rature huile : pr\303\251sent (second groupe)"},
    {23u,0x02u,0u,"Air admission : pr\303\251sent (second groupe)"},
    {23u,0x01u,1u,"Temp\303\251rature liquide : pr\303\251sent (second groupe)"},
    {25u,0x08u,1u,"MAP : historique"},
    {25u,0x04u,1u,"Temp\303\251rature huile : historique"},
    {25u,0x02u,0u,"Air admission : historique"},
    {25u,0x01u,1u,"Temp\303\251rature liquide : historique"},
    {24u,0x02u,1u,"Synchronisation moteur : historique"},
    {27u,0x01u,1u,"Vitesse route : historique"},
    {27u,0x02u,1u,"Communication bo\303\256te auto : historique"},
    {26u,0x01u,1u,"Vitesse route : pr\303\251sent"},
    {26u,0x02u,1u,"Communication bo\303\256te auto : pr\303\251sent"},
    {26u,0x10u,1u,"Correction carburant banc 1 : pr\303\251sent"},
    {26u,0x20u,1u,"Correction carburant banc 2 : pr\303\251sent"},
    {27u,0x10u,1u,"Correction carburant banc 1 : historique"},
    {27u,0x20u,1u,"Correction carburant banc 2 : historique"},
    {28u,0x01u,0u,"Vitesse route : historique"},
    {28u,0x02u,0u,"Communication bo\303\256te auto : historique"},
    {28u,0x10u,0u,"Correction carburant : historique"},
};
_Static_assert(sizeof(common19_labels)/sizeof(common19_labels[0])==MEMS_2J_COMMON_LABEL_COUNT,"2J common labels");
bool mems_manager_mems2j_decode_common_faults(const uint8_t* payload,size_t length,
    mems_2j_common_faults* out)
{
    mems_2j_common_faults r={0};
    if(!payload||!out||length<2u||length>MEMS_2J_DTC_MAX_BYTES||
       payload[0]!=0x61u||payload[1]!=0x19u)return false;
    r.length=(uint16_t)length;r.complete=(uint8_t)(length>=28u);
    r.count=MEMS_2J_COMMON_LABEL_COUNT;
    memcpy(r.raw,payload,length);memcpy(r.unassigned+2,payload+2,length-2u);
    for(size_t i=0;i<MEMS_2J_COMMON_LABEL_COUNT;++i){
        const common19_label* p=&common19_labels[i];
        mems_2j_common_label* e=&r.entries[i];
        e->offset=p->offset;e->mask=p->mask;e->evidence=p->evidence;
        memcpy(e->label,p->label,sizeof(e->label));
        if(p->offset<length){
            e->present=1u;e->bit_set=(uint8_t)((payload[p->offset]&p->mask)!=0u);
            if(p->evidence==MEMS_2J_LABEL_DOCUMENTED)
                r.unassigned[p->offset]&=(uint8_t)~p->mask;
        }
    }
    *out=r;return true;
}

/* Current MEMS3 application mapping, mems3protocol.h 0e34f6d94f2ea00281b380a639a1e82f1ee6e702.
 * The numeric code and status are always preserved independently of labels. */
typedef struct mems3_label {uint16_t code;char label[80];} mems3_label;
static const mems3_label mems3_labels[]={
    {0x1232u,"Relais pompe carburant, circuit ouvert"},
    {0x0650u,"Circuit temoin moteur"},
    {0x0481u,"Ventilateur condenseur climatisation"},
    {0x1508u,"Commande moteur pas a pas, circuit ouvert"},
    {0x1186u,"Chauffage sonde lambda amont"},
    {0x1185u,"Chauffage sonde lambda amont"},
    {0x1192u,"Chauffage sonde lambda aval"},
    {0x0445u,"Commande purge canister"},
    {0x0480u,"Ventilateur refroidissement"},
    {0x1610u,"Relais principal, circuit ouvert"},
    {0x0113u,"Sonde air admission, court-circuit"},
    {0x0118u,"Sonde liquide, court-circuit"},
    {0x0122u,"Capteur papillon, court-circuit"},
    {0x0562u,"Tension alimentation"},
    {0x0197u,"Sonde huile, court-circuit"},
    {0x0462u,"Niveau carburant, court-circuit masse"},
    {0x0340u,"Capteur position arbre a cames"},
    {0x0106u,"Pression admission incorrecte"},
    {0x1316u,"Rates combustion / emissions"},
    {0x0170u,"Systeme carburant"},
    {0x0655u,"Voyant temperature compartiment moteur, circuit ouvert"},
};
static uint8_t mems3_state_kind(uint8_t state)
{
    switch(state){
    case 0x20:return MEMS_3_DTC_STATE_HISTORIC;
    case 0x30:return MEMS_3_DTC_STATE_HISTORIC_INCOMPLETE;
    case 0x61:case 0x62:case 0x64:return MEMS_3_DTC_STATE_PRESENT;
    case 0x74:case 0x58:case 0x71:return MEMS_3_DTC_STATE_PRESENT_INCOMPLETE;
    default:return MEMS_3_DTC_STATE_UNKNOWN;
    }
}
bool mems_manager_mems3_decode_fault_evidence(const uint8_t* payload,size_t length,
    mems_3_dtc_evidence* out)
{
    mems_3_dtc_evidence r={0};
    if(!payload||!out||!length||length>sizeof(r.raw)||payload[0]!=0x58u)return false;
    r.length=(uint16_t)length;memcpy(r.raw,payload,length);
    if(length>=2u){
        r.header_present=1;r.header=payload[1];
        r.complete=(uint8_t)((length-2u)%3u==0);
        r.complete_count=(uint8_t)((length-2u)/3u);
        for(size_t pos=2u;pos<length;pos+=3u){
            mems_3_dtc_entry* e=&r.entries[r.entry_count++];
            e->offset=(uint8_t)pos;e->code_bytes=1;
            if(length-pos>=2u){
                e->code_bytes=2;e->code=(uint16_t)(((uint16_t)payload[pos]<<8)|payload[pos+1]);
                for(size_t j=0;j<sizeof(mems3_labels)/sizeof(mems3_labels[0]);++j)
                    if(mems3_labels[j].code==e->code){
                        e->label_known=1;memcpy(e->label,mems3_labels[j].label,sizeof(e->label));break;
                    }
            }
            if(length-pos>=3u){
                e->state_present=1;e->state=payload[pos+2];e->state_kind=mems3_state_kind(e->state);
            }
        }
    }
    *out=r;return true;
}
