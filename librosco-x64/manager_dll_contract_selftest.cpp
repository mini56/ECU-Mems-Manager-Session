/* Current Manager 264 public header, not obsolete Session 205. */
#include "reference-session264/rosco.h"
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <cstdio>

static_assert(sizeof(mems_data_frame_80)==28, "Manager frame80 ABI mismatch");
static_assert(sizeof(mems_data_frame_7d)==32, "Manager frame7d ABI mismatch");
static_assert(sizeof(mems_data)==60, "Manager data ABI mismatch");
static_assert(sizeof(mems_info)==16, "Manager 64-bit handles ABI mismatch");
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
                  #name " Manager-declared function signature changed")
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
VERIFY_CPP_ABI(mems_read_serial,Serial);
VERIFY_CPP_ABI(mems_write_serial,Serial);
VERIFY_CPP_ABI(temperature_value_to_degrees_f,Temperature);
VERIFY_CPP_ABI(mems_save,InfoBool);
VERIFY_CPP_ABI(mems_reset_emi,InfoBool);
VERIFY_CPP_ABI(mems_reset_ECU_rosco45,InfoBool);
static_assert(sizeof(mems_raw_frames)==510,"Raw frame ABI mismatch");

using AdditionalSignature0=bool (*)(mems_info*);
VERIFY_CPP_ABI(mems_lock,AdditionalSignature0);
using AdditionalSignature1=void (*)(mems_info*);
VERIFY_CPP_ABI(mems_unlock,AdditionalSignature1);
using AdditionalSignature2=bool (*)(mems_info*,const char*);
VERIFY_CPP_ABI(mems_openserial,AdditionalSignature2);
using AdditionalSignature3=bool (*)(mems_info*,uint8_t);
VERIFY_CPP_ABI(mems_send_command,AdditionalSignature3);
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
    std::puts("MANAGER_264_DLL_HEADER_PASS: structs, reset byte mapping, signatures and selected linked calls");
    return 0;
}
