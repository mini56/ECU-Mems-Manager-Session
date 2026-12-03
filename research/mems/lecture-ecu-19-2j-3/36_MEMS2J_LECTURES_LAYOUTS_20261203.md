# MEMS 2J — vérification des lectures supplémentaires et variantes 03/12/2026

Archive source : ef3a6a52844fa535f903e58dc3a177de55db6ac3. Les neuf BIN du dossier firmwares-extraits/Firmware Archive/Rover MEMS 2J/ ont été lus en base64 via GitHub, puis les tables de descripteurs ont été parcourues à partir de l'adresse ROM moins 0x100000. Les sept XF3 ont été relus pour les symboles et conversions. Aucun accès matériel ni compilation.

| BIN | Adresse ROM | Entrées parcourues | Données 0B | Données 0C |
|---|---|---:|---:|---:|
| adjmp002 | 11177E | 32 | 13 | 20 |
| adjmp003 | 111870 | 32 | 13 | 20 |
| kmj7p003 | 112B9E | 34 | 19 | 28 |
| kmj7v001 | 113540 | 33 | 19 | 28 |
| ksj3p008 | 11204C | 32 | 13 | 20 |
| ksj3p010 | 111F2E | 33 | 13 | 20 |
| ksjbi009 | 111B1C | 33 | 13 | 20 |
| ksjbp005 | 111AD4 | 33 | 13 | 20 |
| ksjbp007 | 111B32 | 33 | 13 | 20 |

Onze identifiants présents dans les neuf tables : 04, 0E, 14, 15, 16, 18, 20, 24, 32, 33, 35. 17 présent dans les deux KMJ. Masques de permissions identiques : 04/14/15/16/20/35 = 06 ; 0E/18/32/33 = 07 ; 24 = 04 ; 17 = 06. Les réponses négatives du calculateur restent respectées, conservées et ne deviennent pas une liste noire.

ADJMP003.asm : service 21 à 10BB9C, contrôle longueur à 10BBB6, recherche de table à 10BBD2, contrôle du masque à 10BC10 puis appel de sub_10BEFC. La routine sélectionne base RAM 0 (10BF3A), ROM 0x100000 (10BF48) ou base a5 (10BF50), puis copie de l'adresse source vers le tampon de réponse (10BF74) et calcule le checksum. Les nouvelles requêtes sont exclusivement 21/id ; aucune commande de changement de mode, d'actionneur ou d'écriture. La présence d'un sélecteur ROM ne transforme pas le champ en RAM. 0E, 32, 33 notamment restent bruts lorsque leur sens n'est pas démontré. Les autres routines de copie des variantes ne sont pas individuellement désassemblées dans ce contrôle.

0B : descripteurs de longueurs 4/8/1 dans sept BIN, 6/12/1 dans deux KMJ. XF3 : charge SW x0,002 ms, angles SW x0,1 degré. Le mot C034 de la capture est -16332 signé : conservé brut, pas qualifié de temps physique. Les angles ne sont pas assimilés à l'avance avant PMH. 0C : 2/16/2 ou 2/24/2 ; durée calculée sur 32 bits signés, temps mort terminal. 0A offset 8 : moyenne de correction ou correction du banc 2 selon variante, unité commune %, pas d'attribution automatique. 3A format long KMJ7P003 : deux mots d'adaptation à partir de 6. 20 : mot non signé 32 bits. Les octets restants restent disponibles dans les deux vues et le journal.

Décision : rotation 4 lectures principales et 2 supplémentaires par cycle, 09 et 19 inchangées en tête ; 34 IDs dans le plan total. Pas d'identité firmware forcée. Tests sources adaptés, exécution et validation physique non réalisées.
