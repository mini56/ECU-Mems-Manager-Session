# Définitions XF3 — lots 9 à 13
| Firmware | TUNE AREA START ADDRESS | TUNE AREA SIZE hex | octets | offset cylindrée |
|---|---|---|---:|---|
| ADJMP002 | 471A | 1DE0 | 7648 | 0318 |
| ADJMP003 | 4722 | 1E7E | 7806 | 031E |
| KMJ7P003 | 47F0 | 1E78 | 7800 | 034E |
| KMJ7V001 | 47F8 | 1E64 | 7780 | 0350 |
| KSJBI009 | 4958 | 1D92 | 7570 | 0314 |
| KSJBP005 | 472A | 1D92 | 7570 | 0314 |
| KSJBP007 | 472A | 1D92 | 7570 | 0314 |
Sept XF3 : big endian, TUNE CONSTANT INDEX, TUNE MAP INDEX. sf_engine_capacity (SW, unité cc), sf_inj_grouped_enbi/hyst, sf_inj_seq_enbi/hyst, sf_end_of_cycle, sf_min_pw, ms_cylinder_ang, sf_pw_cyl_trim, vs_0_4_sensor_fitted, sf_inj_eoi_enbi, sf_inj_force_soi. Les deux KMJ définissent six angles et six corrections, les cinq autres quatre. Ce n'est pas une preuve de nombre de sorties physiques.
sf_inj_firing_int_sv : 0 inactive, 1 banked, 2 grouped, 3 sequential ; état de stratégie, pas une preuve de commande de sélection. fan_twin_drives : une/deux vitesses. mc_strat_tune_point, ma_tune_page_point, ma_tune_checksum présents 7/7. Le compteur de pages travaille par blocs de 32 octets dans ADJMP002 ; ne pas assimiler pages de transfert et choix de cartographie.
Lot 13 : lire BIN à TUNE AREA START + offset cylindrée donne respectivement 550,5,20085,4604,19578,6,3 : méthode invalide. ASM ADJMP002 0x102468 copie une routine à 0x471A puis l'exécute ; adresse distincte de la calibration ROM.
