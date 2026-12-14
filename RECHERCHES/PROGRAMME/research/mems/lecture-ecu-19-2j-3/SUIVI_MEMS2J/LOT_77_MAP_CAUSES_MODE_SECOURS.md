# Lot 77 — MAP : distinction des causes de passage en mode secours et état courant

04/12/2026. Base 990a8ff0d14a4325f7da801034de2d2862795d8e. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md et rapports 55, 59, 76 relus. Recherche ciblée anti-répétition dans les rapports 10,11,12,35,36,39,53,73 : aucune occurrence des symboles pbu_* ou des expressions pression/secours recherchées. Le lot 55 documente déjà la correspondance 61/19 23/08 et 25/08 avec pbu_dif_fault_log; le lot 76 inscrit la nouvelle question de distinction des causes et de l'état de secours. Ne pas refaire l'attribution de ces DTC. Le contrôle automatique de tous les anciens rapports en une invocation a atteint la limite d'appels; la vérification d'antériorité est limitée au registre, à l'index et aux rapports nommés, non à tous les fichiers historiques.

## Trois drapeaux et un automate distincts

Source archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 nomment pbu_range_fault_log (historique de secours dû à l'entrée hors plage), pbu_dif_fault_log (historique dû à une fluctuation insuffisante), pbu_active_status (secours en cours) et pbu_ctrl_sv (état 0–3). Les deux KSJ3 sans XF3 ont des séquences homologues, vérifiées sur leurs propres ASM.

| ROM | Hors plage RAM/masque | Fluctuation RAM/masque | Secours actif RAM/masque | Etat RAM | BSET hors plage (premier) / fluctuation / BCLR secours (sortie) |
|---|---|---|---|---|---|
| ADJMP002 | 056E/01 | 0571/01 | 0575/02 | 0523 | 10EFE4/10F024/10F092 |
| ADJMP003 | 0578/01 | 057B/01 | 057F/02 | 052D | 10F0EC/10F12C/10F19A |
| KMJ7P003 | 0642/80 | 0645/80 | 064A/02 | 05EF | 1104B0/1104F0/11055E |
| KMJ7V001 | 064A/80 | 064D/80 | 0652/02 | 05F7 | 110F16/110F56/110FC4 |
| KSJBI009 | 05D2/01 | 05D5/02 | 05D9/04 | 0587 | 10F0CC/10F10C/10F17A |
| KSJBP005 | 057E/01 | 0581/02 | 0585/04 | 0533 | 10F0A6/10F0E6/10F154 |
| KSJBP007 | 057E/01 | 0581/02 | 0585/04 | 0533 | 10F0CC/10F10C/10F17A |
| KSJ3P008 | 0592/01 | 0595/02 | 0599/04 | 0547 | 10F620/10F660/10F6CE |
| KSJ3P010 | 0590/01 | 0593/02 | 0597/04 | 0545 | 10F4C8/10F508/10F576 |

XF3 ADJMP002 : lignes 848,1737,1827,1846; KMJ7P003 : 890,1812,2064,2004; KMJ7V001 : 878,1680,1932,1872. Les lignes ASM de l'écriture du drapeau fluctuation par ROM (ordre tableau) : 26977,27066,29393,30609,27191,27101,27126,27864,27656.

## Nouveau résultat : deux causes et cycle du mode secours

Les neuf automates examinés ont les mêmes transitions. Exemple ADJMP002 table 10EFB2, états 0/1/2/3 vers 10EFC2/10EFDA/10F010/10F07E :
- Etat 0 : efface le secours actif et le bit courant de fluctuation puis entre en 1.
- Etat 1 : si bit 0 de 0017 actif, enregistre hors plage, active le secours et entre en 3. Sinon un autre drapeau moteur (057F bit 3) autorise la transition vers 2.
- Etat 2 : compare deux valeurs RAM aux seuils de calibration (ADJMP002 10F010–10F022, paramètres XF3 pbu_pres_enbi 02BE et pbu_low_dif_limit 02C0; compteur pbu_low_dif_cnt 02A6). Si les deux comparaisons franchissent les seuils dans le sens testé (valeurs RAM strictement supérieures aux mots de calibration), mémorise la cause fluctuation, active le secours et positionne les deux bits DTC déjà connus. Sinon vérifie également le défaut hors plage. Si aucun de ces deux déclenchements et que le drapeau moteur est à zéro, revient en 1.
- Etat 3 : si le drapeau moteur et le défaut hors plage sont tous deux à zéro, efface le secours actif et revient en 1. Les drapeaux de cause ne sont pas effacés dans cette branche. Cela distingue l'activation réelle du secours des causes mémorisées. L'état 3 ne prouve pas une panne physique du capteur : la durite, les conditions d'admission et les conditions du test peuvent être impliquées.

Les intitulés des états sont ceux des sept XF3 (0 inactif, 1 moteur arrêté, 2 contrôle des fluctuations, 3 pression de secours). La cadence et la valeur effective des seuils de calibration ne sont pas établies; ne pas inventer un seuil en kPa ou en secondes. Les transitions du calculateur ne doivent pas devenir des restrictions de connexion du logiciel.

## Accès diagnostique

Nouveau contrôle sur les quatre adresses du tableau pour chacune des neuf ROM, soit 36 adresses, dans les limites des tables 21 du lot 63. Décodage des neuf BIN, parcours des champs directs (longueur codée & C000 == 0) : 616 champs cumulés, neuf marqueurs FF atteints à la limite prévue, aucune intersection directe avec ces 36 adresses. Ce contrôle ne porte pas sur les anciens bits 61/19 du lot 55, ni sur les autres zones déjà étudiées. Les trois drapeaux et l'état pourraient être lus via 23/63 aux adresses prouvées; aucun essai ECU. Ne pas confondre absence de lecture et absence de panne. Conserver les bits voisins bruts. Ne pas inventer de P-code ni compter quatre nouvelles pannes.

## Conclusion

Nouveauté utile : distinguer dans le futur diagnostic MAP une entrée hors plage, une fluctuation insuffisante, un secours encore actif et la phase du contrôle. La correspondance DTC du lot 55 reste acquise; aucune nouvelle entrée intégrée, compteur 81. Neuf ASM, neuf BIN et sept XF3 examinés. Le compteur et la chaîne de calcul de fluctuation restent à qualifier si nécessaires, sinon poursuivre en priorité papillon et démarrage/synchronisation moteur, après contrôle d'antériorité. Aucun changement de programme, DLL, affichage, test ou workflow. Aucun run manuel ni validation matérielle.
