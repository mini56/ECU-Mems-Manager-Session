#include "fault_states.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<10)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    uint8_t a[28]={28},b[32]={32},p[255]={0x61,0x19};
    mems_rosco_dtc_group g[7],saved[7];
    mems_rosco_dtc_profile profile={3,MEMS_DTC_PTC,MEMS_DTC_AC,MEMS_DTC_LAMBDA_HEATER};
    mems_2j_dtc_snapshot s,old;
    const uint8_t offsets[]={13,14,5,14,17,22,16};
    const uint8_t known[29]={[4]=0x75,[5]=0x97,[8]=0x75,[9]=0x97,[12]=0x74,[13]=0x97,[23]=0x0D,[25]=0x0D,[26]=0x33};
    for(unsigned mode=0;mode<3;++mode)for(unsigned val=0;val<256;++val){
        profile.dtc0_mask=mode==2?0x23:3;
        for(unsigned j=0;j<7;++j)(j<2?a:b)[offsets[j]]=(uint8_t)val;
        CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,mode?&profile:NULL,g,7));
        for(unsigned j=0;j<7;++j){
            const unsigned mask=j==0?profile.dtc0_mask:j==1?0xBE:j==2?0x14:0;
            const unsigned state=j==2?0x40:0;
            CHECK(g[j].raw==val);
            const unsigned common=j==0?3u:j==1?0xA2u:0u;
            const bool constant=mode&&j>=3&&val==255u;
            const bool common_complete=!mode&&j<2&&!(val&~common);
            CHECK(g[j].availability==(constant?MEMS_DTC_NOT_USED:
                (mode&&j<3)||common_complete?MEMS_DTC_AVAILABLE:MEMS_DTC_UNVERIFIED));
            CHECK(g[j].fault_bits==(val&(mode?mask:common)));
            CHECK(g[j].state_bits==(mode?(val&state):0));
            CHECK(g[j].unknown_bits==(constant?0u:val&~(mode?(mask|state):common)));
        }
        if(mode){CHECK(g[1].circuit[2]==MEMS_DTC_PTC&&g[1].circuit[3]==MEMS_DTC_AC);CHECK(g[2].circuit[6]==MEMS_DTC_THROTTLE_SWITCH);}
    }
    {
        mems_rosco_dtc_group fallback[MEMS_ROSCO_DTC_GROUPS];
        mems_rosco_dtc_profile invalid={0xFF,0xFF,0xFF,0xFF};
        CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,NULL,fallback,7));
        CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&invalid,g,7));
        /* Even a malformed optional label does not revoke the caller's
         * explicit NA layout. Only variable labels remain unknown. */
        CHECK(g[0].fault_bits==fallback[0].fault_bits);
        CHECK(g[1].fault_bits==0xB2u&&g[1].unknown_bits==0x4Du&&g[1].circuit[4]==MEMS_DTC_CANISTER);
        CHECK(g[2].fault_bits==0x10u&&g[2].state_bits==0x40u&&g[2].unknown_bits==0xAFu);
        CHECK(g[2].circuit[4]==MEMS_DTC_SYNC&&g[2].circuit[6]==MEMS_DTC_THROTTLE_SWITCH);
        memcpy(fallback,g,sizeof(fallback));
        mems_rosco_dtc_group fully_qualified[7];
        CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&profile,fully_qualified,7));
        for(unsigned j=0;j<4u;++j){
            mems_rosco_dtc_profile partial=profile;
            unsigned group=j==0?0u:j==3?2u:1u;
            if(j==0)partial.dtc0_mask=0xFF;
            else if(j==1)partial.dtc1_bit04=0xFF;
            else if(j==2)partial.dtc1_bit08=0xFF;
            else partial.dtc2_bit04=0xFF;
            CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&partial,g,7));
            for(unsigned k=0;k<7u;++k){
                mems_rosco_dtc_group expected=k==group?fallback[k]:fully_qualified[k];
                if(k==group&&group==1u){
                    const unsigned bit=j==1?3u:2u;
                    const uint8_t mask=(uint8_t)(1u<<bit);
                    expected.circuit[bit]=j==1?profile.dtc1_bit08:profile.dtc1_bit04;
                    expected.fault_bits|=expected.raw&mask;
                    expected.unknown_bits&=(uint8_t)~mask;
                }
                CHECK(!memcmp(&g[k],&expected,sizeof(g[k])));
            }
        }
        /* Every raw byte, each of the two independently qualified bits. */
        for(unsigned which=0;which<2u;++which)for(unsigned val=0;val<256u;++val){
            mems_rosco_dtc_profile partial=profile;
            const uint8_t mask=which?0x04u:0x08u;
            if(which)partial.dtc1_bit08=0xFF;else partial.dtc1_bit04=0xFF;
            a[14]=(uint8_t)val;
            CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&partial,g,7));
            CHECK(g[1].availability==MEMS_DTC_UNVERIFIED&&g[1].raw==val);
            CHECK(g[1].fault_bits==(val&(0xB2u|mask))&&g[1].unknown_bits==(val&~(0xB2u|mask)));
        }
        /* Zero is an unidentified circuit, not a qualified fault label.
         * Compare to the existing invalid-profile fallback for every byte,
         * preserving all independently qualified groups and DTC1 bits. */
        for(unsigned which=0;which<4u;++which)for(unsigned val=0;val<256u;++val){
            mems_rosco_dtc_profile zero=profile,invalid=profile;
            if(which==0u){zero.dtc1_bit04=0;invalid.dtc1_bit04=255;}
            if(which==1u){zero.dtc1_bit08=0;invalid.dtc1_bit08=255;}
            if(which==2u){zero.dtc2_bit04=0;invalid.dtc2_bit04=255;}
            if(which==3u){zero.dtc1_bit04=zero.dtc1_bit08=zero.dtc2_bit04=0;invalid.dtc1_bit04=invalid.dtc1_bit08=invalid.dtc2_bit04=255;}
            a[14]=b[5]=(uint8_t)val;
            CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&zero,g,7));
            CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&invalid,fallback,7));
            CHECK(!memcmp(g,fallback,sizeof(fallback)));
            if(which==0u||which==3u)CHECK(g[1].unknown_bits==(val&~(which==3u?0xB2u:0xBAu)));
            if(which==1u)CHECK(g[1].unknown_bits==(val&~0xB6u));
            if(which>=2u){
                CHECK(g[2].raw==val&&g[2].unknown_bits==(val&~0x50u)&&g[2].availability==MEMS_DTC_UNVERIFIED);
                CHECK(g[2].fault_bits==(val&0x10u)&&g[2].state_bits==(val&0x40u));
                CHECK(g[2].circuit[2]==0&&g[2].circuit[4]==MEMS_DTC_SYNC&&g[2].circuit[6]==MEMS_DTC_THROTTLE_SWITCH);
            }
        }
        a[14]=b[5]=255u;
    }
    CHECK(mems_manager_rosco_decode_variant_dtc(NULL,0,b,32,&profile,g,7));CHECK(g[0].availability==MEMS_DTC_MISSING);
    a[0]=15;CHECK(mems_manager_rosco_decode_variant_dtc(a,15,NULL,0,&profile,g,7));CHECK(g[0].availability==MEMS_DTC_AVAILABLE&&g[1].availability==MEMS_DTC_AVAILABLE&&g[2].availability==MEMS_DTC_MISSING);
    CHECK(mems_manager_rosco_decode_variant_dtc(a,28,b,32,&profile,g,7));CHECK(g[0].availability==MEMS_DTC_MISSING&&g[2].availability==MEMS_DTC_AVAILABLE);memcpy(saved,g,sizeof(g));
    a[0]=28;CHECK(!mems_manager_rosco_decode_variant_dtc(a,28,b,32,&profile,g,6));CHECK(!memcmp(g,saved,sizeof(g)));
    for(unsigned n=2;n<=255;++n)for(unsigned bit=0;bit<8;++bit)for(unsigned qualify=0;qualify<2;++qualify){
        memset(p+2,1u<<bit,n-2);CHECK(mems_manager_mems2j_decode_fault_states(p,n,qualify!=0,&s));
        CHECK(s.length==n&&s.complete==(n>=28)&&s.qualified==qualify&&s.count==44u);
        CHECK(!memcmp(p,s.raw,n));
        for(unsigned i=2;i<n;++i)CHECK(s.unknown[i]==(uint8_t)(p[i]&~(i<29?known[i]:0)));
        unsigned ambiguous=0;uint8_t seen[29]={0};
        for(unsigned i=0;i<s.count;++i){
            const mems_2j_dtc_entry* e=&s.entries[i];
            CHECK(e->offset<29u&&e->mask&&!(seen[e->offset]&e->mask));
            seen[e->offset]|=e->mask;
            CHECK(e->present==(e->offset<n));CHECK(e->active==(e->offset<n&&((1u<<bit)&e->mask)!=0));
            const bool candidate=e->offset==28u||((e->offset==23u||e->offset==25u)&&e->mask==2u);
            CHECK((e->kind==MEMS_2J_DTC_AMBIGUOUS)==candidate);
            CHECK((e->circuit==MEMS_DTC_UNKNOWN)==candidate);
            if(candidate)++ambiguous;
            if(e->offset==12&&e->mask==4)CHECK(e->kind==MEMS_2J_DTC_PRESENT&&e->circuit==MEMS_DTC_COOLANT);
        }
        CHECK(ambiguous==5u);
        /* No profile may change any field evidence or unknown masks. */
        mems_2j_dtc_snapshot other;
        CHECK(mems_manager_mems2j_decode_fault_states(p,n,!qualify,&other));
        CHECK(other.qualified!=s.qualified);
        other.qualified=s.qualified;
        CHECK(!memcmp(&s,&other,sizeof(s)));
    }
    old=s;p[0]=0;CHECK(!mems_manager_mems2j_decode_fault_states(p,29,true,&s));CHECK(!memcmp(&old,&s,sizeof(s)));
    p[0]=0x61;CHECK(!mems_manager_mems2j_decode_fault_states(p,256,true,&s));CHECK(!mems_manager_mems2j_decode_fault_states(p,1,true,&s));CHECK(!memcmp(&old,&s,sizeof(s)));
    {
        static const char refs[][9]={"ADJMP002","ADJMP003","KMJ7P003","KMJ7V001","KSJ3P008","KSJ3P010","KSJBI009","KSJBP005","KSJBP007"};
        static const uint16_t starts[][9]={
            {0x58cu,0x588u,0x14u,0x228u,0x590u,0x36au,0x5a8u,0x509u,0x5b0u},
            {0x594u,0x590u,0x14u,0x228u,0x598u,0x374u,0x5b0u,0x513u,0x5b8u},
            {0x660u,0x65cu,0x14u,0x2a8u,0x664u,0x412u,0x67cu,0x5d3u,0x686u},
            {0x668u,0x664u,0x14u,0x2b8u,0x66cu,0x422u,0x684u,0x5e0u,0x68eu},
            {0x5b0u,0x5acu,0x14u,0x248u,0x5b4u,0x382u,0x5ccu,0x52cu,0x5d4u},
            {0x5acu,0x5a8u,0x14u,0x240u,0x5b0u,0x382u,0x5c8u,0x52au,0x5d0u},
            {0x5f0u,0x5ecu,0x68u,0x288u,0x5f4u,0x3c8u,0x60cu,0x56du,0x614u},
            {0x59cu,0x598u,0x14u,0x234u,0x5a0u,0x374u,0x5b8u,0x519u,0x5c0u},
            {0x59cu,0x598u,0x14u,0x234u,0x5a0u,0x374u,0x5b8u,0x519u,0x5c0u},
        };
        static const uint32_t rows[]={0x1118c6u,0x1119b8u,0x112cfeu,0x113648u,0x112194u,0x112076u,0x111c64u,0x111c1cu,0x111c7au};
        static const unsigned sizes[]={4,4,4,4,4,2,2,1,1};
        static const uint8_t masks[28]={[3]=1,[4]=0xFC,[5]=0xFF,[7]=1,[8]=0xFC,[9]=0xFF,[13]=0x87,[24]=2,[26]=3,[27]=3};
        mems_2j_firmware_dtc v;
        for(unsigned i=0;i<9;++i)for(unsigned n=2;n<=255;++n)for(unsigned bit=0;bit<8;++bit){
            bool described=i!=4&&i!=5;
            memset(p+2,1u<<bit,n-2);p[0]=0x61;p[1]=0x19;
            CHECK(mems_manager_mems2j_decode_firmware_faults(p,n,refs[i],8,&v));
            CHECK(v.layout_known&&v.rom_table_row==rows[i]&&v.documented_flags==described);
            CHECK(v.length==n&&v.length_matches==(n==28)&&!memcmp(p,v.raw,n));
            CHECK(v.flag_count==MEMS_2J_TABLE_FLAG_COUNT);
            size_t pos=0;
            for(unsigned k=0;k<9;++k)for(unsigned j=0;j<sizes[k];++j,++pos){
                CHECK(v.ram_address[pos]==(n<=28?starts[i][k]+j:0u));
                CHECK(v.present[pos]==(pos+2<n));
            }
            for(unsigned j=0;j<255;++j)CHECK(v.described_mask[j]==(j<n&&j<28?masks[j]:0));
            for(unsigned j=0;j<v.flag_count;++j){
                const mems_2j_table_flag* flag=&v.flags[j];
                CHECK(flag->ram_address==(described&&n<=28?v.ram_address[flag->offset-2]:0u));
                CHECK(flag->present==(flag->offset<n));
                CHECK(flag->bit_set==(flag->offset<n&&(flag->mask&(1u<<bit))!=0));
                CHECK(flag->symbol[0]!=0);
            }
        }
        CHECK(mems_manager_mems2j_decode_firmware_faults(p,28,"adjmp003",8,&v)&&v.layout_known&&v.ram_address[0]==0x594);
        CHECK(mems_manager_mems2j_decode_firmware_faults(p,28,"unlisted",8,&v)&&!v.layout_known&&v.flag_count==39u&&!memcmp(p,v.raw,28));
        CHECK(mems_manager_mems2j_decode_firmware_faults(p,28,NULL,0,&v)&&!v.layout_known&&!memcmp(p,v.raw,28));
        for(unsigned n=2;n<=255u;++n)for(unsigned ref=0;ref<3u;++ref)
        for(unsigned bit=0;bit<8u;++bit){
            mems_2j_common_faults common;
            memset(p+2,1u<<bit,n-2u);
            CHECK(mems_manager_mems2j_decode_firmware_faults(p,n,ref==0?NULL:ref==1?"UNKNOWN!":"unlisted",ref?8u:0u,&v));
            CHECK(!v.layout_known&&v.flag_count==39u&&!v.documented_flags&&!v.length_matches&&!memcmp(v.raw,p,n));
            for(unsigned pos=0;pos<MEMS_2J_TABLE_DATA_BYTES;++pos)
                CHECK(v.present[pos]==(pos+2u<n)&&!v.ram_address[pos]);
            CHECK(mems_manager_mems2j_decode_common_faults(p,n,&common));
            for(unsigned j=0;j<255u;++j)CHECK(v.described_mask[j]==(j<n&&j<28?masks[j]:0));
            for(unsigned j=0;j<v.flag_count;++j){
                const mems_2j_table_flag* flag=&v.flags[j];
                CHECK(!flag->ram_address&&flag->symbol[0]);
                unsigned matches=0;
                for(unsigned k=0;k<common.count;++k){
                    const mems_2j_common_label* label=&common.entries[k];
                    if(label->offset==flag->offset&&label->mask==flag->mask){
                        ++matches;
                        CHECK(label->evidence==MEMS_2J_LABEL_DOCUMENTED&&label->present==flag->present&&label->bit_set==flag->bit_set);
                    }
                }
                CHECK(matches==1u);
            }
        }
        CHECK(mems_manager_mems2j_decode_firmware_faults(p,28,NULL,0,&v));
        mems_2j_firmware_dtc copy;memcpy(&copy,&v,sizeof(v));
        CHECK(mems_manager_mems2j_decode_firmware_faults(p,28,NULL,8,&v)&&!memcmp(&copy,&v,sizeof(v)));
        p[0]=0x62;CHECK(!mems_manager_mems2j_decode_firmware_faults(p,28,NULL,0,&v)&&!memcmp(&copy,&v,sizeof(v)));
    }
    {
        uint8_t x[255]={0},y[255]={0};
        mems_rosco_dtc_layout rules[7]={0};
        mems_rosco_dtc_evidence e,copy;
        rules[0]=(mems_rosco_dtc_layout){0x80,28,13,3,4,2,0,{MEMS_DTC_COOLANT,MEMS_DTC_INTAKE,MEMS_DTC_THROTTLE_SWITCH}};
        rules[3]=(mems_rosco_dtc_layout){0x7D,32,14,0,0,0,1,{0}};
        for(unsigned v=0;v<256;++v){
            x[0]=28;y[0]=32;x[13]=(uint8_t)v;y[14]=(uint8_t)v;
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,28,y,32,rules,7,&e));
            CHECK(e.length80==28&&e.length7d==32&&!memcmp(x,e.raw80,28)&&!memcmp(y,e.raw7d,32));
            CHECK(e.groups[0].availability==MEMS_DTC_AVAILABLE&&e.groups[0].raw==v);
            CHECK(e.groups[0].fault_bits==((v^2u)&3u)&&e.groups[0].state_bits==(v&4u)&&e.groups[0].unknown_bits==(v&248u));
            CHECK(e.groups[3].availability==MEMS_DTC_NOT_USED&&e.groups[3].raw==v);
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,28,y,32,NULL,0,&e));
            CHECK(e.groups[0].availability==((v&~3u)?MEMS_DTC_UNVERIFIED:MEMS_DTC_AVAILABLE)&&
                e.groups[0].unknown_bits==(v&~3u)&&e.groups[0].fault_bits==(v&3u));
            CHECK(e.groups[3].availability==MEMS_DTC_UNVERIFIED&&e.groups[3].raw==v);
        }
        /* Different lengths/offsets: only the independently qualified layout
         * is interpreted. These are synthetic rules, not ECU assignments. */
        for(unsigned n=2;n<=255;++n){
            x[0]=(uint8_t)n;x[n-1]=0xA5;
            rules[0]=(mems_rosco_dtc_layout){0x80,(uint8_t)n,(uint8_t)(n-1),1,0,0,0,{MEMS_DTC_COOLANT}};
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,n,NULL,0,rules,7,&e));
            CHECK(e.groups[0].raw==0xA5&&e.groups[0].fault_bits==1&&e.groups[0].unknown_bits==0xA4&&e.groups[3].availability==MEMS_DTC_MISSING);
            if(n<255){
                x[0]=(uint8_t)(n+1);
                CHECK(mems_manager_rosco_decode_qualified_dtc(x,n+1,NULL,0,rules,7,&e));
                CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&e.groups[0].raw==0xA5&&e.groups[0].unknown_bits==0xA5);
            }
        }
        copy=e;
        CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,NULL,0,rules,6,&e));
        CHECK(e.groups[0].availability==MEMS_DTC_AVAILABLE&&e.groups[0].raw==0xA5&&e.groups[0].fault_bits==1);
        {
            /* Actual one-element buffer: no access to omitted rules. */
            mems_rosco_dtc_layout one=rules[0];
            y[0]=32;y[14]=0xFF;x[13]=0xFF;
            for(size_t count=0;count<=1u;++count){
                CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,&one,count,&e));
                CHECK(e.groups[0].availability==(count?MEMS_DTC_AVAILABLE:MEMS_DTC_UNVERIFIED));
                CHECK(e.groups[3].availability==MEMS_DTC_UNVERIFIED&&e.groups[3].raw==0xFF&&e.groups[3].unknown_bits==0xFF);
            }
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,NULL,1,&e));
            CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&e.groups[0].fault_bits==3u);
        }
        /* No subtype/firmware and no layout: the established ordinary
         * bits must survive in all legacy decoder entry points. */
        {
            uint8_t aa[28]={28},bb[32]={32};
            mems_rosco_dtc_layout empty[7]={0};
            mems_rosco_dtc_group generic[7];
            for(unsigned val=0;val<256u;++val)for(unsigned side=0;side<3u;++side){
                for(unsigned j=0;j<7u;++j)(j<2?aa:bb)[offsets[j]]=(uint8_t)val;
                const uint8_t* a80=side==1u?NULL:aa;
                const uint8_t* b7d=side==2u?NULL:bb;
                const size_t n80=a80?sizeof(aa):0u,n7d=b7d?sizeof(bb):0u;
                CHECK(mems_manager_rosco_decode_variant_dtc(a80,n80,b7d,n7d,NULL,generic,7));
                CHECK(mems_manager_rosco_decode_qualified_dtc(a80,n80,b7d,n7d,NULL,0,&e)&&!memcmp(e.groups,generic,sizeof(generic)));
                CHECK(mems_manager_rosco_decode_qualified_dtc(a80,n80,b7d,n7d,empty,7,&e)&&!memcmp(e.groups,generic,sizeof(generic)));
                CHECK(mems_manager_rosco_decode_catalogued_dtc(a80,n80,b7d,n7d,false,NULL,0,false,0,&e)&&!memcmp(e.groups,generic,sizeof(generic)));
            }
        }
        /* Additional rules cannot disable the ABI prefix. Compare all
         * byte values, complete and partial frames, counts from 7 to 64.
         * Unknown tail is deliberately contradictory and never consumed. */
        {
            mems_rosco_dtc_layout extended[64]={0};
            mems_rosco_dtc_evidence expected;
            memcpy(extended,rules,sizeof(rules));
            memset(extended+7,0xFF,sizeof(extended)-sizeof(rules));
            for(unsigned v=0;v<256u;++v){
                x[254]=(uint8_t)v;y[14]=(uint8_t)v;
                for(unsigned side=0;side<3u;++side){
                    const uint8_t* a80=side==1u?NULL:x;
                    const uint8_t* a7d=side==2u?NULL:y;
                    const size_t n80=a80?255u:0u,n7d=a7d?32u:0u;
                    CHECK(mems_manager_rosco_decode_qualified_dtc(a80,n80,a7d,n7d,rules,7,&expected));
                    for(size_t count=7;count<=64u;++count){
                        CHECK(mems_manager_rosco_decode_qualified_dtc(a80,n80,a7d,n7d,extended,count,&e));
                        CHECK(!memcmp(&expected,&e,sizeof(e)));
                    }
                    /* Only seven accessible entries needed: the count
                     * describes an extended caller format, not a read quota. */
                    CHECK(mems_manager_rosco_decode_qualified_dtc(a80,n80,a7d,n7d,rules,SIZE_MAX,&e));
                    CHECK(!memcmp(&expected,&e,sizeof(e)));
                }
            }
            x[254]=0xA5;y[14]=0xFF;
        }
        /* A malformed circuit label cannot suppress independent qualified
         * bits in the same byte. Sweep every value and invalid bit. */
        {
            mems_rosco_dtc_layout mixed={0x80,255,254,0x03,0x04,0x02,0,
                {MEMS_DTC_COOLANT,MEMS_DTC_INTAKE,MEMS_DTC_THROTTLE_SWITCH}};
            for(unsigned invalid=0;invalid<3u;++invalid){
                mems_rosco_dtc_layout candidate=mixed;
                candidate.circuit[invalid]=MEMS_DTC_CRUISE_OUTPUT+1u;
                const uint8_t bad=(uint8_t)(1u<<invalid);
                const uint8_t faults=(uint8_t)(3u&~bad),states=(uint8_t)(4u&~bad);
                for(unsigned v=0;v<256u;++v){
                    x[254]=(uint8_t)v;
                    CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,&candidate,1,&e));
                    CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&e.groups[0].raw==v&&
                        e.groups[0].fault_bits==((v^2u)&faults)&&e.groups[0].state_bits==(v&states)&&
                        e.groups[0].unknown_bits==(v&~(faults|states))&&!e.groups[0].circuit[invalid]);
                    for(unsigned bit=0;bit<3u;++bit)if(bit!=invalid)
                        CHECK(e.groups[0].circuit[bit]==mixed.circuit[bit]);
                    CHECK(!memcmp(e.raw80,x,255)&&!memcmp(e.raw7d,y,32));
                }
            }
            x[254]=0xA5;
        }
        /* Contradictory bit masks and polarity cannot erase an independent
         * fault or state. Preserve each raw byte and the exact layout. */
        {
            const mems_rosco_dtc_layout mixed={0x80,255,254,3,4,2,0,
                {MEMS_DTC_COOLANT,MEMS_DTC_INTAKE,MEMS_DTC_THROTTLE_SWITCH}};
            for(unsigned conflict=0;conflict<5u;++conflict){
                mems_rosco_dtc_layout candidate=mixed;
                uint8_t faults=3,states=4;
                switch(conflict){
                case 0:candidate.state_mask|=1;faults&=(uint8_t)~1u;break;
                case 1:candidate.state_mask|=2;faults&=(uint8_t)~2u;break;
                case 2:candidate.fault_mask|=4;states=0;break;
                case 3:candidate.active_low_mask|=4;states=0;break;
                case 4:candidate.active_low_mask|=8;break;
                }
                for(unsigned v=0;v<256u;++v){
                    x[254]=(uint8_t)v;
                    CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,&candidate,1,&e));
                    CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&e.groups[0].raw==v&&
                        e.groups[0].fault_bits==((v^2u)&faults)&&e.groups[0].state_bits==(v&states)&&
                        e.groups[0].unknown_bits==(v&~(faults|states)));
                    for(unsigned bit=0;bit<8u;++bit)
                        CHECK(e.groups[0].circuit[bit]==(((faults|states)&(1u<<bit))?mixed.circuit[bit]:0));
                    CHECK(!memcmp(e.raw80,x,255)&&!memcmp(e.raw7d,y,32));
                }
            }
            /* A contradictory whole-group statement remains unqualified. */
            mems_rosco_dtc_layout bad=mixed;
            bad.not_used=1;
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,&bad,1,&e));
            CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&!e.groups[0].fault_bits&&!e.groups[0].state_bits);
            bad=(mems_rosco_dtc_layout){0x80,255,254,0,0,1,1,{0}};
            CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,y,32,&bad,1,&e));
            CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED&&!e.groups[0].fault_bits&&!e.groups[0].state_bits);
            x[254]=0xA5;
        }
        rules[0].state_mask=1;
        CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,NULL,0,rules,7,&e));
        rules[0].state_mask=0;rules[0].active_low_mask=2;
        CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,NULL,0,rules,7,&e));
        rules[0].active_low_mask=0;rules[0].not_used=1;
        CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,NULL,0,rules,7,&e));
        rules[0].not_used=0;rules[0].circuit[0]=0;
        CHECK(mems_manager_rosco_decode_qualified_dtc(x,255,NULL,0,rules,7,&e));
        CHECK(e.length80==255&&!memcmp(e.raw80,x,255)&&e.groups[0].availability==MEMS_DTC_UNVERIFIED);
    }
    {
        static const struct {char name[9];uint32_t id;mems_rosco_dtc_profile p;} profiles[]={
#include "dtc_profiles_data.inc"
        };
        uint8_t x[29]={28},y[32]={32};
        mems_rosco_dtc_evidence e,copy;
        mems_rosco_dtc_group legacy[7];
        for(size_t i=0;i<sizeof(profiles)/sizeof(profiles[0]);++i){
            for(unsigned v=0;v<256;++v){
                for(unsigned j=0;j<7;++j)(j<2?x:y)[offsets[j]]=(uint8_t)v;
                CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,profiles[i].name,8,true,profiles[i].id,&e));
                CHECK(e.length80==28&&e.length7d==32&&!memcmp(e.raw80,x,28)&&!memcmp(e.raw7d,y,32));
                CHECK(mems_manager_rosco_decode_variant_dtc(x,28,y,32,&profiles[i].p,legacy,7));
                for(unsigned j=0;j<7;++j)CHECK(!memcmp(&e.groups[j],&legacy[j],sizeof(legacy[j])));
                for(unsigned j=3;j<7;++j)CHECK(e.groups[j].availability==(v==255u?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED)&&
                    e.groups[j].raw==v&&e.groups[j].unknown_bits==(v==255u?0u:v)&&!e.groups[j].fault_bits&&!e.groups[j].state_bits);
            }
            CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,profiles[i].name,8,false,0,&e));
            CHECK(e.groups[0].availability==MEMS_DTC_AVAILABLE);
            CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,profiles[i].name,8,true,profiles[i].id^1u,&e));
            for(unsigned j=0;j<7;++j)CHECK(e.groups[j].availability==MEMS_DTC_UNVERIFIED&&e.groups[j].unknown_bits==(j==0?0xFCu:j==1?0x4Du:j==2?0xAFu:255u)&&e.groups[j].fault_bits==(j==0?3u:j==1?0xB2u:j==2?0x10u:0u)&&e.groups[j].state_bits==(j==2?0x40u:0u));
            CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,false,profiles[i].name,8,true,profiles[i].id,&e));
            CHECK(e.groups[0].availability==MEMS_DTC_UNVERIFIED);
            x[0]=29;
            CHECK(mems_manager_rosco_decode_catalogued_dtc(x,29,y,32,true,profiles[i].name,8,true,profiles[i].id,&e));
            CHECK(e.length80==29&&!memcmp(e.raw80,x,29)&&e.groups[0].availability==MEMS_DTC_AVAILABLE&&
                e.groups[1].availability==MEMS_DTC_AVAILABLE&&e.groups[2].availability==MEMS_DTC_AVAILABLE);
            x[0]=28;
            CHECK(mems_manager_rosco_decode_catalogued_dtc(NULL,0,y,32,true,profiles[i].name,8,true,profiles[i].id,&e));
            CHECK(!e.length80&&e.groups[0].availability==MEMS_DTC_MISSING&&e.groups[2].availability==MEMS_DTC_AVAILABLE);
        }
        /* All independently confirmed NA variants share these three
         * bit meanings; unknown/missing/conflicting firmware names must
         * not gate them. Compare against all 123 documented mappings. */
        for(unsigned v=0;v<256u;++v){
            for(unsigned j=0;j<7u;++j)(j<2?x:y)[offsets[j]]=(uint8_t)v;
            for(unsigned name=0;name<3u;++name){
                const char* ref=name==0?NULL:name==1?"UNKNOWN!":profiles[0].name;
                const size_t len=name?8u:0u;
                const bool has_id=name==2;
                const uint32_t id=profiles[0].id^1u;
                CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,ref,len,has_id,id,&e));
                CHECK(e.groups[1].circuit[4]==MEMS_DTC_CANISTER&&e.groups[2].circuit[4]==MEMS_DTC_SYNC&&e.groups[2].circuit[6]==MEMS_DTC_THROTTLE_SWITCH);
                CHECK(e.groups[1].fault_bits==(v&0xB2u)&&e.groups[1].unknown_bits==(v&0x4Du));
                CHECK(e.groups[2].fault_bits==(v&0x10u)&&e.groups[2].state_bits==(v&0x40u)&&e.groups[2].unknown_bits==(v&0xAFu));
                CHECK(e.groups[2].availability==MEMS_DTC_UNVERIFIED);
                CHECK(!memcmp(e.raw80,x,28)&&!memcmp(e.raw7d,y,32));
                for(unsigned j=3;j<7u;++j)CHECK(e.groups[j].raw==v&&e.groups[j].unknown_bits==v&&e.groups[j].availability==MEMS_DTC_UNVERIFIED);
                for(size_t k=0;k<sizeof(profiles)/sizeof(profiles[0]);++k){
                    CHECK(mems_manager_rosco_decode_variant_dtc(x,28,y,32,&profiles[k].p,legacy,7));
                    CHECK((legacy[1].fault_bits&0x10u)==(e.groups[1].fault_bits&0x10u)&&
                        (legacy[2].fault_bits&0x10u)==e.groups[2].fault_bits&&legacy[2].state_bits==e.groups[2].state_bits);
                }
                CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,false,ref,len,has_id,id,&e));
                CHECK(e.groups[1].fault_bits==(v&0xA2u)&&e.groups[1].unknown_bits==(v&0x5Du));
                CHECK(!e.groups[2].fault_bits&&!e.groups[2].state_bits&&e.groups[2].unknown_bits==v);
            }
        }
        /* All possible coherent lengths; known profile decodes only existing
         * fields, unknown identity retains every candidate byte. */
        for(unsigned n=1;n<=255;++n){
            uint8_t xx[255]={0},yy[255]={0};xx[0]=yy[0]=(uint8_t)n;
            xx[13]=xx[14]=yy[5]=0xFF;
            CHECK(mems_manager_rosco_decode_catalogued_dtc(xx,n,yy,n,true,profiles[0].name,8,true,profiles[0].id,&e));
            CHECK(e.length80==n&&e.length7d==n&&!memcmp(e.raw80,xx,n)&&!memcmp(e.raw7d,yy,n));
            CHECK(e.groups[0].availability==(n>13?MEMS_DTC_AVAILABLE:MEMS_DTC_MISSING));
            CHECK(e.groups[1].availability==(n>14?MEMS_DTC_AVAILABLE:MEMS_DTC_MISSING));
            CHECK(e.groups[2].availability==(n>5?MEMS_DTC_AVAILABLE:MEMS_DTC_MISSING));
            for(unsigned j=3;j<7;++j)CHECK(e.groups[j].availability==(n>offsets[j]?MEMS_DTC_UNVERIFIED:MEMS_DTC_MISSING));
            for(unsigned j=3;j<7;++j)yy[offsets[j]]=255u;
            CHECK(mems_manager_rosco_decode_catalogued_dtc(xx,n,yy,n,true,profiles[0].name,8,true,profiles[0].id,&e));
            CHECK(!memcmp(e.raw7d,yy,n));
            for(unsigned j=3;j<7;++j)CHECK(e.groups[j].availability==(n>offsets[j]?MEMS_DTC_NOT_USED:MEMS_DTC_MISSING));
            CHECK(mems_manager_rosco_decode_catalogued_dtc(xx,n,yy,n,true,"UNKNOWN!",8,false,0,&e));
            CHECK(e.length80==n&&e.length7d==n&&!memcmp(e.raw80,xx,n)&&!memcmp(e.raw7d,yy,n));
            CHECK(e.groups[0].availability==(n>13?MEMS_DTC_UNVERIFIED:MEMS_DTC_MISSING));
            CHECK(e.groups[1].availability==(n>14?MEMS_DTC_UNVERIFIED:MEMS_DTC_MISSING));
            CHECK(e.groups[2].availability==(n>5?MEMS_DTC_UNVERIFIED:MEMS_DTC_MISSING));
            CHECK(e.groups[1].fault_bits==(n>14?0xB2u:0u)&&e.groups[2].fault_bits==(n>5?0x10u:0u)&&
                e.groups[2].state_bits==(n>5?0x40u:0u));
            for(unsigned j=3;j<7;++j)CHECK(e.groups[j].availability==(n>offsets[j]?MEMS_DTC_UNVERIFIED:MEMS_DTC_MISSING));
        }
        CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,"UNKNOWN!",8,false,0,&e));
        for(unsigned j=0;j<7;++j)CHECK(e.groups[j].availability==MEMS_DTC_UNVERIFIED&&e.groups[j].unknown_bits==(j==0?0xFCu:j==1?0x4Du:j==2?0xAFu:255u)&&e.groups[j].fault_bits==(j==0?3u:j==1?0xB2u:j==2?0x10u:0u)&&e.groups[j].state_bits==(j==2?0x40u:0u));
        CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,NULL,0,false,0,&e));
        CHECK(e.length80==28&&e.length7d==32&&!memcmp(e.raw80,x,28)&&!memcmp(e.raw7d,y,32));
        memcpy(&copy,&e,sizeof(e));
        CHECK(mems_manager_rosco_decode_catalogued_dtc(x,28,y,32,true,NULL,8,false,0,&e));
        CHECK(!memcmp(&copy,&e,sizeof(e)));
        CHECK(mems_manager_rosco_decode_catalogued_dtc(x,27,y,32,true,NULL,0,false,0,&e));
        CHECK(!e.length80&&e.length7d==32&&!memcmp(e.raw7d,y,32));
        copy=e;
        CHECK(!mems_manager_rosco_decode_catalogued_dtc(NULL,0,NULL,0,true,NULL,0,false,0,&e));
        CHECK(!memcmp(&copy,&e,sizeof(e)));
    }
    {
        const uint8_t documented[29]={[3]=0x1u,[4]=0xffu,[5]=0xffu,[7]=0x1u,[8]=0xffu,[9]=0xffu,[11]=0x1u,[12]=0xffu,[13]=0xffu,[15]=0x1eu,[19]=0x1eu,[23]=0xdu,[24]=0x2u,[25]=0xdu,[26]=0x33u,[27]=0x33u};
        uint8_t raw[255]={0x61,0x19};
        mems_2j_common_faults common,previous;
        for(size_t n=2;n<=255u;++n){
            memset(raw+2,0xFF,253u);
            CHECK(mems_manager_mems2j_decode_common_faults(raw,n,&common));
            CHECK(common.length==n&&common.complete==(n>=28u)&&common.count==81u&&!memcmp(raw,common.raw,n));
            unsigned kinds[3]={0};uint8_t seen[255]={0};
            for(size_t i=0;i<common.count;++i){
                const mems_2j_common_label* e=&common.entries[i];
                CHECK(e->offset>=2u&&e->offset<29u&&e->mask&&!(e->mask&(e->mask-1u)));
                CHECK(!(seen[e->offset]&e->mask));seen[e->offset]|=e->mask;
                CHECK(e->evidence<=2u);if(e->evidence<=2u)++kinds[e->evidence];
                CHECK(e->present==(e->offset<n)&&e->bit_set==e->present);
                CHECK(e->label[0]&&memchr(e->label,0,sizeof(e->label)));
                CHECK((e->evidence==MEMS_2J_LABEL_DOCUMENTED)==((documented[e->offset]&e->mask)!=0));
            }
            CHECK(kinds[0]==5u&&kinds[1]==74u&&kinds[2]==2u);
            for(size_t i=2;i<n;++i)CHECK(common.unassigned[i]==(uint8_t)~(i<29u?documented[i]:0u));
        }
        for(size_t j=2;j<255u;++j)for(unsigned bit=0;bit<8u;++bit){
            memset(raw+2,0,253u);raw[j]=(uint8_t)(1u<<bit);
            CHECK(mems_manager_mems2j_decode_common_faults(raw,255,&common));
            CHECK(!memcmp(common.raw,raw,255));
            for(size_t i=0;i<common.count;++i){
                const mems_2j_common_label* e=&common.entries[i];
                CHECK(e->present&&e->bit_set==(e->offset==j&&e->mask==raw[j]));
            }
            CHECK(common.unassigned[j]==(uint8_t)(raw[j]&~(j<29u?documented[j]:0u)));
        }
        previous=common;raw[1]=0x18;
        CHECK(!mems_manager_mems2j_decode_common_faults(raw,28,&common)&&!memcmp(&previous,&common,sizeof(common)));
        raw[1]=0x19;
        CHECK(!mems_manager_mems2j_decode_common_faults(raw,1,&common));
        CHECK(!mems_manager_mems2j_decode_common_faults(raw,256,&common));
        CHECK(!mems_manager_mems2j_decode_common_faults(NULL,28,&common));
        CHECK(!mems_manager_mems2j_decode_common_faults(raw,28,NULL));
        CHECK(!memcmp(&previous,&common,sizeof(common)));
    }
    {
        uint8_t x[255]={0},y[255]={0};mems_rosco_dtc_evidence e;
        x[0]=255;y[0]=255;
        for(unsigned v=0;v<256u;++v){
            x[13]=y[5]=y[14]=y[17]=y[22]=y[16]=(uint8_t)v;
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,"KBHBG009",8,&e));
            CHECK(!memcmp(e.raw80,x,255)&&!memcmp(e.raw7d,y,255));
            CHECK(e.groups[0].fault_bits==(v&7u)&&e.groups[0].unknown_bits==(v&~7u));
            CHECK(e.groups[2].fault_bits==(v==255u?0u:v&0xB4u));
            CHECK(e.groups[3].fault_bits==(v==255u?0u:v&1u)&&e.groups[3].state_bits==(v==255u?0u:v&4u));
            CHECK(e.groups[4].availability==(v==0u?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED));
            CHECK(e.groups[5].fault_bits==(v==255u?0u:v&6u));
            CHECK(e.groups[6].availability==(v==255u?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED));
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,"REGI1224",8,&e));
            CHECK(e.groups[5].fault_bits==(v==255u?0u:v&0x1Eu));
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,"TCF7X005",8,&e));
            CHECK(e.groups[4].fault_bits==(v==255u?0u:v&3u)&&e.groups[3].unknown_bits==v);
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,"ABEMR002",8,&e));
            CHECK(e.groups[2].fault_bits==(v==255u?0u:v&3u)&&e.groups[3].unknown_bits==v);
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,NULL,0,&e));
            CHECK(e.groups[0].fault_bits==(v&3u)&&e.groups[2].unknown_bits==v);
            /* The verified constant-FF table includes KLH4V010. */
            CHECK(mems_manager_rosco_decode_extended_dtc(x,255,y,255,"KLH4V010",8,&e));
            CHECK(e.groups[6].availability==(v==255u?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED));
            CHECK(e.groups[6].raw==v&&e.groups[6].unknown_bits==(v==255u?0u:v));
        }
        /* All documentary constant groups, with every possible byte and
         * a missing byte. An unknown reference must never infer NOT_USED. */
        static const struct {char ref[9];uint8_t group,offset,constant;} constants[]={
            {"KBHBG009",6,16,255},
            {"KLH4V010",6,16,255},
            {"KLH3G015",6,16,255},
            {"TAH7G018",6,16,255},
            {"TFHSV006",6,16,255},
            {"TBP7F015",6,16,255},
            {"SELFG007",6,16,255},
            {"KBHBV002",6,16,255},
            {"TBP7F015",3,14,255},{"TBP7F015",4,17,255},{"TBP7F015",5,22,255},
            {"SELFG007",3,14,255},
            {"TCF7X005",5,22,255},{"TCF8X005",5,22,255},{"TFF8X000",5,22,255},{"TFFSX000",5,22,255},
            {"KBHBG009",4,17,0},{"KBHBV002",4,17,0}
        };
        for(unsigned i=0;i<sizeof(constants)/sizeof(constants[0]);++i){
            const unsigned group=constants[i].group,offset=constants[i].offset;
            y[0]=(uint8_t)offset;
            CHECK(mems_manager_rosco_decode_extended_dtc(NULL,0,y,offset,constants[i].ref,8,&e));
            CHECK(e.groups[group].availability==MEMS_DTC_MISSING);
            y[0]=(uint8_t)(offset+1u);
            for(unsigned v=0;v<256u;++v){
                y[offset]=(uint8_t)v;
                CHECK(mems_manager_rosco_decode_extended_dtc(NULL,0,y,offset+1u,constants[i].ref,8,&e));
                const bool expected=v==constants[i].constant;
                CHECK(e.groups[group].availability==(expected?MEMS_DTC_NOT_USED:MEMS_DTC_UNVERIFIED));
                CHECK(e.groups[group].raw==v&&e.groups[group].unknown_bits==(expected?0u:v));
                CHECK(!e.groups[group].fault_bits&&!e.groups[group].state_bits);
                CHECK(!memcmp(e.raw7d,y,offset+1u));
                CHECK(mems_manager_rosco_decode_extended_dtc(NULL,0,y,offset+1u,NULL,0,&e));
                CHECK(e.groups[group].availability!=MEMS_DTC_NOT_USED&&e.groups[group].raw==v);
            }
        }
        for(unsigned len=1;len<=255u;++len){
            y[0]=(uint8_t)len;y[5]=4;y[14]=5;y[22]=0x1E;
            CHECK(mems_manager_rosco_decode_extended_dtc(NULL,0,y,len,"regi1224",8,&e));
            CHECK(e.length7d==len&&!memcmp(e.raw7d,y,len)&&e.groups[0].availability==MEMS_DTC_MISSING);
            CHECK(e.groups[3].fault_bits==(len>14u?1u:0u)&&e.groups[3].state_bits==(len>14u?4u:0u));
            CHECK(e.groups[5].fault_bits==(len>22u?0x1Eu:0u));
        }
    }
    {
        uint8_t raw[256]={0x58,0xA5};
        mems_3_dtc_evidence e,old;
        static const uint8_t states[256]={[0x20]=1,[0x30]=3,[0x61]=2,[0x62]=2,[0x64]=2,[0x74]=4,[0x58]=4,[0x71]=4};
        for(unsigned v=0;v<256u;++v){
            raw[2]=0x12;raw[3]=0x32;raw[4]=(uint8_t)v;
            CHECK(mems_manager_mems3_decode_fault_evidence(raw,5,&e));
            CHECK(e.complete&&e.complete_count==1&&e.entry_count==1);
            CHECK(e.entries[0].code==0x1232&&e.entries[0].label_known&&e.entries[0].state_present);
            CHECK(e.entries[0].state==v&&e.entries[0].state_kind==states[v]);
        }
        for(unsigned len=1;len<=255u;++len){
            for(unsigned pos=2;pos<255u;++pos)raw[pos]=(uint8_t)(pos*31u);
            CHECK(mems_manager_mems3_decode_fault_evidence(raw,len,&e));
            CHECK(e.length==len&&!memcmp(e.raw,raw,len)&&e.header_present==(len>=2u));
            CHECK(e.complete==(len>=2u&&(len-2u)%3u==0));
            CHECK(e.complete_count==(len>=2u?(len-2u)/3u:0u));
            CHECK(e.entry_count==(len>=2u?len/3u:0u));
            for(unsigned i=0;i<e.entry_count;++i){
                unsigned pos=2u+3u*i;const mems_3_dtc_entry* d=&e.entries[i];
                CHECK(d->offset==pos&&d->code_bytes==(len-pos>=2u?2u:1u));
                CHECK(d->state_present==(len-pos>=3u));
                if(d->code_bytes==2)CHECK(d->code==((unsigned)raw[pos]*256u+raw[pos+1]));
                else CHECK(!d->label_known&&!d->code);
                if(d->state_present)CHECK(d->state==raw[pos+2]&&d->state_kind==states[d->state]);
                else CHECK(!d->state_kind&&!d->state);
            }
        }
        raw[2]=0xFF;raw[3]=0xFF;
        CHECK(mems_manager_mems3_decode_fault_evidence(raw,4,&e)&&!e.complete&&e.entry_count==1);
        CHECK(e.entries[0].code==0xFFFF&&!e.entries[0].label_known&&!e.entries[0].state_present);
        memcpy(&old,&e,sizeof(old));raw[0]=0x59;
        CHECK(!mems_manager_mems3_decode_fault_evidence(raw,4,&e));
        raw[0]=0x58;CHECK(!mems_manager_mems3_decode_fault_evidence(raw,256,&e));
        CHECK(!mems_manager_mems3_decode_fault_evidence(raw,0,&e));
        CHECK(!mems_manager_mems3_decode_fault_evidence(NULL,1,&e));
        CHECK(!memcmp(&old,&e,sizeof(e)));
    }
    printf("FAULT_STATES %u/%u\n",checks-failures,checks);return failures?1:0;
}
