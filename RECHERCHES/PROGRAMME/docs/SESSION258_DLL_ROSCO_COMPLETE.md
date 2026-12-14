# SESSION 258 — fonctions manquantes ROSCO
Référence réelle : mini56/ROSCO c7f5285060c68f9bd9b5d86f9b0b6136a6627b13, src/librosco.dll 63161 octets, SHA256 05df0bbabc1fe3a492c86e6ae401e3a0c80de3bbd958652f267de397d1fdefe8, 45 exports. Copie d'audit identique (blob 2b334adfd63d3eb606195ad2ac806ffe6fbd4748) dans tools/dll_audit_20261129/reference, non livrée. Le contrat 43 noms provient du .def ROSCO 3 et non d'un autre PE vérifié. Run 257 46251011567 job 141309015323 terminé succès. Commandes extraites automatiquement du désassemblage de chaque fonction puis comparées aux valeurs implémentées.
| Fonction | Commande confirmée |
|---|---|
| mems_Boost_Valve_Off | 0xB |
| mems_Boost_Valve_On | 0x1B |
| mems_CloseIAC | 0xFE |
| mems_Fan1_Off | 0xD |
| mems_Fan1_On | 0x1D |
| mems_Fan2_Off | 0xE |
| mems_Fan2_On | 0x1E |
| mems_O2Heater_Off | 0x9 |
| mems_O2Heater_On | 0x19 |
| mems_OpenIAC | 0xFD |
| mems_Purge_Valve_Off | 0x8 |
| mems_Purge_Valve_On | 0x18 |
| mems_fuel_trim_minus | 0x7A |
| mems_fuel_trim_plus | 0x79 |
| mems_idle_decay_minus | 0x8A |
| mems_idle_decay_plus | 0x89 |
| mems_idle_speed_minus | 0x92 |
| mems_idle_speed_plus | 0x91 |
| mems_ignition_advance_minus | 0x94 |
| mems_ignition_advance_plus | 0x93 |
| mems_Save | 0x81 |
| mems_reset_ADJ | 0xFA |
| mems_reset_EMI | 0xF |
| mems_reset_ECU_rosco45 | 0xAF |
temperature_value_to_degrees_f : x86 soustrait 55, tronque à uint8, multiplie par double 1.8 (adresse 6EC872D0) et ajoute float 32 (6EC872D8), tronque vers zéro. La nouvelle implémentation ne reproduit pas le débordement sous 55, retourne int16 signé. 
Les 20 fonctions avec réponse nommée en x86 lisent l'octet dans une variable locale ; les headers documentent un pointeur résultat. La nouvelle version renseigne le pointeur facultatif, uniquement si échange réussi, sans changer les octets sur le fil. Les fonctions save/reset de l'ancien binaire peuvent retourner un succès malgré un échec : non reproduit. Pas de preuve universelle des statuts ni effets selon firmware.
Conflit critique : mems_reset_ECU du binaire 45 envoie AF, celui du binaire historique 22 envoie FA. Ne pas écraser le comportement existant ; mems_reset_ECU_rosco45 est l'entrée explicite AF, aucune activation applicative. mems_reset_ADJ du 45 = FA, mems_reset_EMI = 0F. Les alias mems_save et mems_reset_emi portent les comportements respectifs 81 et 0F. Le contrat 43 expose aussi reset_adjustments : le nom historique 0F reste conservé, il ne faut pas prétendre que son effet est universel. 
54 exports attendus, conservation des 27 et de leurs ordinaux, couverture nominale 45/45 et 43/43, plus test fonctionnel simulé individuel. Pas de déplacement physique, pas de nouvelle intégration automatique dans l'interface. La lecture des trames courtes et sa consommation par l'application restent non résolues à ce stade. Le comportement de toutes les fonctions communes du 45 (mapping, timing, init, reset) n'est pas encore démontré intégralement. Aucun Setup ou publication.

## Résultats vérifiés
Run 46251233231. Job simulation 141309691685 : succès. ROSCO_NAMED_EXPORTS_27_TESTED ; ORIGINAL_MAPPING_512_PAIRS_60_BYTES_OK ; DLL_CORRECTION_TESTS_OK ; ROSCO45 MISSING [] ; ROSCO43_DECLARED MISSING [] ; ROSCO_NATIVE_TOTAL 54. Empreinte corrigée selon le SHA256 calculé sur les octets du dépôt ROSCO, et non l'empreinte du binaire externe consignée dans le rapport ancien. Job Windows 141309737282 : completed / success.
2026-11-29T10:13:55.3498342Z 100% tests passed out of 1
2026-11-29T10:13:56.5255381Z AUDIT_NATIVE_PE32PLUS_AMD64_OK
2026-11-29T10:13:56.5255961Z AUDIT_NATIVE_SIZE 27648
2026-11-29T10:13:56.5256602Z AUDIT_NATIVE_SHA256 6ab48797423ba84a3e408f421bf7985047dac68b3a9abbe4e8b43302dc79d5c2
2026-11-29T10:13:56.5264534Z AUDIT_NATIVE_EXPORTS 54 {'mems_Boost_Valve_Off': 28, 'mems_Boost_Valve_On': 29, 'mems_CloseIAC': 30, 'mems_Fan1_Off': 31, 'mems_Fan1_On': 32, 'mems_Fan2_Off': 33, 'mems_Fan2_On': 34, 'mems_O2Heater_Off': 35, 'mems_O2Heater_On': 36, 'mems_OpenIAC': 37, 'mems_Purge_Valve_Off': 38, 'mems_Purge_Valve_On': 39, 'mems_Save': 48, 'mems_cleanup': 1, 'mems_clear_faults': 2, 'mems_command_kline19': 25, 'mems_connect': 3, 'mems_disconnect': 4, 'mems_fuel_trim_minus': 40, 'mems_fuel_trim_plus': 41, 'mems_get_lib_version': 5, 'mems_heartbeat': 6, 'mems_idle_decay_minus': 42, 'mems_idle_decay_plus': 43, 'mems_idle_speed_minus': 44, 'mems_idle_speed_plus': 45, 'mems_ignition_advance_minus': 46, 'mems_ignition_advance_plus': 47, 'mems_init': 7, 'mems_init_link': 8, 'mems_init_link_kline19': 23, 'mems_is_connected': 9, 'mems_lock': 10, 'mems_move_iac': 11, 'mems_move_iac_kline19': 26, 'mems_openserial': 12, 'mems_read': 13, 'mems_read_frames': 27, 'mems_read_iac_position': 14, 'mems_read_kline19': 24, 'mems_read_raw': 15, 'mems_read_serial': 16, 'mems_reset_ADJ': 49, 'mems_reset_ECU': 17, 'mems_reset_ECU_rosco45': 54, 'mems_reset_EMI': 50, 'mems_reset_adjustments': 18, 'mems_reset_emi': 53, 'mems_save': 52, 'mems_send_command': 19, 'mems_test_actuator': 20, 'mems_unlock': 21, 'mems_write_serial': 22, 'temperature_value_to_degrees_f': 51}
