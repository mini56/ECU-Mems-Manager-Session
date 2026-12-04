# Lot 122 — réinitialisation des données apprises MEMS 2J

04/12/2026. Base 57b2cf40f6c2db964a3a3f912384a7e1fec78865. AGENTS.md, registre et index consultés. Question nouvelle : effet aval du signal C9 du lot 111. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J, neuf ASM complets et sept XF3. Aucun envoi ECU.

**Erratum du lot 111 : 08F8 est BSET, non BCLR.** C9 positionne deux signaux. Le consommateur du premier efface le signal puis appelle la copie de page depuis une table ROM. Huit pointeurs C9/04 et leurs 14 octets cibles reconstruits depuis les directives dc.l/dc.w ASM ; KMJ7V001 table indexée 1134D4, entrée C9 1134F8.

| ROM | Routine C9 | Signal | BTST / appel copie | Routine copie | RAM | ROM défauts | Octets |
|---|---|---|---|---|---|---|---:|
| ADJMP002 | 111DF4 | 021E.5 | 1043F0/10440E | 1046A4 | 0588–05B3 | 11450C | 44 |
| ADJMP003 | 111EE6 | 021E.5 | 1043F0/10440E | 1046A4 | 0590–05BB | 114600 | 44 |
| KMJ7P003 | 11336E | 029C.0 | 105902/105920 | 105BB6 | 065C–0689 | 115A88 | 46 |
| KMJ7V001 | 10E0D6 | 029F.0 | 1059F6/105A14 | 105CAA | 0664–0691 | 115724 | 46 |
| KSJ3P008 | 112592 | 0232.6 | 104602/104620 | 1048B6 | 05AC–05D7 | 114B88 | 44 |
| KSJ3P010 | 1125B8 | 0232.6 | 1045D6/1045F4 | 10488A | 05A8–05D3 | 114CD0 | 44 |
| KSJBI009 | 1121A0 | 027B.6 | 1045D6/1045F4 | 10488A | 05EC–0617 | 115188 | 44 |
| KSJBP005 | 112158 | 0229.6 | 1045B2/1045D0 | 104866 | 0598–05C3 | 114870 | 44 |
| KSJBP007 | 1121B6 | 0229.6 | 1045D6/1045F4 | 10488A | 0598–05C3 | 1148D0 | 44 |

Octets cibles : ADJMP002/003 08F80005021E08F80001021D4E75 ; KMJ7P003 08F80000029C08F80001029A4E75 ; KSJ3P008/010 08F80006023208F8000102314E75 ; KSJBI009 08F80006027B08F80001027A4E75 ; KSJBP005/007 08F80006022908F8000102284E75. KMJ7V001 BSET 0,029F à 10E0D6 ; BSET 1,029D à 10E0DC ; RTS 10E0E2. Copie par mots, compteur initial 0, incrément 2, borne 2B/2D : 44/46 octets écrits. Consommateur conduit à l'état 8 de l'automate PD_CTRL_SV (« non vol area initialised », XF3 ADJMP002 ligne 850). Persistance non démontrée.

Les sept XF3 confirment les offsets relatifs mc_real_time_seconds +12, id_dbpos +18, dg_eng_spd_sp_ofst +22, mc_pwup_stp_position +24, dg_ign_ofst +30, ms_thrt_closed_volts +36, fa_adapt_offset[1] +38 ; deux KMJ fa_adapt_offset[2] +40. Six XF3 nomment ai_fault_high_log +0, ai_fault_low_log +4, kp_drive_fault_log +8, kp_sensor_fault_log +32. Pas de symboles indépendants de ces historiques dans le contrôle KMJ7V001 ni de XF3 pour les deux KSJ3.

Neuf tables de valeurs initiales relues dans ASM : quatre longs zéro, 00000050, 00000000, 006434BC, deux longs zéro, 13880000 ; sept pages 44 octets se terminent 0000FFFF ; deux pages 46 octets se terminent par des zéros. Champs nommés : temps fonctionnement et historiques précités zéro, id_dbpos 80 bruts (40 pas), position démarrage 100 bruts (50 pas), corrections régime/allumage/adaptation carburant zéro, tension papillon fermé 5000 bruts (5 V, valeur initiale, non mesure réelle). Ces valeurs diffèrent de l'initialisation carburant commandée par calibration des lots 111–112.

Conclusion : C9 réinitialise une page entière, pas exclusivement les adaptations. Ne pas la raccorder silencieusement au bouton de reset ciblé ni la confondre avec l'effacement DTC. Qualifier format exact, conditions de session, persistance, conséquences du reset et décision utilisateur sur la portée du bouton. Vérifier la relecture 61/3A et 61/19 après la commande. Rectification demandée par l'utilisateur : l'effacement des historiques internes fait partie de la réinitialisation ; aucune sauvegarde préalable obligatoire, aucune intervention sur les journaux PC. Ne pas ajouter de bridage lié à ces historiques. Les conditions de libération des actionneurs restent ouvertes.

Limites : deux tentatives d'accès aux BIN ont échoué sur encodage non UTF-8 ; octets reconstruits depuis ASM et non revérifiés dans BIN. Aucune commande active intégrée, aucun changement de production, DLL, affichage, test, workflow, Setup, publication. Aucun run ou test matériel. Les neuf ROM sont des preuves, non une liste d'autorisation par firmware.
