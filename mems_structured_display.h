#pragma once
// Shared display metadata for decoded MEMS 2J and 3 packets.
// The actual values and their raw words remain in the protocol decoder.
namespace MemsStructuredDisplay {
struct Field {
  const char *key; int label; const char *unit; const char *packet; const char *rawLabel;
  constexpr Field(const char *k,int l,const char *u,const char *p=nullptr,const char *rawName=nullptr)
    :key(k),label(l),unit(u),packet(p),rawLabel(rawName){}
};
struct List { const Field *rows; int count; };
inline List fields(bool is3)
{
  static const Field fields2J[]={
    {"rpm",29120,"tr/min","61/09"},
    {"coolant_c",29121,"°C","61/01"},
    {"intake_c",29122,"°C","61/03"},
    {"oil_c",29123,"°C","61/02"},
    {"map_kpa",29124,"kPa","61/07"},
    {"throttle_deg",29125,"°","61/08"},
    {"battery_v",29126,"V","61/10"},
    {"lambda_feedback_percent",29127,"%","61/0A"},
    {"lambda_voltage_v",29128,"V","61/0A","fb_o2s_volts[1]"},
    {"fuel_temp_c",29129,"°C","61/05","ms_fuel_rail_temp"},
    {"idle_steps",29130,"","61/12"},
    {"idle_target_correction_rpm",29131,"tr/min","61/3A","dg_eng_spd_sp_ofst"},
    {"ignition_correction_deg",29132,"°","61/3A","dg_ign_ofst"},
    {"rpm_error",29133,"tr/min","61/21"},
    {"speed_raw",29134,"","61/0D"},
    {"coil1_ms",29135,"ms","61/0B","mc_ign_charge_time[1]"},
    {"coil2_ms",29136,"ms","61/0B","mc_ign_charge_time[2]"},
    // Calculated internal slots, not a count of physical injectors.
    {"injection_calculated1_ms",29137,"ms","61/0C","sf_pw_final[1]"},
    {"injection_calculated2_ms",29138,"ms","61/0C","sf_pw_final[2]"},
    {"injection_calculated3_ms",29139,"ms","61/0C","sf_pw_final[3]"},
    {"injection_calculated4_ms",29140,"ms","61/0C","sf_pw_final[4]"},
    {"ignition_on",29141,"0/1","61/0F"},
    {"throttle_closed",29142,"0/1","61/0F"},
    {"ac_requested",29143,"0/1","61/0F"},
    {"primary_sync",29144,"0/1","61/11"},
    {"secondary_sync",29145,"0/1","61/11"},
    {"closed_loop",29146,"0/1","61/13"},
    {"cam_raw",29147,"","61/25"},
    {"faults_raw",29148,"","61/19"},
    {"DATA_00_RAW",29149,"","61/00"},
    {"DATA_06_RAW",29150,"","61/06"}
  };
  static const Field fields3[]={
    {"rpm",29120,"tr/min","61/06"},
    {"coolant_c",29121,"°C","61/00"},
    {"oil_c",29123,"°C","61/00"},
    {"intake_c",29122,"°C","61/00"},
    {"map_kpa",29124,"kPa","61/06"},
    {"throttle_mv",29151,"mV","61/06"},
    {"lambda_feedback_percent",29127,"%","61/0A"},
    {"lambda_mv",29152,"mV","61/0A"},
    {"coil1_us",29153,"µs","61/0B"},
    {"coil2_us",29154,"µs","61/0B"},
    {"rpm_deviation_raw",29155,"","61/21"},
    {"faults_raw",29148,"","58"}
  };
  return is3?List{fields3,int(sizeof(fields3)/sizeof(fields3[0]))}:
             List{fields2J,int(sizeof(fields2J)/sizeof(fields2J[0]))};
}
}
