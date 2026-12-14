# Recherche MEMS 2J — projection des trames 21/61 et des variables RAM

03/12/2026. Archive source ef3a6a52844fa535f903e58dc3a177de55db6ac3, dossier firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM examinés pour les longueurs (ADJMP002 11177E, ADJMP003 111870, KMJ7P003 112B9E, KMJ7V001 113540, KSJ3P008 11204C, KSJ3P010 111F2E, KSJBI009 111B1C, KSJBP005 111AD4, KSJBP007 111B32). Les sept fichiers XF3 disponibles ont été relus et la projection ci-dessous est limitée à VOLATILE STORAGE (exclusion des constantes de calibration, même si elles portent la même adresse); SD/SL normalisés en long signé 32 bits. Les types et unités sont documentaires; les valeurs atypiques nécessitent vérification sur moteur. Les sélecteurs non nuls ne sont pas assimilés à la RAM directe. Les offsets sont décimaux et comptent depuis 61=0, identifiant=1.

## Capture matérielle
Archive 2026-12-03_16-00-19-626_MEMS-2J_Communications_ECU.zip SHA256 a58d6630060c6f9fcbd77498ef3cfa0c5f86fb2415c4249bbb9fdccf9e2b0a50. Analyse locale des lignes RX contenant un écho 21 et une réponse complète de longueur/checksum valide : 1802 réponses positives, 21 identifiants, 139 octets de données par ensemble représentatif, 24 refus 21 25 / 7F 21 10. Les lectures qui ne tiennent pas dans une seule ligne RX ne sont pas comptées ici. Aucun identifiant firmware reçu. Référence boîtier MKC104290 Mini MPI (source utilisateur et https://www.datch.fr/fr/injection-c-8_45_4524_452419.html?sort=2a). Ne pas assimiler numéro de pièce et identification logicielle.

| Firmware avec XF3 | Longueurs positives concordantes sur 21 | 25 présent dans la table |
|---|---:|---|
| ADJMP002 | 21 | non |
| ADJMP003 | 21 | non |
| KMJ7P003 | 18 | non |
| KMJ7V001 | 18 | non |
| KSJBI009 | 21 | oui |
| KSJBP005 | 21 | oui |
| KSJBP007 | 21 | oui |

ADJMP002 et ADJMP003 sont particulièrement compatibles avec les longueurs et l'absence de 25 dans leur table. Le refus générique 7F 21 10 n'exclut cependant pas tous les autres firmwares; ne pas assigner une identité automatiquement. KSJ3P008/010 sans XF3 : longueurs uniquement. KSJ3P008 ne contient pas 3A dans la table analysée; KSJ3P010 contient 3A et 25. Aucune modification du dialogue ni écriture ECU.

## Projection des champs ADJMP003 et comparaison inter-firmwares

| 61/id | Offset | Octets | RAM ADJMP003 (hex) | Symbole XF3 | Type | Facteur | Offset de conversion | Unité | Concordances (sur 7) |
|---|---:|---:|---|---|---|---:|---:|---|---:|
| 10 | 2 | 2 | 292 | ms_battery_voltage | SW | 0.001 | 0 | volts | 7 |
| 10 | 4 | 2 | 56 | ai_battery_voltage | SW | 0.001 | 0 | volts | 7 |
| 11 | 3 | 2 | ee | cam_position | SW | 1 | 0 | NULL | 7 |
| 11 | 5 | 2 | 8a | cr_crank_position | SW | 10 | 0 | degrees | 7 |
| 12 | 2 | 2 | dc | stp_current_position | SW | 0.5 | 0 | Steps | 7 |
| 15 | 2 | 2 | 384 | kp_do_status | W | 1 | 0 | NULL | 6 |
| 16 | 2 | 2 | ba | pg_req_duty_ratio | SW | 0.01 | 0 | percent | 7 |
| 19 | 2 | 4 | 594 | ai_fault_low_log | L | 1 | 0 | NULL | 6 |
| 19 | 6 | 1 | 590 | kp_msg_buffer[64] | B | 1 | 0 | NULL | 1 |
| 19 | 18 | 4 | 598 | kp_drive_fault_log | L | 1 | 0 | NULL | 6 |
| 19 | 24 | 2 | 5b0 | kp_sensor_fault_log | W | 1 | 0 | NULL | 6 |
| 19 | 27 | 1 | 5b8 | kp_deduced_flt_log | B | 1 | 0 | NULL | 6 |
| 20 | 2 | 4 | 22c | kp_features_info | L | 1 | 0 | NULL | 7 |
| 21 | 2 | 2 | 304 | id_error_speed | SW | 1 | 0 | rpm | 7 |
| 33 | 6 | 1 | 1c8 | jl_rxd_buf[2] | SB | 1 | 0 | NULL | 5 |
| 33 | 7 | 1 | 1c9 | jl_rxd_buf[3] | SB | 1 | 0 | NULL | 5 |
| 33 | 8 | 1 | 1ca | jl_rxd_buf[4] | SB | 1 | 0 | NULL | 5 |
| 33 | 9 | 1 | 1cb | jl_rxd_buf[5] | SB | 1 | 0 | NULL | 5 |
| 35 | 2 | 2 | 66 | ai_purge_diag | SW | 0.001 | 0 | volts | 7 |
| 35 | 4 | 2 | 68 | ai_vis_1_diag | SW | 0.001 | 0 | volts | 7 |
| 00 | 2 | 2 | 2b2 | ms_coolant_temp | SW | 0.1 | -273.2 | DegC | 7 |
| 00 | 4 | 2 | 5c | ai_coolant_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 6 | 2 | 2a2 | ms_oil_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 8 | 2 | 60 | ai_oil_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 10 | 2 | 29e | ms_inlet_air_temp | SW | 0.1 | -273.2 | DegC | 7 |
| 00 | 12 | 2 | 4a | ai_inlet_air_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 14 | 2 | 290 | ms_ambient_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 16 | 2 | 64 | ai_ambient_air_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 18 | 2 | 29c | ms_fuel_rail_temp | SW | 0.1 | -273.2 | degC | 7 |
| 00 | 20 | 2 | 5e | ai_fuel_temp | SW | 0.1 | -273.2 | degC | 7 |
| 01 | 2 | 2 | 2b2 | ms_coolant_temp | SW | 0.1 | -273.2 | DegC | 7 |
| 02 | 2 | 2 | 2a2 | ms_oil_temp | SW | 0.1 | -273.2 | degC | 7 |
| 03 | 2 | 2 | 29e | ms_inlet_air_temp | SW | 0.1 | -273.2 | DegC | 7 |
| 04 | 2 | 2 | 290 | ms_ambient_temp | SW | 0.1 | -273.2 | degC | 7 |
| 05 | 2 | 2 | 29c | ms_fuel_rail_temp | SW | 0.1 | -273.2 | degC | 7 |
| 06 | 2 | 2 | 2a0 | ms_man_abs_pres_1 | SW | 0.01 | 0 | kPa | 7 |
| 06 | 4 | 2 | 48 | ai_man_abs_pres_1 | SW | 0.01 | 0 | kPa | 7 |
| 06 | 6 | 2 | 39a | ms_throttle_angle | SW | 0.01 | 0 | degrees | 7 |
| 06 | 8 | 2 | 4c | ai_throttle_pot_vlt | SW | 0.001 | 0 | volt | 7 |
| 06 | 10 | 2 | b4 | mc_engine_speed | SW | 1 | 0 | rpm | 7 |
| 07 | 2 | 2 | 2a0 | ms_man_abs_pres_1 | SW | 0.01 | 0 | kPa | 7 |
| 0A | 2 | 2 | 48c | fb_pw_correction[1] | SW | 0.01 | 0 | percent | 7 |
| 0A | 4 | 2 | 462 | fb_o2s_volts[1] | SW | 0.001 | 0 | volts | 7 |
| 0A | 6 | 2 | 50 | ai_o2_sense_1 | SW | 0.001 | 0 | volts | 7 |
| 0A | 8 | 2 | 48e | fb_pw_avg_corr[1] | SW | 0.01 | 0 | percent | 5 |
| 0A | 12 | 2 | 52 | ai_o2_sense_2 | SW | 0.001 | 0 | volts | 7 |
| 0A | 14 | 2 | b4 | mc_engine_speed | SW | 1 | 0 | rpm | 7 |
| 3A | 2 | 2 | 5ae | dg_ign_ofst | SW | 0.1 | 0 | Degrees | 6 |
| 3A | 4 | 2 | 5a6 | dg_eng_spd_sp_ofst | SW | 1 | 0 | rpm | 6 |
| 3A | 6 | 2 | 5b6 | fa_adapt_offset[1] | SW | 1 | 0 | usec | 6 |
| 0B | 2 | 2 | fa | mc_ign_charge_time[1 | SW | 0.002 | 0 | mSec | 7 |
| 0B | 4 | 2 | fc | mc_ign_charge_time[2 | SW | 0.002 | 0 | mSec | 7 |
| 0B | 6 | 2 | 4ac | ign_comp_fire_ang[1] | SW | 0.1 | 0 | Degrees | 5 |
| 0B | 8 | 2 | 4ae | ign_comp_fire_ang[2] | SW | 0.1 | 0 | Degrees | 5 |
| 0B | 10 | 2 | 4b0 | ign_comp_fire_ang[3] | SW | 0.1 | 0 | Degrees | 5 |
| 0B | 12 | 2 | 4b2 | ign_comp_fire_ang[4] | SW | 0.1 | 0 | Degrees | 5 |
| 09 | 2 | 2 | b4 | mc_engine_speed | SW | 1 | 0 | rpm | 7 |
| 08 | 2 | 2 | 39a | ms_throttle_angle | SW | 0.01 | 0 | degrees | 7 |
| 0C | 2 | 2 | 3ec | sf_inj_firing_int | SW | 0.1 | 0 | degrees | 7 |
| 0C | 4 | 4 | 264 | sf_pw_final[1] | SL | 0.001 | 0 | mS | 7 |
| 0C | 8 | 4 | 268 | sf_pw_final[2] | SL | 0.001 | 0 | mS | 7 |
| 0C | 12 | 4 | 26c | sf_pw_final[3] | SL | 0.001 | 0 | mS | 7 |
| 0C | 16 | 4 | 270 | sf_pw_final[4] | SL | 0.001 | 0 | mS | 7 |
| 0C | 20 | 2 | 4bc | sf_deadtime_final[1] | SW | 0.001 | 0 | msec | 5 |

## Corrections à préparer
00 : dix mots température x0,1-273,2 °C; 06 : pression traitée et acquisition, angle papillon, tension TPS (x0,001 V), régime. 0A : tension lambda 1 traitée et acquisition, 0,001 V/LSB; correction x0,01 %; offset 8 correction moyenne ou banc 2 selon variante, ne pas fusionner; offset 10 variable selon variante. 0B : temps de charge des deux premières bobines sur deux mots (x0,002 ms), pas deux octets; angles calculés x0,1 degré, ne pas assimiler à l'avance avant PMH; 13 et 19 octets de données selon variantes. Les mots C034 de la capture ont une valeur signée négative : ne pas les présenter comme un temps physique valide sans éclaircir l'encodage. 0C : intervalle injection sur 2 octets x0,1 degré; valeurs calculées de durée d'injection sur 4 octets x0,001 ms; 4 ou 6 valeurs internes ne prouvent pas autant d'injecteurs physiques. Temps mort x0,001 ms en fin de trame, 20/28 octets de données. Capture moteur arrêté 0000372C = 14,124 ms calculés, ne prouve pas une injection réelle. 10 : première tension batterie traitée, deuxième tension acquisition, x0,001 V; actuellement la seconde est prise pour la première. 11 : position arbre à cames et vilebrequin, ne pas confondre avec 25 VVC. 3A : correction allumage en degrés, correction consigne ralenti en tr/min (pas régime cible), adaptation injection en µs signés; capture FF10 = -240 µs. Températures manifestement atypiques sur voies non exploitées physiquement à conserver comme données ECU, sans inventer état capteur ni les présenter comme température réelle mesurée. 0D : le descripteur copie l'octet bas du mot mc_vehicle_speed, confirmer la projection et la sémantique avant intégration.

Autres identifiants 21 dans les neuf tables : 04, 0E, 14, 15, 16, 18, 20, 24, 32, 33, 35, et 17 sur KMJ, non interrogés par la version actuelle. Présence de descripteurs ne suffit pas à autoriser automatiquement une requête nouvelle : examiner permissions et routine de copie notamment sélecteurs 0x40 avant extension. Ne pas modifier le réveil validé. Pas de nouvelle compilation ni changement du programme lors de cette recherche. Les colonnes de comparaison décrivent la documentation, pas une validation physique exhaustive.
