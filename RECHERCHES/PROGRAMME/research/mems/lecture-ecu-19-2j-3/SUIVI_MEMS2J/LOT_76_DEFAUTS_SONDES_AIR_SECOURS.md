# Lot 76 — défauts des sondes d'air et utilisation des températures de secours

04/12/2026. Base 9aa48bb2ccd49c87be8a713a0f4e37b49cd50785. AGENTS.md et REGISTRE.md relus. Nouvelle priorité explicite : erreurs des sondes et fonctionnement moteur avant les exceptions CPU et communications internes. La recherche d'atomicité du cadre CPU est suspendue ; elle n'est pas déclarée terminée. Les recherches lambda et masques analogiques antérieurs ne sont pas répétées.

## Deux indicateurs complémentaires des stratégies moteur

Sept XF3 identifient ms_iat_sensor_fail (température d'air admission) et ms_ambient_temp_fail (température extérieure). Les deux KSJ3 sans XF3 ont des séquences homologues, vérifiées dans leurs ASM. Source : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

| ROM | RAM | Masques admission/extérieure | Admission BSET/BCLR | Extérieure BSET | Lignes XF3 admission/extérieure |
|---|---|---|---|---|---|
| ADJMP002 | 056C | 02/08 | 105DFC/105E0A | 105B7C | 1819/1821 |
| ADJMP003 | 0576 | 02/08 | 105DFC/105E0A | 105B7C | 1828/1830 |
| KMJ7P003 | 0641 | 02/08 | 106D16/106D24 | 106AA8 | 1986/1988 |
| KMJ7V001 | 0649 | 02/08 | 106E0A/106E18 | 106B9C | 1863/1865 |
| KSJBI009 | 05D0 | 04/10 | 105FD0/105FDE | 105D62 | 1823/1825 |
| KSJBP005 | 057C | 04/10 | 105FAC/105FBA | 105D3E | 1827/1829 |
| KSJBP007 | 057C | 04/10 | 105FD0/105FDE | 105D62 | 1828/1830 |
| KSJ3P008 | 0590 | 04/10 | 105FFC/10600A | 105D8E | ASM 11551/11248 |
| KSJ3P010 | 058E | 04/10 | 105FD0/105FDE | 105D62 | ASM 11518/11215 |

Les neuf chemins admission testent le bit 1 de RAM 0017 (006B sur KSJBI009). Exemple ADJMP002 lignes 11274–11283 : si bit actif, BSET du drapeau et copie du mot RAM 0400 vers 029E ; sinon BCLR et copie de 004A vers 029E. Les neuf chemins extérieurs testent le bit 6 de RAM 0016 (006A sur KSJBI009), puis BSET du drapeau et lecture d'un mot de calibration à l'indice 0E ; sinon copie du mot capteur 0064 vers la variable utilisée. Exemple ADJMP002 lignes 10967–10976. L'autre branche ne remet pas directement le drapeau extérieur à zéro. Recherche directe BCLR de ce bit sur les neuf ASM : zéro occurrence. Les écritures indirectes ou initialisations restent possibles. Ne pas traiter les deux drapeaux comme ayant la même durée de mémorisation.

Ces résultats distinguent le défaut électrique analogique déjà recensé et la sélection d'une température de remplacement dans la stratégie moteur. Ne pas compter deux fois une même panne. Ne pas prétendre que le bit 1 non attribué du second groupe DTC (61/19 offsets 23/25) est ainsi résolu : il s'agit d'autres adresses.

## Voie diagnostique

Pour ces neuf nouvelles adresses (une par ROM, deux masques), contrôle direct des tables 21 aux limites établies au lot 63, sur les neuf BIN : champs directs 66,66,70,67,70,70,70,67,70 (616 au total), marqueur FF atteint dans chaque table, aucune intersection directe avec l'octet cible. Le balayage porte sur ces adresses nouvelles seulement. Une lecture 23/63 d'un octet est candidate dans les limites RAM établies au rapport 38, sans validation ECU. Conserver les bits non interprétés et éviter les collisions de contexte exposées au lot 74. L'absence de carte mémoire ne doit bloquer aucune lecture commune.

## Suite

Priorité sondes et moteur : établir les voies spécifiques de secours MAP (pression hors plage / fluctuation), les autres sondes de température, le papillon, les défauts de synchronisation et de démarrage, puis les défauts d'injection/allumage réellement démontrés. Les symboles XF3 pbu_range_fault_log, pbu_dif_fault_log, ms_thrt_slow_ctrl_sv, cr_miss_tth_valid_failed_sig et ms_failed_start constituent des pistes, non des nouveaux DTC certifiés. Ne pas confondre défaut de démarrage, inhibition volontaire et panne physique. Le travail sur exceptions CPU/communications reste secondaire.

Neuf ASM et neuf BIN examinés, sept XF3. Deux indicateurs de stratégie localisés sur les neuf ROM, aucune nouvelle correspondance DTC intégrée (81). Aucun code, DLL, affichage, test ou workflow modifié. Aucune commande ECU, aucun run manuel ni test compilé ou matériel.
