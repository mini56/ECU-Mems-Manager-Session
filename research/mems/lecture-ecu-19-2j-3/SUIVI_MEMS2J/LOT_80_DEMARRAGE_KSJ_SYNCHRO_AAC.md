# Lot 80 — Variantes du démarrage et perte de synchronisation arbre à cames

04/12/2026. Base dcd484d0a4cbe5e75dd7d6b3171b190617b880f8. AGENTS.md relu intégralement; registre, index et rapport 79 consultés. Question nouvelle : chemin homologue d'arrêt des cinq KSJ non résolues, puis drapeau propre AAC des KMJ. Les lots 35 et 61, référencés dans l'index, couvrent déjà positions et états de synchronisation 61/11; le lot 79 couvre validation de dent manquante vilebrequin. Ne pas les recompter. Vérification d'antériorité ciblée, non exhaustive.

Source archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

## Cinq variantes restantes du démarrage

| ROM | RAM état moteur | RAM timer arrêt (mot) | RAM signal vilebrequin / masque | RAM moteur démarré / masque | RAM démarré depuis mise sous tension / masque | CMP timer / retour état 1 | Ligne ASM CMP |
|---|---|---|---|---|---|---|---|
| KSJBI009 | 057B | 0168 | 027F/08 | 05D3/02 | 05DA/10 | 10DAD8/10DAF6 | 24615 |
| KSJBP005 | 0527 | 0116 | 022D/08 | 057F/02 | 0586/10 | 10DAB2/10DAD0 | 24555 |
| KSJBP007 | 0527 | 0116 | 022D/08 | 057F/02 | 0586/10 | 10DAD8/10DAF6 | 24555 |
| KSJ3P008 | 053B | 0116 | 0236/08 | 0593/02 | 059A/10 | 10E02C/10E04A | 25288 |
| KSJ3P010 | 0539 | 0116 | 0236/08 | 0591/02 | 0598/10 | 10DED4/10DEF2 | 25080 |

Les trois XF3 KSJ disponibles nomment ms_ctrl_eng_stat_sv (838,846,846), ms_eng_stop_timer@ (1478,1482,1483, unité ms), ms_engine_started (1759,1763,1764) et ms_engine_had_start (1861,1865,1866). Les deux KSJ3 sans XF3 ont des séquences homologues, et les masques sont confirmés par écritures ASM.

Exemple KSJBI009 : état 0 à 10DA1E–10DA36 efface le drapeau démarré et celui depuis mise sous tension. La branche 10DAD8–10DAFC teste le timer <=0 puis l'absence de signal vilebrequin. Elle positionne le bit 5 de 05D9, efface le bit 3 de 05D8 et retourne directement à l'état 1. Contrairement aux quatre variantes du lot 79, elle ne teste pas le drapeau ms_eng_std_this_time et n'écrit pas le bit ms_failed_start dans cette branche. Les cinq KSJ ont la même différence. Les branches de démarrage réussi positionnent ms_engine_started et ms_engine_had_start (KSJBI009 10DA92/10DA98 et 10DB5A/10DB60; KSJBP005 10DA6C/10DA72 et 10DB34/10DB3A; KSJBP007 10DA92/10DA98 et 10DB5A/10DB60; KSJ3P008 10DFE6/10DFEC et 10E0AE/10E0B4; KSJ3P010 10DE8E/10DE94 et 10DF56/10DF5C).

Conclusion limitée : absence de mémorisation spécifique de l'échec dans les cinq chemins homologues, non preuve d'absence de tout autre mécanisme dans le firmware. Ne pas attribuer arbitrairement un bit ms_failed_start sur KSJ. La gestion du démarrage et de l'arrêt est désormais examinée sur neuf ROM; le drapeau spécifique reste prouvé seulement sur quatre. Les deux états démarré et démarré depuis mise sous tension ne sont pas un DTC d'échec.

## Drapeau spécifique de perte de synchronisation AAC (deux KMJ)

| ROM | RAM perte/masque | RAM état AAC | RAM signal AAC/masque (1 OK) | RAM position AAC (mot) | RAM décalage AAC/vilebrequin (mot) | BCLR / deux BSET | Deux BTST / retours état 1 et 2 |
|---|---|---|---|---|---|---|---|
| KMJ7P003 | 02A4/04 | 01E1 | 029E/80 | 0088 | 008E | 10154E/101566/10157C | 101162/1011CE ; 10117C/1011E8 |
| KMJ7V001 | 02A7/04 | 01E3 | 02A1/80 | 0088 | 008E | 101528/101540/101556 | 10113C/1011A8 ; 101156/1011C2 |

XF3 KMJ7P003 : cam_lost_sync_sig ligne 1699, cam_input_control_sv 819, cam_signal_status 1866, cam_position 957, cam_to_crank_error 958, cam_missing_tooth_found_sig 1853, paramètre cam_missing_tooth 30. KMJ7V001 : respectivement 1567,803,1734,945,946,1721,29. Le décalage est déclaré signé SW x0,1 degré dans les deux XF3; sa chaîne de calcul n'est pas analysée dans ce lot. La position 0088 est déjà un champ de 61/11, ne pas la recompter.

KMJ7P003 ASM lignes 3017–3042 : efface le bit perte, charge paramètre a5+0094 (cam_missing_tooth), teste bit 3 de 02A5 (détection dent manquante AAC). Si le bit est actif et la position 0088 diffère de la calibration, positionne perte; si elles sont égales, positionne signal AAC OK. Si le bit est inactif, positionne perte lorsque la position égale la calibration. KMJ7V001 séquence homologue lignes 2997–3022 avec bit 3 de 02A8. Les deux chemins par ROM testent le résultat et, s'il est actif, relancent l'automate AAC en état 1 ou 2. États XF3 : 0 inactif, 1 attente synchronisation AAC ou vilebrequin, 2 attente synchro AAC, 3 attente synchro vilebrequin, 4 validation position AAC, 5 attente perte synchro vilebrequin. Ce drapeau signale une incohérence de synchronisation, pas une preuve de capteur HS ni un historique permanent. L'attribution d'un drapeau analogue aux sept autres ROM n'a pas été établie dans ce lot.

## Export direct

Sept BIN décodés depuis base64, descripteur initial unique 00 06 00 0A et dix longueurs 0002, parcours jusqu'au FF. Champs directs (longueur & C000 == 0) : KMJ7P003 70, KMJ7V001 67, KSJBI009 70, KSJBP005 70, KSJBP007 70, KSJ3P008 67, KSJ3P010 70; total 484. Pour les deux KMJ, quatre zones par ROM : perte, automate AAC, signal AAC, mot décalage (cinq octets). Pour les cinq KSJ, trois zones : automate moteur, drapeau démarré et drapeau depuis mise sous tension. Total 23 zones (25 octets). Aucune intersection directe avec les champs des tables. Les autres variables du tableau ne font pas partie de cette vérification. Cela n'exclut pas les copies indirectes ou une lecture mémoire 23/63 ciblée. Le fonctionnement commun ne doit pas dépendre de ces cartes RAM.

## Bilan

Sept ASM et sept BIN examinés pour les nouveaux résultats, cinq XF3 (trois KSJ, deux KMJ). Ne pas déclarer neuf ASM nouvellement analysés : le résultat cumulatif démarrage s'appuie sur le lot 79 pour les quatre autres variantes. Aucun DTC supplémentaire intégré; inventaire précédent 81 inchangé, non recompilé. Suite : autres indicateurs AAC hors KMJ et chaîne de calcul du décalage seulement si utile, puis injection et allumage. Aucun changement de programme, DLL, affichage, test ou workflow. Aucune commande ECU, aucun run manuel ni validation compilée ou matérielle.
