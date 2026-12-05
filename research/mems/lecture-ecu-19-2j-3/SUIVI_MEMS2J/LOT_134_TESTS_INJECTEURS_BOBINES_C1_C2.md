# Lot 134 — identification des tests C1 (bobines) et C2 (voies d'injection)

05/12/2026. Base 4d4e328163f1987b5ea36e7fe56eb3cd9c6c3e7b. AGENTS.md, registre, index, lots 46, 49, 82, 84, 132, 133 consultés. Sources primaires : neuf ASM et sept XF3 de ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Analyse statique, aucune commande envoyée.

## 1. Tables et attribution comparées

| ROM | Table service 31 | C1 routine | C2 routine | Nombre de voies normales injection | Borne haute C1 | Borne haute C2 après soustraction |
|---|---|---|---|---|---|---|
| ADJMP002 | 1119FA | 10AF32 | 112154 | 4 | 2 | 4 |
| ADJMP003 | 111AEC | 10AF3C | 112246 | 4 | 2 | 4 |
| KMJ7P003 | 112E48 | 10C2AA | 1136CE | 6 | 3 | 6 |
| KMJ7V001 | 1134D4 | 10ED48 -> 10C48C | 10ED50 | 6 | 3 | 6 |
| KSJ3P008 | 11226C | 10B4A6 | 1128F2 | 4 | 2 | 4 |
| KSJ3P010 | 1121BE | 10B4E8 | 112918 | 4 | 2 | 4 |
| KSJBI009 | 111DA6 | 10B0EC | 112500 | 4 | 2 | 4 |
| KSJBP005 | 111D5E | 10B0C6 | 1124B8 | 4 | 2 | 4 |
| KSJBP007 | 111DBC | 10B0EC | 112516 | 4 | 2 | 4 |

Huit tables d'entrées de six octets : C1 et C2 ont toutes deux un masque 04 (accès total). KMJ7V001 : table de pointeurs C0–DA, C1 index 1, C2 index 2 ; 10DF0C–10DF40 exige le bit de mode 2, sauf CB. Les adresses sont preuves de code, pas listes de permission. Le lot 49 établit déjà le masque général 06 de service 31 ; le masque 04 des sous-commandes est une condition supplémentaire. Pas de contournement de session.

## 2. C2 — preuve d'identification injection

Dans les huit ASM dont les routines hautes sont affichées comme données, reconstruction des octets big-endian dc.l/dc.w/dc.b à partir de la base du bloc de 2048 octets (longueur vérifiée), découpage à l'adresse exacte du pointeur de table. KMJ7P003 traverse la limite 1136F0 ; les mots suivants prolongent la séquence. KMJ7V001 possède un désassemblage direct de la routine. Les huit signatures concordent avec ce dernier. La comparaison signée du mot index après soustraction de 1 n'établit pas de borne inférieure ; il existe aussi un indice supplémentaire par rapport à la boucle d'injection normale. Ces anomalies imposent de ne pas déduire une plage sûre du seul comparateur.

| ROM | Base bloc brut C2 | Mot de calibration C2 relatif a5 | Routine normale injection (lecture temps mort / écriture) |
|---|---|---|---|
| ADJMP002 | 111AA0 | 0236 | 103A5C / 103B1A |
| ADJMP003 | 111B94 | 023C | 103A5C / 103B1A (homologue) |
| KMJ7P003 | 112EF0 | 025E | 104D92 / boucle 104D56 |
| KMJ7V001 | ASM direct | 025E | 104E9E / 104F5C |
| KSJ3P008 | 11230C | 0248 | 103AA2 / boucle 103A66 |
| KSJ3P010 | 112264 | 024C | 103A5E / boucle 103A22 |
| KSJBI009 | 111E4C | 0238 | 103A5E / boucle 103A22 |
| KSJBP005 | 111E04 | 0238 | 103A4C / boucle 103A10 |
| KSJBP007 | 111E64 | 0238 | 103A5E / boucle 103A22 |

ADJMP002 C2 : signature initiale 4247 1E39 0000 0549 5347 0C47 0004 6F0A ; voie de paramètre à FFFFFF40, écriture 316D 0236 0002, puis demande de service 7A01 EDA5 EDA5 8BB8 FE18. Même mécanisme que KMJ7V001 10ED50–10ED8C. L'adresse de paramètre sélectionnée avance de 16 octets par indice, les blocs démarrent au canal TPU 4. La boucle normale utilise 4 blocs (ADJMP002 103A2A–103A34), ou 6 (KMJ7V001 104E6C–104E76). ADJMP002 : 103A5C lit sf_deadtime_final[1] 04B2 (XF3 1225), 103A86 lit sf_inj_angle[1] 04B6 (1229), 103AD0/103B00 lit sf_pw_final[1] 0264 (774), 103B1A écrit mc_inj_pulsewidth_1 00B2 (1036). KMJ7V001 mêmes étapes 104E9E, 104EC8, 104F12/104F42, 104F5C ; symboles 0570, 0578, 02EC, 00D0 (XF3 1262, 1270, 792, 1061). Les sept XF3 confirment les symboles de temps mort, angles et durées d'injection associés aux variantes ; les deux KSJ3 sont homologues.

C2 est donc identifié comme une demande de test de voie d'injection, non de bobine. Une demande de service matériel ne démontre ni l'ouverture mécanique d'un injecteur ni sa durée. Les mots de calibration C2 ne sont pas assimilables à des définitions RAM de même adresse ; valeur active, échelle et correspondance physique canal/cylindre restent non établies. Sur Mini MPI, notamment, quatre voies logicielles normales ne prouvent pas quatre étages physiques indépendants : tenir compte des deux groupes du montage, sans déduire leur affectation du seul indice. Aucun test de l'indice supplémentaire ou de zéro. Ne pas envoyer un test C2 moteur tournant : la routine examinée ne comporte pas le contrôle explicite du régime de C1, ce qui ne signifie pas que les conditions amont l'autorisent. Imposer moteur arrêté et protections matérielles, à justifier avec les conditions de réception et de retour normal.

## 3. C1 — test de bobine avec mesure de charge

Neuf entrées C1 relues directement. Toutes commencent par une comparaison du régime à zéro (RAM 00B4, 00D2 ou 0108 selon la ROM). Sept XF3 nomment mc_engine_speed (ADJMP002 1034, ADJMP003 1043, KMJ7P003 1087, KMJ7V001 1058, KSJBI009 1039, KSJBP005 1044, KSJBP007 1044). Si non nul, chemin de refus. ADJMP002 10AF40–10AF64 sélectionne la voie dans le quartet bas, avec limites 1–2 ; KMJ7V001 10C49A–10C4BA sélectionne l'octet et contrôle 1–3. Les autres variantes comparées utilisent le quartet bas et les bornes du tableau. Les blocs de paramètres sont à FFFFFF10, distincts des blocs injection C2.

ADJMP002 10AF7A–10B0F4 : reconfiguration du canal, capture de deux valeurs de temps, deux opérations matérielles avec mots 89 et 8A, surveillance du port FFFFFA19 et du registre FFFFFE20, réinitialisation de la configuration normale par sub_103836. 10B0FA–10B102 calcule la différence et écrit 037C, nommé kp_coil_charge_time (XF3 1015, microsecondes). Le sélecteur sauvegardé 04FF est nommé kp_coil_fire_option (XF3 1274). KMJ7V001 10C4D0–10C620 : même organisation, restauration par 104C78, différence 10C626–10C62E écrite en 041C ; définition symbolique du résultat non retrouvée dans le XF3 KMJ7V001, ne pas inventer une lecture générique. Les cinq autres XF3 avec symbole kp_coil_charge_time (ADJMP003, KMJ7P003, KSJBI009, KSJBP005, KSJBP007) corroborent le sens du test. Le chemin ADJMP002 distingue une option haute 10 (10B014–10B060) ; KMJ7V001 n'a pas cette branche au site homologue. Signification précise de cette option à qualifier avant émission.

Le test est une sollicitation de bobine avec mesure du temps de charge, pas une preuve d'étincelle ni d'énergie secondaire. Plusieurs boucles attendent un événement matériel sans borne de temps explicite visible (ADJMP002 10AFB0, 10B00C, 10B08E, 10B0E8 ; KMJ7V001 10C506, 10C562, 10C5BA, 10C614). La restauration normale existe mais n'est atteinte qu'après les attentes ; un timeout PC ou une déconnexion ne garantit pas la fin de la routine. Pas d'arrêt manuel ECU universel déduit. Vérifier la sortie du test et la lecture éventuelle du résultat via 61/23, sans extrapolation des adresses ni envoi de commandes brutes à l'utilisateur. Les conditions matérielles (allumage haute tension, carburant isolé lors des essais de bobine, véhicule immobilisé) doivent être explicites.

## 4. Raccordement à préparer et limites

Deux fonctions nouvelles identifiées sur neuf ROM : test de voie d'injection et test de bobine avec mesure de charge. Le lot 46 établit le retour 71/ID, non la réussite électrique ; ne pas assimiler cet ACK à la mesure ou au mouvement. Les longueurs exactes de réception pour C1/C2, les options, la durée de C2, les éventuelles lectures de résultat et la terminaison sûre (notamment attente bloquante C1) restent à établir. Il faut distinguer tests ponctuels de ces deux voies et forçages continus 30. Aucune nouvelle commande envoyée ni mise en production, aucun changement DLL, affichage, autres générations, tests, workflow. Aucun run ou validation matérielle. Ne pas reporter le raccordement des autres actionneurs déjà prouvés en attendant l'attribution fine de ces deux fonctions, mais ne pas déclarer opérationnel un bouton sans arrêt et transport qualifiés.
