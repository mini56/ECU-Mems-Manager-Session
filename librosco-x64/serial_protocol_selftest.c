/*
 * Offline transport regression test. Compiles the actual protocol.c unchanged,
 * intercepting only Win32 serial I/O inside this standalone TEST executable.
 * This test cannot communicate with a real ECU or a COM device.
 */
#include "rosco.h"
#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t receive[2048];
    size_t receive_count;
    size_t receive_index;
    uint8_t sent[256];
    size_t sent_count;
    uint8_t iac_position;
    uint8_t d0_id[4];
    bool connected;
    bool local_echo;
    bool bad_echo;
    bool no_reply;
    bool fail_partial_write;
    bool fail_partial_read;
    bool short_frame_7d;
    uint8_t init_status;
    bool custom_frame;
    uint8_t custom_length;
    bool custom_truncated;
    bool iac_stuck;
    bool iac_stale_reply;
    bool iac_reverse;
    bool extended_frames;
    bool complete_short_frames;
    DWORD lock_result;
    unsigned lock_depth;
    unsigned lock_releases;
    COMMTIMEOUTS timeouts;
    unsigned timeout_gets,timeout_sets,save_delay_ms;
    bool fail_timeout_get,fail_timeout_set,fail_timeout_restore;
} mock_session;

static mock_session g;
static int failures = 0;

static void mock_reset(void)
{
    memset(&g, 0, sizeof(g));
    g.connected = true;
    g.iac_position = 10;
    {const uint8_t id[]={0x11,0x22,0x33,0x44};memcpy(g.d0_id,id,sizeof(id));}
    g.lock_result = WAIT_OBJECT_0;
    g.timeouts.ReadIntervalTimeout=100;
    g.timeouts.ReadTotalTimeoutConstant=100;
    g.timeouts.WriteTotalTimeoutConstant=100;
    g.timeouts.WriteTotalTimeoutMultiplier=2;
}
static void append_receive(const void* ptr, size_t length)
{
    if (g.receive_count + length > sizeof(g.receive)) {
        fprintf(stderr, "Mock receive queue overflow\n");
        ++failures;
        return;
    }
    memcpy(g.receive + g.receive_count, ptr, length);
    g.receive_count += length;
}
static void append_byte(uint8_t v) { append_receive(&v, 1); }

static BOOL WINAPI FakeReadFile(HANDLE h, LPVOID dest, DWORD requested,
                                LPDWORD actual, LPOVERLAPPED asynchronous)
{
    size_t available;
    size_t n;
    (void)h;
    (void)asynchronous;
    if (!actual || !dest)
        return FALSE;
    available = g.receive_count - g.receive_index;
    if(g.sent_count&&g.sent[g.sent_count-1]==0x81u&&available==1u&&!g.no_reply){
        const uint64_t wait=g.timeouts.ReadIntervalTimeout==MAXDWORD&&
            g.timeouts.ReadTotalTimeoutMultiplier==MAXDWORD?
            g.timeouts.ReadTotalTimeoutConstant:
            (uint64_t)g.timeouts.ReadTotalTimeoutConstant+g.timeouts.ReadTotalTimeoutMultiplier;
        if(g.save_delay_ms>wait){*actual=0;return TRUE;}
    }
    n = requested < available ? requested : available;
    /* Exercise partial ReadFile() success, not only ideal full reads. */
    if (n > 4)
        n = 4;
    if (n)
        memcpy(dest, g.receive + g.receive_index, n);
    g.receive_index += n;
    *actual = (DWORD)n;
    return g.fail_partial_read ? FALSE : TRUE;
}
static BOOL WINAPI FakeWriteFile(HANDLE h, LPCVOID data, DWORD length,
                                 LPDWORD actual, LPOVERLAPPED asynchronous)
{
    const uint8_t* bytes = (const uint8_t*)data;
    DWORD i;
    (void)h;
    (void)asynchronous;
    if (!actual || !bytes || g.sent_count + length > sizeof(g.sent))
        return FALSE;
    if(g.fail_partial_write){
        g.sent[g.sent_count++]=bytes[0];*actual=1;return FALSE;
    }
    for (i = 0; i < length; ++i) {
        const uint8_t cmd = bytes[i];
        mems_data_frame_80 frame80;
        mems_data_frame_7d frame7d;

        g.sent[g.sent_count++] = cmd;
        if (g.local_echo)
            append_byte(cmd);
        append_byte(g.bad_echo ? (uint8_t)(cmd ^ 0xFFu) : cmd);

        if (g.no_reply)
            continue;
        if(g.custom_frame&&(cmd==0x80u||cmd==0x7Du)){
            append_byte(g.custom_length);
            for(unsigned k=1;k<g.custom_length;++k)
                if(!g.custom_truncated||k+1u<g.custom_length)append_byte((uint8_t)(k^cmd));
            continue;
        }
        switch (cmd) {
        case 0xCA: case 0x75: break;
        case 0xF4: append_byte(g.init_status); break;
        case 0xD0: append_receive(g.d0_id, sizeof(g.d0_id)); break;
        case 0x80:
            memset(&frame80, 0, sizeof(frame80));
            frame80.bytes_in_frame = (uint8_t)sizeof(frame80);
            frame80.engine_rpm_hi = 0x12;
            frame80.engine_rpm_lo = 0x34;
            frame80.coolant_temp = 79;
            frame80.dtc0 = 0x03;
            frame80.dtc1 = 0x82;
            frame80.iac_position = g.iac_position;
            if(g.extended_frames)frame80.bytes_in_frame+=2;
            if(g.complete_short_frames)frame80.bytes_in_frame=15;
            append_receive(&frame80, g.complete_short_frames?15:sizeof(frame80));
            if(g.extended_frames){append_byte(0xA5);append_byte(0x5A);}
            break;
        case 0x7D:
            memset(&frame7d, 0, sizeof(frame7d));
            frame7d.bytes_in_frame = (uint8_t)sizeof(frame7d);
            frame7d.lambda_voltage = 47;
            frame7d.long_term_fuel_trim = 135;
            if(g.extended_frames)frame7d.bytes_in_frame+=1;
            if(g.complete_short_frames)frame7d.bytes_in_frame=14;
            append_receive(&frame7d, g.short_frame_7d ? 6 : g.complete_short_frames?14:sizeof(frame7d));
            if(g.extended_frames)append_byte(0xC3);
            break;
        case 0xFB: append_byte(g.iac_position); break;
        case 0xFD: {
            uint8_t previous=g.iac_position;
            if(g.iac_reverse && g.iac_position) --g.iac_position;
            else if (!g.iac_stuck && g.iac_position < IAC_MAXIMUM) ++g.iac_position;
            append_byte(g.iac_stale_reply?previous:g.iac_position); break;
        }
        case 0xFE: {
            uint8_t previous=g.iac_position;
            if (g.iac_position) --g.iac_position;
            append_byte(g.iac_stale_reply?previous:g.iac_position); break;
        }
        default: append_byte(0x55); break;
        }
    }
    *actual = length;
    return TRUE;
}
static DWORD WINAPI FakeWaitForSingleObject(HANDLE object, DWORD milliseconds)
{
    (void)object;
    (void)milliseconds;
    if(g.lock_result==WAIT_OBJECT_0||g.lock_result==WAIT_ABANDONED)++g.lock_depth;
    return g.lock_result;
}
static BOOL WINAPI FakeReleaseMutex(HANDLE object)
{
    (void)object;
    if(!g.lock_depth){++failures;return FALSE;}
    --g.lock_depth;++g.lock_releases;
    return TRUE;
}

bool mems_is_connected(mems_info* info)
{
    return info != NULL && g.connected;
}

static BOOL WINAPI FakeGetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS out)
{
    (void)h;++g.timeout_gets;
    if(!g.lock_depth||g.fail_timeout_get)return FALSE;
    *out=g.timeouts;return TRUE;
}
static BOOL WINAPI FakeSetCommTimeouts(HANDLE h,LPCOMMTIMEOUTS in)
{
    (void)h;++g.timeout_sets;
    if(!g.lock_depth)return FALSE;
    if(g.timeout_sets==1u&&g.fail_timeout_set)return FALSE;
    if(g.timeout_sets==2u&&g.fail_timeout_restore)return FALSE;
    g.timeouts=*in;return TRUE;
}
/* Use the production protocol with only Win32 I/O intercepted. */
#define GetCommTimeouts FakeGetCommTimeouts
#define SetCommTimeouts FakeSetCommTimeouts
#define ReadFile FakeReadFile
#define WriteFile FakeWriteFile
#define WaitForSingleObject FakeWaitForSingleObject
#define ReleaseMutex FakeReleaseMutex
#include "protocol.c"
#undef ReadFile
#undef WriteFile
#undef WaitForSingleObject
#undef ReleaseMutex
#undef GetCommTimeouts
#undef SetCommTimeouts

/* Additive library modules are tested against the SAME synthetic
 * session/serial transport used by the historical regression tests. */
#include "family.c"
#include "transient_injection.c"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "FAILED line %d: %s\n", __LINE__, #expr); ++failures; \
} } while (0)

typedef bool (*reply_operation)(mems_info*, uint8_t*);
typedef bool (*plain_operation)(mems_info*);
typedef struct {
    const char* name;
    reply_operation operation;
    uint8_t command;
} operation_with_reply;
typedef struct {
    const char* name;
    plain_operation operation;
    uint8_t command;
} operation_plain;

static uint8_t trace_tx[64],trace_rx[128];static size_t trace_tx_n,trace_rx_n;
static void observe_trace(void *user,int direction,uint64_t tick,const uint8_t *p,size_t n)
{
    (void)user;(void)tick;
    if(direction==1&&trace_tx_n+n<=sizeof(trace_tx)){memcpy(trace_tx+trace_tx_n,p,n);trace_tx_n+=n;}
    if(direction==2&&trace_rx_n+n<=sizeof(trace_rx)){memcpy(trace_rx+trace_rx_n,p,n);trace_rx_n+=n;}
}
int main(void)
{
    mems_info info;
    mems_data_frame_80 frame80;
    mems_data_frame_7d frame7d;
    mems_data data;
    uint8_t reply = 0;
    uint8_t id[4] = {0};
    uint8_t pos = 0;
    size_t i;
    const operation_with_reply commands[] = {
        {"fuel_trim_plus", mems_fuel_trim_plus, 0x79},
        {"fuel_trim_minus", mems_fuel_trim_minus, 0x7A},
        {"idle_decay_plus", mems_idle_decay_plus, 0x89},
        {"idle_decay_minus", mems_idle_decay_minus, 0x8A},
        {"idle_speed_plus", mems_idle_speed_plus, 0x91},
        {"idle_speed_minus", mems_idle_speed_minus, 0x92},
        {"ignition_advance_plus", mems_ignition_advance_plus, 0x93},
        {"ignition_advance_minus", mems_ignition_advance_minus, 0x94},
        {"purge_on", mems_Purge_Valve_On, 0x18},
        {"purge_off", mems_Purge_Valve_Off, 0x08},
        {"oxygen_heater_on", mems_O2Heater_On, 0x19},
        {"oxygen_heater_off", mems_O2Heater_Off, 0x09},
        {"boost_valve_on", mems_Boost_Valve_On, 0x1B},
        {"boost_valve_off", mems_Boost_Valve_Off, 0x0B},
        {"fan1_on", mems_Fan1_On, 0x1D},
        {"fan1_off", mems_Fan1_Off, 0x0D},
        {"fan2_on", mems_Fan2_On, 0x1E},
        {"fan2_off", mems_Fan2_Off, 0x0E},
        {"iac_open", mems_OpenIAC, 0xFD},
        {"iac_close", mems_CloseIAC, 0xFE},
        {"additional_fuel_trim_plus", mems_fuel_trim_2_plus, 0x7B},
        {"additional_fuel_trim_minus", mems_fuel_trim_2_minus, 0x7C}
    };
    const operation_plain requests[] = {
        {"clear_faults", mems_clear_faults, 0xCC},
        {"reset_ADJ", mems_reset_ADJ, 0xFA},
        {"clear_computed_and_learned_params_Manager_reset_ECU", mems_reset_ECU, 0xFA},
        {"reset_EMI", mems_reset_EMI, 0x0F},
        {"save", mems_Save, 0x81},
        {"reset_user_adjustable_settings_Manager", mems_reset_adjustments, 0x0F},
        {"reset_ECU_leopold_explicit", mems_reset_ECU_leopold, 0xAF},
        {"save_adjustments_alias", mems_save_adjustments, 0x81},
        {"heartbeat", mems_heartbeat, 0xF4}
    };

    memset(&info, 0, sizeof(info));
    info.sd = (HANDLE)(uintptr_t)1;
    info.mutex = (HANDLE)(uintptr_t)2;

    for (i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        mock_reset();
        reply = 0;
        CHECK(commands[i].operation(&info, &reply));
        CHECK(g.sent_count == 1 && g.sent[0] == commands[i].command);
        CHECK(reply == 0x55 || commands[i].command == 0xFD || commands[i].command == 0xFE);
    }
    for (i = 0; i < sizeof(requests) / sizeof(requests[0]); ++i) {
        mock_reset();
        CHECK(requests[i].operation(&info));
        CHECK(g.sent_count == 1 && g.sent[0] == requests[i].command);
        CHECK(g.receive_index == g.receive_count);
    }

    /* SAVE delay, all existing entrypoint styles and transport variants.
     * The fake byte remains pending beyond the configured read window. */
    for(unsigned path=0;path<7u;++path)
    for(unsigned delay=0;delay<6u;++delay)
    for(unsigned config=0;config<4u;++config){
        static const unsigned waits[]={145,186,189,190,700,701};
        mock_reset();g.local_echo=path==5u||path==6u;
        g.save_delay_ms=waits[delay];
        if(config==1u)g.timeouts.ReadTotalTimeoutConstant=1200;
        if(config==2u){g.timeouts.ReadIntervalTimeout=MAXDWORD;g.timeouts.ReadTotalTimeoutConstant=0;}
        if(config==3u){g.timeouts.ReadIntervalTimeout=MAXDWORD;g.timeouts.ReadTotalTimeoutMultiplier=MAXDWORD;g.timeouts.ReadTotalTimeoutConstant=100;}
        const COMMTIMEOUTS original=g.timeouts;reply=0xCC;
        bool ok;
        switch(path){
        case 0:ok=mems_Save(&info);break;
        case 1:ok=mems_save_adjustments(&info);break;
        case 2:ok=mems_save(&info);break;
        case 3:ok=mems_test_actuator(&info,(actuator_cmd)0x81,&reply);break;
        case 4:case 5:ok=mems_command_kline19(&info,0x81,g.local_echo,&reply);break;
        default:ok=mems_manager_family_save_adjustments(&info,MEMS_MANAGER_FAMILY_19,g.local_echo,&reply);break;
        }
        CHECK(ok==(delay<5u||config==1u));
        CHECK(g.sent_count==1&&g.sent[0]==0x81&&g.timeout_gets==1&&g.timeout_sets==(config==1u?0u:2u));
        CHECK(!memcmp(&g.timeouts,&original,sizeof(original))&&g.lock_depth==0);
        if(path>=3u)CHECK(reply==(ok?0x55:0xCC));
        if(ok)CHECK(g.receive_index==g.receive_count);
    }
    for(unsigned fault=0;fault<4u;++fault)for(unsigned transport=0;transport<3u;++transport){
        mock_reset();g.local_echo=transport==2u;g.save_delay_ms=190;reply=0xCC;
        g.fail_timeout_get=fault==0u;g.fail_timeout_set=fault==1u;
        g.fail_timeout_restore=fault==2u;g.no_reply=fault==3u;
        const COMMTIMEOUTS original=g.timeouts;
        CHECK(!(transport?mems_command_kline19(&info,0x81,g.local_echo,&reply):
            mems_test_actuator(&info,(actuator_cmd)0x81,&reply)));
        CHECK(g.sent_count==(fault>=2u?1u:0u)&&reply==0xCC&&g.lock_depth==0);
        CHECK(g.timeout_sets==(fault==0u?0u:2u));
        if(fault!=2u)CHECK(!memcmp(&g.timeouts,&original,sizeof(original)));
    }
    mock_reset();reply=0xCC;
    CHECK(mems_test_actuator(&info,(actuator_cmd)0x79,&reply)&&!g.timeout_gets&&!g.timeout_sets);

    mock_reset();
    {
        mems_internal_trace_scope scope;mems_info other=info;
        other.sd=(HANDLE)(uintptr_t)999;
        mems_internal_trace_begin(&scope,&info,observe_trace,NULL);
        mems_internal_trace_bytes(other.sd,1,0,(const uint8_t*)"X",1);
        CHECK(mems_init_link(&info,id));
        CHECK(trace_tx_n==g.sent_count&&memcmp(trace_tx,g.sent,trace_tx_n)==0);
        CHECK(trace_rx_n==g.receive_count&&memcmp(trace_rx,g.receive,trace_rx_n)==0);
        mems_internal_trace_end(&scope);
        size_t old=trace_tx_n;
        CHECK(mems_heartbeat(&info));CHECK(trace_tx_n==old);
    }
    mock_reset();
    {
        uint8_t bytes[]={0xCA,0x75};
        mems_internal_trace_scope scope;
        trace_tx_n=trace_rx_n=0;
        g.fail_partial_write=true;
        mems_internal_trace_begin(&scope,&info,observe_trace,NULL);
        CHECK(mems_write_serial(&info,bytes,2)==-1);
        mems_internal_trace_end(&scope);
        CHECK(g.sent_count==1&&trace_tx_n==1&&trace_tx[0]==0xCA&&g.lock_depth==0);
    }
    mock_reset();
    {
        uint8_t bytes[4]={0};
        const uint8_t incoming[]={0x11,0x22};
        mems_internal_trace_scope scope;
        trace_tx_n=trace_rx_n=0;
        append_receive(incoming,sizeof(incoming));
        g.fail_partial_read=true;
        mems_internal_trace_begin(&scope,&info,observe_trace,NULL);
        CHECK(mems_read_serial(&info,bytes,sizeof(bytes))==0);
        mems_internal_trace_end(&scope);
        CHECK(trace_rx_n==sizeof(incoming)&&memcmp(trace_rx,incoming,sizeof(incoming))==0);
        CHECK(g.receive_index==sizeof(incoming)&&g.lock_depth==0);
    }
    mock_reset();
    CHECK(mems_init_link(&info, id));
    CHECK(g.sent_count == 4 && g.sent[0] == 0xCA && g.sent[1] == 0x75
          && g.sent[2] == 0xF4 && g.sent[3] == 0xD0);
    CHECK(id[0] == 0x11 && id[3] == 0x44);

    mock_reset();
    memset(&frame80, 0, sizeof(frame80));
    memset(&frame7d, 0, sizeof(frame7d));
    CHECK(mems_read_raw(&info, &frame80, &frame7d));
    CHECK(g.sent_count == 2 && g.sent[0] == 0x80 && g.sent[1] == 0x7D);
    CHECK(frame80.bytes_in_frame == 28 && frame7d.bytes_in_frame == 32);
    CHECK(frame80.engine_rpm_hi == 0x12 && frame7d.lambda_voltage == 47);

    mock_reset();
    memset(&data, 0, sizeof(data));
    CHECK(mems_read(&info, &data));
    CHECK(data.engine_rpm == 0x1234);
    CHECK(data.fault_codes == 0x0F);
    CHECK(data.lambda_voltage == 47);

    mock_reset();
    g.short_frame_7d = true;
    CHECK(!mems_read_raw(&info, &frame80, &frame7d));

    mock_reset();
    CHECK(mems_read_iac_position(&info, &pos));
    CHECK(pos == 10);
    mock_reset();
    CHECK(mems_move_iac(&info, 11));
    CHECK(g.sent_count == 2 && g.sent[0] == 0xFB && g.sent[1] == 0xFD);
    CHECK(g.iac_position == 11);

    mock_reset();
    CHECK(mems_command_kline19(&info, 0xCC, false, &reply));
    CHECK(reply == 0x55 && g.sent_count == 1 && g.sent[0] == 0xCC);
    mock_reset();
    g.local_echo = true;
    CHECK(mems_command_kline19(&info, 0xCC, true, &reply));
    CHECK(reply == 0x55);

    mock_reset();
    g.local_echo = true;
    CHECK(mems_init_link_kline19(&info, id, true));
    CHECK(g.sent_count == 4 && g.sent[0] == 0xCA && g.sent[3] == 0xD0);
    CHECK(id[0] == 0x11 && id[3] == 0x44);
    mock_reset();
    g.local_echo = true;
    CHECK(mems_read_kline19(&info, &data, true));
    CHECK(data.engine_rpm == 0x1234 && data.lambda_voltage == 47);

    mock_reset();
    g.local_echo = true;
    CHECK(mems_move_iac_kline19(&info, 11, true));
    CHECK(g.sent_count == 2 && g.sent[0] == 0xFB && g.sent[1] == 0xFD);

    mock_reset();
    g.no_reply = true;
    CHECK(!mems_Save(&info));
    CHECK(!mems_reset_ADJ(&info));
    mock_reset();
    g.bad_echo = true;
    CHECK(!mems_Save(&info));
    mock_reset();
    g.connected = false;
    CHECK(!mems_clear_faults(&info));
    CHECK(!mems_test_actuator(&info, MEMS_Fan1On, &reply));

    CHECK(temperature_value_to_degrees_f(55) == 32);
    CHECK(temperature_value_to_degrees_f(65) == 50);
    CHECK(temperature_value_to_degrees_f(0) == -67);
    CHECK(temperature_value_to_degrees_f(255) == 392);
    CHECK(temperature_value_to_degrees_f(54) == 30);
    mock_reset();CHECK(mems_save(&info)&&g.sent_count==1&&g.sent[0]==0x81);
    mock_reset();CHECK(mems_reset_emi(&info)&&g.sent_count==1&&g.sent[0]==0x0F);
    mock_reset();CHECK(mems_reset_ECU_rosco45(&info)&&g.sent_count==1&&g.sent[0]==0xAF);


    /* Exhaust the historical command wrappers on negative responses,
     * not just the success path. No ECU or COM port is ever opened. */
    for (i = 0; i < sizeof(commands) / sizeof(commands[0]); ++i) {
        mock_reset();
        g.bad_echo = true;
        reply = 0xAA;
        CHECK(!commands[i].operation(&info, &reply));
        CHECK(g.sent_count == 1 && g.sent[0] == commands[i].command);
        CHECK(reply == 0xAA);
        mock_reset();
        g.no_reply = true;
        CHECK(!commands[i].operation(&info, &reply));
        CHECK(g.sent_count == 1 && g.sent[0] == commands[i].command);
    }
    for (i = 0; i < sizeof(requests) / sizeof(requests[0]); ++i) {
        mock_reset();
        g.bad_echo = true;
        CHECK(!requests[i].operation(&info));
        CHECK(g.sent_count == 1 && g.sent[0] == requests[i].command);
        mock_reset();
        g.no_reply = true;
        CHECK(!requests[i].operation(&info));
        CHECK(g.sent_count == 1 && g.sent[0] == requests[i].command);
    }
    mock_reset();
    g.bad_echo = true;
    CHECK(!mems_init_link(&info, id));
    mock_reset();
    g.no_reply = true;
    CHECK(!mems_init_link(&info, id));
    mock_reset();
    g.bad_echo = true;
    CHECK(!mems_read_raw(&info, &frame80, &frame7d));
    mock_reset();
    g.local_echo = true;
    g.bad_echo = true;
    CHECK(!mems_command_kline19(&info, 0xCC, true, &reply));
    mock_reset();
    g.local_echo = true;
    g.no_reply = true;
    CHECK(!mems_read_kline19(&info, &data, true));
    mock_reset();
    g.local_echo = true;
    g.short_frame_7d = true;
    CHECK(!mems_read_kline19(&info, &data, true));
    mock_reset();
    CHECK(mems_move_iac(&info, 10));
    CHECK(g.sent_count == 1 && g.sent[0] == 0xFB);
    mock_reset();
    CHECK(mems_move_iac_kline19(&info, 10, false));
    CHECK(g.sent_count == 1 && g.sent[0] == 0xFB);
    mock_reset();
    g.connected = false;
    CHECK(!mems_send_command(&info, 0xCC));
    CHECK(!mems_init_link_kline19(&info, id, false));
    CHECK(!mems_command_kline19(&info, 0xCC, false, &reply));
    CHECK(!mems_read_kline19(&info, &data, false));
    mock_reset();
    CHECK(!mems_clear_faults(NULL));
    CHECK(!mems_reset_ADJ(NULL));
    CHECK(!mems_reset_EMI(NULL));
    CHECK(!mems_reset_ECU(NULL));
    CHECK(!mems_reset_ECU_leopold(NULL));
    CHECK(!mems_Save(NULL));
    CHECK(!mems_read(NULL, &data));
    CHECK(!mems_read(&info, NULL));


    {
        uint8_t raw[256],before[256];size_t length;
        for(unsigned mode=0;mode<3;++mode)for(unsigned which=0;which<2;++which)
        for(unsigned n=1;n<=255;++n){
            const uint8_t command=which?0x7Du:0x80u;
            mock_reset();g.custom_frame=true;g.custom_length=(uint8_t)n;g.local_echo=mode==2;
            memset(raw,0xCC,sizeof(raw));length=0;
            CHECK(mems_manager_rosco_read_frame(&info,mode!=0,mode==2,command,raw,n,&length));
            CHECK(length==n&&raw[0]==n&&raw[n]==0xCC&&g.sent_count==1&&g.sent[0]==command);
            for(unsigned k=1;k<n;++k)CHECK(raw[k]==(uint8_t)(k^command));
            CHECK(g.receive_index==g.receive_count&&!g.lock_depth);
            if(n>1){
                mock_reset();g.custom_frame=true;g.custom_length=(uint8_t)n;g.local_echo=mode==2;
                memset(raw,0xCC,sizeof(raw));memcpy(before,raw,sizeof(raw));length=777;
                CHECK(!mems_manager_rosco_read_frame(&info,mode!=0,mode==2,command,raw,n-1,&length));
                CHECK(length==777&&!memcmp(raw,before,sizeof(raw))&&g.receive_index==g.receive_count&&g.sent_count==1&&!g.lock_depth);
                mock_reset();g.custom_frame=true;g.custom_length=(uint8_t)n;g.custom_truncated=true;g.local_echo=mode==2;
                CHECK(!mems_manager_rosco_read_frame(&info,mode!=0,mode==2,command,raw,sizeof(raw),&length));
                CHECK(length==777&&!memcmp(raw,before,sizeof(raw))&&g.sent_count==1&&!g.lock_depth);
            }
        }
        mock_reset();memset(raw,0xCC,sizeof(raw));memcpy(before,raw,sizeof(raw));length=777;
        CHECK(!mems_manager_rosco_read_frame(&info,false,false,0xCC,raw,sizeof(raw),&length)&&!g.sent_count);
        CHECK(!mems_manager_rosco_read_frame(&info,false,true,0x80,raw,sizeof(raw),&length)&&!g.sent_count);
        CHECK(!mems_manager_rosco_read_frame(&info,false,false,0x80,raw,0,&length)&&!g.sent_count);
        mock_reset();g.custom_frame=true;g.custom_length=0;
        CHECK(!mems_manager_rosco_read_frame(&info,false,false,0x80,raw,sizeof(raw),&length));
        CHECK(length==777&&!memcmp(raw,before,sizeof(raw))&&!g.lock_depth);
        mock_reset();g.bad_echo=true;
        CHECK(!mems_manager_rosco_read_frame(&info,false,false,0x80,raw,sizeof(raw),&length));
        CHECK(length==777&&!memcmp(raw,before,sizeof(raw))&&!g.lock_depth);
    }
    /* The paired API has the same transport contract as the single-frame API.
     * Each nonzero announced length must survive; no fabricated decoded fields. */
    {
        mems_raw_frames frames,before;
        for(unsigned mode=0;mode<3;++mode)for(unsigned n=1;n<=255;++n){
            mock_reset();g.custom_frame=true;g.custom_length=(uint8_t)n;g.local_echo=mode==2;
            memset(&frames,0xCC,sizeof(frames));
            CHECK(mems_read_frames(&info,mode!=0,mode==2,&frames));
            CHECK(frames.frame80[0]==n&&frames.frame7d[0]==n&&g.sent_count==2);
            for(unsigned k=1;k<n;++k){
                CHECK(frames.frame80[k]==(uint8_t)(k^0x80u));
                CHECK(frames.frame7d[k]==(uint8_t)(k^0x7Du));
            }
            CHECK(g.receive_index==g.receive_count&&!g.lock_depth);
            memcpy(&before,&frames,sizeof(before));
            if(n>1){
                mock_reset();g.custom_frame=true;g.custom_length=(uint8_t)n;g.custom_truncated=true;g.local_echo=mode==2;
                CHECK(!mems_read_frames(&info,mode!=0,mode==2,&frames));
                CHECK(!memcmp(&frames,&before,sizeof(frames))&&!g.lock_depth);
            }
        }
        /* A complete first frame remains accessible on second-frame failure. */
        for(unsigned mode=0;mode<3;++mode){
            mock_reset();g.short_frame_7d=true;g.local_echo=mode==2;
            memset(&frames,0xCC,sizeof(frames));
            CHECK(!mems_read_frames(&info,mode!=0,mode==2,&frames));
            CHECK(frames.frame80[0]==28&&frames.frame80[1]==0x12&&frames.frame80[2]==0x34);
            for(unsigned k=0;k<255;++k)CHECK(frames.frame7d[k]==0);
            CHECK(g.sent_count==2&&!g.lock_depth);
        }
        mock_reset();g.custom_frame=true;g.custom_length=0;
        memcpy(&before,&frames,sizeof(before));
        CHECK(!mems_read_frames(&info,false,false,&frames));
        CHECK(!memcmp(&frames,&before,sizeof(frames))&&!g.lock_depth);
    }
    /* Regression cases discovered after the previous green CI. */
    {
        mems_raw_frames frames;
        mems_data before;
        memset(&data,0xA5,sizeof(data));memcpy(&before,&data,sizeof(data));
        mock_reset();g.complete_short_frames=true;
        CHECK(mems_read_frames(&info,false,false,&frames));
        CHECK(frames.frame80[0]==15&&frames.frame7d[0]==14);
        CHECK(g.receive_count==g.receive_index);
        mock_reset();g.complete_short_frames=true;g.local_echo=true;
        CHECK(!mems_read_kline19(&info,&data,true));
        CHECK(memcmp(&data,&before,sizeof(data))==0);
        mock_reset();g.extended_frames=true;
        CHECK(mems_read_frames(&info,false,false,&frames));
        CHECK(frames.frame80[0]==30&&frames.frame80[28]==0xA5&&frames.frame80[29]==0x5A);
        CHECK(frames.frame7d[0]==33&&frames.frame7d[32]==0xC3);
        mock_reset();g.init_status=1;memset(id,0xA5,sizeof(id));
        CHECK(!mems_init_link(&info,id)&&id[0]==0xA5&&g.sent_count==3);
        mock_reset();g.no_reply=true;CHECK(!mems_move_iac(&info,0));
        mock_reset();CHECK(!mems_move_iac(&info,181)&&g.sent_count==0);
        mock_reset();CHECK(!mems_move_iac_kline19(&info,181,false)&&g.sent_count==0);
        /* Manager constrains the requested target, not the reported
         * starting byte. Preserve a downward correction from above 180. */
        mock_reset();g.iac_position=181;
        CHECK(mems_move_iac(&info,180)&&g.sent_count==2&&g.sent[0]==0xFB&&g.sent[1]==0xFE&&g.iac_position==180);
        mock_reset();g.iac_position=181;
        CHECK(mems_move_iac_kline19(&info,180,false)&&g.sent_count==2&&g.sent[0]==0xFB&&g.sent[1]==0xFE&&g.iac_position==180);
        mock_reset();g.iac_position=181;g.local_echo=true;
        CHECK(mems_move_iac_kline19(&info,180,true)&&g.sent_count==2&&g.sent[0]==0xFB&&g.sent[1]==0xFE&&g.iac_position==180);
        mock_reset();CHECK(!mems_test_actuator(&info,(actuator_cmd)0x100,&reply)&&g.sent_count==0);
        mock_reset();CHECK(!mems_manager_family_actuator(&info,MEMS_MANAGER_FAMILY_19,(actuator_cmd)0x100,false,&reply)&&g.sent_count==0);
        mock_reset();g.iac_stuck=true;
        CHECK(!mems_move_iac(&info,11)&&g.sent_count==3&&g.sent[2]==0xFB);
        for(unsigned mode=0;mode<3;++mode){
            mock_reset();g.iac_stale_reply=true;g.local_echo=mode==2;
            CHECK(mode?mems_move_iac_kline19(&info,11,g.local_echo):mems_move_iac(&info,11));
            CHECK(g.iac_position==11&&g.sent_count==3&&g.sent[0]==0xFB&&g.sent[1]==0xFD&&g.sent[2]==0xFB);
            mock_reset();g.iac_stale_reply=true;g.local_echo=mode==2;
            CHECK(mode?mems_move_iac_kline19(&info,8,g.local_echo):mems_move_iac(&info,8));
            CHECK(g.iac_position==8&&g.sent_count==5&&g.sent[1]==0xFE&&g.sent[2]==0xFB&&g.sent[3]==0xFE&&g.sent[4]==0xFB);
            mock_reset();g.iac_stuck=true;g.local_echo=mode==2;
            CHECK(!(mode?mems_move_iac_kline19(&info,11,g.local_echo):mems_move_iac(&info,11)));
            CHECK(g.iac_position==10&&g.sent_count==3&&g.sent[2]==0xFB&&g.lock_depth==0);
        }
        mock_reset();g.iac_reverse=true;CHECK(!mems_move_iac_kline19(&info,11,false)&&g.sent_count==2);
        mock_reset();g.lock_result=WAIT_FAILED;
        CHECK(!mems_send_command(&info,0xFB)&&g.sent_count==0&&g.lock_depth==0);
        CHECK(mems_write_serial(&info,&reply,1)==-1&&g.sent_count==0);
        CHECK(mems_read_serial(&info,&reply,1)==0&&g.receive_index==0);
        mock_reset();g.lock_result=WAIT_ABANDONED;
        CHECK(!mems_send_command(&info,0xFB)&&g.sent_count==0&&g.lock_depth==0&&g.lock_releases==1);
        mock_reset();CHECK(mems_send_command(&info,0xFB)&&g.lock_depth==0&&g.lock_releases==3);
        mock_reset();CHECK(mems_read_serial(&info,&reply,32768)==0&&g.receive_index==0);
        CHECK(mems_write_serial(&info,&reply,32768)==-1&&g.sent_count==0);
    }

    /* Family routes preserve the working three-pin ROSCO 1.x byte sequences;
     * MEMS 1.9 has its already-open K-Line connection and optional cable echo.
     */
    {
        const mems_manager_family families[] = {
            MEMS_MANAGER_FAMILY_12, MEMS_MANAGER_FAMILY_13,
            MEMS_MANAGER_FAMILY_16, MEMS_MANAGER_FAMILY_19
        };
        size_t n;
        CHECK(!mems_manager_family_supported((mems_manager_family)0));
        CHECK(mems_manager_family_uses_kline19(MEMS_MANAGER_FAMILY_19));
        CHECK(!mems_manager_family_uses_kline19(MEMS_MANAGER_FAMILY_16));
        for (n = 0; n < sizeof(families)/sizeof(families[0]); ++n)
        {
            const mems_manager_family family = families[n];
            const bool echo = family == MEMS_MANAGER_FAMILY_19;
            uint8_t family_id[4] = {0};
            uint8_t family_reply = 0;
            mems_data family_data;

            CHECK(mems_manager_family_supported(family));

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_init_link(&info, family, family_id, echo));
            CHECK(g.sent_count == 4 && g.sent[0] == 0xCA &&
                  g.sent[1] == 0x75 && g.sent[2] == 0xF4 &&
                  g.sent[3] == 0xD0);
            CHECK(family_id[0] == 0x11 && family_id[3] == 0x44);
            /* Distinct synthetic identities; no particular firmware is
             * required to establish a link and read generic measurements. */
            {
                const uint8_t ids[][4]={{0x21,0x32,0x43,0x54},{0xA5,0xC3,0x7E,0x19},{0x90,0x08,0x72,0x01},
                    {0,0,0,0},{255,255,255,255},{0x98,0,2,0},{0x98,0,2,255}};
                for(size_t k=0;k<sizeof(ids)/sizeof(ids[0]);++k){
                    for(unsigned mode=0;mode<(family==MEMS_MANAGER_FAMILY_19?2u:1u);++mode){
                        mock_reset();g.local_echo=mode!=0;
                        memcpy(g.d0_id,ids[k],4);
                        CHECK(mems_manager_family_init_link(&info,family,family_id,g.local_echo));
                        CHECK(memcmp(family_id,ids[k],4)==0);
                        CHECK(mems_manager_family_read(&info,family,&family_data,g.local_echo));
                        CHECK(family_data.engine_rpm==0x1234);
                        CHECK(mems_manager_family_read_iac(&info,family,&family_reply,g.local_echo));
                        CHECK(family_reply==10&&g.lock_depth==0);
                        CHECK(mems_manager_family_clear_faults(&info,family,g.local_echo));
                        CHECK(mems_manager_family_reset_adjustments(&info,family,g.local_echo));
                        CHECK(mems_manager_family_reset_ecu(&info,family,g.local_echo));
                        CHECK(mems_manager_family_save_adjustments(&info,family,g.local_echo,&family_reply));
                        CHECK(g.sent_count==11u&&g.sent[7]==0xCC&&g.sent[8]==0x0F&&
                            g.sent[9]==0xFA&&g.sent[10]==0x81&&g.lock_depth==0);
                    }
                }
            }

            mock_reset();
            g.local_echo = echo;
            memset(&family_data, 0, sizeof(family_data));
            CHECK(mems_manager_family_read(&info, family, &family_data, echo));
            CHECK(g.sent_count == 2 && g.sent[0] == 0x80 && g.sent[1] == 0x7D);
            CHECK(family_data.engine_rpm == 0x1234 &&
                  family_data.lambda_voltage == 47);

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_read_iac(&info, family, &family_reply, echo));
            CHECK(g.sent_count == 1 && g.sent[0] == 0xFB &&
                  family_reply == 10);

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_move_iac(&info, family, 11, echo));
            CHECK(g.sent_count == 2 && g.sent[0] == 0xFB &&
                  g.sent[1] == 0xFD && g.iac_position == 11);

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_clear_faults(&info, family, echo));
            CHECK(g.sent_count == 1 && g.sent[0] == 0xCC);

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_reset_adjustments(&info, family, echo));
            CHECK(g.sent_count == 1 && g.sent[0] == 0x0F);

            mock_reset();
            g.local_echo = echo;
            CHECK(mems_manager_family_reset_ecu(&info, family, echo));
            CHECK(g.sent_count == 1 && g.sent[0] == 0xFA);

            mock_reset();
            g.local_echo = echo;
            family_reply = 0xFF;
            CHECK(mems_manager_family_save_adjustments(
                      &info, family, echo, &family_reply));
            CHECK(g.sent_count == 1 && g.sent[0] == 0x81 &&
                  family_reply == 0x55);

            mock_reset();
            g.local_echo = echo;
            family_reply = 0;
            CHECK(mems_manager_family_actuator(
                      &info, family, MEMS_Fan1On, echo, &family_reply));
            CHECK(g.sent_count == 1 && g.sent[0] == 0x1D &&
                  family_reply == 0x55);

            mock_reset();
            CHECK(!mems_manager_family_read(NULL, family, &family_data, echo));
            CHECK(!mems_manager_family_read(&info, family, NULL, echo));
            CHECK(!mems_manager_family_clear_faults(
                      &info, (mems_manager_family)0, echo));
            CHECK(g.sent_count == 0);

            mock_reset();
            g.connected = false;
            CHECK(!mems_manager_family_init_link(&info, family, family_id, echo));
            CHECK(!mems_manager_family_reset_ecu(&info, family, echo));
            CHECK(g.sent_count == 0);

            mock_reset();
            g.local_echo = echo;
            g.bad_echo = true;
            CHECK(!mems_manager_family_clear_faults(&info, family, echo));
        }
    }
    /* Wire-format parsing only, without firmware selection or RAM interpretation. */
    {
        const uint8_t validId[] = {0xD1,0xD1,1,2,3,4,5,6,7,8,9,10,11};
        const uint8_t doubledId[] = {0xD1,0xD1,0xD1,1,2,3,4,5,6,7,8,9,10,11};
        uint8_t repeated[25],record[12];
        const uint8_t goodMode[] = {0xF0,0xF0,0x1E};
        const uint8_t badMode[] = {0xF0,0xF0,0xFE};
        const uint8_t goodWord[] = {0x40,0x40,0x07,0x52};
        const uint8_t badWord[] = {0x40,0x41,0x07,0x52};
        uint8_t frame[29] = {0};
        uint8_t mode = 0;
        uint8_t battery = 0;
        uint16_t rpm = 0;
        uint16_t word = 0;
        CHECK(mems_manager_parse_d1_record(validId, sizeof(validId),record,sizeof(record)));
        CHECK(memcmp(record,validId+1,12)==0);
        CHECK(mems_manager_parse_d1_record(doubledId, sizeof(doubledId),record,sizeof(record)));
        CHECK(memcmp(record,doubledId+2,12)==0);
        CHECK(!mems_manager_parse_d1_record(validId, 4,record,sizeof(record)));
        CHECK(!mems_manager_parse_d1_record(validId, 9,record,sizeof(record)));
        CHECK(!mems_manager_parse_d1_record(validId,sizeof(validId),record,11));
        memcpy(repeated,validId,sizeof(validId));memcpy(repeated+13,validId+1,12);
        CHECK(mems_manager_parse_d1_record(repeated,sizeof(repeated),record,sizeof(record)));
        repeated[24]^=1;CHECK(!mems_manager_parse_d1_record(repeated,sizeof(repeated),record,sizeof(record)));
        repeated[0]=0;CHECK(!mems_manager_parse_d1_record(repeated,sizeof(repeated),record,sizeof(record)));
        CHECK(mems_manager_transient_parse_mode_reply(
                 goodMode, sizeof(goodMode), &mode) && mode == 0x1E);
        CHECK(mems_manager_transient_parse_mode_reply(
                 badMode, sizeof(badMode), &mode)&&mode==0xFE);

        frame[0] = 0x80;
        frame[1] = 0x1C;
        frame[2] = 0x12;
        frame[3] = 0x34;
        frame[9] = 119;
        CHECK(mems_manager_transient_parse_data80(
                  frame, sizeof(frame), &rpm, &battery) &&
              rpm == 0x1234 && battery == 119);
        CHECK(!mems_manager_transient_parse_data80(
                   frame, 28, &rpm, &battery));

        CHECK(mems_manager_transient_parse_word_reply(
                  goodWord, sizeof(goodWord), 0x40, &word) &&
              word == 0x5207);
        CHECK(!mems_manager_transient_parse_word_reply(
                   badWord, sizeof(badWord), 0x40, &word));
        /* Pure parsing cannot send any commands. */
    }

    {
        uint8_t a[255],b[255];
        mems_legacy_measurements decoded;
        for(unsigned n=0;n<=255;++n){
            memset(a,0xA7,sizeof(a));a[0]=(uint8_t)n;
            memset(b,0x5C,sizeof(b));b[0]=(uint8_t)n;
            if(!n){CHECK(!mems_manager_rosco_decode_partial(a,0,b,0,&decoded));continue;}
            CHECK(mems_manager_rosco_decode_partial(a,n,b,n,&decoded));
            CHECK(decoded.present[offsetof(mems_data,coolant_temp)]==(n>offsetof(mems_data_frame_80,coolant_temp)));
            if(n>offsetof(mems_data_frame_80,coolant_temp))CHECK(decoded.data.coolant_temp==0xA7);
            CHECK(decoded.present[offsetof(mems_data,ambient_temp)]==(n>offsetof(mems_data_frame_80,ambient_temp)));
            if(n>offsetof(mems_data_frame_80,ambient_temp))CHECK(decoded.data.ambient_temp==0xA7);
            CHECK(decoded.present[offsetof(mems_data,intake_air_temp)]==(n>offsetof(mems_data_frame_80,intake_air_temp)));
            if(n>offsetof(mems_data_frame_80,intake_air_temp))CHECK(decoded.data.intake_air_temp==0xA7);
            CHECK(decoded.present[offsetof(mems_data,fuel_temp)]==(n>offsetof(mems_data_frame_80,fuel_temp)));
            if(n>offsetof(mems_data_frame_80,fuel_temp))CHECK(decoded.data.fuel_temp==0xA7);
            CHECK(decoded.present[offsetof(mems_data,map_kpa)]==(n>offsetof(mems_data_frame_80,map_kpa)));
            if(n>offsetof(mems_data_frame_80,map_kpa))CHECK(decoded.data.map_kpa==0xA7);
            CHECK(decoded.present[offsetof(mems_data,battery_voltage)]==(n>offsetof(mems_data_frame_80,battery_voltage)));
            if(n>offsetof(mems_data_frame_80,battery_voltage))CHECK(decoded.data.battery_voltage==0xA7);
            CHECK(decoded.present[offsetof(mems_data,throttle_pot)]==(n>offsetof(mems_data_frame_80,throttle_pot)));
            if(n>offsetof(mems_data_frame_80,throttle_pot))CHECK(decoded.data.throttle_pot==0xA7);
            CHECK(decoded.present[offsetof(mems_data,idle_switch)]==(n>offsetof(mems_data_frame_80,idle_switch)));
            if(n>offsetof(mems_data_frame_80,idle_switch))CHECK(decoded.data.idle_switch==0xA7);
            CHECK(decoded.present[offsetof(mems_data,uk1)]==(n>offsetof(mems_data_frame_80,uk1)));
            if(n>offsetof(mems_data_frame_80,uk1))CHECK(decoded.data.uk1==0xA7);
            CHECK(decoded.present[offsetof(mems_data,park_neutral_switch)]==(n>offsetof(mems_data_frame_80,park_neutral_switch)));
            if(n>offsetof(mems_data_frame_80,park_neutral_switch))CHECK(decoded.data.park_neutral_switch==0xA7);
            CHECK(decoded.present[offsetof(mems_data,idle_set_point)]==(n>offsetof(mems_data_frame_80,idle_set_point)));
            if(n>offsetof(mems_data_frame_80,idle_set_point))CHECK(decoded.data.idle_set_point==0xA7);
            CHECK(decoded.present[offsetof(mems_data,idle_hot)]==(n>offsetof(mems_data_frame_80,idle_hot)));
            if(n>offsetof(mems_data_frame_80,idle_hot))CHECK(decoded.data.idle_hot==0xA7);
            CHECK(decoded.present[offsetof(mems_data,uk2)]==(n>offsetof(mems_data_frame_80,uk2)));
            if(n>offsetof(mems_data_frame_80,uk2))CHECK(decoded.data.uk2==0xA7);
            CHECK(decoded.present[offsetof(mems_data,iac_position)]==(n>offsetof(mems_data_frame_80,iac_position)));
            if(n>offsetof(mems_data_frame_80,iac_position))CHECK(decoded.data.iac_position==0xA7);
            CHECK(decoded.present[offsetof(mems_data,ignition_advance_offset)]==(n>offsetof(mems_data_frame_80,ignition_advance_offset)));
            if(n>offsetof(mems_data_frame_80,ignition_advance_offset))CHECK(decoded.data.ignition_advance_offset==0xA7);
            CHECK(decoded.present[offsetof(mems_data,ignition_advance)]==(n>offsetof(mems_data_frame_80,ignition_advance)));
            if(n>offsetof(mems_data_frame_80,ignition_advance))CHECK(decoded.data.ignition_advance==0xA7);
            CHECK(decoded.present[offsetof(mems_data,uk3)]==(n>offsetof(mems_data_frame_80,uk3)));
            if(n>offsetof(mems_data_frame_80,uk3))CHECK(decoded.data.uk3==0xA7);
            CHECK(decoded.present[offsetof(mems_data,uk4)]==(n>offsetof(mems_data_frame_80,uk4)));
            if(n>offsetof(mems_data_frame_80,uk4))CHECK(decoded.data.uk4==0xA7);
            CHECK(decoded.present[offsetof(mems_data,uk5)]==(n>offsetof(mems_data_frame_80,uk5)));
            if(n>offsetof(mems_data_frame_80,uk5))CHECK(decoded.data.uk5==0xA7);
            CHECK(decoded.present[offsetof(mems_data,ignition_switch)]==(n>offsetof(mems_data_frame_7d,ignition_switch)));
            if(n>offsetof(mems_data_frame_7d,ignition_switch))CHECK(decoded.data.ignition_switch==0x5C);
            CHECK(decoded.present[offsetof(mems_data,throttle_angle)]==(n>offsetof(mems_data_frame_7d,throttle_angle)));
            if(n>offsetof(mems_data_frame_7d,throttle_angle))CHECK(decoded.data.throttle_angle==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk6)]==(n>offsetof(mems_data_frame_7d,uk6)));
            if(n>offsetof(mems_data_frame_7d,uk6))CHECK(decoded.data.uk6==0x5C);
            CHECK(decoded.present[offsetof(mems_data,air_fuel_ratio)]==(n>offsetof(mems_data_frame_7d,air_fuel_ratio)));
            if(n>offsetof(mems_data_frame_7d,air_fuel_ratio))CHECK(decoded.data.air_fuel_ratio==0x5C);
            CHECK(decoded.present[offsetof(mems_data,dtc2)]==(n>offsetof(mems_data_frame_7d,fault_code0)));
            if(n>offsetof(mems_data_frame_7d,fault_code0))CHECK(decoded.data.dtc2==0x5C);
            CHECK(decoded.present[offsetof(mems_data,lambda_voltage)]==(n>offsetof(mems_data_frame_7d,lambda_voltage)));
            if(n>offsetof(mems_data_frame_7d,lambda_voltage))CHECK(decoded.data.lambda_voltage==0x5C);
            CHECK(decoded.present[offsetof(mems_data,lambda_sensor_frequency)]==(n>offsetof(mems_data_frame_7d,lambda_sensor_frequency)));
            if(n>offsetof(mems_data_frame_7d,lambda_sensor_frequency))CHECK(decoded.data.lambda_sensor_frequency==0x5C);
            CHECK(decoded.present[offsetof(mems_data,lambda_sensor_dutycycle)]==(n>offsetof(mems_data_frame_7d,lambda_sensor_dutycycle)));
            if(n>offsetof(mems_data_frame_7d,lambda_sensor_dutycycle))CHECK(decoded.data.lambda_sensor_dutycycle==0x5C);
            CHECK(decoded.present[offsetof(mems_data,lambda_sensor_status)]==(n>offsetof(mems_data_frame_7d,lambda_sensor_status)));
            if(n>offsetof(mems_data_frame_7d,lambda_sensor_status))CHECK(decoded.data.lambda_sensor_status==0x5C);
            CHECK(decoded.present[offsetof(mems_data,closed_loop)]==(n>offsetof(mems_data_frame_7d,closed_loop)));
            if(n>offsetof(mems_data_frame_7d,closed_loop))CHECK(decoded.data.closed_loop==0x5C);
            CHECK(decoded.present[offsetof(mems_data,long_term_fuel_trim)]==(n>offsetof(mems_data_frame_7d,long_term_fuel_trim)));
            if(n>offsetof(mems_data_frame_7d,long_term_fuel_trim))CHECK(decoded.data.long_term_fuel_trim==0x5C);
            CHECK(decoded.present[offsetof(mems_data,short_term_fuel_trim)]==(n>offsetof(mems_data_frame_7d,short_term_fuel_trim)));
            if(n>offsetof(mems_data_frame_7d,short_term_fuel_trim))CHECK(decoded.data.short_term_fuel_trim==0x5C);
            CHECK(decoded.present[offsetof(mems_data,carbon_canister_dutycycle)]==(n>offsetof(mems_data_frame_7d,carbon_canister_dutycycle)));
            if(n>offsetof(mems_data_frame_7d,carbon_canister_dutycycle))CHECK(decoded.data.carbon_canister_dutycycle==0x5C);
            CHECK(decoded.present[offsetof(mems_data,dtc3)]==(n>offsetof(mems_data_frame_7d,fault_code1)));
            if(n>offsetof(mems_data_frame_7d,fault_code1))CHECK(decoded.data.dtc3==0x5C);
            CHECK(decoded.present[offsetof(mems_data,idle_base_pos)]==(n>offsetof(mems_data_frame_7d,idle_base_pos)));
            if(n>offsetof(mems_data_frame_7d,idle_base_pos))CHECK(decoded.data.idle_base_pos==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk7)]==(n>offsetof(mems_data_frame_7d,uk7)));
            if(n>offsetof(mems_data_frame_7d,uk7))CHECK(decoded.data.uk7==0x5C);
            CHECK(decoded.present[offsetof(mems_data,dtc4)]==(n>offsetof(mems_data_frame_7d,uk8)));
            if(n>offsetof(mems_data_frame_7d,uk8))CHECK(decoded.data.dtc4==0x5C);
            CHECK(decoded.present[offsetof(mems_data,ignition_advance2)]==(n>offsetof(mems_data_frame_7d,ignition_advance2)));
            if(n>offsetof(mems_data_frame_7d,ignition_advance2))CHECK(decoded.data.ignition_advance2==0x5C);
            CHECK(decoded.present[offsetof(mems_data,idle_speed_offset)]==(n>offsetof(mems_data_frame_7d,uk9)));
            if(n>offsetof(mems_data_frame_7d,uk9))CHECK(decoded.data.idle_speed_offset==0x5C);
            CHECK(decoded.present[offsetof(mems_data,idle_error2)]==(n>offsetof(mems_data_frame_7d,idle_error2)));
            if(n>offsetof(mems_data_frame_7d,idle_error2))CHECK(decoded.data.idle_error2==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk10)]==(n>offsetof(mems_data_frame_7d,uk10)));
            if(n>offsetof(mems_data_frame_7d,uk10))CHECK(decoded.data.uk10==0x5C);
            CHECK(decoded.present[offsetof(mems_data,dtc5)]==(n>offsetof(mems_data_frame_7d,fault_code4)));
            if(n>offsetof(mems_data_frame_7d,fault_code4))CHECK(decoded.data.dtc5==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk11)]==(n>offsetof(mems_data_frame_7d,uk11)));
            if(n>offsetof(mems_data_frame_7d,uk11))CHECK(decoded.data.uk11==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk12)]==(n>offsetof(mems_data_frame_7d,uk12)));
            if(n>offsetof(mems_data_frame_7d,uk12))CHECK(decoded.data.uk12==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk13)]==(n>offsetof(mems_data_frame_7d,uk13)));
            if(n>offsetof(mems_data_frame_7d,uk13))CHECK(decoded.data.uk13==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk14)]==(n>offsetof(mems_data_frame_7d,uk14)));
            if(n>offsetof(mems_data_frame_7d,uk14))CHECK(decoded.data.uk14==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk15)]==(n>offsetof(mems_data_frame_7d,uk15)));
            if(n>offsetof(mems_data_frame_7d,uk15))CHECK(decoded.data.uk15==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk16)]==(n>offsetof(mems_data_frame_7d,uk16)));
            if(n>offsetof(mems_data_frame_7d,uk16))CHECK(decoded.data.uk16==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk1A)]==(n>offsetof(mems_data_frame_7d,uk1A)));
            if(n>offsetof(mems_data_frame_7d,uk1A))CHECK(decoded.data.uk1A==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk1B)]==(n>offsetof(mems_data_frame_7d,uk1B)));
            if(n>offsetof(mems_data_frame_7d,uk1B))CHECK(decoded.data.uk1B==0x5C);
            CHECK(decoded.present[offsetof(mems_data,uk1C)]==(n>offsetof(mems_data_frame_7d,uk1C)));
            if(n>offsetof(mems_data_frame_7d,uk1C))CHECK(decoded.data.uk1C==0x5C);
            CHECK(decoded.present[offsetof(mems_data,dtc0)]==(n>offsetof(mems_data_frame_80,dtc0)));
            if(n>offsetof(mems_data_frame_80,dtc0))CHECK(decoded.data.dtc0==0xA7);
            CHECK(decoded.present[offsetof(mems_data,dtc1)]==(n>offsetof(mems_data_frame_80,dtc1)));
            if(n>offsetof(mems_data_frame_80,dtc1))CHECK(decoded.data.dtc1==0xA7);
            CHECK(decoded.present[offsetof(mems_data,engine_rpm)]==(n>offsetof(mems_data_frame_80,engine_rpm_lo)));
            if(n>offsetof(mems_data_frame_80,engine_rpm_lo))CHECK(decoded.data.engine_rpm==0xA7A7);
            CHECK(decoded.present[offsetof(mems_data,idle_error)]==(n>offsetof(mems_data_frame_80,idle_error_lo)));
            if(n>offsetof(mems_data_frame_80,idle_error_lo))CHECK(decoded.data.idle_error==0xA7A7);
            CHECK(decoded.present[offsetof(mems_data,coil_time)]==(n>offsetof(mems_data_frame_80,coil_time_lo)));
            if(n>offsetof(mems_data_frame_80,coil_time_lo))CHECK(decoded.data.coil_time==0xA7A7);
            CHECK(decoded.present[offsetof(mems_data,fault_codes)]==(n>offsetof(mems_data_frame_80,dtc1)));
            if(n>offsetof(mems_data_frame_80,dtc1))CHECK(decoded.data.fault_codes==15u);
        }
        a[0]=28;b[0]=31;
        CHECK(mems_manager_rosco_decode_partial(a,28,b,32,&decoded));
        CHECK(decoded.present[offsetof(mems_data,engine_rpm)]&&!decoded.present[offsetof(mems_data,ignition_switch)]);
        CHECK(mems_manager_rosco_decode_partial(a,27,b,31,&decoded));
        CHECK(!decoded.present[offsetof(mems_data,engine_rpm)]&&decoded.present[offsetof(mems_data,ignition_switch)]);
        for(unsigned mode=0;mode<3;++mode){
            mems_raw_frames raw;
            mock_reset();g.local_echo=mode==2;g.custom_frame=true;g.custom_length=1;
            CHECK(mems_manager_rosco_read_partial(&info,mode!=0,mode==2,&raw,&decoded));
            CHECK(raw.frame80[0]==1&&raw.frame7d[0]==1);
            for(size_t j=0;j<sizeof(decoded.present);++j)CHECK(!decoded.present[j]);
        }
    }

    if (failures) {
        fprintf(stderr, "SIMULATED_SERIAL_CONTRACT_FAIL: %d failed checks\n", failures);
        return 1;
    }
    printf("SIMULATED_SERIAL_CONTRACT_PASS: 20 historical setting/actuator commands + 2 additive; "
           "9 clear/reset/save/heartbeat commands; normal & K-Line handshake, frame lengths, "
           "partial reads, IAC, family routing, firmware-neutral frame parsing and negative responses\n");
    return 0;
}
