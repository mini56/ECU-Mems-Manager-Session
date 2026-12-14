# Audit correctif — lot 3 — 29 novembre 2026

Référence ACTUELLE : Manager Session 264, commit 0e02fc35067c17159d2adb2c486c467d74e4c517 (run 46255735956 en cours au moment du relevé ; Session 263, 649633570a8b57367b18a67f5df8c651c753e06a, compilation verte). La Session 205 n'est plus une référence fonctionnelle suffisante. Aucun run lancé.

## Corrections
- Température Fahrenheit : ancien retour uint8_t avec wrap, remplacé par le résultat signé int16_t de Manager actuel. Changement de contrat de l'export existant assumé pour la version actuelle, pas de compatibilité garantie avec un consommateur du retour historique 8 bits.
- Trois alias absents ajoutés, mêmes commandes que la DLL de Manager : mems_save (81), mems_reset_emi (0F), mems_reset_ECU_rosco45 (AF). Les fonctions Manager Reset ECU FA et Reset Adjustments 0F restent distinctes.
- Comparaison des noms d'exports : 54/54 présents dans les 153 déclarations, mais 54 ordinaux diffèrent. NE PAS présenter cela comme une compatibilité binaire. Le choix du plan ordinal doit être traité explicitement (ancien contrat Leopold vs Manager actuel) ; aucune renumérotation silencieuse. 
- Lecture brute : la version actuelle de Manager utilise mems_read_frames directement, pas le décodage complet sur trames courtes. Les corrections du lot 1 correspondent à ce contrat. Les nouveaux profils, mesures, DTC qualifiés et mode 4 restent à inventorier avec sources 264 et rapports actuels.

## Divergences ordinales Manager -> DLL
| Nom | Manager 264 | DLL expérimentale |
|---|---:|---:|
| mems_cleanup | 1 | 14 |
| mems_clear_faults | 2 | 15 |
| mems_connect | 3 | 16 |
| mems_disconnect | 4 | 17 |
| mems_get_lib_version | 5 | 20 |
| mems_heartbeat | 6 | 21 |
| mems_init | 7 | 28 |
| mems_init_link | 8 | 29 |
| mems_is_connected | 9 | 30 |
| mems_lock | 10 | 31 |
| mems_move_iac | 11 | 32 |
| mems_openserial | 12 | 33 |
| mems_read | 13 | 34 |
| mems_read_iac_position | 14 | 35 |
| mems_read_raw | 15 | 36 |
| mems_read_serial | 16 | 37 |
| mems_reset_ECU | 17 | 39 |
| mems_reset_adjustments | 18 | 46 |
| mems_send_command | 19 | 41 |
| mems_test_actuator | 20 | 42 |
| mems_unlock | 21 | 43 |
| mems_write_serial | 22 | 44 |
| mems_init_link_kline19 | 23 | 48 |
| mems_read_kline19 | 24 | 49 |
| mems_command_kline19 | 25 | 50 |
| mems_move_iac_kline19 | 26 | 51 |
| mems_read_frames | 27 | 150 |
| mems_Boost_Valve_Off | 28 | 1 |
| mems_Boost_Valve_On | 29 | 2 |
| mems_CloseIAC | 30 | 3 |
| mems_Fan1_Off | 31 | 4 |
| mems_Fan1_On | 32 | 5 |
| mems_Fan2_Off | 33 | 6 |
| mems_Fan2_On | 34 | 7 |
| mems_O2Heater_Off | 35 | 8 |
| mems_O2Heater_On | 36 | 9 |
| mems_OpenIAC | 37 | 10 |
| mems_Purge_Valve_Off | 38 | 11 |
| mems_Purge_Valve_On | 39 | 12 |
| mems_fuel_trim_minus | 40 | 18 |
| mems_fuel_trim_plus | 41 | 19 |
| mems_idle_decay_minus | 42 | 22 |
| mems_idle_decay_plus | 43 | 23 |
| mems_idle_speed_minus | 44 | 24 |
| mems_idle_speed_plus | 45 | 25 |
| mems_ignition_advance_minus | 46 | 26 |
| mems_ignition_advance_plus | 47 | 27 |
| mems_Save | 48 | 13 |
| mems_reset_ADJ | 49 | 38 |
| mems_reset_EMI | 50 | 40 |
| temperature_value_to_degrees_f | 51 | 45 |
| mems_save | 52 | 151 |
| mems_reset_emi | 53 | 152 |
| mems_reset_ECU_rosco45 | 54 | 153 |

Tests source ajustés, non exécutés. Le workflow existant reste inchangé et pointe encore 205 ; il n'est pas une validation de 264 et ne doit pas être lancé en l'état. Manager inchangé. Aucun verdict exhaustif.
