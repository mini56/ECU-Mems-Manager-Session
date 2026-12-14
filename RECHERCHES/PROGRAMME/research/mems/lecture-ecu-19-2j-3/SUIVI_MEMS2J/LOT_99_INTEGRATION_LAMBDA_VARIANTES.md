# Lot 99 — attribution des champs lambda de 61/0A et 61/13

04/12/2026. Base 80536a7c5fb2cc7b82478f6430483f30e459d215. AGENTS.md, registre, rapport 35, lot 86 consultés. Réutilisation des preuves existantes, vérification ciblée de sept descripteurs 0A et des symboles XF3 (archive ef3a6a52844fa535f903e58dc3a177de55db6ac3). Aucun nouveau balayage général de ROM.

| ROM | Descripteur 0A | Adresse mot offset 8 | Symbole offset 8 | Adresse mot offset 10 |
|---|---|---|---|---|
| ADJMP002 | 111806 | 0484 | fb_pw_avg_corr[1] | 045A |
| ADJMP003 | 1118F8 | 048E | fb_pw_avg_corr[1] | 0464 |
| KMJ7P003 | 112C26 | 0520 | fb_pw_correction[2] | 04F0 |
| KMJ7V001 | 1135C8 | 0526 | fb_pw_correction[2] | 04F6 |
| KSJBI009 | 111BA4 | 04E8 | fb_pw_avg_corr[1] | 04BE |
| KSJBP005 | 111B5C | 0494 | fb_pw_avg_corr[1] | 046A |
| KSJBP007 | 111BBA | 0494 | fb_pw_avg_corr[1] | 046A |

Les sept descripteurs commencent 0A 06 00 07 et copient sept mots dans l'ordre. Dans les deux KMJ, le mot offset 10 correspond exactement à fb_o2s_volts[2] (SW x0,001 V) ; offset 8 est fb_pw_correction[2] (SW x0,01 %). Dans les cinq autres XF3, le mot offset 8 est fb_pw_avg_corr[1] (SW x0,01 %), et l'offset 10 reste sans attribution. Lot 62 : 61/13 bit 1 nommé banc 2 dans les deux KMJ. Offset 12 = ai_o2_sense_2 conservé comme acquisition existante, non assimilée à la tension utilisée. Aucun sens physique du banc 2 déduit du seul bit ou d'une valeur zéro. Deux KSJ3 sans XF3 et ROM inconnues gardent les champs neutres et octets bruts, sans extrapolation.

Quatre projections additionnelles du catalogue existant, sans nouveau polling ni fenêtre RAM : correction banc 2, tension utilisée banc 2, boucle carburant banc 2 (2 ROM documentées), correction moyenne banc 1 (5 ROM documentées). Les trois champs communs et l'ancien libellé de correction neutre restent inchangés. Identification cohérente au moment de la réception requise uniquement pour attribuer un symbole variant, jamais pour accepter la réponse, conserver les octets ou afficher la mesure commune. Changement/contradiction d'identité invalide les projections antérieures; pas de création de nouvel échantillon à l'arrivée d'une identité. Analyse en direct et relecture : les quatre projections exigent une réception disponible et une identité concordante; les anciennes données brutes restent conservées. Résolution d'identité seulement sur les trames concernées, sans coût ajouté aux autres décodages. Tests sources : dix identités, indépendance des champs, conservation brute, JSON, réponse tronquée, réception avant identification, contradiction. Non exécutés. Aucun DTC nouveau, aucune commande d'écriture. 81 correspondances conservées. Aucun changement de DLL, anciens libellés, géométrie, autres familles, workflow, Setup, publication ni run manuel. Traductions et validation matérielle restent nécessaires. Prochaine priorité : vitesse véhicule et position vilebrequin/AAC, sans conversion supposée.
