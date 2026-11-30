# Reprise du chantier fonctionnel DLL — rapprochement des 84 propositions initiales
30/11/2026. Référence de planification : CHIFFRAGE_84_FONCTIONS_DLL_SESSION200_20261123.md. Code DLL compilé : b167b5c4a75117a16e27bb4ac4a11f225c671f3d. Manager Session 298 : 143e12f23c5ff203303914676ab8a838b909b18b, consulté en lecture seule.

Ce document n'est pas une réalisation de nouvelles fonctions. E = nom exact exporté (ne démontre pas la validation fonctionnelle intégrale) ; G = comportement identifié dans une autre fonction ou dans une séquence regroupée ; P = élément seulement partiel ou données brutes ; A = réalisation dédiée non identifiée, même si des primitives génériques existent. Le comptage des A est un inventaire des lignes du plan, non un objectif artificiel d'exports.

| Groupe | E | G | P | A |
|---|---:|---:|---:|---:|
| T | 15 | 0 | 0 | 0 |
| L | 0 | 0 | 3 | 6 |
| N | 0 | 5 | 0 | 1 |
| J | 5 | 5 | 2 | 0 |
| K | 5 | 5 | 0 | 0 |
| R | 7 | 0 | 0 | 0 |
| S | 2 | 3 | 3 | 3 |
| Q | 0 | 0 | 2 | 12 |
| Total | 34 | 18 | 10 | 22 |

| ID | Proposition d'origine | État | Constat |
|---|---|---|---|
| T01 | `mems_manager_list_serial_adapters` | E | mems_manager_list_serial_adapters |
| T02 | `mems_manager_get_adapter_details` | E | mems_manager_get_adapter_details |
| T03 | `mems_manager_detect_adapter_family` | E | mems_manager_detect_adapter_family |
| T04 | `mems_manager_auto_connect` | E | mems_manager_auto_connect |
| T05 | `mems_manager_get_session_identity` | E | mems_manager_get_session_identity |
| T06 | `mems_manager_get_session_family` | E | mems_manager_get_session_family |
| T07 | `mems_manager_get_session_capabilities` | E | mems_manager_get_session_capabilities |
| T08 | `mems_manager_disconnect_auto` | E | mems_manager_disconnect_auto |
| T09 | `mems_manager_cancel_current` | E | mems_manager_cancel_current |
| T10 | `mems_manager_set_session_timeouts` | E | mems_manager_set_session_timeouts |
| T11 | `mems_manager_get_session_timeouts` | E | mems_manager_get_session_timeouts |
| T12 | `mems_manager_get_transport_error` | E | mems_manager_get_transport_error |
| T13 | `mems_manager_get_next_trace_event` | E | mems_manager_get_next_trace_event |
| T14 | `mems_manager_clear_trace` | E | mems_manager_clear_trace |
| T15 | `mems_manager_get_response_timing` | E | mems_manager_get_response_timing |
| L01 | `mems_manager_rosco_read_d1` | P | parseur D1 brut sans transaction dédiée |
| L02 | `mems_manager_rosco_read_d2` | A | Pas de réalisation dédiée identifiée |
| L03 | `mems_manager_rosco_read_f0` | P | parse_mode_reply sans transaction dédiée |
| L04 | `mems_manager_rosco_read_adjustments` | A | Pas de réalisation dédiée identifiée |
| L05 | `mems_manager_rosco_get_unknown_raw` | P | mems_read_frames expose les octets; API dédiée non nécessaire à ce stade |
| L06 | `mems_manager_rosco_decode_variant_dtc` | A | Pas de réalisation dédiée identifiée |
| L07 | `mems_manager_rosco_timed_actuator` | A | Pas de réalisation dédiée identifiée |
| L08 | `mems_manager_rosco_test_fan3` | A | Pas de réalisation dédiée identifiée |
| L09 | `mems_manager_rosco_test_rpm_gauge` | A | Pas de réalisation dédiée identifiée |
| N01 | `mems_manager_mems19_slow_wakeup` | G | mems_manager_mems19_wakeup / wakeup_locked |
| N02 | `mems_manager_mems19_read_sync_keys` | G | receive_sync_keys dans wakeup_locked |
| N03 | `mems_manager_mems19_ack_keys` | G | WriteFile clé complémentée dans wakeup_locked |
| N04 | `mems_manager_mems19_detect_local_echo` | G | receive_address_confirmation + local_echo |
| N05 | `mems_manager_mems19_open_full_session` | G | mems_manager_mems19_connect_identify |
| N06 | `mems_manager_mems19_get_injection_profile` | A | Pas de réalisation dédiée identifiée |
| J01 | `mems_manager_mems2j_open_transport` | G | mems_manager_mems2j_connect / configure_port |
| J02 | `mems_manager_mems2j_fast_wakeup` | G | mems_manager_mems2j_connect / BREAK |
| J03 | `mems_manager_mems2j_start_diagnostic` | G | mems_manager_mems2j_connect / start_service |
| J04 | `mems_manager_mems2j_authenticate` | G | mems_manager_mems2j_connect / seed/key |
| J05 | `mems_manager_mems2j_keepalive` | E | mems_manager_mems2j_keepalive |
| J06 | `mems_manager_mems2j_read_measurement` | E | mems_manager_mems2j_read_measurement |
| J07 | `mems_manager_mems2j_read_cycle` | E | mems_manager_mems2j_read_cycle |
| J08 | `mems_manager_mems2j_read_faults` | E | mems_manager_mems2j_read_faults |
| J09 | `mems_manager_mems2j_decode_fault_states` | P | mems2j_fault_bit sans table complète par variante |
| J10 | `mems_manager_mems2j_clear_faults` | E | mems_manager_mems2j_clear_faults |
| J11 | `mems_manager_mems2j_transaction` | P | exchange interne + last_transaction; pas d'API générale de transaction |
| J12 | `mems_manager_mems2j_close_session` | G | mems_manager_mems2j_close |
| K01 | `mems_manager_mems3_open_transport` | G | mems_manager_mems3_connect / configure_port |
| K02 | `mems_manager_mems3_initialise` | G | mems_manager_mems3_connect / wake |
| K03 | `mems_manager_mems3_start_diagnostic` | G | mems_manager_mems3_connect / start_service |
| K04 | `mems_manager_mems3_authenticate` | G | mems_manager_mems3_connect / seed/key |
| K05 | `mems_manager_mems3_keepalive` | E | mems_manager_mems3_keepalive |
| K06 | `mems_manager_mems3_read_measurement` | E | mems_manager_mems3_read_measurement |
| K07 | `mems_manager_mems3_read_cycle` | E | mems_manager_mems3_read_cycle |
| K08 | `mems_manager_mems3_read_faults` | E | mems_manager_mems3_read_faults |
| K09 | `mems_manager_mems3_clear_faults` | E | mems_manager_mems3_clear_faults |
| K10 | `mems_manager_mems3_close_session` | G | mems_manager_mems3_close |
| R01 | `mems_manager_rc5_open_transport` | E | mems_manager_rc5_open_transport |
| R02 | `mems_manager_rc5_wakeup` | E | mems_manager_rc5_wakeup |
| R03 | `mems_manager_rc5_ping` | E | mems_manager_rc5_ping |
| R04 | `mems_manager_rc5_read_faults` | E | mems_manager_rc5_read_faults |
| R05 | `mems_manager_rc5_decode_fault_detail` | E | mems_manager_rc5_decode_fault_detail |
| R06 | `mems_manager_rc5_clear_faults` | E | mems_manager_rc5_clear_faults |
| R07 | `mems_manager_rc5_close_session` | E | mems_manager_rc5_close_session |
| S01 | `mems_manager_lucas5as_open_transport` | G | mems_manager_lucas5as_open_normal / configure_serial |
| S02 | `mems_manager_lucas5as_slow_wakeup` | G | mems_manager_lucas5as_open_normal / transmit_slow_address |
| S03 | `mems_manager_lucas5as_read_status` | E | mems_manager_lucas5as_read_status |
| S04 | `mems_manager_lucas5as_decode_status` | E | mems_manager_lucas5as_decode_status |
| S05 | `mems_manager_lucas5as_get_identity` | P | decode_status contient série/description brutes avec drapeaux de présence |
| S06 | `mems_manager_lucas5as_get_fob_state` | P | decode_status contient compteurs bruts; pas de qualification d'association |
| S07 | `mems_manager_lucas5as_pulse_output` | P | output_test_commands construit les octets sans les transmettre |
| S08 | `mems_manager_lucas5as_start_fob_learning` | A | Pas de réalisation dédiée identifiée |
| S09 | `mems_manager_lucas5as_stop_fob_learning` | A | Pas de réalisation dédiée identifiée |
| S10 | `mems_manager_lucas5as_get_learning_state` | A | Pas de réalisation dédiée identifiée |
| S11 | `mems_manager_lucas5as_close_session` | G | mems_manager_lucas5as_close |
| Q01 | `mems_manager_mode4_get_mode` | P | parse_mode_reply; pas de lecture live dédiée |
| Q02 | `mems_manager_mode4_enter` | A | Pas de réalisation dédiée identifiée |
| Q03 | `mems_manager_mode4_exit` | A | Pas de réalisation dédiée identifiée |
| Q04 | `mems_manager_mode4_select_bank` | A | Pas de réalisation dédiée identifiée |
| Q05 | `mems_manager_mode4_select_block` | A | Pas de réalisation dédiée identifiée |
| Q06 | `mems_manager_mode4_read_ram_byte` | A | Pas de réalisation dédiée identifiée |
| Q07 | `mems_manager_mode4_read_ram_word` | P | parse_word_reply; aucune transaction RAM complète |
| Q08 | `mems_manager_mode4_read_rom_byte` | A | Pas de réalisation dédiée identifiée |
| Q09 | `mems_manager_mode4_read_rom_block` | A | Pas de réalisation dédiée identifiée |
| Q10 | `mems_manager_mode4_read_rom_full` | A | Pas de réalisation dédiée identifiée |
| Q11 | `mems_manager_mode4_rom_checksum` | A | Pas de réalisation dédiée identifiée |
| Q12 | `mems_manager_injection_transient_acquire` | A | Pas de réalisation dédiée identifiée |
| Q13 | `mems_manager_injection_transient_stop` | A | Pas de réalisation dédiée identifiée |
| Q14 | `mems_manager_injection_read_firmware_profile` | A | Pas de réalisation dédiée identifiée |

## Écarts concrets
- ROSCO : transactions D1/D2/F0, réglages, DTC par variante, séquences actionneurs. Les octets bruts déjà disponibles ne justifient pas d'alias.
- Mode mémoire : mappedinjection_helpers.inc Session 298 lignes 169–336 contient notamment lecture mot, sélection de bloc, entrée Mode 4. mappedinjection_runtime_part4.inc orchestre la transaction. Les parseurs DLL ne réalisent pas ce dialogue. La lecture ROM complète et le checksum restent documentaires, pas démontrés.
- Injection : profils à qualifier pour toutes variantes sans réintroduire un identifiant imposé. Acquisition paramétrée, pas de formule spécifique présentée comme universelle.
- 5AS : lecture statut présente ; sorties temporisées et apprentissage non implémentés en transactions natives. Ne pas confondre compteurs bruts et association prouvée.
- Services 2J exploratoires et autres familles hors des 84 : non comptés comme réalisés.
Aucune modification Manager ni run. Priorité proposée : transactions de lecture ROSCO, moteur mémoire et profils multi-firmwares, puis autres écarts sur preuve source. Les essais matériels restent à faire.
