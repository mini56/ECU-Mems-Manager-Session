# MEMS 2J — lot 60 : conservation des neuf registres de défauts et limites des voies analogiques

04/12/2026. Base a06d9438ef27c28e6d811adfe55b59f0f36eed90, AGENTS.md relu sur la branche fix-documentary-additive-session-161-20261118. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Aucun accès ECU.

## Deux blocs de preuves omis dans les données structurées

Les neuf descripteurs du service 21/19 (rapport 53) ont les longueurs 4,4,4,4,4,2,2,1,1. Le code de faultRegisterEvidence ne conservait que sept blocs dans _faults_2j_registers, alors que la réponse brute conservait déjà les neuf et la page Erreurs les parcourait déjà. Le rapport (diagnosticpanel.cpp, lignes 785–790 sur la base) parcourt la map structurée : il omettait les deux blocs suivants en tant que lignes de preuves distinctes.

| Bloc | Offset | Octets | Clé ajoutée |
|---|---:|---:|---|
| Déclenchements internes des étages de commande | 14 | 4 | drive_detected |
| Second groupe de capteurs | 22 | 2 | sensor_detected |

Les bases RAM de ces blocs sont celles du rapport 53. Le registre d'étages est alimenté par des indications accumulées ; aucun état instantané ni attribution physique supplémentaire n'est affirmé. Ne pas confondre avec les journaux d'étages (18) et de capteurs (24). Aucun changement des clés historiques, des 81 libellés DTC existants ou du code de disposition graphique. Les nouvelles entrées sont exploitées par le parcours existant du rapport. Les données brutes déjà reçues restent disponibles. Les tests ajoutés couvrent neuf blocs présents, zéro réellement reçu, valeurs indépendantes big-endian, blocs tronqués/absents et conservation par les tests existants de refus et d'effacement. Ils ne sont pas exécutés.

## Recherche des bits non attribués

Nouvelle inspection ciblée des instructions directes BSET/BCHG/OR/ORI/MOVE/ADD vers les adresses exactes des blocs 14–27 dans les neuf ASM : ADJMP002, ADJMP003, KMJ7P003, KMJ7V001, KSJBI009, KSJBP005, KSJBP007, KSJ3P008, KSJ3P010. Les écritures BSET retrouvées sont les suivantes (offset/bit, numérotation depuis 0) : 15 et 19 bits 1–4 (bit 0 dans sept ROM), 23 et 25 bits 0,2,3, 24 bit 1, 26 et 27 bits 0,4,5 (bit 1 dans les deux KMJ). Toutes ces positions sont déjà couvertes. Aucun nouveau BSET direct du bit 1 de 23/25 : ne pas considérer pour autant ce bit comme inutilisé ni certifier son attribution air admission. Cette recherche ne couvre pas toutes les écritures indirectes, variantes d'adressage ou blocs machine non désassemblés.

La routine analogique ADJMP002 100E26–100E62 utilise un index de bit d3=d4-1, des seuils bas/haut à 03F4/0434(a5,d3.w*2), des masques long 32 bits. Le XF3 ADJMP002 contient 32 entrées de seuils bas et 32 entrées de seuils hauts (indices 0..31). La routine comporte des appels à indices issus de tables de calibration (100BB4,100C18,100ACE,100CCA) en plus de la boucle directe 0..8 (100DF6). Les 17 canaux nommés dans le décodeur couvrent 51 positions bas/haut/présent. Les 15 indices restants 17..31 correspondent structurellement à 45 positions de bits : cela ne démontre ni leur utilisation sur un véhicule ni 45 défauts physiques nouveaux. Les bits inconnus demeurent conservés, sans libellé physique inventé. Pour ADJMP002, le BIN a une longueur 0x14600, la routine 1017E4 utilise la zone de calibration 114600..116400 hors de ce BIN ; les paramètres effectivement installés ne sont pas établis par le XF3 (qui décrit les index).

Contrôle statique du tableau faultBitLabels sur la base : 81 couples offset/masque uniques, 78 dans la trame documentée de 28 octets, 51 dans les trois masques analogiques. Ce nombre ne change pas. Aucun ajout de P-code ou attribution de composant non démontrée. Les 3 entrées historiques à l'offset 28 restent non démontrées dans le layout 28 octets et sont laissées intactes.

## Périmètre

Deux fichiers de code/test et ce rapport. Aucun nouveau filtrage, aucune nouvelle requête ou écriture ECU, aucune modification DLL, autres générations, workflow, disposition ou ancien libellé. Les deux nouveaux noms de clés de preuve sont techniques, comme les sept précédents ; ils apparaissent dans le rapport existant. Tests C++ préparés mais non exécutés ; pas de run demandé. Non-régression globale, traductions, contrôle matériel et attribution physique des voies non nommées restent ouverts.
