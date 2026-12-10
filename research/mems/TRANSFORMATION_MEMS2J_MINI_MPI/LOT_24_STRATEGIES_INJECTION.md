# Lot 24 — Comparaison des stratégies d'injection
Sources primaires : quatre ASM, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, et définitions XF3 correspondantes.
| Firmware | Comparaison seuil groupé | État stratégie RAM | Routines modes 1/2/3 |
|---|---|---|---|
| ADJMP002 | 1103F0 | 052E | 1104DC/1104EC/1104F4 |
| ADJMP003 | 1104E2 | 0538 | 1105CE/1105DE/1105E6 |
| KSJBP005 | 1102F4 | 053B | 1103E0/1103F0/1103F8 |
| KSJBP007 | 110330 | 053B | 11041C/11042C/110434 |
Les quatre routines homologues utilisent des seuils et hystérésis via A5, des drapeaux RAM et des états 1/2/3 (banked/grouped/sequential selon XF3). Les trois sous-routines écrivent respectivement 0x1C20/4, 0xE10 et 0x1C20, soit 1800,3600,7200 unités brutes, dans une variable commune à chaque ROM. Signification angulaire 180/360/720 degrés plausible, à confirmer par consommateur.
ADJMP002 1105BC et KSJBP007 1104FC : machines à six états homologues. Différence de seuil immédiat #0x3E8 (1000) contre #0x2710 (10000) sur variable de correction candidate (RAM 03EA contre 03F0), observée aussi ADJMP003 et KSJBP005 dans le contrôle voisin. Ne pas conclure à un seuil de régime ni à une différence physique : facteur d'échelle potentiellement différent, à vérifier XF3. 
Conclusion : sélection de stratégie et intervalles internes communs 4/4 ; aucune preuve à ce stade que les affectations physiques des canaux injecteurs soient déterminées uniquement par calibration. Prochaine cible : routines de programmation TPU et tables de correspondance des sorties, identifier les paramètres de peuplement et leur provenance, puis comparer les échelles de correction. Aucun essai ECU, aucune modification code/DLL, aucun run.
