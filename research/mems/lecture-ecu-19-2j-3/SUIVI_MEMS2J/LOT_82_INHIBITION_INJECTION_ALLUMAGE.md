# Lot 82 — Inhibition de carburant, coupure injection et demande d'arrêt des bobines

04/12/2026. Base 3226a35bdab1c7a84c5441d513039008a96a405a. AGENTS.md, README, registre, index, inventaire DTC, lots 79, 65 et diff du lot 81 consultés. Question nouvelle : qualifier les trois états de stratégie avant toute attribution de panne électrique. Contrôle d'antériorité ciblé, non exhaustif de tous les anciens rapports. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

## Preuves comparatives

Adresses et masques hexadécimaux. XF3 : ordre des bits de 0 à 7, corroboré par le lien entre le compteur et le BSET ainsi que par les routines homologues (ne pas inverser cet ordre). Sept XF3 et neuf ASM consultés. Deux KSJ3 sans XF3 attribués par séquences homologues, et non par décalage d'adresse seul.

| ROM | Inhibition RAM/masque | BSET/BCLR/BSET (ligne du premier) | Coupure RAM/masque | BCLR/BSET/BCLR (ligne du BSET) | Arrêt bobines RAM/masque | BCLR/BSET/BSET (ligne du premier BSET) |
|---|---|---|---|---|---|---|
| ADJMP002 | 0579/01 | 110530/110548/11057A (29343) | 0577/20 | 110012/110040/110076 (28758) | 0576/20 | 10B11C/10B144/10B18C (20594) |
| ADJMP003 | 0583/01 | 110622/11063A/11066C (29425) | 0581/20 | 110104/110132/110168 (28840) | 0580/20 | 10B126/10B14E/10B196 (20596) |
| KMJ7P003 | 064E/01 | 111954/11196C/11199E (31680) | 064C/20 | 111436/111464/11149A (31095) | 064B/20 | 10C494/10C4BC/10C504 (22823) |
| KMJ7V001 | 0656/02 | 11234E/112366/112398 (32860) | 0654/40 | 111E7C/111EAA/111EE0 (32299) | 0653/20 | 10C648/10C670/10C6B8 (23057) |
| KSJBI009 | 05DD/04 | 11045A/110472/1104A4 (29379) | 05DB/80 | 10FF88/10FFB6/10FFEC (28818) | 05DA/80 | 10B2D6/10B2FE/10B346 (20829) |
| KSJBP005 | 0589/04 | 110434/11044C/11047E (29289) | 0587/80 | 10FF62/10FF90/10FFC6 (28728) | 0586/80 | 10B2B0/10B2D8/10B320 (20814) |
| KSJBP007 | 0589/04 | 110470/110488/1104BA (29321) | 0587/80 | 10FF9E/10FFCC/110002 (28760) | 0586/80 | 10B2D6/10B2FE/10B346 (20825) |
| KSJ3P008 | 059D/04 | 1109AC/1109C4/1109F6 (30051) | 059B/80 | 1104DA/110508/11053E (29490) | 059A/80 | 10B690/10B6B8/10B700 (21272) |
| KSJ3P010 | 059B/04 | 11086C/110884/1108B6 (29851) | 0599/80 | 11039A/1103C8/1103FE (29290) | 0598/80 | 10B6D2/10B6FA/10B742 (21296) |

XF3 lignes sf_crkg_inhibit : 1809,1818,1976,1854,1832,1836,1837. sf_hispfco_status : 1841,1850,1999,1787,1819,1823,1824. ign_turn_off_coil_drive_sig : 1805,1814,1972,1849,1864,1868,1869. Ordre des sept ROM avec XF3 ci-dessus. Balayage BSET/BCLR directs : trois sites par drapeau sur chaque ROM, 81 sites au total. Ce nombre n'est pas un nombre de DTC.

## Inhibition au démarrage
ADJMP002 ASM 11051E–110588 : charge sf_crkg_inhibit_tdcs (a5+02EC, XF3 ligne 314) dans compteur 0172 (ligne 1511), lance son état 0205 (1512), positionne le bit et l'automate 052F (860) à 1. Lorsque le compteur signé est <=0, efface le bit et passe à 2. Dans cet état, si le moteur est arrêté (0575 bit 4, XF3 ligne 1849) et la calibration non nulle, recharge et repasse à 1. Unité de calibration : tdcs (points morts hauts), non millisecondes. Homologie des sites vérifiée sur neuf ASM; seuils numériques réels de calibration et cadence du compteur non étudiés. Ce bit indique une inhibition de stratégie, pas une panne d'injecteur.

## Coupure de carburant à seuil de régime
ADJMP002 ASM 110012–110088 : initialisation efface le bit et met l'automate 052D à 1 (XF3 864 : 1 injection autorisée, 2 injection coupée). Dans l'état 1, active la coupure si demande de désactivation carburant (0570 bit 5, XF3 1904) OU contact absent (0224 bit 2, XF3 1730) OU régime 00B4 >= seuil 03E0 (XF3 1034 et 1105). Dans l'état 2, réactivation seulement contact présent, demande de désactivation absente et régime strictement inférieur au seuil 03E0 diminué de l'hystérésis a5+02D6 (XF3 324). Le bit est un état actuel et non une preuve de défaut électrique. Sites homologues observés sur neuf ROM; conditions détaillées vérifiées sur ADJMP002 seulement. Ne pas inventer la valeur du seuil réel.

## Commande d'arrêt des bobines
ADJMP002 ASM 10B116–10B198 : efface le signal de demande au début de la routine, puis lève la demande en état 0 et passe à 1; en état 1, si demande d'arrêt allumage absente (0572 bit 0, XF3 1854) et contact présent (0224 bit 2), positionne le signal distinct ign_init_coil_drive_sig (056F bit 5, XF3 1760) et passe à 2. En état 2, si demande d'arrêt présente ou contact absent, lève de nouveau le signal d'arrêt et repasse à 1. Automate 0500, XF3 824 : 0 inactif, 1 bobines coupées, 2 bobines actives. Les deux BTST directs du signal d'arrêt figurent aux lignes 6632,6653. Il s'agit d'une demande de commande, pas d'une mesure électrique ni d'une preuve d'étincelle. Ne pas confondre avec ms_failed_start du lot 79 : autre masque sur le même octet dans quatre ROM. Sites homologues sur neuf ROM; conditions détaillées examinées sur ADJMP002.

## Bilan et limites
Trois états de stratégie cartographiés sur 9 ROM (27 couples RAM/masque). Les mêmes octets peuvent porter d'autres bits déjà étudiés : ne pas les compter comme 27 nouvelles zones mémoire distinctes des lots précédents. Aucun nouveau DTC électrique confirmé; inventaire 81 inchangé, non recompilé. Export 21/61 et copies indirectes pour ces masques non contrôlés dans ce lot; aucune lecture 23/63 essayée. Pas de raccordement ni de nouvelle restriction. Suite prioritaire : établir l'export des états utiles sans répéter la cartographie; rechercher une attribution physique des défauts injecteurs et bobines, distincte des groupes de commande et des stratégies déjà documentées. Aucun changement de programme, DLL, affichage, test ou workflow. Aucune commande ECU ni run déclenché manuellement, aucune validation compilée ou matérielle.
