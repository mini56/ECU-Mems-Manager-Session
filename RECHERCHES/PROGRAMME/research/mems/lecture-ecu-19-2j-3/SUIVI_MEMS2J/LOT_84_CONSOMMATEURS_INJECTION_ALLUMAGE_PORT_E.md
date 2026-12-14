# Lot 84 — Consommateurs inhibition injection / arrêt allumage et limites du retour électrique

04/12/2026. Base 45852bd93c040aa3623a6b65c0b71a0d99e015af. AGENTS.md, README, registre, index, lot 83 consultés. Nouvelle question : effets aval des deux drapeaux du lot 82 et autres accès au port E que ceux déjà étudiés aux lots 56/57. Contrôle d'antériorité ciblé, non exhaustif. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

## Consommateurs directs des deux états de stratégie

Neuf ASM parcourus à la recherche des BTST directs sur les deux adresses/masques du lot 82. Deux sites par état et par ROM, 36 au total. Les deux premiers tests ci-dessous conditionnent les mises à zéro de valeurs calculées; les deux suivants conditionnent les transitions de l'automate d'allumage. Adresses ROM hex, lignes ASM entre parenthèses.

| ROM | Inhibition : BTST mot / long calculés | Base des tableaux mot / long | Arrêt bobines : deux BTST | RAM automate allumage |
|---|---|---|---|---|
| ADJMP002 | 1100A6 (28806) / 110228 (28982) | 04B2 / 0264 | 10372E (6632) / 10375C (6653) | 01B9 |
| ADJMP003 | 110198 (28888) / 11031A (29064) | 04BC / 0264 | 10372E (6632) / 10375C (6653) | 01B9 |
| KMJ7P003 | 1114CA (31143) / 11164C (31319) | 056A / 02E8 | 104A64 (8712) / 104A92 (8733) | 0201 |
| KMJ7V001 | 111F06 (32345) / 112088 (32520) | 0570 / 02EC | 104B70 (8842) / 104B9E (8863) | 0203 |
| KSJBI009 | 110012 (28864) / 110194 (29039) | 0516 / 02C4 | 103730 (6637) / 10375E (6658) | 0211 |
| KSJBP005 | 10FFEC (28774) / 11016E (28949) | 04C2 / 0270 | 10371E (6627) / 10374C (6648) | 01BF |
| KSJBP007 | 110028 (28806) / 1101AA (28981) | 04C2 / 0270 | 103730 (6633) / 10375E (6654) | 01BF |
| KSJ3P008 | 110564 (29536) / 1106E6 (29711) | 04D2 / 027C | 103774 (6670) / 1037A2 (6691) | 01C5 |
| KSJ3P010 | 110424 (29336) / 1105A6 (29511) | 04D0 / 027C | 103730 (6633) / 10375E (6654) | 01C5 |

ADJMP002 : XF3 section volatile, sf_deadtime_final[1] 04B2 ligne 1225 et sf_pw_final[1] 0264 ligne 774; ne pas confondre avec constantes de calibration de même adresse. ASM 110096–1100D0 : le drapeau d'inhibition actif conduit à l'écriture du mot zéro dans le tableau de temps mort calculé, même si d'autres conditions peuvent aussi conduire à zéro. ASM 11021E–11024C : si inhibition active et condition complémentaire testée à 110230 absente, écrit zéro dans le tableau de largeur d'impulsion calculée; sinon écrit d1. Ne pas déduire la cause exacte à partir du seul zéro. Les neuf sites homologues ont les mêmes formes BTST et écriture indexée. Le lot 35 documente déjà la lecture 61/0C des durées calculées : il ne s'agit pas d'une nouvelle mesure ni d'un retour électrique. La nouveauté est l'effet de l'inhibition sur les producteurs. Une valeur zéro n'est donc pas une preuve d'injecteur défaillant.

ADJMP002 : mc_ign_ctrl_ang_sv XF3 ligne 838, 01B9, états 0 inactif, 1 commandes allumage désactivées, 2 activées, 3 synchronisées, 4 en cours de commande. ASM 10372E–103776 : dans un chemin le signal d'arrêt ramène l'état à 1; dans un autre il appelle d'abord 1037F8 puis ramène l'état à 1. La perte de synchronisation peut entraîner un autre retour d'état, indépendamment du signal d'arrêt. Les neuf ASM montrent les deux chemins homologues. La signification symbolique des tableaux et de l'automate est vérifiée ici sur ADJMP002, homologues ASM pour les huit autres; pas de preuve de courant primaire ni d'étincelle. Pas d'export direct/indirect de cet automate contrôlé dans ce lot.

## Autres accès directs au port E

Recherche textuelle de l'opérande absolu ($FFFFFA11) ou ($FA11) dans chaque ASM : 19 sites par ROM. Répartition constante : une écriture initiale de zéro, une lecture d'octet accumulée déjà connue, trois BTST des groupes A/B/C déjà connus, quatre BTST du bit 6, quatre BTST du bit 7, six BSET/BCLR du bit 0. Soit 171 occurrences textuelles, pas 171 défauts. Les 14 accès aux bits 0/6/7 sont distincts des trois groupes étudiés aux lots 56/57.

| ROM | Premier BTST bit 6 | Premier BTST bit 7 | Premier BSET bit 0 |
|---|---|---|---|
| ADJMP002 | 1025F8 | 1026DA | 102924 |
| ADJMP003 | 1025F8 | 1026DA | 102924 |
| KMJ7P003 | 102CF0 | 102DD2 | 10301C |
| KMJ7V001 | 102E08 | 102EEA | 10312E |
| KSJBI009 | 1025FA | 1026DC | 102926 |
| KSJBP005 | 1025E8 | 1026CA | 102914 |
| KSJBP007 | 1025FA | 1026DC | 102926 |
| KSJ3P008 | 1025E8 | 1026CA | 10290E |
| KSJ3P010 | 1025FA | 1026DC | 102926 |

ADJMP002 : le bit 6 alimente l'automate di_fan_request_sw_sv (01AA, XF3 ligne 788), compteur di_fan_sw_dbnce_tmr@ (0108, ligne 1409), état di_fan_request_sw_status (0221 bit 7, ligne 1690). ASM 1025F8–102692 : confirmation des changements par compteur initialisé à 10; annulation sur changement prématuré, BSET/BCLR du statut. Le bit 7 alimente l'automate di_ignition_sw_sv (01AB, ligne 789), compteur di_ign_sw_dbnce_tmr@ (010A, ligne 1411), état di_ignition_sw_status (0224 bit 2, ligne 1730). ASM 1026CA–102780 : compteur de confirmation 10, retour d'état lors d'une transition. Unités des deux compteurs : ms dans XF3. Ce sont des entrées de demande ventilateur et de contact, non des retours de bobine/injecteur. Attribution symbolique ADJMP002 uniquement, sites homologues sur les neuf ASM. Les six écritures du bit 0 ne sont pas un retour de mesure; leur fonction précise reste hors périmètre. Aucun BTST direct supplémentaire des bits 1–4 trouvé hors des trois tests déjà documentés; le bit 4 reste inclus dans la lecture accumulée. Ne pas déduire une absence de retour électrique indirect, ni attribuer arbitrairement les groupes à des composants.

Recherche de noms de fichiers schéma/circuit/pinout/wiring/hardware/TPU dans les arbres de l'archive et de la base (API arbres récursifs, non tronqués) : aucun schéma de liaison des étages identifié par ces noms. Ne prouve pas l'absence de documentation sous d'autres noms ou de schémas externes. Attribution physique non résolue; la recherche devra utiliser un nouveau schéma ou une chaîne d'accès indirecte, pas répéter le balayage direct du port.

## Bilan
36 consommateurs directs des deux indicateurs, 171 occurrences absolues du port E, dont les voies de défaut déjà connues ne sont pas recomptées. Aucun nouveau DTC électrique individualisé. Inventaire antérieur 81 inchangé, non recompilé. Suite : recherche d'autres causes d'anomalies moteur via les producteurs de défauts non encore attribués, ou nouvelle preuve matérielle sur groupes. Aucun changement de programme, DLL, affichage, test ou workflow; aucune commande ECU, compilation ou run manuel, aucune validation matérielle.
