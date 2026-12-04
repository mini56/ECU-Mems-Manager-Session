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
// Additional decoded 2J fields, distinct from physical injector count.
inline List additional2JFields(){
  static const Field rows[]={
    {"coolant_acquired_c",0,"°C","61/00","Température liquide acquise"},
    {"oil_acquired_c",0,"°C","61/00","Température huile acquise"},
    {"intake_acquired_c",0,"°C","61/00","Température admission acquise"},
    {"ambient_c",0,"°C","61/04","Température extérieure traitée"},
    {"ambient_acquired_c",0,"°C","61/00","Température extérieure acquise"},
    {"fuel_acquired_c",0,"°C","61/00","Température carburant acquise"},
    {"map_acquired_kpa",0,"kPa","61/06","Pression collecteur acquise"},
    {"throttle_voltage_v",0,"V","61/06","Tension potentiomètre papillon"},
    {"battery_acquired_v",0,"V","61/10","Tension batterie acquise"},
    {"lambda_acquired_v",0,"V","61/0A","Tension lambda acquise"},
    {"lambda2_acquired_v",0,"V","61/0A","Tension entrée lambda 2 acquise"},
    {"lambda_other_correction_percent",0,"%","61/0A","Correction lambda complémentaire"},
    {"coil3_ms",0,"ms","61/0B","Temps de charge bobine 3"},
    {"ignition_calculated1_deg",0,"°","61/0B","Angle d'allumage calculé 1"},
    {"ignition_calculated2_deg",0,"°","61/0B","Angle d'allumage calculé 2"},
    {"ignition_calculated3_deg",0,"°","61/0B","Angle d'allumage calculé 3"},
    {"ignition_calculated4_deg",0,"°","61/0B","Angle d'allumage calculé 4"},
    {"ignition_calculated5_deg",0,"°","61/0B","Angle d'allumage calculé 5"},
    {"ignition_calculated6_deg",0,"°","61/0B","Angle d'allumage calculé 6"},
    {"injection_interval_deg",0,"°","61/0C","Intervalle d'injection"},
    {"injection_calculated5_ms",0,"ms","61/0C","Durée d'injection calculée 5"},
    {"injection_calculated6_ms",0,"ms","61/0C","Durée d'injection calculée 6"},
    {"injection_deadtime_ms",0,"ms","61/0C","Temps mort d'injection"},
    {"cam_position",0,"","61/11","Position arbre à cames"},
    {"crank_position_deg",0,"°","61/11","Position vilebrequin"},
    {"purge_requested_percent",0,"%","61/16","Rapport cyclique purge demandé"},
    {"purge_diag_v",0,"V","61/35","Tension diagnostic purge"},
    {"vis1_diag_v",0,"V","61/35","Tension diagnostic VIS 1"},
    {"injection_adaptation_us",0,"µs","61/3A","Adaptation injection 1"},
    {"injection_adaptation2_us",0,"µs","61/3A","Adaptation injection 2"},
    {"engine_status_raw",0,"","61/14","État moteur (brut)"},
    {"output_status_raw",0,"","61/15","État sorties (brut)"},
    {"output_request_extended_powerdown",0,"0/1","61/15","Maintien alimentation demandé"},
    {"output_request_fuel_pump",0,"0/1","61/15","Pompe à carburant demandée"},
    {"output_request_mil",0,"0/1","61/15","Voyant moteur demandé"},
    {"output_request_ac",0,"0/1","61/15","Climatisation demandée"},
    {"output_request_radiator_fan",0,"0/1","61/15","Ventilateur radiateur demandé"},
    {"output_request_auxiliary_fan",0,"0/1","61/15","Ventilateur auxiliaire demandé"},
    {"output_request_oxygen_heater1",0,"0/1","61/15","Chauffage lambda 1 demandé"},
    {"output_request_vis1",0,"0/1","61/15","Ouverture VIS 1 demandée"},
    {"output_request_vis2",0,"0/1","61/15","Ouverture VIS 2 demandée"},
    {"output_request_engine_bay_fan",0,"0/1","61/15","Ventilateur compartiment moteur demandé"},
    {"output_request_cruise_disable",0,"0/1","61/15","Désactivation régulateur demandée"},
    {"diagnostic_status_raw",0,"","61/18","État diagnostic (brut)"},
    {"features_raw",0,"","61/20","Configuration ECU (brut)"},
    {"service24_raw",0,"","61/24","61/24 (brut)"},
    {"injection_base1_ms",0,"ms","63","Injection de base 1"},
    {"injection_base2_ms",0,"ms","63","Injection de base 2"},
    {"injection_corrected1_ms",0,"ms","63","Injection corrigée 1"},
    {"injection_corrected2_ms",0,"ms","63","Injection corrigée 2"},
    {"injection_async_ms",0,"ms","63","Durée d'injection asynchrone"},
    {"injection_transient_percent",0,"%","63","Correction transitoire globale"},
    {"ignition_advance_deg",0,"°","63","Avance calculée à l'allumage"},
    {"ignition_base_advance_deg",0,"°","63","Avance de base à l'allumage"},
    {"injection_transient_state",0,"","63","État de correction transitoire"},
    {"injection_async_count",0,"","63","Compteur d'injections asynchrones"},
    {"injection_transient_throttle_percent",0,"%","63","Correction transitoire papillon"},
    {"injection_transient_map_fast_percent",0,"%","63","Correction transitoire pression rapide"},
    {"injection_transient_map_medium_percent",0,"%","63","Correction transitoire pression moyenne"},
    {"injection_transient_map_slow_percent",0,"%","63","Correction transitoire pression lente"},
    {"injection_async_filter_deg",0,"°","63","Angle papillon filtré pour injection asynchrone"},
    {"injection_minimum1_ms",0,"ms","63","Durée minimale interne injection 1"},
    {"injection_minimum2_ms",0,"ms","63","Durée minimale interne injection 2"},
    {"injection_electrical1_ms",0,"ms","63","Durée électrique calculée injection 1"},
    {"injection_cranking_base_ms",0,"ms","63","Injection de base au démarrage"},
    {"injection_cranking_battery_ms",0,"ms","63","Injection au démarrage corrigée batterie"},
    {"injection_cranking_decayed_ms",0,"ms","63","Injection de démarrage après décroissance"},
    {"ignition_base_or_idle_deg",0,"°","63","Avance de base ou de ralenti"},
    {"injection_async_state",0,"","63","État de commande injection asynchrone"},
    {"injection_cranking_remaining_ms",0,"ms","63","Durée interne restante injection au démarrage"},
    {"injection_transient_map_fast_gain",0,"","63","Gain transitoire pression rapide"},
    {"injection_transient_map_medium_gain",0,"","63","Gain transitoire pression moyenne"},
    {"injection_transient_map_slow_gain",0,"","63","Gain transitoire pression lente"},
    {"injection_async_fine_gain",0,"ms/°","63","Gain fin injection asynchrone"},
    {"sync_loss_logged",0,"0/1","61/11","Perte de synchronisation moteur mémorisée"},
    {"fuel_high_speed_cutoff",0,"0/1","61/14","Coupure carburant à haut régime"},
    {"lambda_feedback_bit1",0,"0/1","61/13","Second indicateur de régulation carburant"},
    {"lambda_fault1_present",0,"0/1","63","Défaut propre lambda banc 1 présent"},
    {"lambda_fault1_logged",0,"0/1","63","Défaut propre lambda banc 1 mémorisé"},
    {"lambda_fitted1",0,"0/1","63","Lambda banc 1 reconnue montée"},
    {"lambda_fault2_present",0,"0/1","63","Défaut propre lambda banc 2 présent"},
    {"lambda_fault2_logged",0,"0/1","63","Défaut propre lambda banc 2 mémorisé"},
    {"lambda_fitted2",0,"0/1","63","Lambda banc 2 reconnue montée"}
  };
  return List{rows,int(sizeof(rows)/sizeof(rows[0]))};
}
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
    {"lambda_voltage_v",29128,"V","61/0A","Tension lambda traitée"},
    {"fuel_temp_c",29129,"°C","61/05","Température carburant traitée"},
    {"idle_steps",29130,"","61/12"},
    {"idle_target_correction_rpm",29131,"tr/min","61/3A","Correction consigne ralenti"},
    {"ignition_correction_deg",29132,"°","61/3A","Correction allumage"},
    {"rpm_error",29133,"tr/min","61/21"},
    {"speed_raw",29134,"","61/0D"},
    {"coil1_ms",29135,"ms","61/0B","Temps de charge bobine 1"},
    {"coil2_ms",29136,"ms","61/0B","Temps de charge bobine 2"},
    // Calculated internal slots, not a count of physical injectors.
    {"injection_calculated1_ms",29137,"ms","61/0C","Durée d'injection calculée 1"},
    {"injection_calculated2_ms",29138,"ms","61/0C","Durée d'injection calculée 2"},
    {"injection_calculated3_ms",29139,"ms","61/0C","Durée d'injection calculée 3"},
    {"injection_calculated4_ms",29140,"ms","61/0C","Durée d'injection calculée 4"},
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
