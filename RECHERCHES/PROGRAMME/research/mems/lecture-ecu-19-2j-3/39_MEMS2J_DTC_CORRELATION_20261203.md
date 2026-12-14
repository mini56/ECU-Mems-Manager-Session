# Recherche MEMS 2J — corrélation des DTC 61/19, après SESSION 341

03/12/2026. Archive analysée : ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Source applicative relue : de3d508e2c683fbc0031d2927b30bfdccc5687e4, mems2jprotocol.h (174–263, 367–378). Consultation des neuf ASM et sept XF3, sans compilation ni commande ECU.

## Bit 12.2 : défaut de sonde de liquide de refroidissement

Les neuf tables 21/19 comportent neuf blocs de longueurs 4,4,4,4,4,2,2,1,1, soit 26 octets de données et 28 avec 61 19. Le troisième bloc commence à l'offset 10 ; son troisième octet (offset 12) est RAM 0016 sauf KSJBI009 (006A). Le bit 2 de ce byte provoque la mise à 1 du drapeau ms_coolant_sensor_fail dans les sept XF3; les deux KSJ3 sans XF3 ont le même chemin homologue.

| ROM | Adresse de table | RAM troisième bloc | BTST #2 | BSET | RAM destination / bit |
|---|---|---|---|---|---|
| ADJMP002 | 11177E | 0014 | 105B12 | 105B1C | 057D / 6 |
| ADJMP003 | 111870 | 0014 | 105B12 | 105B1C | 0587 / 6 |
| KMJ7P003 | 112B9E | 0014 | 106A3E | 106A48 | 0652 / 6 |
| KMJ7V001 | 113540 | 0014 | 106B32 | 106B3C | 065A / 7 |
| KSJBI009 | 111B1C | 0068 | 105CF8 | 105D02 | 05E2 / 0 |
| KSJBP005 | 111AD4 | 0014 | 105CD4 | 105CDE | 058E / 0 |
| KSJBP007 | 111B32 | 0014 | 105CF8 | 105D02 | 058E / 0 |
| KSJ3P008 | 11204C | 0014 | 105D24 | 105D2E | 05A2 / 0 |
| KSJ3P010 | 111F2E | 0014 | 105CF8 | 105D02 | 05A0 / 0 |

Les XF3 désignent explicitement ms_coolant_sensor_fail aux lignes 1932, 1941, 2090, 1959, 1920, 1924, 1925 respectivement (dans l'ordre des sept variantes avec XF3 ci-dessus). Le libellé actuel « Bit 12.2 : liquide / tension système (ambigu, non attribué) » peut donc être réexaminé : le chemin refroidissement est établi, le second sens « tension système » n'est pas démontré. Ne pas déduire une polarité électrique de ce seul bit. Les bits masque 02 aux offsets 4 et 12 restent indéterminés.

## Deux derniers octets : état actuel et mémoire

| ROM | RAM offset 26 | RAM offset 27 |
|---|---|---|
| ADJMP002 | 0509 | 05B0 |
| ADJMP003 | 0513 | 05B8 |
| KMJ7P003 | 05D3 | 0686 |
| KMJ7V001 | 05E0 | 068E |
| KSJBI009 | 056D | 0614 |
| KSJBP005 | 0519 | 05C0 |
| KSJBP007 | 0519 | 05C0 |
| KSJ3P008 | 052C | 05D4 |
| KSJ3P010 | 052A | 05D0 |

Les sept XF3 nomment les bits 0 et 1 de l'octet courant vs_sensor_fault et jl_link_failure; les bits 0 et 1 du journal vs_sensor_fault_log et jl_link_failure_log. Le décodeur possède déjà les entrées 26/01,26/02 et 27/01,27/02. Il possède aussi 28/01,28/02,28/10 issus d'une projection antérieure, non confirmés par les neuf layouts de 28 octets : index 28 hors de ces trames. Ne pas présenter ces entrées comme établies sur les neuf ROM; ne pas rejeter une réponse plus longue d'une variante non étudiée. Pour 26/10,26/20, les sept tables de bits de l'octet courant déclarent NULL aux positions 4 et 5, donc attribution correction carburant non confirmée. Garder les octets bruts. Ne pas supprimer ni modifier les libellés existants sans autorisation; une étude des variantes plus longues reste nécessaire.

## Transitoires

Les sept XF3 donnent quatre corrections partielles SW à 0,01 % : ts_tp_adj_fast, ts_mp_adj_fast, ts_mp_adj_med, ts_mp_adj_slow. Pour ADJMP002 : 0414,0416,0418,041A; ADJMP003 : 041E,0420,0422,0424; KMJ7P003 : 04BC,04BE,04C0,04C2; KMJ7V001 : 04C2,04C4,04C6,04C8; KSJBI009 : 046E,0470,0472,0474; KSJBP005/007 : 041A,041C,041E,0420. Ces corrections sont des pourcentages, pas des durées. ADJMP002 111096–1110AC : le multiplicateur global est appliqué au produit intermédiaire puis écrit dans sf_pw_corr. Il ne faut pas soustraire la base de la durée finale pour isoler le seul transitoire, ni assimiler le compteur asynchrone signé à l'état historique ROSCO. Correspondance exacte des cadrans historiques non établie; aucun changement d'affichage.

Recherche documentaire uniquement. Aucun fichier applicatif, test, DLL, workflow, binaire ou réglage modifié; aucun run demandé. Validation matérielle et interprétation exhaustive des DTC restant à faire.
