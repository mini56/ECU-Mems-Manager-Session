/* Exact build 322 headers pinned from the current program revision. */
#ifdef TEST_DLL_OWN_HEADER
#include "rosco.h"
#elif defined(TEST_PROGRAM_HEADER)
#include "reference-session322/program_rosco.h"
#else
#include "reference-session322/rosco.h"
#endif
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <cstdio>

static_assert(sizeof(mems_data_frame_80)==28, "Manager frame80 ABI mismatch");
static_assert(sizeof(mems_data_frame_7d)==32, "Manager frame7d ABI mismatch");
static_assert(sizeof(mems_data)==60, "Manager data ABI mismatch");
#if defined(_WIN64)
static_assert(sizeof(mems_info)==16, "Manager 64-bit handles ABI mismatch");
#else
static_assert(sizeof(mems_info)==8, "32-bit handles ABI mismatch");
#endif
static_assert(offsetof(mems_info,mutex)==sizeof(HANDLE), "Session mutex offset mismatch");
static_assert(offsetof(mems_data, engine_rpm)==0, "RPM offset mismatch");
static_assert(offsetof(mems_data, fault_codes)==12, "DTC bits offset mismatch");
static_assert(offsetof(mems_data, iac_position)==16, "IAC offset mismatch");
static_assert(offsetof(mems_data, dtc0)==58, "DTC0 offset mismatch");
static_assert(offsetof(mems_data, dtc1)==59, "DTC1 offset mismatch");
static_assert(MEMS_ResetECU==0xFA, "Manager ECU action expects FA");
static_assert(MEMS_ResetAdj==0x0F, "Manager adjustments action expects 0F");
static_assert(MEMS_ClearFaults==0xCC, "Manager clear DTC expects CC");

#define VERIFY_CPP_ABI(name,sig) \
    static_assert(std::is_same<decltype(&name),sig>::value, \
                  #name " Manager-declared function signature changed"); \
    static bool link_##name() { sig volatile address = &name; return address != nullptr; }
using InfoVoid=void (*)(mems_info*);
using InfoBool=bool (*)(mems_info*);
using Connect=bool (*)(mems_info*,const char*);
using IdOut=bool (*)(mems_info*,uint8_t*);
using Read=bool (*)(mems_info*,mems_data*);
using ManagerReadRawSig=bool (*)(mems_info*,mems_data_frame_80*,mems_data_frame_7d*);
using Iac=bool (*)(mems_info*,uint8_t);
using Actuator=bool (*)(mems_info*,actuator_cmd,uint8_t*);
using NameReply=bool (*)(mems_info*,uint8_t*);
using KlineCommand=bool (*)(mems_info*,uint8_t,bool,uint8_t*);
using KlineMove=bool (*)(mems_info*,uint8_t,bool);
using KlineId=bool (*)(mems_info*,uint8_t*,bool);
using KlineRead=bool (*)(mems_info*,mems_data*,bool);
using Version=librosco_version (*)(void);

VERIFY_CPP_ABI(mems_init,InfoVoid);
VERIFY_CPP_ABI(mems_init_link,IdOut);
VERIFY_CPP_ABI(mems_cleanup,InfoVoid);
VERIFY_CPP_ABI(mems_connect,Connect);
VERIFY_CPP_ABI(mems_disconnect,InfoVoid);
VERIFY_CPP_ABI(mems_is_connected,InfoBool);
VERIFY_CPP_ABI(mems_read_raw,ManagerReadRawSig);
VERIFY_CPP_ABI(mems_read,Read);
VERIFY_CPP_ABI(mems_command_kline19,KlineCommand);
VERIFY_CPP_ABI(mems_move_iac_kline19,KlineMove);
VERIFY_CPP_ABI(mems_init_link_kline19,KlineId);
VERIFY_CPP_ABI(mems_read_kline19,KlineRead);
VERIFY_CPP_ABI(mems_read_iac_position,IdOut);
VERIFY_CPP_ABI(mems_move_iac,Iac);
VERIFY_CPP_ABI(mems_test_actuator,Actuator);
VERIFY_CPP_ABI(mems_clear_faults,InfoBool);
VERIFY_CPP_ABI(mems_reset_ECU,InfoBool);
VERIFY_CPP_ABI(mems_reset_adjustments,InfoBool);
VERIFY_CPP_ABI(mems_heartbeat,InfoBool);
VERIFY_CPP_ABI(mems_fuel_trim_plus,NameReply);
VERIFY_CPP_ABI(mems_fuel_trim_minus,NameReply);
VERIFY_CPP_ABI(mems_idle_decay_plus,NameReply);
VERIFY_CPP_ABI(mems_idle_decay_minus,NameReply);
VERIFY_CPP_ABI(mems_idle_speed_plus,NameReply);
VERIFY_CPP_ABI(mems_idle_speed_minus,NameReply);
VERIFY_CPP_ABI(mems_ignition_advance_plus,NameReply);
VERIFY_CPP_ABI(mems_ignition_advance_minus,NameReply);
VERIFY_CPP_ABI(mems_Purge_Valve_On,NameReply);
VERIFY_CPP_ABI(mems_Purge_Valve_Off,NameReply);
VERIFY_CPP_ABI(mems_O2Heater_On,NameReply);
VERIFY_CPP_ABI(mems_O2Heater_Off,NameReply);
VERIFY_CPP_ABI(mems_Fan1_On,NameReply);
VERIFY_CPP_ABI(mems_Fan1_Off,NameReply);
VERIFY_CPP_ABI(mems_Fan2_On,NameReply);
VERIFY_CPP_ABI(mems_Fan2_Off,NameReply);
VERIFY_CPP_ABI(mems_Boost_Valve_On,NameReply);
VERIFY_CPP_ABI(mems_Boost_Valve_Off,NameReply);
VERIFY_CPP_ABI(mems_get_lib_version,Version);

using RawFrames=bool (*)(mems_info*,bool,bool,mems_raw_frames*);
using Serial= int16_t (*)(mems_info*,uint8_t*,uint16_t);
using Temperature=int16_t (*)(uint8_t);
VERIFY_CPP_ABI(mems_read_frames,RawFrames);
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_read_serial,Serial);
#endif
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_write_serial,Serial);
#endif
VERIFY_CPP_ABI(temperature_value_to_degrees_f,Temperature);
VERIFY_CPP_ABI(mems_save,InfoBool);
VERIFY_CPP_ABI(mems_reset_emi,InfoBool);
VERIFY_CPP_ABI(mems_reset_ECU_rosco45,InfoBool);
static_assert(sizeof(mems_raw_frames)==510,"Raw frame ABI mismatch");

using AdditionalSignature0=bool (*)(mems_info*);
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_lock,AdditionalSignature0);
#endif
using AdditionalSignature1=void (*)(mems_info*);
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_unlock,AdditionalSignature1);
#endif
using AdditionalSignature2=bool (*)(mems_info*,const char*);
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_openserial,AdditionalSignature2);
#endif
using AdditionalSignature3=bool (*)(mems_info*,uint8_t);
#ifndef TEST_PROGRAM_HEADER
VERIFY_CPP_ABI(mems_send_command,AdditionalSignature3);
#endif
using AdditionalSignature4=bool (*)(mems_info*,uint8_t*);
VERIFY_CPP_ABI(mems_CloseIAC,AdditionalSignature4);
using AdditionalSignature5=bool (*)(mems_info*,uint8_t*);
VERIFY_CPP_ABI(mems_OpenIAC,AdditionalSignature5);
using AdditionalSignature6=bool (*)(mems_info*);
VERIFY_CPP_ABI(mems_Save,AdditionalSignature6);
using AdditionalSignature7=bool (*)(mems_info*);
VERIFY_CPP_ABI(mems_reset_ADJ,AdditionalSignature7);
using AdditionalSignature8=bool (*)(mems_info*);
VERIFY_CPP_ABI(mems_reset_EMI,AdditionalSignature8);

int main()
{
    /* Actual linker references: 54 internal ABI or 48 program-header exports. No ECU calls. */
    if(!link_mems_init())return 1;
    if(!link_mems_init_link())return 1;
    if(!link_mems_cleanup())return 1;
    if(!link_mems_connect())return 1;
    if(!link_mems_disconnect())return 1;
    if(!link_mems_is_connected())return 1;
    if(!link_mems_read_raw())return 1;
    if(!link_mems_read())return 1;
    if(!link_mems_command_kline19())return 1;
    if(!link_mems_move_iac_kline19())return 1;
    if(!link_mems_init_link_kline19())return 1;
    if(!link_mems_read_kline19())return 1;
    if(!link_mems_read_iac_position())return 1;
    if(!link_mems_move_iac())return 1;
    if(!link_mems_test_actuator())return 1;
    if(!link_mems_clear_faults())return 1;
    if(!link_mems_reset_ECU())return 1;
    if(!link_mems_reset_adjustments())return 1;
    if(!link_mems_heartbeat())return 1;
    if(!link_mems_fuel_trim_plus())return 1;
    if(!link_mems_fuel_trim_minus())return 1;
    if(!link_mems_idle_decay_plus())return 1;
    if(!link_mems_idle_decay_minus())return 1;
    if(!link_mems_idle_speed_plus())return 1;
    if(!link_mems_idle_speed_minus())return 1;
    if(!link_mems_ignition_advance_plus())return 1;
    if(!link_mems_ignition_advance_minus())return 1;
    if(!link_mems_Purge_Valve_On())return 1;
    if(!link_mems_Purge_Valve_Off())return 1;
    if(!link_mems_O2Heater_On())return 1;
    if(!link_mems_O2Heater_Off())return 1;
    if(!link_mems_Fan1_On())return 1;
    if(!link_mems_Fan1_Off())return 1;
    if(!link_mems_Fan2_On())return 1;
    if(!link_mems_Fan2_Off())return 1;
    if(!link_mems_Boost_Valve_On())return 1;
    if(!link_mems_Boost_Valve_Off())return 1;
    if(!link_mems_get_lib_version())return 1;
    if(!link_mems_read_frames())return 1;
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_read_serial())return 1;
#endif
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_write_serial())return 1;
#endif
    if(!link_temperature_value_to_degrees_f())return 1;
    if(!link_mems_save())return 1;
    if(!link_mems_reset_emi())return 1;
    if(!link_mems_reset_ECU_rosco45())return 1;
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_lock())return 1;
#endif
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_unlock())return 1;
#endif
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_openserial())return 1;
#endif
#ifndef TEST_PROGRAM_HEADER
    if(!link_mems_send_command())return 1;
#endif
    if(!link_mems_CloseIAC())return 1;
    if(!link_mems_OpenIAC())return 1;
    if(!link_mems_Save())return 1;
    if(!link_mems_reset_ADJ())return 1;
    if(!link_mems_reset_EMI())return 1;
    const librosco_version ver=mems_get_lib_version();
    if(ver.major!=3 || ver.minor!=0 || ver.patch!=0) {
        std::fprintf(stderr,"Manager DLL version mismatch\n");
        return 1;
    }
    /* Actual linked calls, no serial hardware. */
    if(temperature_value_to_degrees_f(0)!=-67 ||
       mems_read_frames(nullptr,false,false,nullptr) ||
       mems_save(nullptr) || mems_reset_emi(nullptr) ||
       mems_reset_ECU_rosco45(nullptr))return 1;
#if defined(_WIN64)
    std::puts("BUILD_322_DLL_HEADER_PASS: structs, reset byte mapping, signatures and selected linked calls");
#else
    std::puts("X86_CURRENT_HEADER_PASS: structs, reset byte mapping, signatures and selected linked calls; not historical binary qualification");
#endif
    return 0;
}
