#include "protocol_catalogue.h"
#include <string.h>
#include <math.h>

static uint16_t read_be16(const uint8_t* p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}
static int32_t read_signed_be16(const uint8_t* p)
{
    const uint16_t raw=read_be16(p);
    return raw>=0x8000u?(int32_t)raw-65536:(int32_t)raw;
}
static uint32_t read_be32(const uint8_t* p)
{
    return ((uint32_t)read_be16(p)<<16)|read_be16(p+2);
}
static bool add_metric(mems_codec_measurements* output, uint16_t field, double value)
{
    if (output->count >= MEMS_CODEC_MAX_METRICS)
        return false;
    output->metrics[output->count].field = field;
    output->metrics[output->count].value = value;
    ++output->count;
    return true;
}
static mems_codec_response response_status(const uint8_t* p, size_t length,
    uint8_t requested, uint8_t positive, uint8_t id)
{
    if (!p || length == 0 || length>MEMS_CODEC_MAX_PAYLOAD)
        return MEMS_RESPONSE_INVALID;
    if (length >= 2 && p[0] == 0x7F && p[1] == requested)
        /* Manager accepts the 7F/service/code prefix with extra data.
         * Do not convert an extended negative response into a timeout. */
        return length >= 3 ?
            (p[2] == 0x78 ? MEMS_RESPONSE_PENDING : MEMS_RESPONSE_NEGATIVE) :
            MEMS_RESPONSE_INVALID;
    if (p[0] != positive)
        return MEMS_RESPONSE_INVALID;
    if (positive == 0x61 && (length < 2 || p[1] != id))
        return MEMS_RESPONSE_INVALID;
    return MEMS_RESPONSE_POSITIVE;
}

/* MEMS 2J -- framed requests and measured replies */
bool mems2j_frame_encode(const uint8_t* payload, size_t length,
    uint8_t* output, size_t capacity, size_t* written)
{
    size_t i;
    uint32_t sum;
    if (written) *written = 0;
    if (!payload || !output || !written || length < 1 ||
        length > MEMS_CODEC_MAX_PAYLOAD || capacity < length + 2)
        return false;
    memmove(output+1,payload,length);
    output[0] = (uint8_t)length;
    sum = (uint32_t)length;
    for (i = 0; i < length; ++i) sum += output[1+i];
    output[length+1] = (uint8_t)sum;
    *written = length + 2;
    return true;
}
bool mems2j_frame_decode(const uint8_t* frame, size_t length,
    uint8_t* output, size_t capacity, size_t* written)
{
    size_t i, count;
    uint32_t sum = 0;
    if (written) *written = 0;
    if (!frame || !output || !written || length < 3)
        return false;
    count = frame[0];
    if (count < 1 || count > MEMS_CODEC_MAX_PAYLOAD ||
        length != count + 2 || capacity < count)
        return false;
    for (i = 0; i <= count; ++i)
        sum += frame[i];
    if ((uint8_t)sum != frame[count+1])
        return false;
    memmove(output, frame + 1, count);
    *written = count;
    return true;
}
bool mems2j_make_read_request(uint8_t id,
    uint8_t* output, size_t capacity, size_t* written)
{
    uint8_t bytes[2] = {0x21, id};
    return mems2j_frame_encode(bytes, 2, output, capacity, written);
}
bool mems2j_make_clear_fault_request(
    uint8_t* output, size_t capacity, size_t* written)
{
    uint8_t bytes[17] = {0x31, 0xCB};
    /* The 15 trailing zero bytes are confirmed by the archived 2J code. */
    return mems2j_frame_encode(bytes, sizeof(bytes), output, capacity, written);
}
bool mems2j_make_key_request(uint16_t key,
    uint8_t* output, size_t capacity, size_t* written)
{
    uint8_t bytes[4] = {0x27, 0x02, (uint8_t)(key >> 8), (uint8_t)key};
    return mems2j_frame_encode(bytes, sizeof(bytes), output, capacity, written);
}
uint16_t mems2j_seed_key(uint16_t seed)
{
    unsigned int loops = 1 + ((seed & 0x8000u) ? 8 : 0) +
        ((seed & 0x0080u) ? 4 : 0) + ((seed & 0x0010u) ? 2 : 0) +
        ((seed & 0x0001u) ? 1 : 0);
    uint16_t key = 0;
    while (loops-- > 0)
    {
        key = (uint16_t)(seed >> 1);
        if ((seed & 0x2000u) && (seed & 0x0008u))
            key = (uint16_t)(key & 0xFFFEu);
        else
            key = (uint16_t)(key | 0x0001u);
        if (!!(seed & 0x0200u) ^ !!(seed & 0x0100u) ^
            !!(seed & 0x0004u) ^ !!(seed & 0x0002u))
            key = (uint16_t)(key | 0x8000u);
        seed = key;
    }
    return key;
}
mems_codec_response mems2j_response_status(
    const uint8_t* p, size_t length,
    uint8_t requested, uint8_t positive, uint8_t id)
{
    return response_status(p, length, requested, positive, id);
}
static bool mems2j_decode_measurement_impl(uint8_t id, const uint8_t* p, size_t n,
    mems_codec_measurements* output)
{
    if (!p || !output || n < 2 || n>MEMS_CODEC_MAX_PAYLOAD || p[0] != 0x61 || p[1] != id)
        return false;
    memset(output, 0, sizeof(*output));
    output->id = id;
    switch (id)
    {
    case 0x00:
        /* Project the principal temperatures supported by the old ABI.
         * The extended decoder independently exposes acquired values. */
        return n>=4u &&
            add_metric(output,MEMS_FIELD_COOLANT_C,read_signed_be16(p+2)*0.1-273.2) &&
            (n<8u||add_metric(output,MEMS_FIELD_OIL_C,read_signed_be16(p+6)*0.1-273.2)) &&
            (n<12u||add_metric(output,MEMS_FIELD_INTAKE_C,read_signed_be16(p+10)*0.1-273.2)) &&
            (n<16u||add_metric(output,MEMS_FIELD_AMBIENT_C,read_signed_be16(p+14)*0.1-273.2)) &&
            (n<20u||add_metric(output,MEMS_FIELD_FUEL_TEMP_C,read_signed_be16(p+18)*0.1-273.2));
    case 0x06:
        return n>=4u &&
            add_metric(output,MEMS_FIELD_MAP_KPA,read_signed_be16(p+2)/100.0) &&
            (n<8u||add_metric(output,MEMS_FIELD_THROTTLE_DEG,read_signed_be16(p+6)/100.0)) &&
            (n<10u||add_metric(output,MEMS_FIELD_THROTTLE_MV,read_signed_be16(p+8))) &&
            (n<12u||add_metric(output,MEMS_FIELD_RPM,read_signed_be16(p+10))) &&
            (n<6u||add_metric(output,MEMS_FIELD_MAP_ACQUIRED_KPA,read_signed_be16(p+4)/100.0));
    case 0x01: case 0x02: case 0x03:
        if (n < 4) return false;
        return add_metric(output, id == 1 ? MEMS_FIELD_COOLANT_C :
            id == 2 ? MEMS_FIELD_OIL_C : MEMS_FIELD_INTAKE_C,
            ((double)read_signed_be16(p+2)-2732.0)/10.0);
    case 0x04:
        return n>=4u&&add_metric(output,MEMS_FIELD_AMBIENT_C,read_signed_be16(p+2)*0.1-273.2);
    case 0x05:
        return n>=4u&&add_metric(output,MEMS_FIELD_FUEL_RAW,read_be16(p+2))&&
            add_metric(output,MEMS_FIELD_FUEL_TEMP_C,read_signed_be16(p+2)*0.1-273.2);
    case 0x07:
        return n >= 4 && add_metric(output, MEMS_FIELD_MAP_KPA, read_signed_be16(p+2)/100.0);
    case 0x08:
        return n >= 4 && add_metric(output, MEMS_FIELD_THROTTLE_DEG, read_signed_be16(p+2)/100.0);
    case 0x09:
        return n >= 4 && add_metric(output, MEMS_FIELD_RPM, read_signed_be16(p+2));
    case 0x0A:
        return n >= 4 &&
            add_metric(output, MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT, read_signed_be16(p+2)/100.0) &&
            (n < 6 || add_metric(output, MEMS_FIELD_LAMBDA_RAW, read_be16(p+4))) &&
            (n < 8 || add_metric(output, MEMS_FIELD_LAMBDA_ACQUIRED_V,read_signed_be16(p+6)/1000.0)) &&
            (n < 10 || add_metric(output, MEMS_FIELD_LAMBDA_OTHER_CORRECTION_PERCENT,read_signed_be16(p+8)/100.0)) &&
            (n < 14 || add_metric(output, MEMS_FIELD_LAMBDA2_ACQUIRED_V,read_signed_be16(p+12)/1000.0)) &&
            (n < 16 || add_metric(output, MEMS_FIELD_RPM,read_signed_be16(p+14)));
    case 0x0B: {
        static const uint16_t raw_fields[]={MEMS_FIELD_COIL_1_RAW,MEMS_FIELD_COIL_2_RAW,MEMS_FIELD_COIL_3_RAW};
        static const uint16_t us_fields[]={MEMS_FIELD_COIL_1_US,MEMS_FIELD_COIL_2_US,MEMS_FIELD_COIL_3_US};
        const size_t coils=n==21u?3u:2u;
        if(n<4u)return false;
        for(size_t i=0;i<coils&&n>=4u+2u*i;++i)
            if(!add_metric(output,raw_fields[i],read_be16(p+2u+2u*i)))return false;
        for(size_t i=0;i<coils&&n>=4u+2u*i;++i){
            const int32_t raw=read_signed_be16(p+2u+2u*i);
            if(raw>=0&&!add_metric(output,us_fields[i],raw*2.0))return false;
        }
        return true;
    }
    case 0x0C:
        /* The first two data bytes are the firing interval. Calculated
         * duration slots start at payload offset 4 and occupy four bytes. */
        if(n<4u)return false;
        for(size_t i=0;i<(n==30u?6u:4u)&&n>=8u+4u*i;++i){
            static const uint16_t fields[]={MEMS_FIELD_INJECTOR_1_RAW,MEMS_FIELD_INJECTOR_2_RAW,
                MEMS_FIELD_INJECTOR_3_RAW,MEMS_FIELD_INJECTOR_4_RAW,MEMS_FIELD_INJECTOR_5_RAW,MEMS_FIELD_INJECTOR_6_RAW};
            if(!add_metric(output,fields[i],read_be32(p+4u+4u*i)))return false;
        }
        if(n!=30u&&!add_metric(output,MEMS_FIELD_INJECTION_INTERVAL_DEG,read_signed_be16(p+2)*0.1))return false;
        if(n==22u&&!add_metric(output,MEMS_FIELD_INJECTION_DEADTIME_MS,read_signed_be16(p+20)*0.001))return false;
        return true;
    case 0x0D:
        return n >= 3 && add_metric(output, MEMS_FIELD_SPEED_RAW, p[2]) &&
            add_metric(output,MEMS_FIELD_VEHICLE_SPEED_KMH,p[2]);
    case 0x0F:
        return n >= 3 &&
            add_metric(output, MEMS_FIELD_THROTTLE_CLOSED, (p[2]&1u) ? 0:1) &&
            add_metric(output, MEMS_FIELD_IGNITION_ON, (p[2]&2u) ? 1:0) &&
            add_metric(output, MEMS_FIELD_AC_REQUESTED, (p[2]&8u) ? 1:0);
    case 0x10:
        return n>=4u&&add_metric(output,MEMS_FIELD_BATTERY_V,read_signed_be16(p+2)/1000.0)&&
            (n<6u||add_metric(output,MEMS_FIELD_BATTERY_ACQUIRED_V,read_signed_be16(p+4)/1000.0));
    case 0x11:
        return n >= 3 &&
            add_metric(output, MEMS_FIELD_PRIMARY_SYNC, (p[2]&1u) ? 0:1) &&
            add_metric(output, MEMS_FIELD_SECONDARY_SYNC, (p[2]&2u) ? 0:1)&&
            add_metric(output,MEMS_FIELD_SYNC_LOSS_LOGGED,(p[2]&4u)?1:0)&&
            (n<5u||add_metric(output,MEMS_FIELD_CAM_POSITION,read_signed_be16(p+3)))&&
            (n<7u||add_metric(output,MEMS_FIELD_CRANK_POSITION_DEG,read_signed_be16(p+5)*10.0));
    case 0x12:
        return n >= 4 && add_metric(output, MEMS_FIELD_IDLE_STEPS, read_signed_be16(p+2)/2.0);
    case 0x13:
        return n >= 3 && add_metric(output, MEMS_FIELD_CLOSED_LOOP, (p[2]&1u) ? 1:0) &&
            add_metric(output,MEMS_FIELD_LAMBDA_FEEDBACK_BIT1,(p[2]&2u)?1:0);
    case 0x14:return n>=3u&&add_metric(output,MEMS_FIELD_ENGINE_STATUS_RAW,p[2]);
    case 0x15:
        /* Each high-byte request is independently present at n=3.
         * Do not fabricate the absent low byte or its request flags. */
        return n>=3u &&
            (n<4u||add_metric(output,MEMS_FIELD_OUTPUT_STATUS_RAW,read_be16(p+2))) &&
            add_metric(output,MEMS_FIELD_OUTPUT_REQUEST_VIS2,(p[2]&1u)?1:0) &&
            add_metric(output,MEMS_FIELD_OUTPUT_REQUEST_ENGINE_BAY_FAN,(p[2]&2u)?1:0) &&
            add_metric(output,MEMS_FIELD_OUTPUT_REQUEST_CRUISE_DISABLE,(p[2]&4u)?1:0);
    case 0x16:return n>=4u&&add_metric(output,MEMS_FIELD_PURGE_REQUESTED_PERCENT,read_signed_be16(p+2)/100.0);
    case 0x18:return n>=3u&&add_metric(output,MEMS_FIELD_DIAGNOSTIC_STATUS_RAW,p[2]);
    case 0x20:return n>=6u&&add_metric(output,MEMS_FIELD_FEATURES_RAW,read_be32(p+2));
    case 0x24:return n>=3u&&add_metric(output,MEMS_FIELD_SERVICE24_RAW,p[2]);
    case 0x35:
        return n>=4u&&add_metric(output,MEMS_FIELD_PURGE_DIAG_V,read_signed_be16(p+2)/1000.0)&&
            (n<6u||add_metric(output,MEMS_FIELD_VIS1_DIAG_V,read_signed_be16(p+4)/1000.0));
    case 0x21: {
        if(n<4)return false;
        const uint16_t raw=read_be16(p+2);
        const int32_t signed_value=raw>=0x8000u?(int32_t)raw-65536:(int32_t)raw;
        return add_metric(output,MEMS_FIELD_RPM_ERROR_SIGNED,signed_value);
    }
    case 0x25:
        return n >= 4 && add_metric(output, MEMS_FIELD_CAM_RAW, read_be16(p+2)) &&
            (n!=10u||(add_metric(output,MEMS_FIELD_VVC_REQUESTED_PERIOD_DEG,read_signed_be16(p+2)*0.1)&&
                add_metric(output,MEMS_FIELD_VVC_MEASURED_PERIOD_DEG,read_signed_be16(p+4)*0.1)&&
                add_metric(output,MEMS_FIELD_VVC_START_ANGLE_DEG,read_signed_be16(p+6)*0.1)&&
                add_metric(output,MEMS_FIELD_VVC_END_ANGLE_DEG,read_signed_be16(p+8)*0.1)));
    case 0x3A:
        return n>=4u&&add_metric(output,MEMS_FIELD_IGNITION_CORRECTION_DEG,read_signed_be16(p+2)/10.0)&&
            (n<6u||add_metric(output,MEMS_FIELD_IDLE_TARGET_CORRECTION_RPM,read_signed_be16(p+4)))&&
            (n<8u||add_metric(output,MEMS_FIELD_INJECTION_ADAPTATION_US,read_signed_be16(p+6)))&&
            (n!=10u||add_metric(output,MEMS_FIELD_INJECTION_ADAPTATION2_US,read_signed_be16(p+8)));
    /* Other IDs and fields not represented by this ABI remain available
     * via the full decoder and native raw reply. */
    default:
        return false;
    }
}
bool mems2j_decode_measurement(uint8_t id,const uint8_t* p,size_t n,mems_codec_measurements* output)
{
    mems_codec_measurements decoded;
    if(!output || !mems2j_decode_measurement_impl(id,p,n,&decoded))return false;
    *output=decoded;return true;
}
/* Current 2J application decoder, blob 124052842c830af6078e063bd1a6a2f2f66feff2.
 * This independent additive ABI preserves the historical field IDs and
 * structures. Every field has its own bounds and original wire value. */
static bool full_add(mems_2j_full_measurements* r,const char* key,const char* unit,
    unsigned off,unsigned width,unsigned mask,uint32_t raw,double value)
{
    if(r->count>=MEMS_2J_FULL_METRICS||strlen(key)>=sizeof(r->metrics[0].key)||
       strlen(unit)>=sizeof(r->metrics[0].unit))return false;
    mems_2j_full_metric* m=&r->metrics[r->count++];
    m->value=value;m->raw=raw;m->offset=(uint8_t)off;m->width=(uint8_t)width;m->mask=(uint8_t)mask;
    memcpy(m->key,key,strlen(key)+1u);memcpy(m->unit,unit,strlen(unit)+1u);
    return true;
}
static bool full_word(mems_2j_full_measurements* r,const uint8_t* p,size_t n,
    const char* key,unsigned off,double factor,double bias,const char* unit,bool sign)
{
    if(n<off+2u)return true;
    const uint16_t raw=read_be16(p+off);
    const int32_t v=sign&&raw>=0x8000u?(int32_t)raw-65536:(int32_t)raw;
    return full_add(r,key,unit,off,2,0,raw,v*factor+bias);
}
static bool full_byte(mems_2j_full_measurements* r,const uint8_t* p,size_t n,
    const char* key,unsigned off,unsigned mask,bool invert)
{
    if(n<=off)return true;
    const uint8_t raw=p[off];
    return full_add(r,key,mask?"bool":"raw",off,1,mask,raw,
        mask?(((raw&mask)!=0u)!=invert?1.0:0.0):raw);
}
 static bool mems2j_decode_measurement_full_impl(uint8_t id,const uint8_t* p,size_t n,
    uint32_t lambda_layout,uint32_t qualified_layout,mems_2j_full_measurements* out)
{
    mems_2j_full_measurements r={0};
    if(!p||!out||n<2u||n>MEMS_CODEC_MAX_PAYLOAD||p[0]!=0x61u||p[1]!=id)return false;
    r.length=(uint16_t)n;r.id=id;memcpy(r.raw,p,n);
#define WORD(key,off,factor,bias,unit) do{if(!full_word(&r,p,n,key,off,factor,bias,unit,true))return false;}while(0)
#define RAWWORD(key,off) do{if(!full_word(&r,p,n,key,off,1,0,"raw",false))return false;}while(0)
#define BYTE(key,off,mask,inv) do{if(!full_byte(&r,p,n,key,off,mask,inv))return false;}while(0)
    static const char* const temps[]={"coolant_c","coolant_acquired_c","oil_c","oil_acquired_c",
        "intake_c","intake_acquired_c","ambient_c","ambient_acquired_c","fuel_temp_c","fuel_acquired_c"};
    static const char* const coil_raw[]={"coil1_raw","coil2_raw","coil3_raw"};
    static const char* const coil_ms[]={"coil1_ms","coil2_ms","coil3_ms"};
    static const char* const angles[]={"ignition_calculated1_deg","ignition_calculated2_deg",
        "ignition_calculated3_deg","ignition_calculated4_deg","ignition_calculated5_deg","ignition_calculated6_deg"};
    static const char* const inj_raw[]={"injector1_raw","injector2_raw","injector3_raw",
        "injector4_raw","injector5_raw","injector6_raw"};
    static const char* const inj_ms[]={"injection_calculated1_ms","injection_calculated2_ms",
        "injection_calculated3_ms","injection_calculated4_ms","injection_calculated5_ms","injection_calculated6_ms"};
    switch(id){
    case 0x00:
        for(unsigned i=0;i<10u;++i){WORD(temps[i],2u+2u*i,0.1,-273.2,"C");}break;
    case 0x01:case 0x02:case 0x03:case 0x04:case 0x05:
        WORD(temps[(id-1u)*2u],2,0.1,-273.2,"C");break;
    case 0x06:
        WORD("map_kpa",2,0.01,0,"kPa");WORD("map_acquired_kpa",4,0.01,0,"kPa");
        WORD("throttle_deg",6,0.01,0,"deg");WORD("throttle_voltage_v",8,0.001,0,"V");
        WORD("rpm",10,1,0,"rpm");break;
    case 0x07:WORD("map_kpa",2,0.01,0,"kPa");break;
    case 0x08:WORD("throttle_deg",2,0.01,0,"deg");break;
    case 0x09:WORD("rpm",2,1,0,"rpm");break;
    case 0x0A:
        WORD("lambda_feedback_percent",2,0.01,0,"%");WORD("lambda_voltage_v",4,0.001,0,"V");
        RAWWORD("lambda_o2_raw",4);WORD("lambda_mv",4,1,0,"mV");
        WORD("lambda_acquired_v",6,0.001,0,"V");
        WORD("lambda_other_correction_percent",8,0.01,0,"%");
        WORD("lambda2_acquired_v",12,0.001,0,"V");WORD("rpm",14,1,0,"rpm");
        /* Supplement common evidence only when the descriptor meaning
         * has been independently established, not by firmware identity. */
        if(lambda_layout==MEMS_2J_LAMBDA_LAYOUT_TWO_BANK){
            WORD("lambda_bank2_feedback_percent",8,0.01,0,"%");
            WORD("lambda_bank2_voltage_v",10,0.001,0,"V");
        }else if(lambda_layout==MEMS_2J_LAMBDA_LAYOUT_BANK1_AVERAGE){
            WORD("lambda_bank1_average_percent",8,0.01,0,"%");
        }
        break;
    case 0x0B:{
        /* Qualified field offsets remain useful on shorter/longer replies. */
        const unsigned shape=(qualified_layout==15u||qualified_layout==21u)?
            (unsigned)qualified_layout:(n==15u||n==21u?(unsigned)n:0u);
        const unsigned coils=shape==21u?3u:2u;
        for(unsigned i=0;i<coils;++i){
            const unsigned pos=2u+2u*i;
            RAWWORD(coil_raw[i],pos);
            if(n>=pos+2u&&read_be16(p+pos)<0x8000u){WORD(coil_ms[i],pos,0.002,0,"ms");}
        }
        if(shape)
            for(unsigned i=0;i<coils*2u;++i){WORD(angles[i],2u+2u*coils+2u*i,0.1,0,"deg");}
        break;}
    case 0x0C:{
        const unsigned shape=(qualified_layout==22u||qualified_layout==30u)?
            (unsigned)qualified_layout:(n==22u||n==30u?(unsigned)n:0u);
        WORD("injection_interval_deg",2,0.1,0,"deg");
        for(unsigned i=0;i<(shape==30u?6u:4u);++i){
            const unsigned pos=4u+4u*i;
            if(n<pos+4u)continue;
            const uint32_t raw=read_be32(p+pos);
            const int64_t v=raw<UINT32_C(0x80000000)?(int64_t)raw:(int64_t)raw-INT64_C(4294967296);
            if(!full_add(&r,inj_ms[i],"ms",pos,4,0,raw,(double)v*0.001)||
               !full_add(&r,inj_raw[i],"raw",pos,4,0,raw,raw))return false;
        }
        if(shape){WORD("injection_deadtime_ms",shape-2u,0.001,0,"ms");}
        break;}
    case 0x0D:
        BYTE("speed_raw",2,0,false);
        /* Program lot 100: actual transmitted speed byte, not a reconstruction. */
        if(n>=3u&&!full_add(&r,"vehicle_speed_kmh","km/h",2,1,0,p[2],p[2]))return false;
        break;
    case 0x0F:
        BYTE("throttle_closed",2,1,true);BYTE("ignition_on",2,2,false);BYTE("ac_requested",2,8,false);
        /* Input/request states, not physical feedback or authorization. */
        BYTE("fan_request_input",2,0x04u,false);BYTE("drive_neutral_input",2,0x10u,false);
        BYTE("security_input_high",2,0x20u,false);BYTE("kick_down_request",2,0x40u,false);break;
    case 0x10:
        WORD("battery_v",2,0.001,0,"V");WORD("battery_acquired_v",4,0.001,0,"V");break;
    case 0x11:
        BYTE("primary_sync",2,1,true);BYTE("secondary_sync",2,2,true);BYTE("sync_loss_logged",2,4,false);
        WORD("cam_position",3,1,0,"raw");WORD("crank_position_deg",5,10,0,"deg");break;
    case 0x12:WORD("idle_steps",2,0.5,0,"steps");break;
    case 0x13:
        BYTE("closed_loop",2,1,false);
        /* Independent feedback bit, without asserting a second bank. */
        BYTE("lambda_feedback_bit1",2,2,false);
        if(lambda_layout==MEMS_2J_LAMBDA_LAYOUT_TWO_BANK){
            BYTE("lambda_bank2_closed_loop",2,2,false);
        }
        break;
    case 0x14:
        BYTE("engine_status_raw",2,0,false);
        BYTE("idle_control_closed_loop",2,0x01u,false);
        BYTE("engine_cranking",2,0x08u,false);BYTE("engine_started",2,0x10u,false);
        BYTE("engine_stopped",2,0x20u,false);BYTE("fuel_overrun_cutoff",2,0x40u,false);
        BYTE("fuel_high_speed_cutoff",2,0x80u,false);break;
    case 0x18:BYTE("diagnostic_status_raw",2,0,false);break;
    case 0x24:BYTE("service24_raw",2,0,false);break;
    case 0x15:{
        static const char* const keys[]={"output_request_extended_powerdown","output_request_fuel_pump",
            "output_request_mil","output_request_ac","output_request_radiator_fan","output_request_auxiliary_fan",
            "output_request_oxygen_heater1","output_request_vis1","output_request_vis2",
            "output_request_engine_bay_fan","output_request_cruise_disable"};
        RAWWORD("output_status_raw",2);
        for(unsigned bit=0;bit<11u;++bit){BYTE(keys[bit],bit<8u?3u:2u,1u<<(bit%8u),false);}
        break;}
    case 0x16:WORD("purge_requested_percent",2,0.01,0,"%");break;
    case 0x20:
        if(n>=6u){const uint32_t raw=read_be32(p+2);
            if(!full_add(&r,"features_raw","raw",2,4,0,raw,raw))return false;}
        break;
    case 0x21:WORD("rpm_error",2,1,0,"rpm");break;
    case 0x25:
        RAWWORD("cam_raw",2);
        /* Only the documented four-word VVC layout identifies angles.
         * All other lengths still retain their original bytes. */
        if(n==10u||qualified_layout==10u){
            WORD("vvc_requested_period_deg",2,0.1,0,"deg");
            WORD("vvc_measured_period_deg",4,0.1,0,"deg");
            WORD("vvc_start_angle_deg",6,0.1,0,"deg");
            WORD("vvc_end_angle_deg",8,0.1,0,"deg");
        }
        break;
    case 0x35:WORD("purge_diag_v",2,0.001,0,"V");WORD("vis1_diag_v",4,0.001,0,"V");break;
    case 0x3A:
        WORD("ignition_correction_deg",2,0.1,0,"deg");WORD("idle_target_correction_rpm",4,1,0,"rpm");
        WORD("injection_adaptation_us",6,1,0,"us");
        if(n==10u||qualified_layout==10u){WORD("injection_adaptation2_us",8,1,0,"us");}break;
    default:break;
    }
#undef BYTE
#undef RAWWORD
#undef WORD
    *out=r;return true;
}
bool mems2j_decode_measurement_full(uint8_t id,const uint8_t* p,size_t n,mems_2j_full_measurements* out)
{
    return mems2j_decode_measurement_full_impl(id,p,n,MEMS_2J_LAMBDA_LAYOUT_UNKNOWN,0u,out);
}
bool mems2j_decode_measurement_full_layout(uint8_t id,const uint8_t* p,size_t n,
    uint32_t lambda_layout,mems_2j_full_measurements* out)
{
    return mems2j_decode_measurement_full_impl(id,p,n,lambda_layout,0u,out);
}
bool mems2j_decode_measurement_full_context(uint8_t id,const uint8_t* p,size_t n,
    uint32_t lambda_layout,uint32_t qualified_layout,mems_2j_full_measurements* out)
{
    return mems2j_decode_measurement_full_impl(id,p,n,lambda_layout,qualified_layout,out);
}
bool mems2j_fault_bit(const uint8_t* payload,size_t length,
    size_t index,uint8_t mask,bool* active)
{
    if (!payload || !active || length < 2 || length>MEMS_CODEC_MAX_PAYLOAD ||
        payload[0] != 0x61 || payload[1] != 0x19 ||
        index < 2 || index >= length || mask == 0)
        return false;
    *active = (payload[index] & mask) != 0;
    return true;
}

/* Mirrors the active application's firmwareCandidates2J,
 * firmwareName2J and ramIdentity2J rules, without gating raw data. */
static bool normalize_identity8(const uint8_t* bytes,char name[9])
{
    unsigned first=0,last=8;
    for(unsigned i=0;i<8u;++i)
        if(bytes[i]<0x20u||bytes[i]>0x7Eu)return false;
    while(first<last&&bytes[first]==0x20u)++first;
    while(last>first&&bytes[last-1u]==0x20u)--last;
    if(first==last)return false;
    for(unsigned i=first;i<last;++i){
        const uint8_t c=bytes[i];
        name[i-first]=(char)(c>='a'&&c<='z'?c-'a'+'A':c);
    }
    name[last-first]=0;
    return true;
}
bool mems2j_decode_identity_evidence(
    const uint8_t* p0e,size_t n0e,const uint8_t* p32,size_t n32,
    const uint8_t* p33,size_t n33,mems_2j_identity_evidence* output)
{
    static const uint8_t ids[]={0x0Eu,0x32u,0x33u};
    const uint8_t* packets[]={p0e,p32,p33};
    const size_t lengths[]={n0e,n32,n33};
    mems_2j_identity_evidence r={0};
    if(!output)return false;
    for(unsigned i=0;i<3u;++i){
        const uint8_t* p=packets[i];
        const size_t n=lengths[i];
        if(!p||n<2u||n>MEMS_CODEC_MAX_PAYLOAD||p[0]!=0x61u||p[1]!=ids[i])continue;
        r.packet_mask|=(uint8_t)(1u<<i);
        r.length[i]=(uint8_t)n;
        memcpy(r.raw[i],p,n);
        bool named=false;
        if(i==0u&&n>=18u){
            uint8_t bytes[8];bool paired=true;
            for(unsigned j=0;j<8u;++j){
                bytes[j]=p[2u+2u*j];
                if(bytes[j]!=p[3u+2u*j])paired=false;
            }
            if(paired)named=normalize_identity8(bytes,r.candidates[i]);
        }else if(i==1u){
            if(n>=10u)named=normalize_identity8(p+2,r.candidates[i]);
            if(n>=18u)r.calibration_present=(uint8_t)normalize_identity8(p+10,r.calibration_name);
        }else if(i==2u&&n>=18u)named=normalize_identity8(p+10,r.candidates[i]);
        if(named){r.candidate_mask|=(uint8_t)(1u<<i);++r.candidate_count;}
    }
    if(!r.packet_mask)return false;
    for(unsigned i=0;i<3u;++i){
        if(!(r.candidate_mask&(1u<<i)))continue;
        unsigned matches=0;
        for(unsigned j=0;j<3u;++j)
            if((r.candidate_mask&(1u<<j))&&!strcmp(r.candidates[i],r.candidates[j]))++matches;
        if(matches!=r.candidate_count)r.conflict=1;
        if(matches==r.candidate_count)memcpy(r.consistent_name,r.candidates[i],9);
        if(matches>=2u||r.candidate_count==1u)memcpy(r.display_name,r.candidates[i],9);
    }
    *output=r;return true;
}

bool mems2j_decode_ram_fields(
    const uint8_t* payload,size_t length,bool attributed,uint32_t address,uint16_t requested_count,
    const mems_2j_ram_field* fields,size_t field_count,mems_2j_ram_value* values,size_t capacity,
    mems_2j_ram_evidence* evidence)
{
    if(!payload||!evidence||!length||length>MEMS_CODEC_MAX_PAYLOAD||payload[0]!=0x63u)return false;
    mems_2j_ram_evidence r={0};
    r.address=address;r.requested_count=requested_count;r.length=(uint16_t)length;
    memcpy(r.raw,payload,length);
    r.length_matches=(uint8_t)(attributed&&requested_count>=1u&&requested_count<=MEMS_CODEC_MAX_PAYLOAD-1u&&
        address<UINT32_C(0x1000000)&&requested_count<=UINT32_C(0x1000000)-address&&
        length==(size_t)requested_count+1u);
    const size_t count=fields&&values?(field_count<capacity?field_count:capacity):0u;
    for(size_t i=0;i<count;++i){
        mems_2j_ram_value v={0};
        const mems_2j_ram_field* f=&fields[i];
        if(f->width!=1u&&f->width!=2u&&f->width!=4u)v.flags=MEMS_2J_RAM_INVALID;
        else if(r.length_matches&&f->address>=address){
            const uint32_t off=f->address-address;
            if(off<requested_count&&f->width<=requested_count-off){
                for(unsigned j=0;j<f->width;++j)v.raw=(v.raw<<8)|r.raw[1u+off+j];
                v.flags=MEMS_2J_RAM_RAW;
                if((f->mask&&f->width!=1u)||f->unsigned_value>1u||
                   (!f->mask&&!isfinite(f->factor)))v.flags|=MEMS_2J_RAM_INVALID;
                else{
                    const uint64_t modulus=UINT64_C(1)<<(8u*f->width);
                    const int64_t signed_value=(uint64_t)v.raw>=modulus/2u?
                        (int64_t)v.raw-(int64_t)modulus:(int64_t)v.raw;
                    const double number=f->mask?(double)((v.raw&f->mask)!=0u):
                        (f->unsigned_value?(double)v.raw:(double)signed_value)*f->factor;
                    if(isfinite(number)){v.value=number;v.flags|=MEMS_2J_RAM_VALUE;}
                    else v.flags|=MEMS_2J_RAM_INVALID;
                }
            }
        }
        values[i]=v;
    }
    *evidence=r;return true;
}

/* Source: program documentedRam2JReads, Session 352 (786cb78f).
 * Diagnostic bits and independent strategy/actuator observations only;
 * these are not all DTCs or measured electrical/mechanical feedback.
 * No automatic selection or active read. */
typedef struct ram_diagnostic_bit {const char* key;uint16_t address;uint8_t mask;} ram_diagnostic_bit;
static const ram_diagnostic_bit ram_diag_0[]={
    {"lambda_fault1_present",0x4E4u,0x1u},
    {"lambda_fault1_logged",0x4E7u,0x1u},
    {"lambda_fitted1",0x4E6u,0x1u},
    {"intake_air_backup_active",0x56Cu,0x2u},
    {"ambient_air_failure_flag",0x56Cu,0x8u},
    {"map_range_backup_logged",0x56Eu,0x1u},
    {"map_variation_backup_logged",0x571u,0x1u},
    {"map_backup_active",0x575u,0x2u},
    {"engine_failed_start",0x576u,0x4u},
    {"crank_missing_tooth_validation_failed",0x21Eu,0x1u},
    {"crank_missing_tooth_interval_invalid",0x226u,0x10u},
    {"cam_signal_ok",0x221u,0x1u},
    {"ecu_serial_noise_flag",0x573u,0x20u},
    {"ecu_serial_data_loss_flag",0x574u,0x20u},
    {"ecu_serial_frame_error_flag",0x577u,0x1u},
    {"ecu_serial_unexpected_interrupt_flag",0x224u,0x1u},
    {"idle_control_abort_flag",0x57Eu,0x20u},
    {"adaptation_disabled_fault_flag",0x57Eu,0x8u},
    {"ecu_tx_buffer_loss_flag",0x5B4u,0x4u},
    {"ecu_saved_data_defaults_warning",0x221u,0x2u},
    {"ecu_saved_data_not_latest_warning",0x222u,0x2u},
    {"ecu_message_contents_error_flag",0x57Cu,0x8u},
    {"fuel_cranking_inhibited",0x579u,0x1u},
    {"ignition_coil_stop_request",0x576u,0x20u},
    {"idle_test_conditions_met",0x570u,0x1u},
    {"idle_test_pass_signal",0x57Bu,0x80u},
    {"idle_test_speed_difference_in_range",0x57Fu,0x80u},
    {"diagnostic_fuel_disable",0x570u,0x20u},
    {"diagnostic_ignition_disable",0x572u,0x1u},
    {"ecu_immobilised",0x571u,0x80u},
    {"iac_moving",0x21Eu,0x8u},
    {"iac_force_requested",0x222u,0x4u},
    {"iac_lock_requested",0x226u,0x4u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const ram_diagnostic_bit ram_diag_1[]={
    {"lambda_fault1_present",0x4EEu,0x1u},
    {"lambda_fault1_logged",0x4F1u,0x1u},
    {"lambda_fitted1",0x4F0u,0x1u},
    {"intake_air_backup_active",0x576u,0x2u},
    {"ambient_air_failure_flag",0x576u,0x8u},
    {"map_range_backup_logged",0x578u,0x1u},
    {"map_variation_backup_logged",0x57Bu,0x1u},
    {"map_backup_active",0x57Fu,0x2u},
    {"engine_failed_start",0x580u,0x4u},
    {"crank_missing_tooth_validation_failed",0x21Eu,0x1u},
    {"crank_missing_tooth_interval_invalid",0x226u,0x10u},
    {"cam_signal_ok",0x221u,0x1u},
    {"ecu_serial_noise_flag",0x57Du,0x20u},
    {"ecu_serial_data_loss_flag",0x57Eu,0x20u},
    {"ecu_serial_frame_error_flag",0x581u,0x1u},
    {"ecu_serial_unexpected_interrupt_flag",0x224u,0x1u},
    {"idle_control_abort_flag",0x588u,0x20u},
    {"adaptation_disabled_fault_flag",0x588u,0x8u},
    {"ecu_tx_buffer_loss_flag",0x5BCu,0x4u},
    {"ecu_saved_data_defaults_warning",0x221u,0x2u},
    {"ecu_saved_data_not_latest_warning",0x222u,0x2u},
    {"ecu_message_contents_error_flag",0x586u,0x8u},
    {"fuel_cranking_inhibited",0x583u,0x1u},
    {"ignition_coil_stop_request",0x580u,0x20u},
    {"idle_test_conditions_met",0x57Au,0x1u},
    {"idle_test_pass_signal",0x585u,0x80u},
    {"idle_test_speed_difference_in_range",0x589u,0x80u},
    {"diagnostic_fuel_disable",0x57Au,0x20u},
    {"diagnostic_ignition_disable",0x57Cu,0x1u},
    {"ecu_immobilised",0x57Bu,0x80u},
    {"iac_moving",0x21Eu,0x8u},
    {"iac_force_requested",0x222u,0x4u},
    {"iac_lock_requested",0x226u,0x4u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const ram_diagnostic_bit ram_diag_2[]={
    {"lambda_fault1_present",0x5ADu,0x1u},
    {"lambda_fault1_logged",0x5B0u,0x1u},
    {"lambda_fitted1",0x5AFu,0x1u},
    {"lambda_fault2_present",0x5ADu,0x2u},
    {"lambda_fault2_logged",0x5B0u,0x2u},
    {"lambda_fitted2",0x5AFu,0x2u},
    {"intake_air_backup_active",0x641u,0x2u},
    {"ambient_air_failure_flag",0x641u,0x8u},
    {"map_range_backup_logged",0x642u,0x80u},
    {"map_variation_backup_logged",0x645u,0x80u},
    {"map_backup_active",0x64Au,0x2u},
    {"engine_failed_start",0x64Bu,0x4u},
    {"crank_missing_tooth_validation_failed",0x29Bu,0x2u},
    {"crank_missing_tooth_interval_invalid",0x2A5u,0x20u},
    {"cam_signal_ok",0x29Eu,0x80u},
    {"cam_sync_loss_detected",0x2A4u,0x4u},
    {"ecu_serial_noise_flag",0x648u,0x20u},
    {"ecu_serial_data_loss_flag",0x649u,0x20u},
    {"ecu_serial_frame_error_flag",0x64Cu,0x1u},
    {"ecu_serial_unexpected_interrupt_flag",0x2A2u,0x20u},
    {"idle_control_abort_flag",0x653u,0x20u},
    {"adaptation_disabled_fault_flag",0x653u,0x8u},
    {"ecu_tx_buffer_loss_flag",0x68Au,0x4u},
    {"ecu_saved_data_defaults_warning",0x29Fu,0x1u},
    {"ecu_saved_data_not_latest_warning",0x2A0u,0x4u},
    {"ecu_message_contents_error_flag",0x651u,0x8u},
    {"fuel_cranking_inhibited",0x64Eu,0x1u},
    {"ignition_coil_stop_request",0x64Bu,0x20u},
    {"idle_test_conditions_met",0x644u,0x80u},
    {"idle_test_pass_signal",0x650u,0x80u},
    {"idle_test_speed_difference_in_range",0x654u,0x80u},
    {"diagnostic_fuel_disable",0x645u,0x10u},
    {"diagnostic_ignition_disable",0x647u,0x1u},
    {"ecu_immobilised",0x646u,0x40u},
    {"iac_moving",0x29Bu,0x20u},
    {"iac_force_requested",0x2A0u,0x8u},
    {"iac_lock_requested",0x2A5u,0x4u},
    {"purge_output_requested",0xDCu,0x2u},
};
static const ram_diagnostic_bit ram_diag_3[]={
    {"lambda_fault1_present",0x5B3u,0x1u},
    {"lambda_fault1_logged",0x5B6u,0x1u},
    {"lambda_fitted1",0x5B5u,0x1u},
    {"lambda_fault2_present",0x5B3u,0x2u},
    {"lambda_fault2_logged",0x5B6u,0x2u},
    {"lambda_fitted2",0x5B5u,0x2u},
    {"intake_air_backup_active",0x649u,0x2u},
    {"ambient_air_failure_flag",0x649u,0x8u},
    {"map_range_backup_logged",0x64Au,0x80u},
    {"map_variation_backup_logged",0x64Du,0x80u},
    {"map_backup_active",0x652u,0x2u},
    {"engine_failed_start",0x653u,0x4u},
    {"crank_missing_tooth_validation_failed",0x29Eu,0x2u},
    {"crank_missing_tooth_interval_invalid",0x2A8u,0x20u},
    {"cam_signal_ok",0x2A1u,0x80u},
    {"cam_sync_loss_detected",0x2A7u,0x4u},
    {"ecu_serial_noise_flag",0x650u,0x20u},
    {"ecu_serial_data_loss_flag",0x651u,0x20u},
    {"ecu_serial_frame_error_flag",0x654u,0x1u},
    {"ecu_serial_unexpected_interrupt_flag",0x2A5u,0x20u},
    {"idle_control_abort_flag",0x65Bu,0x40u},
    {"adaptation_disabled_fault_flag",0x65Bu,0x10u},
    {"ecu_tx_buffer_loss_flag",0x692u,0x4u},
    {"ecu_saved_data_defaults_warning",0x2A2u,0x1u},
    {"ecu_saved_data_not_latest_warning",0x2A3u,0x4u},
    {"ecu_message_contents_error_flag",0x659u,0x10u},
    {"fuel_cranking_inhibited",0x656u,0x2u},
    {"ignition_coil_stop_request",0x653u,0x20u},
    {"idle_test_conditions_met",0x64Cu,0x80u},
    {"idle_test_pass_signal",0x659u,0x1u},
    {"idle_test_speed_difference_in_range",0x65Du,0x1u},
    {"diagnostic_fuel_disable",0x64Du,0x10u},
    {"diagnostic_ignition_disable",0x64Fu,0x1u},
    {"ecu_immobilised",0x64Eu,0x40u},
    {"iac_moving",0x29Eu,0x20u},
    {"iac_force_requested",0x2A3u,0x8u},
    {"iac_lock_requested",0x2A8u,0x4u},
    {"purge_output_requested",0xDCu,0x2u},
};
static const ram_diagnostic_bit ram_diag_4[]={
    {"lambda_fault1_present",0x548u,0x1u},
    {"lambda_fault1_logged",0x54Bu,0x1u},
    {"lambda_fitted1",0x54Au,0x1u},
    {"intake_air_backup_active",0x5D0u,0x4u},
    {"ambient_air_failure_flag",0x5D0u,0x10u},
    {"map_range_backup_logged",0x5D2u,0x1u},
    {"map_variation_backup_logged",0x5D5u,0x2u},
    {"map_backup_active",0x5D9u,0x4u},
    {"crank_missing_tooth_validation_failed",0x27Bu,0x1u},
    {"crank_missing_tooth_interval_invalid",0x284u,0x1u},
    {"cam_signal_ok",0x27Eu,0x8u},
    {"ecu_serial_noise_flag",0x5D7u,0x40u},
    {"ecu_serial_data_loss_flag",0x5D8u,0x40u},
    {"ecu_serial_frame_error_flag",0x5DBu,0x4u},
    {"ecu_serial_unexpected_interrupt_flag",0x281u,0x10u},
    {"idle_control_abort_flag",0x5E2u,0x80u},
    {"adaptation_disabled_fault_flag",0x5E2u,0x20u},
    {"ecu_tx_buffer_loss_flag",0x618u,0x4u},
    {"ecu_saved_data_defaults_warning",0x27Eu,0x10u},
    {"ecu_saved_data_not_latest_warning",0x27Fu,0x10u},
    {"ecu_message_contents_error_flag",0x5E0u,0x20u},
    {"fuel_cranking_inhibited",0x5DDu,0x4u},
    {"ignition_coil_stop_request",0x5DAu,0x80u},
    {"idle_test_conditions_met",0x5D4u,0x2u},
    {"idle_test_pass_signal",0x5E0u,0x2u},
    {"idle_test_speed_difference_in_range",0x5E4u,0x2u},
    {"diagnostic_fuel_disable",0x5D4u,0x40u},
    {"diagnostic_ignition_disable",0x5D6u,0x2u},
    {"ecu_immobilised",0x5D6u,0x1u},
    {"iac_moving",0x27Bu,0x8u},
    {"iac_force_requested",0x27Fu,0x20u},
    {"iac_lock_requested",0x283u,0x40u},
    {"purge_output_requested",0x112u,0x2u},
};
static const ram_diagnostic_bit ram_diag_5[]={
    {"lambda_fault1_present",0x4F4u,0x1u},
    {"lambda_fault1_logged",0x4F7u,0x1u},
    {"lambda_fitted1",0x4F6u,0x1u},
    {"intake_air_backup_active",0x57Cu,0x4u},
    {"ambient_air_failure_flag",0x57Cu,0x10u},
    {"map_range_backup_logged",0x57Eu,0x1u},
    {"map_variation_backup_logged",0x581u,0x2u},
    {"map_backup_active",0x585u,0x4u},
    {"crank_missing_tooth_validation_failed",0x229u,0x1u},
    {"crank_missing_tooth_interval_invalid",0x232u,0x1u},
    {"cam_signal_ok",0x22Cu,0x8u},
    {"ecu_serial_noise_flag",0x583u,0x40u},
    {"ecu_serial_data_loss_flag",0x584u,0x40u},
    {"ecu_serial_frame_error_flag",0x587u,0x4u},
    {"ecu_serial_unexpected_interrupt_flag",0x22Fu,0x10u},
    {"idle_control_abort_flag",0x58Eu,0x80u},
    {"adaptation_disabled_fault_flag",0x58Eu,0x20u},
    {"ecu_tx_buffer_loss_flag",0x5C4u,0x4u},
    {"ecu_saved_data_defaults_warning",0x22Cu,0x10u},
    {"ecu_saved_data_not_latest_warning",0x22Du,0x10u},
    {"ecu_message_contents_error_flag",0x58Cu,0x20u},
    {"fuel_cranking_inhibited",0x589u,0x4u},
    {"ignition_coil_stop_request",0x586u,0x80u},
    {"idle_test_conditions_met",0x580u,0x2u},
    {"idle_test_pass_signal",0x58Cu,0x2u},
    {"idle_test_speed_difference_in_range",0x590u,0x2u},
    {"diagnostic_fuel_disable",0x580u,0x40u},
    {"diagnostic_ignition_disable",0x582u,0x2u},
    {"ecu_immobilised",0x582u,0x1u},
    {"iac_moving",0x229u,0x8u},
    {"iac_force_requested",0x22Du,0x20u},
    {"iac_lock_requested",0x231u,0x40u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const ram_diagnostic_bit ram_diag_6[]={
    {"lambda_fault1_present",0x4F4u,0x1u},
    {"lambda_fault1_logged",0x4F7u,0x1u},
    {"lambda_fitted1",0x4F6u,0x1u},
    {"intake_air_backup_active",0x57Cu,0x4u},
    {"ambient_air_failure_flag",0x57Cu,0x10u},
    {"map_range_backup_logged",0x57Eu,0x1u},
    {"map_variation_backup_logged",0x581u,0x2u},
    {"map_backup_active",0x585u,0x4u},
    {"crank_missing_tooth_validation_failed",0x229u,0x1u},
    {"crank_missing_tooth_interval_invalid",0x232u,0x1u},
    {"cam_signal_ok",0x22Cu,0x8u},
    {"ecu_serial_noise_flag",0x583u,0x40u},
    {"ecu_serial_data_loss_flag",0x584u,0x40u},
    {"ecu_serial_frame_error_flag",0x587u,0x4u},
    {"ecu_serial_unexpected_interrupt_flag",0x22Fu,0x10u},
    {"idle_control_abort_flag",0x58Eu,0x80u},
    {"adaptation_disabled_fault_flag",0x58Eu,0x20u},
    {"ecu_tx_buffer_loss_flag",0x5C4u,0x4u},
    {"ecu_saved_data_defaults_warning",0x22Cu,0x10u},
    {"ecu_saved_data_not_latest_warning",0x22Du,0x10u},
    {"ecu_message_contents_error_flag",0x58Cu,0x20u},
    {"fuel_cranking_inhibited",0x589u,0x4u},
    {"ignition_coil_stop_request",0x586u,0x80u},
    {"idle_test_conditions_met",0x580u,0x2u},
    {"idle_test_pass_signal",0x58Cu,0x2u},
    {"idle_test_speed_difference_in_range",0x590u,0x2u},
    {"diagnostic_fuel_disable",0x580u,0x40u},
    {"diagnostic_ignition_disable",0x582u,0x2u},
    {"ecu_immobilised",0x582u,0x1u},
    {"iac_moving",0x229u,0x8u},
    {"iac_force_requested",0x22Du,0x20u},
    {"iac_lock_requested",0x231u,0x40u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const ram_diagnostic_bit ram_diag_7[]={
    {"lambda_fault1_present",0x507u,0x1u},
    {"lambda_fault1_logged",0x50Au,0x1u},
    {"intake_air_backup_active",0x590u,0x4u},
    {"ambient_air_failure_flag",0x590u,0x10u},
    {"map_range_backup_logged",0x592u,0x1u},
    {"map_variation_backup_logged",0x595u,0x2u},
    {"map_backup_active",0x599u,0x4u},
    {"crank_missing_tooth_validation_failed",0x232u,0x1u},
    {"crank_missing_tooth_interval_invalid",0x23Bu,0x1u},
    {"cam_signal_ok",0x235u,0x8u},
    {"ecu_serial_noise_flag",0x597u,0x40u},
    {"ecu_serial_data_loss_flag",0x598u,0x40u},
    {"ecu_serial_frame_error_flag",0x59Bu,0x4u},
    {"ecu_serial_unexpected_interrupt_flag",0x238u,0x10u},
    {"idle_control_abort_flag",0x5A2u,0x80u},
    {"adaptation_disabled_fault_flag",0x5A2u,0x20u},
    {"ecu_tx_buffer_loss_flag",0x5D8u,0x4u},
    {"ecu_saved_data_defaults_warning",0x235u,0x10u},
    {"ecu_saved_data_not_latest_warning",0x236u,0x10u},
    {"ecu_message_contents_error_flag",0x5A0u,0x20u},
    {"fuel_cranking_inhibited",0x59Du,0x4u},
    {"ignition_coil_stop_request",0x59Au,0x80u},
    {"idle_test_conditions_met",0x594u,0x2u},
    {"idle_test_pass_signal",0x5A0u,0x2u},
    {"idle_test_speed_difference_in_range",0x5A4u,0x2u},
    {"diagnostic_fuel_disable",0x594u,0x40u},
    {"diagnostic_ignition_disable",0x596u,0x2u},
    {"ecu_immobilised",0x596u,0x1u},
    {"iac_moving",0x232u,0x8u},
    {"iac_force_requested",0x236u,0x20u},
    {"iac_lock_requested",0x23Au,0x40u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const ram_diagnostic_bit ram_diag_8[]={
    {"lambda_fault1_present",0x505u,0x1u},
    {"lambda_fault1_logged",0x508u,0x1u},
    {"intake_air_backup_active",0x58Eu,0x4u},
    {"ambient_air_failure_flag",0x58Eu,0x10u},
    {"map_range_backup_logged",0x590u,0x1u},
    {"map_variation_backup_logged",0x593u,0x2u},
    {"map_backup_active",0x597u,0x4u},
    {"crank_missing_tooth_validation_failed",0x232u,0x1u},
    {"crank_missing_tooth_interval_invalid",0x23Bu,0x1u},
    {"cam_signal_ok",0x235u,0x8u},
    {"ecu_serial_noise_flag",0x595u,0x40u},
    {"ecu_serial_data_loss_flag",0x596u,0x40u},
    {"ecu_serial_frame_error_flag",0x599u,0x4u},
    {"ecu_serial_unexpected_interrupt_flag",0x238u,0x10u},
    {"idle_control_abort_flag",0x5A0u,0x80u},
    {"adaptation_disabled_fault_flag",0x5A0u,0x20u},
    {"ecu_tx_buffer_loss_flag",0x5D4u,0x4u},
    {"ecu_saved_data_defaults_warning",0x235u,0x10u},
    {"ecu_saved_data_not_latest_warning",0x236u,0x10u},
    {"ecu_message_contents_error_flag",0x59Eu,0x20u},
    {"fuel_cranking_inhibited",0x59Bu,0x4u},
    {"ignition_coil_stop_request",0x598u,0x80u},
    {"idle_test_conditions_met",0x592u,0x2u},
    {"idle_test_pass_signal",0x59Eu,0x2u},
    {"idle_test_speed_difference_in_range",0x5A2u,0x2u},
    {"diagnostic_fuel_disable",0x592u,0x40u},
    {"diagnostic_ignition_disable",0x594u,0x2u},
    {"ecu_immobilised",0x594u,0x1u},
    {"iac_moving",0x232u,0x8u},
    {"iac_force_requested",0x236u,0x20u},
    {"iac_lock_requested",0x23Au,0x40u},
    {"purge_output_requested",0xC0u,0x2u},
};
static const struct ram_diagnostic_map {
    char reference[9];const ram_diagnostic_bit* bits;size_t count;
} ram_diagnostic_maps[]={
    {"ADJMP002",ram_diag_0,sizeof(ram_diag_0)/sizeof(ram_diag_0[0])},
    {"ADJMP003",ram_diag_1,sizeof(ram_diag_1)/sizeof(ram_diag_1[0])},
    {"KMJ7P003",ram_diag_2,sizeof(ram_diag_2)/sizeof(ram_diag_2[0])},
    {"KMJ7V001",ram_diag_3,sizeof(ram_diag_3)/sizeof(ram_diag_3[0])},
    {"KSJBI009",ram_diag_4,sizeof(ram_diag_4)/sizeof(ram_diag_4[0])},
    {"KSJBP005",ram_diag_5,sizeof(ram_diag_5)/sizeof(ram_diag_5[0])},
    {"KSJBP007",ram_diag_6,sizeof(ram_diag_6)/sizeof(ram_diag_6[0])},
    {"KSJ3P008",ram_diag_7,sizeof(ram_diag_7)/sizeof(ram_diag_7[0])},
    {"KSJ3P010",ram_diag_8,sizeof(ram_diag_8)/sizeof(ram_diag_8[0])},
};
size_t mems2j_documented_ram_diagnostics(const char* reference,size_t length,
    mems_2j_ram_field* fields,size_t capacity)
{
    char normalized[9]={0};
    if(!reference||length!=8u||!normalize_identity8((const uint8_t*)reference,normalized))return 0;
    for(size_t i=0;i<sizeof(ram_diagnostic_maps)/sizeof(ram_diagnostic_maps[0]);++i){
        const struct ram_diagnostic_map* m=&ram_diagnostic_maps[i];
        if(strcmp(m->reference,normalized))continue;
        if(fields){
            const size_t n=m->count<capacity?m->count:capacity;
            for(size_t j=0;j<n;++j){
                mems_2j_ram_field f={0};
                f.address=m->bits[j].address;f.width=1;f.mask=m->bits[j].mask;
                f.factor=1.0;memcpy(f.key,m->bits[j].key,strlen(m->bits[j].key)+1u);
                fields[j]=f;
            }
        }
        return m->count;
    }
    return 0;
}


/* Passive scalar catalogue, matching documentedRam2JReads in the pinned
 * program. Separate from the bit catalogue to preserve its exact contract.
 * These are stored ECU values, not proof of actual output or a DTC.
 * C1 stored result: lot 135, nine independently identified RAM words;
 * six XF3s establish signed microseconds, three are raw words only.
 * A passive read cannot establish freshness or completion of C1. */
static const mems_2j_ram_field ram_scalar_0[]={
    {0.001,0x280u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x28Cu,4,0,0,0,"injection_base1_ms"},
    {0.001,0x284u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x244u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x248u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x24Cu,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x250u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x254u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x258u,4,0,0,0,"injection_async_ms"},
    {0.01,0x25Cu,4,0,0,0,"injection_transient_percent"},
    {0.1,0x342u,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x346u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x34Au,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x535u,1,0,0,0,"injection_async_state"},
    {1,0x536u,1,0,0,0,"injection_transient_state"},
    {0.01,0x414u,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x416u,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x418u,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x41Au,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x41Cu,2,0,0,0,"injection_async_filter_deg"},
    {1,0x41Eu,2,0,0,0,"injection_async_count"},
    {0.01,0x42Au,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x42Cu,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x42Eu,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x430u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x4EDu,1,0,1,0,"idle_test_phase"},
    {1,0x51Cu,1,0,1,0,"throttle_strategy_state"},
    {1,0x523u,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2C0u,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2C2u,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2C4u,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3C6u,2,0,0,0,"purge_on_time_ms"},
    {1,0x3C8u,2,0,0,0,"purge_off_time_ms"},
    {1,0x37Cu,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x148u,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1F0u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x50Cu,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x230u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x234u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_1[]={
    {0.001,0x280u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x28Cu,4,0,0,0,"injection_base1_ms"},
    {0.001,0x284u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x244u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x248u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x24Cu,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x250u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x254u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x258u,4,0,0,0,"injection_async_ms"},
    {0.01,0x25Cu,4,0,0,0,"injection_transient_percent"},
    {0.1,0x342u,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x346u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x34Au,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x53Fu,1,0,0,0,"injection_async_state"},
    {1,0x540u,1,0,0,0,"injection_transient_state"},
    {0.01,0x41Eu,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x420u,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x422u,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x424u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x426u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x428u,2,0,0,0,"injection_async_count"},
    {0.01,0x434u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x436u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x438u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x43Au,2,0,0,0,"injection_async_fine_gain"},
    {1,0x4F7u,1,0,1,0,"idle_test_phase"},
    {1,0x526u,1,0,1,0,"throttle_strategy_state"},
    {1,0x52Du,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2C0u,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2C2u,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2C4u,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3D0u,2,0,0,0,"purge_on_time_ms"},
    {1,0x3D2u,2,0,0,0,"purge_off_time_ms"},
    {1,0x386u,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x148u,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1F0u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x516u,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x230u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x234u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_2[]={
    {0.001,0x310u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x328u,4,0,0,0,"injection_base1_ms"},
    {0.001,0x318u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x314u,4,0,0,0,"injection_corrected2_ms"},
    {0.001,0x32Cu,4,0,0,0,"injection_base2_ms"},
    {0.001,0x31Cu,4,0,0,0,"injection_minimum2_ms"},
    {0.001,0x2C4u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x2C8u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x2CCu,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x2D0u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x2D4u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x2D8u,4,0,0,0,"injection_async_ms"},
    {0.01,0x2DCu,4,0,0,0,"injection_transient_percent"},
    {0.1,0x3EAu,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x3EEu,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x3F2u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x5FEu,1,0,0,0,"injection_async_state"},
    {1,0x5FFu,1,0,0,0,"injection_transient_state"},
    {0.01,0x4BCu,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x4BEu,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x4C0u,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x4C2u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x4C4u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x4C6u,2,0,0,0,"injection_async_count"},
    {0.01,0x4D2u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x4D4u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x4D6u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x4D8u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x5B6u,1,0,1,0,"idle_test_phase"},
    {1,0x5E6u,1,0,1,0,"throttle_strategy_state"},
    {1,0x5EFu,1,0,1,0,"map_strategy_state"},
    {1,0x48u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x4Cu,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x368u,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x36Au,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x36Cu,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xE2u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xE8u,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xECu,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xDAu,2,0,0,0,"purge_applied_percent"},
    {1,0x46Eu,2,0,0,0,"purge_on_time_ms"},
    {1,0x470u,2,0,0,0,"purge_off_time_ms"},
    {1,0x424u,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x17Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x267u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x5D6u,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x2B0u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x2B4u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_3[]={
    {0.001,0x314u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x32Cu,4,0,0,0,"injection_base1_ms"},
    {0.001,0x31Cu,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x318u,4,0,0,0,"injection_corrected2_ms"},
    {0.001,0x330u,4,0,0,0,"injection_base2_ms"},
    {0.001,0x320u,4,0,0,0,"injection_minimum2_ms"},
    {0.001,0x2C8u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x2CCu,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x2D0u,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x2D4u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x2D8u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x2DCu,4,0,0,0,"injection_async_ms"},
    {0.01,0x2E0u,4,0,0,0,"injection_transient_percent"},
    {0.1,0x3EEu,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x3F2u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x3F6u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x606u,1,0,0,0,"injection_async_state"},
    {1,0x607u,1,0,0,0,"injection_transient_state"},
    {0.01,0x4C2u,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x4C4u,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x4C6u,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x4C8u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x4CAu,2,0,0,0,"injection_async_filter_deg"},
    {1,0x4CCu,2,0,0,0,"injection_async_count"},
    {0.01,0x4D8u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x4DAu,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x4DCu,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x4DEu,2,0,0,0,"injection_async_fine_gain"},
    {1,0x5BCu,1,0,1,0,"idle_test_phase"},
    {1,0x5EEu,1,0,1,0,"throttle_strategy_state"},
    {1,0x5F7u,1,0,1,0,"map_strategy_state"},
    {1,0x48u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x4Cu,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x36Cu,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x36Eu,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x370u,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xE2u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xE8u,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xECu,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xDAu,2,0,0,0,"purge_applied_percent"},
    {1,0x476u,2,0,0,0,"purge_on_time_ms"},
    {1,0x478u,2,0,0,0,"purge_off_time_ms"},
    {1,0x41Cu,2,0,1,0,"coil_charge_test_stored_raw"},
    {1,0x17Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x269u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x5E2u,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x2ACu,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x2B0u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_4[]={
    {0.001,0x2E0u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x2ECu,4,0,0,0,"injection_base1_ms"},
    {0.001,0x2E4u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x2A4u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x2A8u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x2ACu,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x2B0u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x2B4u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x2B8u,4,0,0,0,"injection_async_ms"},
    {0.01,0x2BCu,4,0,0,0,"injection_transient_percent"},
    {0.1,0x3A0u,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x3A4u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x3A8u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x596u,1,0,0,0,"injection_async_state"},
    {1,0x597u,1,0,0,0,"injection_transient_state"},
    {0.01,0x46Eu,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x470u,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x472u,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x474u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x476u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x478u,2,0,0,0,"injection_async_count"},
    {0.01,0x484u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x486u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x488u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x48Au,2,0,0,0,"injection_async_fine_gain"},
    {1,0x551u,1,0,1,0,"idle_test_phase"},
    {1,0x580u,1,0,1,0,"throttle_strategy_state"},
    {1,0x587u,1,0,1,0,"map_strategy_state"},
    {1,0x94u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x98u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x31Eu,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x320u,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x322u,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0x118u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0x11Eu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0x122u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0x110u,2,0,0,0,"purge_applied_percent"},
    {1,0x422u,2,0,0,0,"purge_on_time_ms"},
    {1,0x424u,2,0,0,0,"purge_off_time_ms"},
    {1,0x3DAu,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x19Cu,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x24Bu,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x570u,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x290u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x294u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_5[]={
    {0.001,0x28Cu,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x298u,4,0,0,0,"injection_base1_ms"},
    {0.001,0x290u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x250u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x254u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x258u,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x25Cu,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x260u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x264u,4,0,0,0,"injection_async_ms"},
    {0.01,0x268u,4,0,0,0,"injection_transient_percent"},
    {0.1,0x34Cu,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x350u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x354u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x542u,1,0,0,0,"injection_async_state"},
    {1,0x543u,1,0,0,0,"injection_transient_state"},
    {0.01,0x41Au,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x41Cu,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x41Eu,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x420u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x422u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x424u,2,0,0,0,"injection_async_count"},
    {0.01,0x430u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x432u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x434u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x436u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x4FDu,1,0,1,0,"idle_test_phase"},
    {1,0x52Cu,1,0,1,0,"throttle_strategy_state"},
    {1,0x533u,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2CAu,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2CCu,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2CEu,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3CEu,2,0,0,0,"purge_on_time_ms"},
    {1,0x3D0u,2,0,0,0,"purge_off_time_ms"},
    {1,0x386u,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x14Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1F9u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x51Cu,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x23Cu,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x240u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_6[]={
    {0.001,0x28Cu,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x298u,4,0,0,0,"injection_base1_ms"},
    {0.001,0x290u,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x250u,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x254u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x258u,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x25Cu,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x260u,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x264u,4,0,0,0,"injection_async_ms"},
    {0.01,0x268u,4,0,0,0,"injection_transient_percent"},
    {0.1,0x34Cu,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x350u,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x354u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x542u,1,0,0,0,"injection_async_state"},
    {1,0x543u,1,0,0,0,"injection_transient_state"},
    {0.01,0x41Au,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x41Cu,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x41Eu,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x420u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x422u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x424u,2,0,0,0,"injection_async_count"},
    {0.01,0x430u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x432u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x434u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x436u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x4FDu,1,0,1,0,"idle_test_phase"},
    {1,0x52Cu,1,0,1,0,"throttle_strategy_state"},
    {1,0x533u,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2CAu,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2CCu,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2CEu,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3CEu,2,0,0,0,"purge_on_time_ms"},
    {1,0x3D0u,2,0,0,0,"purge_off_time_ms"},
    {1,0x386u,2,0,0,0,"coil_charge_test_stored_signed_us"},
    {1,0x14Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1F9u,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x51Cu,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x23Cu,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x240u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_7[]={
    {0.001,0x298u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x2A4u,4,0,0,0,"injection_base1_ms"},
    {0.001,0x29Cu,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x25Cu,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x260u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x264u,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x268u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x26Cu,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x270u,4,0,0,0,"injection_async_ms"},
    {0.01,0x274u,4,0,0,0,"injection_transient_percent"},
    {0.1,0x35Au,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x35Eu,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x362u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x556u,1,0,0,0,"injection_async_state"},
    {1,0x557u,1,0,0,0,"injection_transient_state"},
    {0.01,0x42Au,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x42Cu,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x42Eu,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x430u,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x432u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x434u,2,0,0,0,"injection_async_count"},
    {0.01,0x440u,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x442u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x444u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x446u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x510u,1,0,1,0,"idle_test_phase"},
    {1,0x540u,1,0,1,0,"throttle_strategy_state"},
    {1,0x547u,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2D8u,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2DAu,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2DCu,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3E0u,2,0,0,0,"purge_on_time_ms"},
    {1,0x3E2u,2,0,0,0,"purge_off_time_ms"},
    {1,0x398u,2,0,1,0,"coil_charge_test_stored_raw"},
    {1,0x14Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1FFu,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x530u,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x240u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x244u,4,0,1,0,"actuator_force_value_raw"},
};
static const mems_2j_ram_field ram_scalar_8[]={
    {0.001,0x298u,4,0,0,0,"injection_corrected1_ms"},
    {0.001,0x2A4u,4,0,0,0,"injection_base1_ms"},
    {0.001,0x29Cu,4,0,0,0,"injection_minimum1_ms"},
    {0.001,0x25Cu,4,0,0,0,"injection_cranking_remaining_ms"},
    {0.001,0x260u,4,0,0,0,"injection_electrical1_ms"},
    {0.001,0x264u,4,0,0,0,"injection_cranking_base_ms"},
    {0.001,0x268u,4,0,0,0,"injection_cranking_battery_ms"},
    {0.001,0x26Cu,4,0,0,0,"injection_cranking_decayed_ms"},
    {0.001,0x270u,4,0,0,0,"injection_async_ms"},
    {0.01,0x274u,4,0,0,0,"injection_transient_percent"},
    {0.1,0x35Au,2,0,0,0,"ignition_advance_deg"},
    {0.1,0x35Eu,2,0,0,0,"ignition_base_or_idle_deg"},
    {0.1,0x362u,2,0,0,0,"ignition_base_advance_deg"},
    {1,0x554u,1,0,0,0,"injection_async_state"},
    {1,0x555u,1,0,0,0,"injection_transient_state"},
    {0.01,0x428u,2,0,0,0,"injection_transient_throttle_percent"},
    {0.01,0x42Au,2,0,0,0,"injection_transient_map_fast_percent"},
    {0.01,0x42Cu,2,0,0,0,"injection_transient_map_medium_percent"},
    {0.01,0x42Eu,2,0,0,0,"injection_transient_map_slow_percent"},
    {0.01,0x430u,2,0,0,0,"injection_async_filter_deg"},
    {1,0x432u,2,0,0,0,"injection_async_count"},
    {0.01,0x43Eu,2,0,0,0,"injection_transient_map_fast_gain"},
    {0.001,0x440u,2,0,0,0,"injection_transient_map_medium_gain"},
    {0.001,0x442u,2,0,0,0,"injection_transient_map_slow_gain"},
    {0.001,0x444u,2,0,0,0,"injection_async_fine_gain"},
    {1,0x50Eu,1,0,1,0,"idle_test_phase"},
    {1,0x53Eu,1,0,1,0,"throttle_strategy_state"},
    {1,0x545u,1,0,1,0,"map_strategy_state"},
    {1,0x40u,4,0,1,0,"cpu32_stack_word0_raw"},
    {1,0x44u,4,0,1,0,"cpu32_stack_word1_raw"},
    {1,0x2D8u,2,0,0,0,"idle_test_speed_difference_rpm"},
    {1,0x2DAu,2,0,0,0,"idle_test_max_difference_rpm"},
    {1,0x2DCu,2,0,0,0,"idle_test_error_reference_rpm"},
    {0.5,0xC6u,2,0,0,0,"iac_forced_position_steps"},
    {0.5,0xCCu,2,0,0,0,"iac_selected_position_steps"},
    {0.5,0xD0u,2,0,0,0,"iac_commanded_position_steps"},
    {0.01,0xBCu,2,0,0,0,"purge_applied_percent"},
    {1,0x3DCu,2,0,0,0,"purge_on_time_ms"},
    {1,0x3DEu,2,0,0,0,"purge_off_time_ms"},
    {1,0x394u,2,0,1,0,"coil_charge_test_stored_raw"},
    {1,0x14Au,2,0,0,0,"actuator_timer_remaining_raw_signed"},
    {1,0x1FFu,1,0,1,0,"actuator_timer_command_raw"},
    {1,0x52Eu,1,0,1,0,"actuator_timer_state_raw"},
    {1,0x248u,4,0,1,0,"actuator_force_mask_raw"},
    {1,0x24Cu,4,0,1,0,"actuator_force_value_raw"},
};
static const struct ram_scalar_map {
    char reference[9];const mems_2j_ram_field* fields;size_t count;
} ram_scalar_maps[]={
    {"ADJMP002",ram_scalar_0,sizeof(ram_scalar_0)/sizeof(ram_scalar_0[0])},
    {"ADJMP003",ram_scalar_1,sizeof(ram_scalar_1)/sizeof(ram_scalar_1[0])},
    {"KMJ7P003",ram_scalar_2,sizeof(ram_scalar_2)/sizeof(ram_scalar_2[0])},
    {"KMJ7V001",ram_scalar_3,sizeof(ram_scalar_3)/sizeof(ram_scalar_3[0])},
    {"KSJBI009",ram_scalar_4,sizeof(ram_scalar_4)/sizeof(ram_scalar_4[0])},
    {"KSJBP005",ram_scalar_5,sizeof(ram_scalar_5)/sizeof(ram_scalar_5[0])},
    {"KSJBP007",ram_scalar_6,sizeof(ram_scalar_6)/sizeof(ram_scalar_6[0])},
    {"KSJ3P008",ram_scalar_7,sizeof(ram_scalar_7)/sizeof(ram_scalar_7[0])},
    {"KSJ3P010",ram_scalar_8,sizeof(ram_scalar_8)/sizeof(ram_scalar_8[0])},
};
size_t mems2j_documented_ram_scalars(const char* reference,size_t length,
    mems_2j_ram_field* fields,size_t capacity)
{
    char normalized[9]={0};
    if(!reference||length!=8u||!normalize_identity8((const uint8_t*)reference,normalized))return 0;
    for(size_t i=0;i<sizeof(ram_scalar_maps)/sizeof(ram_scalar_maps[0]);++i){
        const struct ram_scalar_map* m=&ram_scalar_maps[i];
        if(strcmp(m->reference,normalized))continue;
        const size_t n=m->count<capacity?m->count:capacity;
        if(fields&&n)memcpy(fields,m->fields,n*sizeof(*fields));
        return m->count;
    }
    return 0;
}

/* MEMS3 -- separate 8E1 XOR protocol, never ROSCO / 2J. */
bool mems3_frame_encode(const uint8_t* payload,size_t length,
    uint8_t* output,size_t capacity,size_t* written)
{
    size_t i;
    uint8_t checksum = 0;
    if (written) *written = 0;
    if (!payload || !output || !written || length < 1 ||
        length > MEMS_CODEC_MAX_PAYLOAD || capacity < length + 5)
        return false;
    memmove(output+4,payload,length);
    output[0] = 0xB8; output[1] = 0x13; output[2] = 0xF7;
    output[3] = (uint8_t)length;
    for (i = 0; i < length + 4; ++i)
        checksum ^= output[i];
    output[4+length] = checksum;
    *written = length + 5;
    return true;
}
bool mems3_frame_decode(const uint8_t* frame,size_t length,
    uint8_t* output,size_t capacity,size_t* written)
{
    size_t i,count;
    uint8_t checksum = 0;
    if (written) *written = 0;
    if (!frame || !output || !written || length < 6)
        return false;
    count = frame[3];
    if (count < 1 || count > MEMS_CODEC_MAX_PAYLOAD ||
        count + 5 != length || capacity < count)
        return false;
    for (i = 0; i < length; ++i)
        checksum ^= frame[i];
    if (checksum != 0)
        return false;
    memmove(output, frame + 4, count);
    *written = count;
    return true;
}
bool mems3_make_read_request(uint8_t id,uint8_t* output,size_t capacity,size_t* written)
{
    uint8_t bytes[2] = {0x21, id};
    return mems3_frame_encode(bytes, 2, output, capacity, written);
}
mems_codec_response mems3_response_status(const uint8_t* p,size_t length,
    uint8_t requested,uint8_t positive,uint8_t id)
{
    return response_status(p, length, requested, positive, id);
}
static bool mems3_decode_measurement_impl(uint8_t id,const uint8_t* p,size_t n,
    mems_codec_measurements* output)
{
    if (!p || !output || n < 2 || n>MEMS_CODEC_MAX_PAYLOAD || p[0] != 0x61 || p[1] != id)
        return false;
    memset(output,0,sizeof(*output));
    output->id=id;
    switch (id)
    {
    case 0x00:
        return n >= 4 &&
            add_metric(output, MEMS_FIELD_COOLANT_C, ((double)read_be16(p+2)-2730.0)/10.0) &&
            (n < 8 || add_metric(output, MEMS_FIELD_OIL_C, ((double)read_be16(p+6)-2730.0)/10.0)) &&
            (n < 12 || add_metric(output, MEMS_FIELD_INTAKE_C, ((double)read_be16(p+10)-2730.0)/10.0));
    case 0x06:
        return n >= 4 &&
            add_metric(output, MEMS_FIELD_MAP_KPA, read_be16(p+2)/100.0) &&
            (n < 10 || add_metric(output, MEMS_FIELD_THROTTLE_MV, read_be16(p+8))) &&
            (n < 12 || add_metric(output, MEMS_FIELD_RPM, read_be16(p+10)));
    case 0x0A:
        return n >= 4 &&
            add_metric(output, MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT, read_be16(p+2)/100.0) &&
            (n < 6 || add_metric(output, MEMS_FIELD_LAMBDA_RAW, read_be16(p+4)));
    case 0x0B:
        return n >= 4 &&
            add_metric(output, MEMS_FIELD_COIL_1_US, read_be16(p+2)) &&
            (n < 6 || add_metric(output, MEMS_FIELD_COIL_2_US, read_be16(p+4)));
    case 0x21:
        return n >= 4 && add_metric(output, MEMS_FIELD_RPM_DEVIATION_RAW, read_be16(p+2));
    default:
        return false;
    }
}
bool mems3_decode_measurement(uint8_t id,const uint8_t* p,size_t n,mems_codec_measurements* output)
{
    mems_codec_measurements decoded;
    if(!output || !mems3_decode_measurement_impl(id,p,n,&decoded))return false;
    *output=decoded;return true;
}
bool mems3_decode_measurement_full(uint8_t id,const uint8_t* p,size_t n,
    mems_3_full_measurements* out)
{
    mems_3_full_measurements r={0};
    mems_codec_measurements compact;
    if(!p||!out||n<2u||n>MEMS_CODEC_MAX_PAYLOAD||p[0]!=0x61u||p[1]!=id)return false;
    r.length=(uint16_t)n;r.id=id;memcpy(r.raw,p,n);
    /* Reuse the established MEMS3 physical conversion, never the 2J
     * signed-word rules. A compact rejection is not a rejection of raw data. */
    if(mems3_decode_measurement(id,p,n,&compact)){
        for(unsigned i=0;i<compact.count;++i){
            const char* key;const char* unit;unsigned pos;
            switch(compact.metrics[i].field){
            case MEMS_FIELD_COOLANT_C:key="coolant_c";unit="C";pos=2;break;
            case MEMS_FIELD_OIL_C:key="oil_c";unit="C";pos=6;break;
            case MEMS_FIELD_INTAKE_C:key="intake_c";unit="C";pos=10;break;
            case MEMS_FIELD_MAP_KPA:key="map_kpa";unit="kPa";pos=2;break;
            case MEMS_FIELD_THROTTLE_MV:key="throttle_mv";unit="mV";pos=8;break;
            case MEMS_FIELD_RPM:key="rpm";unit="rpm";pos=10;break;
            case MEMS_FIELD_LAMBDA_FEEDBACK_PERCENT:key="lambda_feedback_percent";unit="%";pos=2;break;
            case MEMS_FIELD_LAMBDA_RAW:key="lambda_mv";unit="mV";pos=4;break;
            case MEMS_FIELD_COIL_1_US:key="coil1_us";unit="us";pos=2;break;
            case MEMS_FIELD_COIL_2_US:key="coil2_us";unit="us";pos=4;break;
            case MEMS_FIELD_RPM_DEVIATION_RAW:key="rpm_deviation_raw";unit="raw";pos=2;break;
            default:continue; /* Unknown future field: retain original packet. */
            }
            if(n>=pos+2u&&!full_add(&r,key,unit,pos,2,0,read_be16(p+pos),compact.metrics[i].value))return false;
        }
    }
    *out=r;return true;
}
size_t mems3_fault_count(const uint8_t* payload,size_t length)
{
    if (!payload || length < 2 || length>MEMS_CODEC_MAX_PAYLOAD || payload[0] != 0x58)
        return 0;
    /* Count only complete records, preserving those before a partial tail. */
    return (length-2)/3;
}
bool mems3_fault_at(const uint8_t* payload,size_t length,
    size_t index,uint16_t* code,uint8_t* state)
{
    size_t count=mems3_fault_count(payload,length);
    if (!code || !state || index >= count)
        return false;
    *code=read_be16(payload+2+index*3);
    *state=payload[4+index*3];
    return true;
}

/* RC5 -- airbag SRS 2400 8N1, not an engine MEMS protocol */
bool mems_rc5_make_request(uint8_t command,uint8_t* output,size_t capacity)
{
    if (!output || capacity < 3)
        return false;
    output[0]=0x82;
    output[1]=command;
    output[2]=(uint8_t)(0xFFu-0x82u-command);
    return true;
}
bool mems_rc5_validate_frame(const uint8_t* packet,size_t length)
{
    size_t i;
    uint32_t sum=0;
    size_t expected;
    if(!packet || length<3 || length>64 ||
        ((packet[0]&0xC0u)!=0x80u && (packet[0]&0xC0u)!=0xC0u))
        return false;
    expected=(size_t)(packet[0]&0x3Fu)+1;
    if (expected!=length)
        return false;
    for(i=0;i<length;++i)
        sum+=packet[i];
    return ((uint8_t)sum)==0xFFu;
}
size_t mems_rc5_fault_count(const uint8_t* packet,size_t length)
{
    if (!mems_rc5_validate_frame(packet,length) ||
        (packet[0]&0xC0u)!=0xC0u || packet[1]!=0x33)
        return 0;
    return (length-3)/2;
}
bool mems_rc5_fault_at(const uint8_t* packet,size_t length,
    size_t index,uint16_t* code,bool* historical)
{
    size_t count=mems_rc5_fault_count(packet,length);
    if (!code || !historical || index>=count)
        return false;
    *code=read_be16(packet+2+2*index);
    *historical=(*code>=0x2500u && *code<=0x26FFu);
    return true;
}
