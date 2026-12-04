/*
 * Offline regression tests for the standalone Qt-free protocol codecs.
 * Zero serial I/O: no ECU or physical device is opened or modified.
 */
#include "protocol_catalogue.h"
#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #condition); \
    ++failures; \
} } while (0)
int main(void)
{
    uint8_t packet[128] = {0}, payload[128] = {0};
    size_t n = 0, decoded = 0;
    mems_codec_measurements values;
    bool active = false, historical = false;
    uint16_t code = 0;
    uint8_t state = 0;
    {
        const uint8_t read_rpm[] = {0x02, 0x21, 0x09, 0x2C};
        const uint8_t wake2j[] = {0x03, 0xC1, 0xD5, 0x8F, 0x28};
        const uint8_t positive[] = {0x61,0x09,0x0B,0xB8};
        const uint8_t pending[] = {0x7F,0x21,0x78};
        const uint8_t negative[] = {0x7F,0x21,0x31};
        const uint8_t wrong_id[] = {0x61,0x08,0x0B,0xB8};
        CHECK(mems2j_make_read_request(0x09, packet, sizeof(packet), &n));
        CHECK(n == sizeof(read_rpm) && memcmp(packet,read_rpm,n)==0);
        CHECK(mems2j_frame_decode(packet,n,payload,sizeof(payload),&decoded));
        CHECK(decoded==2 && payload[0]==0x21 && payload[1]==0x09);
        packet[3]^=0x01;
        CHECK(!mems2j_frame_decode(packet,n,payload,sizeof(payload),&decoded));
        packet[3]^=0x01;
        CHECK(!mems2j_frame_decode(packet,n-1,payload,sizeof(payload),&decoded));
        CHECK(mems2j_frame_decode(wake2j,sizeof(wake2j),
                                  payload,sizeof(payload),&decoded));
        CHECK(decoded==3 && payload[0]==0xC1 && payload[2]==0x8F);
        CHECK(!mems2j_make_read_request(0x09,packet,3,&n));
        CHECK(mems2j_make_clear_fault_request(packet,sizeof(packet),&n));
        CHECK(n==19 && packet[0]==17 && packet[1]==0x31 &&
              packet[2]==0xCB && packet[18]==(uint8_t)(17+0x31+0xCB));
        CHECK(mems2j_make_key_request(0x8247,packet,sizeof(packet),&n));
        CHECK(n==6 && packet[0]==4 && packet[1]==0x27 &&
              packet[2]==0x02 && packet[3]==0x82 && packet[4]==0x47);
        CHECK(mems2j_seed_key(0x1234)==0x8247);
        CHECK(mems2j_seed_key(0xABCD)==0x85AF);
        CHECK(mems2j_seed_key(0xFFFF)==0x8081);
        CHECK(mems2j_response_status(positive,sizeof(positive),
              0x21,0x61,0x09)==MEMS_RESPONSE_POSITIVE);
        CHECK(mems2j_response_status(pending,sizeof(pending),
              0x21,0x61,0x09)==MEMS_RESPONSE_PENDING);
        CHECK(mems2j_response_status(negative,sizeof(negative),
              0x21,0x61,0x09)==MEMS_RESPONSE_NEGATIVE);
        {
            const uint8_t extended_negative[]={0x7F,0x21,0x31,0x01};
            const uint8_t extended_pending[]={0x7F,0x21,0x78,0x01};
            const uint8_t short_negative[]={0x7F,0x21};
            CHECK(mems2j_response_status(extended_negative,sizeof(extended_negative),0x21,0x61,9)==MEMS_RESPONSE_NEGATIVE);
            CHECK(mems3_response_status(extended_negative,sizeof(extended_negative),0x21,0x61,9)==MEMS_RESPONSE_NEGATIVE);
            CHECK(mems2j_response_status(extended_pending,sizeof(extended_pending),0x21,0x61,9)==MEMS_RESPONSE_PENDING);
            CHECK(mems3_response_status(extended_pending,sizeof(extended_pending),0x21,0x61,9)==MEMS_RESPONSE_PENDING);
            CHECK(mems2j_response_status(short_negative,sizeof(short_negative),0x21,0x61,9)==MEMS_RESPONSE_INVALID);
            CHECK(mems3_response_status(short_negative,sizeof(short_negative),0x21,0x61,9)==MEMS_RESPONSE_INVALID);
        }
        CHECK(mems2j_response_status(wrong_id,sizeof(wrong_id),
              0x21,0x61,0x09)==MEMS_RESPONSE_INVALID);
    }
    {
        const uint8_t rpm[] = {0x61,0x09,0x0B,0xB8};
        const uint8_t coolant[] = {0x61,0x01,0x0B,0x74};
        const uint8_t error[] = {0x61,0x21,0xFF,0xFF};
        const uint8_t injector[] = {0x61,0x0C,0,1,0,0,0,2,0,0,0,3,0,0,0,4,0,0,0,5,0,0};
        const uint8_t bits[] = {0x61,0x19,0x10,0x40};
        CHECK(mems2j_decode_measurement(0x09,rpm,sizeof(rpm),&values));
        CHECK(values.count==1 && values.metrics[0].field==MEMS_FIELD_RPM &&
              values.metrics[0].value==3000);
        CHECK(mems2j_decode_measurement(0x01,coolant,sizeof(coolant),&values));
        CHECK(values.count==1 && values.metrics[0].value==20);
        CHECK(mems2j_decode_measurement(0x21,error,sizeof(error),&values));
        CHECK(values.count==1 && values.metrics[0].value==-1);
        {const uint8_t min[]={0x61,0x21,0x80,0};
         const uint8_t max[]={0x61,0x21,0x7F,0xFF};
         CHECK(mems2j_decode_measurement(0x21,min,sizeof(min),&values)&&values.metrics[0].value==-32768);
         CHECK(mems2j_decode_measurement(0x21,max,sizeof(max),&values)&&values.metrics[0].value==32767);}
        CHECK(mems2j_decode_measurement(0x0C,injector,sizeof(injector),&values));
        CHECK(values.count==6 && values.metrics[3].value==5);
        CHECK(values.metrics[4].field==MEMS_FIELD_INJECTION_INTERVAL_DEG&&values.metrics[4].value==0.1);
        CHECK(values.metrics[5].field==MEMS_FIELD_INJECTION_DEADTIME_MS&&values.metrics[5].value==0.0);
        CHECK(!mems2j_decode_measurement(0x0C,injector,3,&values));
        CHECK(mems2j_decode_measurement(0x0C,injector,7,&values)&&values.count==1&&values.metrics[0].field==MEMS_FIELD_INJECTION_INTERVAL_DEG);
        CHECK(mems2j_decode_measurement(0x0C,injector,8,&values)&&values.count==2&&values.metrics[0].value==2);
        {const uint8_t charge[]={0x61,0x0B,0x12,0x34,0xAB,0xCD};
         CHECK(mems2j_decode_measurement(0x0B,charge,6,&values)&&values.count==3&&
             values.metrics[0].value==0x1234&&values.metrics[1].value==0xABCD&&
             values.metrics[2].field==MEMS_FIELD_COIL_1_US&&values.metrics[2].value==0x1234*2.0);}
        {const uint8_t battery[]={0x61,0x10,0x2E,0xE0,0x32,0xC8};
         CHECK(mems2j_decode_measurement(0x10,battery,4,&values)&&values.count==1&&values.metrics[0].value==12.0);
         CHECK(mems2j_decode_measurement(0x10,battery,6,&values)&&values.count==2&&values.metrics[0].value==12.0&&
             values.metrics[1].field==MEMS_FIELD_BATTERY_ACQUIRED_V&&values.metrics[1].value==13.0);}
        {uint8_t status[]={0x61,0x0F,1};
         CHECK(mems2j_decode_measurement(0x0F,status,3,&values)&&values.metrics[0].value==0);
         status[2]=0;CHECK(mems2j_decode_measurement(0x0F,status,3,&values)&&values.metrics[0].value==1);}
        {const uint8_t negative[]={0x61,0x0A,0xFF,0x9C};
         CHECK(mems2j_decode_measurement(0x0A,negative,4,&values)&&values.metrics[0].value==-1.0);}
        CHECK(!mems2j_decode_measurement(0x09,rpm,3,&values));
        CHECK(!mems2j_decode_measurement(0x09,coolant,4,&values));
        CHECK(!mems2j_decode_measurement(0x00,rpm,4,&values));
        CHECK(mems2j_fault_bit(bits,sizeof(bits),3,0x40,&active) && active);
        CHECK(mems2j_fault_bit(bits,sizeof(bits),2,0x80,&active) && !active);
        CHECK(!mems2j_fault_bit(bits,sizeof(bits),7,0x40,&active));
    }
    {
        const uint8_t wake_payload[] = {0x1A,0x9A};
        const uint8_t wake_frame[] = {0xB8,0x13,0xF7,0x02,0x1A,0x9A,0xDE};
        const uint8_t measures[] = {0x61,0x06,0x27,0x10,0,0,0,0,4,0xD2,0x0D,0xAC};
        const uint8_t faults[] = {0x58,0x00,0x12,0x32,0x61,0x06,0x50,0x20};
        const uint8_t pending3[] = {0x7F,0x21,0x78};
        CHECK(mems3_frame_encode(wake_payload,sizeof(wake_payload),
                                packet,sizeof(packet),&n));
        CHECK(n==sizeof(wake_frame) && memcmp(packet,wake_frame,n)==0);
        CHECK(mems3_frame_decode(packet,n,payload,sizeof(payload),&decoded));
        CHECK(decoded==2 && payload[0]==0x1A && payload[1]==0x9A);
        packet[n-1]^=0x80;
        CHECK(!mems3_frame_decode(packet,n,payload,sizeof(payload),&decoded));
        CHECK(mems3_make_read_request(0x06,packet,sizeof(packet),&n));
        CHECK(n==7 && packet[4]==0x21 && packet[5]==0x06);
        CHECK(mems3_decode_measurement(0x06,measures,sizeof(measures),&values));
        CHECK(values.count==3 && values.metrics[0].value==100 &&
              values.metrics[1].value==1234 &&
              values.metrics[2].value==3500);
        CHECK(mems3_decode_measurement(0x06,measures,9,&values));
        CHECK(values.count==1&&values.metrics[0].field==MEMS_FIELD_MAP_KPA&&values.metrics[0].value==100);
        CHECK(mems3_decode_measurement(0x06,measures,10,&values)&&values.count==2);
        CHECK(mems3_response_status(pending3,sizeof(pending3),
              0x21,0x61,0x06)==MEMS_RESPONSE_PENDING);
        CHECK(mems3_fault_count(faults,sizeof(faults))==2);
        CHECK(mems3_fault_at(faults,sizeof(faults),1,&code,&state));
        CHECK(code==0x0650 && state==0x20);
        CHECK(!mems3_fault_at(faults,sizeof(faults),2,&code,&state));
        /* A partial final record does not erase a complete preceding DTC. */
        CHECK(mems3_fault_count(faults,sizeof(faults)-1)==1);
        CHECK(mems3_fault_at(faults,sizeof(faults)-1,0,&code,&state));
        CHECK(code==0x1232 && state==0x61);
        CHECK(!mems3_fault_at(faults,sizeof(faults)-1,1,&code,&state));
        CHECK(mems3_fault_count(faults,4)==0);
        CHECK(!mems3_fault_at(faults,4,0,&code,&state));
    }
    {
        const uint8_t fault_present[] = {0xC4,0x33,0x15,0x0A,0xE9};
        const uint8_t fault_history[] = {0xC4,0x33,0x25,0x0A,0xD9};
        CHECK(mems_rc5_make_request(0x33,packet,sizeof(packet)));
        CHECK(packet[0]==0x82 && packet[1]==0x33 && packet[2]==0x4A);
        CHECK(mems_rc5_validate_frame(fault_present,sizeof(fault_present)));
        CHECK(mems_rc5_fault_count(fault_present,sizeof(fault_present))==1);
        CHECK(mems_rc5_fault_at(fault_present,sizeof(fault_present),0,&code,
                                &historical));
        CHECK(code==0x150A && !historical);
        CHECK(mems_rc5_fault_at(fault_history,sizeof(fault_history),0,&code,
                                &historical));
        CHECK(code==0x250A && historical);
        CHECK(!mems_rc5_fault_at(fault_present,sizeof(fault_present),1,&code,
                                 &historical));
        CHECK(!mems_rc5_validate_frame(fault_present,sizeof(fault_present)-1));
        CHECK(!mems_rc5_make_request(0x33,packet,2));
    }
    {
        const uint8_t req[]={0x21,0x09};
        memcpy(packet,req,sizeof(req));
        CHECK(mems2j_frame_encode(packet,2,packet,sizeof(packet),&n));
        CHECK(n==4&&packet[1]==0x21&&packet[2]==0x09&&packet[3]==0x2C);
        CHECK(mems2j_frame_decode(packet,n,packet,sizeof(packet),&decoded)&&decoded==2&&memcmp(packet,req,2)==0);
        memcpy(packet,req,sizeof(req));
        CHECK(mems3_frame_encode(packet,2,packet,sizeof(packet),&n));
        CHECK(mems3_frame_decode(packet,n,packet,sizeof(packet),&decoded)&&decoded==2&&memcmp(packet,req,2)==0);
        const uint8_t short_reply[]={0x61,0x09,0x01};
        unsigned char before[sizeof(values)];
        memset(&values,0xA5,sizeof(values));memcpy(before,&values,sizeof(values));
        CHECK(!mems2j_decode_measurement(9,short_reply,sizeof(short_reply),&values));
        CHECK(memcmp(before,&values,sizeof(values))==0);
        const uint8_t short3[]={0x61,0x06,0};
        CHECK(!mems3_decode_measurement(6,short3,sizeof(short3),&values));
        CHECK(memcmp(before,&values,sizeof(values))==0);
    }
    /* Field boundaries from the exact program build 322; trailing bytes
     * unrelated to a field cannot suppress the field already received. */
    {
        static const struct {uint8_t protocol,id,count,ends[6];uint16_t fields[6];} rules[]={
            {2,0x0A,6,{4,6,8,10,14,16},{MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT,MEMS_FIELD_LAMBDA_RAW,
                MEMS_FIELD_LAMBDA_ACQUIRED_V,MEMS_FIELD_LAMBDA_OTHER_CORRECTION_PERCENT,MEMS_FIELD_LAMBDA2_ACQUIRED_V,MEMS_FIELD_RPM}},
            {2,0x15,4,{4,3,3,3},{MEMS_FIELD_OUTPUT_STATUS_RAW,MEMS_FIELD_OUTPUT_REQUEST_VIS2,
                MEMS_FIELD_OUTPUT_REQUEST_ENGINE_BAY_FAN,MEMS_FIELD_OUTPUT_REQUEST_CRUISE_DISABLE}},
            {2,0x00,5,{4,8,12,16,20},{MEMS_FIELD_COOLANT_C,MEMS_FIELD_OIL_C,MEMS_FIELD_INTAKE_C,MEMS_FIELD_AMBIENT_C,MEMS_FIELD_FUEL_TEMP_C}},
            {2,0x06,5,{4,8,10,12,6},{MEMS_FIELD_MAP_KPA,MEMS_FIELD_THROTTLE_DEG,MEMS_FIELD_THROTTLE_MV,MEMS_FIELD_RPM,MEMS_FIELD_MAP_ACQUIRED_KPA}},
            {2,0x0B,2,{4,6},{MEMS_FIELD_COIL_1_RAW,MEMS_FIELD_COIL_2_RAW}},
            {2,0x0C,4,{8,12,16,20},{MEMS_FIELD_INJECTOR_1_RAW,MEMS_FIELD_INJECTOR_2_RAW,MEMS_FIELD_INJECTOR_3_RAW,MEMS_FIELD_INJECTOR_4_RAW}},
            {2,0x3A,3,{4,6,8},{MEMS_FIELD_IGNITION_CORRECTION_DEG,MEMS_FIELD_IDLE_TARGET_CORRECTION_RPM,MEMS_FIELD_INJECTION_ADAPTATION_US}},
            {2,0x11,5,{3,3,3,5,7},{MEMS_FIELD_PRIMARY_SYNC,MEMS_FIELD_SECONDARY_SYNC,MEMS_FIELD_SYNC_LOSS_LOGGED,MEMS_FIELD_CAM_POSITION,MEMS_FIELD_CRANK_POSITION_DEG}},
            {2,0x10,2,{4,6},{MEMS_FIELD_BATTERY_V,MEMS_FIELD_BATTERY_ACQUIRED_V}},
            {2,0x35,2,{4,6},{MEMS_FIELD_PURGE_DIAG_V,MEMS_FIELD_VIS1_DIAG_V}},
            {3,0x00,3,{4,8,12},{MEMS_FIELD_COOLANT_C,MEMS_FIELD_OIL_C,MEMS_FIELD_INTAKE_C}},
            {3,0x06,3,{4,10,12},{MEMS_FIELD_MAP_KPA,MEMS_FIELD_THROTTLE_MV,MEMS_FIELD_RPM}},
            {3,0x0A,2,{4,6},{MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT,MEMS_FIELD_LAMBDA_RAW}},
            {3,0x0B,2,{4,6},{MEMS_FIELD_COIL_1_US,MEMS_FIELD_COIL_2_US}}
        };
        uint8_t raw[MEMS_CODEC_MAX_PAYLOAD]={0x61};
        for(size_t i=0;i<sizeof(rules)/sizeof(rules[0]);++i){
            raw[1]=rules[i].id;
            for(size_t len=0;len<=sizeof(raw);++len){
                unsigned expected=0;
                for(unsigned j=0;j<rules[i].count;++j)if(len>=rules[i].ends[j])++expected;
                mems_codec_measurements old;
                memset(&values,0xA5,sizeof(values));memcpy(&old,&values,sizeof(old));
                if(rules[i].protocol==2){
                    if(rules[i].id==0x0B)expected=2u*(expected+(len==21u?1u:0u));
                    if(rules[i].id==0x0C)expected+=len==30u?2u:(len>=4u?1u:0u)+(len==22u?1u:0u);
                    if(rules[i].id==0x3A&&len==10u)++expected;
                }
                bool ok=rules[i].protocol==2?mems2j_decode_measurement(raw[1],raw,len,&values):
                    mems3_decode_measurement(raw[1],raw,len,&values);
                CHECK(ok==(expected!=0));
                if(ok){
                    CHECK(values.count==expected&&values.id==raw[1]);
                    unsigned k=0;
                    for(unsigned j=0;j<rules[i].count;++j)
                        if(len>=rules[i].ends[j])CHECK(values.metrics[k++].field==rules[i].fields[j]);
                    if(rules[i].protocol==2&&rules[i].id==0x0B){
                        if(len==21u)CHECK(values.metrics[k++].field==MEMS_FIELD_COIL_3_RAW);
                        if(len>=4u)CHECK(values.metrics[k++].field==MEMS_FIELD_COIL_1_US);
                        if(len>=6u)CHECK(values.metrics[k++].field==MEMS_FIELD_COIL_2_US);
                        if(len==21u)CHECK(values.metrics[k++].field==MEMS_FIELD_COIL_3_US);
                    }
                    if(rules[i].protocol==2&&rules[i].id==0x0C&&len==30u){
                        CHECK(values.metrics[k++].field==MEMS_FIELD_INJECTOR_5_RAW);
                        CHECK(values.metrics[k++].field==MEMS_FIELD_INJECTOR_6_RAW);
                    }else if(rules[i].protocol==2&&rules[i].id==0x0C){
                        if(len>=4u)CHECK(values.metrics[k++].field==MEMS_FIELD_INJECTION_INTERVAL_DEG);
                        if(len==22u)CHECK(values.metrics[k++].field==MEMS_FIELD_INJECTION_DEADTIME_MS);
                    }
                    if(rules[i].protocol==2&&rules[i].id==0x3A&&len==10u)
                        CHECK(values.metrics[k++].field==MEMS_FIELD_INJECTION_ADAPTATION2_US);
                    CHECK(k==expected);
                }else CHECK(!memcmp(&values,&old,sizeof(old)));
            }
        }
    }
    {
        const uint8_t correction[]={0x61,0x3A,0xFF,0xF6,0xFF,0x9C,0,50,0xFF,0xFF,0x00};
        CHECK(mems2j_decode_measurement(0x3A,correction,10,&values)&&values.count==4);
        CHECK(values.metrics[0].field==MEMS_FIELD_IGNITION_CORRECTION_DEG&&values.metrics[0].value==-1.0);
        CHECK(values.metrics[1].field==MEMS_FIELD_IDLE_TARGET_CORRECTION_RPM&&values.metrics[1].value==-100);
        CHECK(values.metrics[2].value==50&&values.metrics[3].value==-1);
        CHECK(mems2j_decode_measurement(0x3A,correction,11,&values)&&values.count==3);
        const uint8_t feature[]={0x61,0x20,0xFF,0xFF,0xFF,0xFF};
        CHECK(mems2j_decode_measurement(0x20,feature,6,&values)&&values.count==1&&values.metrics[0].value==4294967295.0);
        const uint8_t status[]={0x61,0x18,0xFF};
        CHECK(mems2j_decode_measurement(0x18,status,3,&values)&&values.metrics[0].field==MEMS_FIELD_DIAGNOSTIC_STATUS_RAW&&values.metrics[0].value==255);
    }
    {
        const uint8_t lambda[]={0x61,0x0A,0xFF,0x9C,0xFF,0xFF,0x03,0xE8,0xFF,0x38,0xAA,0xBB,0x07,0xD0,0x0B,0xB8};
        CHECK(mems2j_decode_measurement(0x0A,lambda,sizeof(lambda),&values)&&values.count==6);
        CHECK(values.metrics[0].value==-1.0&&values.metrics[1].value==65535.0);
        CHECK(values.metrics[2].value==1.0&&values.metrics[3].value==-2.0);
        CHECK(values.metrics[4].value==2.0&&values.metrics[5].value==3000.0);
        CHECK(mems2j_decode_measurement(0x0A,lambda,12,&values)&&values.count==4);
        for(unsigned v=0;v<256u;++v){
            uint8_t req[]={0x61,0x15,(uint8_t)v,0xA5};
            CHECK(mems2j_decode_measurement(0x15,req,3,&values)&&values.count==3);
            for(unsigned k=0;k<3u;++k)CHECK(values.metrics[k].value==((v>>k)&1u));
            CHECK(mems2j_decode_measurement(0x15,req,4,&values)&&values.count==4);
            CHECK(values.metrics[0].value==(v*256u+0xA5u));
            for(unsigned k=0;k<3u;++k)CHECK(values.metrics[k+1].value==((v>>k)&1u));
        }
    }
    {
        uint8_t charge[21]={0x61,0x0B,0xFF,0xFF,0,250,0x7F,0xFF};
        CHECK(mems2j_decode_measurement(0x0B,charge,21,&values)&&values.count==5);
        CHECK(values.metrics[0].value==65535.0&&values.metrics[1].value==250.0&&values.metrics[2].value==32767.0);
        CHECK(values.metrics[3].field==MEMS_FIELD_COIL_2_US&&values.metrics[3].value==500.0);
        CHECK(values.metrics[4].field==MEMS_FIELD_COIL_3_US&&values.metrics[4].value==65534.0);
        CHECK(mems2j_decode_measurement(0x0B,charge,4,&values)&&values.count==1);
        uint8_t inj[30]={0x61,0x0C,0xFF,0xF6};
        inj[20]=0x03;inj[21]=0xE8;
        CHECK(mems2j_decode_measurement(0x0C,inj,4,&values)&&values.count==1&&values.metrics[0].value==-1.0);
        CHECK(mems2j_decode_measurement(0x0C,inj,22,&values)&&values.count==6&&values.metrics[5].value==1.0);
        CHECK(mems2j_decode_measurement(0x0C,inj,23,&values)&&values.count==5);
        CHECK(mems2j_decode_measurement(0x0C,inj,30,&values)&&values.count==6&&values.metrics[4].field==MEMS_FIELD_INJECTOR_5_RAW);
    }
    if (failures)
    {
        fprintf(stderr,"PROTOCOL_CATALOGUE_FAIL: %d failed checks\n",failures);
        return 1;
    }
    printf("PROTOCOL_CATALOGUE_PASS: 2J/3/RC5 frame, key, measurements, faults\n");
    return 0;
}
