# MEMS 2J — durées internes au démarrage, minimum et avance de ralenti
03/12/2026. Base aa4829e7f1cbd1ecb0fa275dc57d5a3ffb6bea8c. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Sept XF3 (VOLATILE STORAGE) et neuf ASM examinés. sf_pw_minimum[1..2] (SL/SD, ×0,001 ms) suit le tableau sf_pw_corr, sans dépasser la fenêtre existante. sf_pw_final_elec_1, sf_pw_cranking_base, sf_pw_crkg_bv_adj, sf_pw_crkg_decayed (SL/SD ×0,001 ms) précèdent ts_async_pw de 16,12,8,4 octets. ign_adv_base_or_idle (SW ×0,1°) se trouve à ign_adv_angle+4. ts_async_ctrl_sv (SB, état 0/1) précède ts_ctrl_adjust_sv d'un octet; ne pas confondre avec l'état transitoire 0..3 ou le compteur. Les KSJ3 sans XF3 ont des séquences homologues, unités reprises des sept XF3, validation physique nécessaire.

| ROM | Minimum RAM / instruction écriture | RAM électrique, base, batterie, décroissance | Écritures ASM correspondantes | RAM avance base/ralenti / instruction de copie de l'avance de base | RAM état asynchrone / lecture ASM |
|---|---|---|---|---|---|
| ADJMP002 | 0284 / 1110B2 | 0248,024C,0250,0254 | 11025E,1107F0,110818,110904 | 0346 / 10ADBA | 0535 / 111308 |
| ADJMP003 | 0284 / 1111A4 | 0248,024C,0250,0254 | 110350,1108E2,11090A,1109F6 | 0346 / 10ADC0 | 053F / 1113FA |
| KMJ7P003 | 0318,031C / 1124D6 | 02C8,02CC,02D0,02D4 | 111682,111C14,111C3C,111D28 | 03EE / 10C132 | 05FE / 11272C |
| KMJ7V001 | 031C,0320 / 112E9E | 02CC,02D0,02D4,02D8 | 1120BE,11260A,112632,1126FE | 03F2 / 10C314 | 0606 / 113084 |
| KSJBI009 | 02E4 / 110FEE | 02A8,02AC,02B0,02B4 | 1101CA,1106C2,1106EA,1107B6 | 03A4 / 10AF74 | 0596 / 1111F6 |
| KSJBP005 | 0290 / 110FC8 | 0254,0258,025C,0260 | 1101A4,11069C,1106C4,110790 | 0350 / 10AF4E | 0542 / 1111D0 |
| KSJBP007 | 0290 / 111004 | 0254,0258,025C,0260 | 1101E0,1106D8,110700,1107CC | 0350 / 10AF74 | 0542 / 11120C |
| KSJ3P008 | 029C / 111540 | 0260,0264,0268,026C | 11071C,110C14,110C3C,110D08 | 035E / 10B32E | 0556 / 111748 |
| KSJ3P010 | 029C / 111400 | 0260,0264,0268,026C | 1105DC,110AD4,110AFC,110BC8 | 035E / 10B370 | 0554 / 111608 |

Deux banques uniquement pour les KMJ, par les XF3 et les boucles indexées déjà examinées; les durées sont des variables internes calculées et ne prouvent pas la durée réelle d'ouverture d'un injecteur. L'avance intermédiaire +6 n'est pas ajoutée : preuve ASM insuffisante pour KSJ3. La durée restante avant injection n'est pas ajoutée : les preuves homologues sont incomplètes.

Fenêtres conservées au nombre de cinq : 16/32,24,10,2,12 octets, toutes de longueur distincte par ROM, aucune au-delà de 34. Les deux fenêtres étendues ajoutent 17 octets utiles au total sur un cycle complet des cinq requêtes; aucune requête supplémentaire. Aucun changement de commandes ordinaires 21. Les lectures absolues nécessitent toujours une adresse documentée et une identité concordante, jamais une condition pour lire les réponses ordinaires. Les huit champs (sept sur variantes à une banque) sont ajoutés en fin de registre additional2JFields, utilisé par tableaux, Analyse et CSV; valeurs et octets d'origine conservés par le mécanisme de preuve existant. Les cadrans historiques, leurs plages et la DLL ne changent pas. Tests sources des neuf fenêtres, adresses, deux banques, conversions, état distinct et corrélation de réponse. Pas de compilation ni test matériel.
