# ISO0008 — Registre de suivi de l'analyse TestBook
Dernière mise à jour : 14 décembre 2026.
## Règles de suivi
- Consulter ce registre avant tout nouveau lot. Ne pas répéter les recherches terminées, sauf anomalie documentée.
- Ajouter chaque lot, fichiers étudiés, fonctions identifiées, commandes et réponses validées, points non résolus et prochaine étape.
- Distinguer une fonction documentée, une routine binaire identifiée et une commande ECU effectivement validée.
- Aucune modification du programme, de sa DLL ou de son affichage sans suivre les règles du projet. Aucun run CI demandé pour ce lot.
## Lot 01 — Inventaire et identification constructeur
Statut : terminé pour les deux premiers morceaux.
Source : ISO0008/part-0001.bin et part-0002.bin, lus en base64 via GitHub puis décodés et concaténés en mémoire. ISO9660 CD001. 11 morceaux présents, 208 171 008 octets au total.
40 000 000 premiers octets analysés. 4 482 fichiers recensés, 4 465 entièrement accessibles (99,62 % par nombre de fichiers, pas par volume). 17 fichiers non lus intégralement. BIN : 108 DLL, 81 EXE, 1 BAT, 1 INI. DIAGTEXT : 4 215 TSG, 37 TXG, 1 TBG.
### DLL identifiées par leur contenu interne
| Fichier | Calculateur | Offset absolu (octets) | Taille |
|---|---|---:|---:|
| BIN/DAVP0027.DLL | MEMS 1.6/1.9/Dragonfly | 27918336 | 37888 |
| BIN/DAVP0046.DLL | MEMS 2J/Thunder | 32397312 | 59392 |
| BIN/DAVP0078.DLL | MEMS 3 | 33675264 | 72704 |
| BIN/DAVV0017.DLL | 5AS | 23599104 | 23040 |
| BIN/DAVV0032.DLL | 5AS mode Lucas | 15267840 | 9728 |
| BIN/DAVI0021.DLL | Airbag EC5/RC5 | 23574528 | 23040 |
| BIN/DAXX0038.DLL | Interface de communication EC5/RC5 | 15544320 | 10240 |
### Lot 02 — Identification des fonctions (premier passage terminé)
Les DLL DAVI0021, DAXX0038 et DAVP0046 sont au format Windows NE (16 bits). Leurs tables d'exports ont été lues. Les noms de routines ne sont pas des commandes sur le fil.
- DAVI0021 : lecture des données et DTC, effacement des DTC, mise à l'échelle, gestion de la communication. États de défaut : absent, intermittent, permanent.
- DAXX0038 : couche de communication EC5/RC5, fonctions d'émission et réception de paquets, gestion des délais et de la liaison.
- DAVP0027 : identification MEMS, données par identifiant local/global, mise à l'échelle et commande d'actionneurs.
- DAVP0046 : identification, lecture des données et DTC, effacement, routines de test, gestion de session, actionneurs, mise à l'échelle.
- DAVP0078 : identification, VIN, lecture des données et DTC, effacement, routines de diagnostic, actionneurs, statut de session.
- DAVV0017 et DAVV0032 : identification des deux modes 5AS, lecture/gestion des données et liaison.
### Cartes MEMS 2J confirmées
| Fichier DIAGTEXT | Fonction |
|---|---|
| DDBR3902.TSG | Identification ECM et paramètres moteur |
| DDBR3907.TSG | Test tension batterie |
| DDBR3915.TSG | Tests des sorties |
| DDBR3990.TSG | Lecture et affichage DTC |
| DDBR3600.TSG | Distinction défaut actif/intermittent |
| DDBR4101.TSG | Test individuel des injecteurs, répétition et confirmation auditive |
| DDBR4200.TSG | Lecture distincte de l'état de la ligne antidémarrage et de l'état de sécurité ECM |
| DDBR4403.TSG | Réinitialisation des valeurs adaptatives |
| DDBR4406.TSG | Autotest ECM avec lecture des résultats |
| DDBR4703.TSG | Correction avance |
| DDBR4704.TSG | Correction richesse |
| DDBR5101.TSG | Test MAP |
| DDBR5201.TSG | Test IAC ; position et variation du régime |
| DDBR5202.TSG | Correction ralenti |
| DDBR5203.TSG | Réglage butée papillon |
| DDBR5305.TSG | Test circuit capteur vilebrequin |
| DDBR5401.TSG | Pompe et relais carburant |
| DDBR5402.TSG | Chauffage lambda |
| DDBR5405.TSG | Sonde lambda |
| DDBR5501.TSG | Test purge canister |
| DDBR5502.TSG | Rapport cyclique purge |
| DDBR5601.TSG | Ventilateurs |
| DDBR5602.TSG | Embrayage climatisation |
| DDBR5704.TSG | Test potentiomètre papillon |
| DDBR5904.TSG | Test VIS/VVC |
| DDBR5905.TSG | Test vannes VVC |
| DDBR5913.TSG | Test bobines, temps de charge en microsecondes |
| DDBRRTI4.TSG / DDBRRTI6.TSG | Mesures temps réel 4/6 cylindres |
### SRS : identification et code-barres
DDJH1610.TSG affiche type ECU, code-barres, configuration des allumeurs et identifiants. Le rattachement exact de cette carte au RC5 reste à établir. DDJH1020.TSG concerne l'ABS : ne pas le confondre avec le RC5. Aucune commande code-barres RC5 confirmée.
### Résultats à ne pas surestimer
Aucune nouvelle trame ECU complète (requête/réponse) validée dans ces lots. Aucun test matériel. Les TSG sont des ressources textuelles de diagnostic, pas une preuve du codage des requêtes. Les DLL constructeur n'ont pas été modifiées et les résultats ne sont pas encore raccordés au programme.
### Fichiers restant à lire intégralement
12 TSG : DDFH0009, DDFH0033, DDFM0009, DDFM0025, DDFM0033, DDFT0009, DDFU0009, DDFU0033, DDFV0009, DDFV0015, DDFV0025, DDFV0033.
ROVER/DREG008Y/ROVER.DAT (147 667 300 octets), ROVER.IDX, GERMAN/ROVER.IDX, GERMAN/MOD1/DER1/ROVER.IDX et TOPIC1.IDX.
## Prochain lot 03 — À faire
1. Localiser les cartes compilées et leurs liens vers les DLL, en commençant par ROVER.DAT et les index associés.
2. Examiner les tables de communication du RC5 (lecture identification, code-barres, défauts et réponses).
3. Rechercher les paramètres des tests injecteurs, bobines et autotest du MEMS 2J et les lectures distinctes des états de diagnostic.
4. Comparer les résultats au code et aux recherches déjà présents dans le dépôt avant toute intégration.
5. Mettre à jour ce registre avec les preuves, offsets, requêtes/réponses validées et limites.


## Lot 03 — Cartes compilées SML et index (premier passage)
Statut : cartes localisées et appels identifiés ; extraction des trames non terminée.
Sources : morceaux 1, 2, 3, 10 et 11, décodés en mémoire. Les offsets ci-dessous sont absolus dans l'ISO, base zéro.
- ROVER/DREG008Y/ROVER.DAT : offset 38471680, 147667300 octets ; en-tête RIFF/key ; cartes .SS compilées Hewlett-Packard SML Version 5.00m.
- ROVER.IDX : 186945536 ; GERMAN/ROVER.IDX : 193892352 ; GERMAN/MOD1/DER1/ROVER.IDX : 200355840 ; TOPIC1.IDX : 204107776. Les index contiennent des références .SS et .NSG ; format complet non encore décodé.
### MEMS 2J
| Carte | Offset nom interne | Éléments identifiés |
|---|---:|---|
| DDBR4101.SS | 48643687 | INJECTOR1 à INJECTOR6 ; appels DAVP0050.EXE ; variables INJFAULT, CIRCUITFAULT, FAULTFOUND |
| DDBR5913.SS | 48866926 | TESTCOIL1 à 3, READCOIL1 à 3 ; appels DAVP0050.EXE ; CHTIMECOIL1 à 3, COILTIME, COILFAULT |
| DDBR4406.SS | 48704888 | ECUTEST, READRESULTS ; appels DAVP0050.EXE ; TESTPASSED, ECUFAULT, ROMFAULT, ADCFAULT, BOTHFAULTS, DISPFAULT |
Les six injecteurs et trois bobines correspondent à une carte générique quatre/six cylindres ; ne pas en déduire le nombre de sorties d'un Mini MPI.
### SRS EC5/RC5
- DDJHCOMM.SS : nom interne à 50261619. SETEC5 à 50266393, SETRC5 à 50266611 ; RF_EC5 et RF_RC5 à 50267829 et 50268043. WAKECOMMS1, INITCOMMS, SHUTCOMMS, READIDENT appellent DAVI0022.EXE. CLEARFAULTS, READFAULTS, FIRSTFAULT, NEXTFAULT, LISTFAULTS.
- DDJH1610.SS : nom interne à 50128670 ; GETECUIDENTS, PROCESSIDENT, DISPLAYIDENT ; référence GETECUIDENTS vers DDJHCOMM.SS à 50087007 ; variable $SBARCODE à 50134410. La carte commune expose $SBARCODE à 50274301 et @SBARCODE à 50274323, $IIDENT1 à $IIDENT15, $IALLSQUIBS, $SSRSECUID, FAULTCODE, FAULTSTATUS et FAULTCOUNT. Ceci confirme le lien de la carte d'identification au module commun EC5/RC5, sans prouver une commande spécifique au RC5.
- Attention : plusieurs libellés allemands parlent d'ABS dans des cartes portant des variables SRS et des nœuds EC5/RC5 ; ne pas se fonder sur ces libellés pour l'identification.
### Limites et prochaine étape
Les noms DAVI0022.EXE et DAVP0050.EXE sont des références dans les cartes, mais ne figurent pas comme fichiers autonomes dans l'inventaire ISO9660 de 4482 fichiers. Rechercher leur représentation embarquée ou leur correspondance avec DAVI0021.DLL et DAVP0046.DLL, puis décoder les arguments SML et suivre les appels de communication. Aucun nouvel octet de commande/requête/réponse confirmé. Les morceaux 4 à 9 n'ont pas été examinés dans ce lot. Comparaison avec le code du programme non effectuée : l'arbre GitHub renvoyé n'exposait pas les chemins du code recherchés. Aucune modification du programme, de sa DLL ou de l'affichage, aucun run lancé.

## Lot 04 — Exécutables incorporés (premier passage)
Les morceaux 4 à 9 (120 000 000 octets) ont été décodés en mémoire et examinés pour les références ciblées. Morceau 4 : appels DAVP0050.EXE ; morceau 5 : DDBR4101.NSG à 83935830, DDBR4406.NSG à 83955986, DDBR5913.NSG à 84038479, DDJHCOMM.NSG à 84663361. Morceaux 7–9 : aucune occurrence ASCII exacte des six noms ciblés.
- DAVI0022.EXE : nom à 104357238, MZ à 104357459, NE à 104358483, nom résident à 104358588. Rover DISCUS 3.11. Chaînes ECU_SETRETRIES, ECU_STOPPING, ECU_GETSCALEDVALUE, ECU_CLEARDIAGINFO, ECU_STARTPING ; description EC5 Air Bag System Test Tactic.
- DAVP0050.EXE : nom à 109321870, MZ à 109322091, NE à 109323115, nom résident à 109323220. Rover DISCUS 3.11. Chaînes ECU_ROUTINERESULTSBYLOCALID, ECU_STARTROUTINEBYLOCALID, ECU_IOCONTROLBYLOCALID, ECU_GETSCALEDSTRING, ECU_STOPROUTINEBYLOCALID, ECU_GETSCALEDVALUE, ECU_CLEARDIAGINFO, ECU_READDIAGTROUBLECODES. Description MEMS 2J System Test.
- Les deux modules référencent DAXX0009. Références de versions d'en-têtes davi0022.h,r1.1 à 111785996 et davp0050.h,r1.2 à 111860006 (MEMS2J system test tactic). Il s'agit de références, pas du contenu des en-têtes.
Limite : les arguments des appels, les trames et les réponses ne sont pas encore décodés ; aucune nouvelle commande validée. Prochaine étape : tables NE de relocalisation et sites d'appel, arguments, correspondance avec DAXX0009. Aucun changement programme/DLL/UI, aucun run demandé.

## Lot 05 — Appels des exécutables (bilan repris de la discussion)
Deux exécutables analysés ; treize fonctions importées signalées dans le bilan précédent, premiers arguments binaires décodés. Aucun couple complet requête/réponse propre à un test validé. Ce bilan n'avait pas été enregistré. Le lot 06 ci-dessous fournit les preuves binaires vérifiées indépendamment.
## Lot 06 — Résolution de DAXX0009, services KWP et code-barres
Sources : ISO0008/part-0001.bin (répertoire ISO9660), part-0002.bin (DLL), part-0003.bin (cartes SML), part-0006.bin (EXE incorporés), lus via GitHub en base64. Analyse statique NE, tables d'exports, relocalisations chaînées et instructions x86 16 bits. Offsets ISO absolus en décimal ; offsets segment en hexadécimal sauf indication contraire.
### DAXX0009.DLL
BIN/DAXX0009.DLL : offset ISO 22679552, taille 20480, NE à +128, description « DAXX0009 - Generic ECU DLL ». 50 entrées exportées, dont WEP et stub. Segment 4 à +10752. Les wrappers récupèrent ECU_Handle via DAXX0007, recherchent la routine ECUS_* et transmettent les arguments à un pointeur far (FF 5E FC). Ce module générique ne constitue pas lui-même les trames.
| API | Ordinal | Segment:offset | Octets d'arguments nettoyés par RETF |
|---|---:|---|---:|
| ECU_IOCONTROLBYLOCALID | 12 | 4:04AB | 10 |
| ECU_STARTROUTINEBYLOCALID | 7 | 4:0642 | 12 |
| ECU_STOPROUTINEBYLOCALID | 32 | 4:06AC | 6 |
| ECU_ROUTINERESULTSBYLOCALID | 3 | 4:070C | 14 |
| ECU_READECUIDENT | 9 | 4:092E | 14 |
### MEMS 2J : chaîne confirmée
DAVP0050.EXE (ISO 109322091) -> DAXX0009 -> DAVP0046.DLL (ISO 32397312) -> DAXX0030.DLL (ISO 22835200, 20992 octets). DAVP0050 segment 1 à +2048 : relocalisations d'appels ECU_IOCONTROLBYLOCALID 994 et 1095 ; START 3595 ; STOP 3711 ; RESULTS 3829 (offsets décimaux du champ relocalisé après opcode 9A). Segment 2 à +25088 : @iRoutineID à 0x14A/16B/18C, @iResultsSize à 0x1A7, @iResults%d à 0x1B5, @iCoilTime à 0x1C1. Le wrapper START lit un ID sur un octet et construit un tampon de paramètres de longueur variable ; RESULTS lit l'ID et publie taille/résultats. DAVP0046 segment 3 à +15360 : ECUS_IOCONTROLBYLOCALID 2068, ECUS_STARTROUTINEBYLOCALID 23ED, ECUS_STOPROUTINEBYLOCALID 2462, ECUS_ROUTINERESULTSBYLOCALID 24C7. Appels relocalisés DAXX0030 aux offsets 2248, 2454, 24B9, 2524 respectivement. RESULTS copie les octets reçus à partir de l'index 2 et uniquement lorsque le statut est zéro.
| Fonction DAXX0030 | Ordinal | Segment:offset | Payload construit | SID positif attendu |
|---|---:|---|---|---|
| KW_IOCONTROLBYLOCALID | 19 | 1:200A | 30 ID paramètres | 70 |
| KW_STARTROUTINEBYLOCALID | 3 | 1:16B0 | 31 ID paramètres | 71 |
| KW_STOPROUTINEBYLOCALID | 11 | 1:1772 | 32 ID paramètres (wrapper DAVP0046 : aucun paramètre) | 72 |
| KW_RESULTSBYLOCALID | 29 | 1:1834 | 33 ID | 73 |
Preuve : instructions MOV byte [BP-0110h],30/31/32 ; copie ID et paramètres ; PUSH 70/71/72 avant appel commun. RESULTS écrit ID dans DS:064F, transmet tampon DS:064E de longueur 2, PUSH 73. Les SID sont établis par analyse statique, pas par capture matérielle. Identifiants individuels, paramètres, longueur et interprétation des réponses propres à chaque routine encore à établir.
### Cartes SML : nœuds ciblés confirmés
DDBR4101.SS INJECTOR1–6 : noms internes ISO 48644573, 48646339, 48648105, 48649871, 48651437, 48653203 ; chacun appelle DAVP0050.EXE. DDBR4406.SS ECUTEST 48705254, READRESULTS 48705896, séquence ECUTEST -> READRESULTS -> ANARESULTS. DDBR5913.SS TESTCOIL3/1/2 : 48867474/48869038/48870602 ; READCOIL3/1/2 : 48868258/48869822/48871386. Les paramètres binaires SML n'ont pas encore été décodés ; les valeurs d'en-tête 0x0296, 0x019C, 0x022A/0x0226 ne sont pas démontrées comme identifiants ECU.
### Airbag EC5/RC5 : reconstruction code-barres établie
DAVI0022.EXE ISO 104357459, segment 1 à +2048, segment 2 à +19968. Appels relocalisés ECU_GETSCALEDVALUE avec paramètres internes 0x1071, 0x1072, 0x1073, 0x1074 aux offsets décimaux 5990, 6099, 6208, 6317. Les résultats convertis en entiers longs sont stockés dans les locaux BP-24h, BP-20h, BP-1Ch, BP-18h respectivement. Assemblage en ordre inverse avec le format %02lX%02lX%02lX%02lX (segment 2 offset 0x891), publication @sBarCode (0x8A6). Exemple illustratif : 12,34,56,78 -> 78563412. Ces identifiants sont internes à l'API, non des octets de requête RC5. DAVI0021.DLL dépend de DAXX0038 et exporte ECUS_GETSCALEDVALUE (ordinal 21, segment 1:0535) ; prochaine étape : table des quatre paramètres et requête de lecture qui les alimente.
### Bilan et suite
Quatre couples de SID génériques confirmés statiquement ; méthode code-barres confirmée ; zéro nouvelle trame complète spécifique à un injecteur, une bobine, un autotest ou au RC5 validée. Pas de test matériel. Lot 07 : comparer les corps binaires des nœuds SML (différences entre injecteurs, entre bobines, entre ECUTEST et READRESULTS), résoudre les variables d'entrée du dispatcher DAVP0050, remonter la table de données DAVI0021 et la liaison DAXX0038 pour les quatre valeurs du code-barres. Comparer aux recherches existantes avant intégration. Aucune modification du programme/DLL/UI, aucun run demandé.

## Lot 07 — Paramètres des cartes SML et index code-barres
Analyse directe part-0003.bin et part-0002.bin en base64. Les six nœuds INJECTOR1–6 aux offsets du lot 06 contiennent PAR `2 0xC2 %1` et un enregistrement ASN `0e 00 09 00 02 00 0b 00 NN 00 00 00` où NN vaut 01 à 06 selon le nœud. Les trois TESTCOIL contiennent PAR `2 0xC1 %1`, ASN `0e 00 01 00 02 00 0b 00 NN 00 00 00` (01 à 03). Les trois READCOIL contiennent PAR `4 0xC1`. ECUTEST contient PAR `2 0xC8`, READRESULTS PAR `4 0xC8`. Hypothèse à vérifier dans le dispatcher DAVP0050 : 2 = START, 4 = RESULTS, d'où payloads candidats 31 C2 NN, 31 C1 NN, 33 C1, 31 C8, 33 C8. Ne pas considérer les payloads comme validés avant vérification du dispatcher et des réponses. RC5 : DAVI0021.DLL à 23574528, table à offset fichier décimal 16948 : `71 10 09 00 72 10 0a 00 73 10 0b 00 74 10 0c 00`. Correspondances internes 1071->9, 1072->10, 1073->11, 1074->12 (index décimaux). La nature exacte des index et la requête RC5 restent à établir. Aucun test matériel ni comparaison firmware dans ce lot. Suite : vérifier dispatcher 2/4, format et décodage des résultats, suivre les index DAVI0021 jusqu'à la requête DAXX0038. Aucun changement programme/DLL/UI, aucun run demandé.

## Lot 08 — Reprise du bilan de discussion
Identifiants C1 (bobines), C2 (injecteurs), C8 (autotest) retrouvés dans les cartes constructeur (preuves lot 07). Le détail original du lot 08 n'étant pas disponible dans le registre, aucune validation supplémentaire n'est attribuée à ce lot.
## Lot 09 — Vérification binaire partielle
DAVP0050.EXE, ISO 109322091, segment 1 +2048 : appel RESULTS relocalisé à 3829 (décimal). Après retour, statut local BP-06 et octet BP-04 doivent être nuls ; longueur BP-48h, tableau BP-46h, boucle index BP-4Ah. Publication @iResultsSize et @iResults%d (index zéro). Branche C1 : octets de preuve `1e 68 c1 01 8a 46 bc 8a 66 bb d1 e0 99 52 50` ; assemble le troisième octet du tableau comme poids faible, deuxième comme poids fort, multiplie par deux sur 16 bits, étend le signe, publie @iCoilTime. Interprétation en microsecondes cohérente avec la carte DDBR5913 ; pas de validation matérielle. Décodage des indicateurs C8 et correspondance dispatcher SML non achevés.
RC5 : relus directement DAVI0021 (ISO 23574528, 23040 octets), DAXX0038 (ISO 15544320, 10240 octets). Table DAVI0021 +16948 décimal : `71 10 09 00 72 10 0a 00 73 10 0b 00 74 10 0c 00`. DAXX0038 contient EC5_COMMAND, EC5_PARAMETER, EC5_INITIALISE, EC5_TxPacket, EC5_RxPacket. Requête code-barres non établie. Comparaison neuf firmwares non effectuée : binaires non localisés dans l'arbre main consulté. Aucune modification programme/DLL/UI, aucun run demandé. Lot partiel, à poursuivre sur C8, dispatcher, requête RC5 et localisation des firmwares.

## Lot 10 — Localisation de l'archive firmware
Arbre main récursif non tronqué : les workflows extract-mems-firmwares.yml et transfer-firmwares-samsung.yml identifient la release privée research-firmwares-20261126. API release : Firmwares_archive.zip (118001615 octets, asset 795625686, SHA256 5725ecd4655a410f2dda57a3e512f0ca426336c4c647aa48601cbb318f7aaa81), inventaire-firmwares.csv (177471 octets, asset 795741701), resume-firmwares.json (311 octets, asset 795741791). Recherche Actions par nom firmwares-mems-extraits : total_count=0. Lecture de l'inventaire via URL de téléchargement : HTTP 404. Archive localisée, mais neuf binaires individuels non lus ni comparés. Aucun nouveau décodage C8, dispatcher C1/C2/C8 ou requête RC5 dans ce lot. Aucun changement programme/DLL/UI, aucun run lancé.

## Lot 11 — Comparaison initiale des images MM2
Dossier Rover MEMS 2J : 13 fichiers .mm2, 10 blobs Git distincts, tous lus intégralement en base64. Comparaison octet par octet du préfixe de 131072 octets (hypothèse image brute, frontière à confirmer) : MKC104000/MKC104001 KSJ3P010 identiques ; Rover 200 Coupe/Vi KSJBP007 identiques ; Lotus KSJ3P010 modifié vs standard : 72 différences, offsets décimaux 1042–123903 ; ADJMP002/ADJMP003 : 49552 différences, offsets 1038–99453. Les fichiers font 131744 ou 131756 octets et comportent des données supplémentaires après 131072. Le corpus contient sept identifiants nominaux : ADJMP002/003, KSJ3P008/010, KSJBP005/007, KMJ7P003. Ne pas assimiler dix blobs à dix versions firmware. Les routines C1/C2/C8 ne sont pas encore localisées ; comparaison fonctionnelle non effectuée. Aucun run de recherche explicitement lancé, accès direct aux fichiers suffisant. Aucun changement programme/DLL/UI/firmwares.

## Lot 12 — Dispatcher et paramètres C1/C2/C8 confirmés côté TestBook
Sources relues en base64 : part-0006.bin et part-0003.bin. DAVP0050.EXE ISO 109322091, segment 1 +2048. Dispatcher à 0274–0291 : DEC AX, CMP AX,7, table 0282 contenant 0216,0221,022C,0237,0242,024D,0258,0263. Cas 2 (0221) appelle 0599 (START, appel externe à 0E0A) ; cas 3 (022C) appelle 0E46 (STOP) ; cas 4 (0237) appelle 0EB2 (RESULTS). Switch START à 0D96 soustrait C0 et indexe table 0DA9. C1->05D7 et C2->05F7 : lecture d'un paramètre, stockage BP-1Ah, longueur BP-1Ch=1 (`88 46 e6 c6 46 e4 01`). C8->06DD : `c6 46 e4 00` longueur zéro. Appel commun 0DF0–0E16. Avec les cartes SML lot 07 et la couche DAXX0030 lot 06, payloads statiquement établis côté outil : 31 C1 NN (NN 01–03), 31 C2 NN (01–06), 31 C8, 33 C1, 33 C8 ; SID positifs 71/73. Pas de capture ECU. RESULTS 0EF0–0FBF publie les octets de résultats ; traitement particulier uniquement C1 (lot 09). C8 est interprété dans DDBR4406.SS, non dans DAVP0050. Carte : ANARESULTS ISO 48706538, branche TESTPASSED/ECUFAULT ; variable @IRESULTS0 ISO 48709774. ECUFAULT branches ROMFAULT/ADCFAULT/BOTHFAULTS (48707432/48707632/48707832). Comparateurs candidats 1/4/5 aux offsets 48707276/48707324/48707372, encodage SML à confirmer avant attribution certaine aux octets ECU. Aucune nouvelle preuve firmware ou RC5. Aucun changement programme/DLL/UI, aucun run lancé.

## Lot 13 — Reconstitution du bilan de discussion (partiel)
Poursuite du décodage numérique C8, conditions injecteurs/bobines et recherche RC5. Aucun nouvel octet C8 définitivement validé d'après le bilan disponible. Les preuves binaires originales de ce lot ne sont pas conservées ici ; ne pas lui attribuer de nouvelle validation.
## Lot 14 — Reconstitution du bilan de discussion (partiel)
Extraction binaire supplémentaire signalée, sans nouvel octet de résultat C8 définitivement validé. Décodage des comparateurs SML, localisation des routines firmware et remontée RC5 non achevés. Les offsets originaux de ce lot ne sont pas disponibles ; voir la vérification indépendante du lot 16.
## Lot 15 — Reconstitution du bilan de discussion (incomplet)
Aucune nouvelle commande validée. Comparaison fonctionnelle des dix images MM2 et remontée des index RC5 9–12 encore à effectuer. Les lots 13–15 sont consignés rétrospectivement à partir des bilans de discussion, non comme preuves binaires originales.
## Lot 16 — Comparaison binaire ciblée des dix images MM2 et reprise SML
Sources : 13 chemins MM2, 10 blobs Git distincts du dossier Rover MEMS 2J ; lecture intégrale base64 de chacun, analyse du préfixe 131072 octets. Tous : vecteurs initiaux big-endian 00000400 / 0000041C, séquence de démarrage 203C555555550C80555555556708 compatible 68k. Offsets fichier hexadécimaux. Recherche alignée CMPI.B/CMPI.W et SUBI.B/SUBI.W, d'abord registres directs (négative pour le motif commun), puis modes d'adressage élargis.
| Firmware nominal | SHA blob (préfixe) | CMPI.B C1,(A2) | C2,(A2) | C1,(A3) | C2,(A3) |
|---|---|---:|---:|---:|---:|
| KSJ3P010 modifié | 28d359fc | 14038 | 1405C | 145FE | 14622 |
| KSJ3P010 standard | 9c81f110 | 14038 | 1405C | 145FE | 14622 |
| KSJ3P008 | 80aff3f7 | 13EF0 | 13F14 | 144B6 | 144DA |
| KSJBP005 | 832ec2d0 | 13BD8 | 13BFC | 1419E | 141C2 |
| KSJ3P010 standard | 4c31825a | 14038 | 1405C | 145FE | 14622 |
| KSJBP007 | 58f5c340 | 13C38 | 13C5C | 141FE | 14222 |
| KSJBP007 | 3b3adf5f | 13C38 | 13C5C | 141FE | 14222 |
| KMJ7P003 | 7c2d6625 | 14DF0 | 14E14 | 153B6 | 153DA |
| ADJMP002 | 6d40d80c | 13874 | 13898 | 13E3A | 13E5E |
| ADJMP003 | 97354e85 | 13968 | 1398C | 13F2E | 13F52 |
ADJMP002 : première série A2=RAM 000002, A3=RAM 0005B4 (initialisation 137A0). CMPI.B C1/C2 suivi de BNE puis lecture octet, ANDI.L #40,D0, ANDI.L #FF,D0, BEQ, appel indirect (A4), JSR PC-relatif. C1 destination 142A4, C2 destination 1438C dans les deux séries (déplacement PC relatif calculé depuis le mot d'extension). 142A4 efface l'octet RAM 5BC puis transmet zéro à 1136B2 ; 1438C incrémente RAM 5BC puis transmet sa valeur à 1136B2. Ces effets ne prouvent pas une commande bobine/injecteur ; ne pas confondre l'identifiant local et le contexte de service. ADJMP002 1390A : comparaisons C7 et C9 bornant une branche commune et test du masque 40 ; JSR vers 13FEE (calcul à partir de l'extension 1392C). La routine lit RAM 2, calcule un index et exploite des données ; rôle C8 autotest non prouvé. Le motif 0C7F00C8 trouvé dans toutes les images est suivi d'une série décroissante de mots et n'est pas une comparaison C8 démontrée : probable table de données (ex. ADJMP002 1707E). Ne pas utiliser ce faux positif.
SML : relecture directe part-0003.bin, offset ISO absolu 48707180–48707440. BRN suivi de trois enregistrements de 48 octets, en-tête 30 00 01 00 02 00, champs 0A/0B/0C et 01 00 01/04/05 00 00 00 ; quatrième enregistrement en-tête 30 00 04 00 02 00, champ 0D. ANARESULTS : BRN avec premier enregistrement de même type, champ 08 et valeur 00, puis second de type 04, champ 09. La structure renforce l'hypothèse de comparaisons avec 0/1/4/5, mais relation exacte des opérandes et sémantique du comparateur non démontrées. Aucun nouvel octet C8 définitivement validé. RC5 non repris dans ce lot.
Bilan : comparaison ciblée réalisée 10/10 ; fonctions des branches non certifiées ; aucune nouvelle trame ECU validée ni capture matérielle. Aucune modification programme/DLL/UI/firmwares. Documentation seule, commit avec [skip ci] car manual.yml se déclenche sur push main. Suite : remonter le répartiteur des SID 31/33 pour distinguer ces branches des autres services ; résoudre BRN/ASN et les index RC5 à partir des preuves existantes, sans refaire l'inventaire.

## Lot 17 — Audit de cohérence interbranches (14 décembre 2026)
Ordre utilisateur : reprendre et vérifier les recherches existantes, éviter les répétitions et les résultats non enregistrés. Audit documentaire et lecture du code, sans réanalyse binaire originale dans ce lot. Les bilans historiques 01–16 sont conservés ; les statuts historiques ne représentent pas l'état actuel du programme.
### Bases de référence
- ISO et registre : main, tête 23e97c78eea12df40312023ddf704a348676e773 avant cet audit.
- Programme de référence : fix/session380-traductions-integrales, commit 832ee17fe7b05500d062ba3167e739f08e7780e3, [SESSION 389 réussie](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/49278109292). Une réussite du run ne constitue pas un essai matériel.
- Le fichier AGENTS.md est présent sur la branche programme, pas à la racine de main. L'arbre main seul ne permet pas de déduire les fonctions ou recherches manquantes.
### RC5 : correction du statut global
- [Rapport TestBook RC5 antérieur](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/RC5_TESTBOOK_INTEGRATION_20261214.md) : preuve déjà enregistrée, DAVI0021 données 0x780 = 82 EE 8F, code 0x119 et 0x143–0x175 ; quinze octets de charge utile, Ident10–13. Le format à 0x5CE4 est un offset dans l'extrait TestBook-RC5-identification.bin, pas un offset absolu dans l'EXE.
- [Code source](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/rc5protocol.h#L92-L118) : décodeur EE et payload.mid(9,4), [lecture](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/rc5protocol.h#L209-L215), [affichage](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/othercontrolunitstab.h#L2074-L2107), [tests](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/rc5protocol_test.cpp#L52-L85). Fonction déjà intégrée, ne pas refaire la recherche de la requête ; validation sur boîtier réel non constatée.
- Conflit à conserver : lot 06 de ce registre propose un ordre inverse des quatre valeurs ; rapport RC5 et code de 389 utilisent l'ordre Ident10–13. Le test synthétique vérifie ce dernier mais ne tranche pas seul la preuve constructeur. Revoir uniquement l'ordre des arguments du formateur ou une capture réelle existante ; ne pas modifier le décodeur sur la base de cette divergence seule.
- [Rapport complémentaire 3C](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/RC5_TESTBOOK_3C_COLLISION_20261214.md) : lecture complémentaire déjà étudiée et intégrée ; sens physique et unité non établis, codes collision distincts non démontrés.
### MEMS 2J : recherches antérieures retrouvées
- [Lot 134](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/LOT_134_TESTS_INJECTEURS_BOBINES_C1_C2.md) documente déjà les routines C1/C2 sur neuf ROM et leurs conditions. Ne pas rechercher à nouveau des comparaisons isolées C1/C2 hors du répartiteur ; confronter les résultats TestBook aux tables déjà identifiées.
- [Registre](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/REGISTRE.md#L865) et [tests de parité](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/mems2jprotocol_test.cpp#L555-L568) : tests injecteurs/bobines déjà implémentés côté source ; preuve matérielle distincte. [Lot 154](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/LOT_154_INTEGRATION_LECTURE_C1_ET_IAC_COMMUNE.md) : lecture de résultat C1 antérieure ; vérifier la correspondance avec la lecture constructeur, sans supposer leur équivalence.
- [Registre C8](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/REGISTRE.md#L786-L800) et [décodeur](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/mems2jprotocol.h#L1532-L1562) : résultat ROM et contrôle analogique déjà décodés et implémentés ; [tests synthétiques](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/mems2jprotocol_test.cpp#L251-L284). Lancement interne présent, raccordement interface non démontré par cet audit ; contrôle SML indépendant reste utile pour corroboration, pas comme recherche initiale. Un résultat nul ne suffit pas à démontrer une réussite ni sa fraîcheur.
### Inventaire et limites de l'audit
- Arbre programme non tronqué : 229 fichiers sous research/mems, 96 rapports LOT_62 à LOT_157 présents sans trou de numérotation dans SUIVI_MEMS2J ; registre et index distincts. Présence de fichier ne prouve pas exhaustivité ni validité des preuves.
- [Suivi Lucas 5AS](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/SUIVI_LUCAS5AS_CONFIGURATION.md) : 1267 lignes, dernier lot numéroté 77 constaté. [Suivi MEMS 1.6](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/research/mems/lecture-ecu-19-2j-3/Suivi_MEMS16_NA_V0.53_Audit_Final.md) : série V0.45 à V0.57 localisée. Les autres générations, la DLL, l'intégralité des lots historiques, les bases reconstruites et les captures matérielles restent à auditer.
- Lots TestBook 05, 08, 13–15 reconstitués : preuves originales non intégralement conservées. Ne pas les présenter comme validations indépendantes.
- Avant nouvelle recherche : lire le registre ISO, la branche du dernier build autorisé, AGENTS.md, le registre et l'index de la famille, le code et les tests existants. Pour chaque fonction distinguer preuve constructeur, preuve firmware, intégration, test logiciel et test réel ; consigner les conflits et lacunes. Prioriser les fonctions de dépannage et les écarts réels, ne pas répéter les recherches résolues.
Aucun changement de code, DLL, affichage, firmware, workflow ni lancement de run. Ajout documentaire au registre existant uniquement, avec [skip ci]. Audit global non clos.

## Lot 18 — Reprise générale interbranches, première passe (14 décembre 2026)
Ordre utilisateur : reprendre l'ensemble des recherches, vérifier les travaux enregistrés et non enregistrés. Cette passe contrôle les arbres, registres, rapports et extraits sources ; ce n'est pas une nouvelle validation binaire exhaustive. Toutes les familles sont dans le périmètre de l'audit, sans autorisation de modification de production ou de lancement de run.
### Sources figées et inventaire
- main : 72930bb51164883b98777dc00b1371a40c4ed4a4, registre TestBook et ISO. Programme : 832ee17fe7b05500d062ba3167e739f08e7780e3 (fix/session380-traductions-integrales), 2334 entrées d'arbre dont 2269 blobs, arbre non tronqué. AGENTS.md, MEMS_RESEARCH_RULES.md et research/mems/ETAT_RECHERCHE.md relus.
- research/mems-firmwares-20261126 : ef3a6a52844fa535f903e58dc3a177de55db6ac3, 1664 blobs, dont 1413 sous firmwares-extraits/Firmware Archive et 226 sous research (86 diagnostic-integral, 82 instruments-integral, 41 peta-remontee-sources, 13 audit-occurrences, 4 rapports/règle). 625 fichiers .bin/.rom/.mm2/.asm dans cet arbre, nombre de fichiers et non nombre de ROM uniques. Ce corpus est distinct de main. Lire les inventaires et résultats avant toute nouvelle recherche.
- dll-manager : 3037d7022fcbfb82812273be7dd2f7003b5629fd, 1609 blobs. Les quatre blobs protocol.c, setup.c, .def et validate_protocol_guards.py diffèrent du programme 389 ; ne pas assimiler les sources ou les tests des deux branches. Aucun changement de DLL.
### Contrôles et écarts par famille
| Famille | Preuves retrouvées dans le programme 389 et/ou la branche firmware | Décision et limite |
|---|---|---|
| 1.3 | mappedinjection_profiles_mems13.inc lignes 1–60 : trois cartographies d'injection à adresses prouvées, échelle 0,001 ms/brut ; ETAT_RECHERCHE.md et ROSCO_COMMAND_CARTOGRAPHY.md | Ne pas transposer les adresses à un firmware inconnu. Comparer les voies communes et les DTC à la base actuelle. Audit de tous les profils et validation physique non réalisés. |
| 1.6 | Suivi_MEMS16_NA_V0.53_Audit_Final.md : 23 choix, 123 profils et 107 IDs déclarés dans ce rapport, écarts F1–F6 ; V0.57 rapporte des corrections mais demande validation véhicule. mems16na_decoder.h 141–164 conserve la preuve brute indépendamment du profil | Vérifier les corrections F1–F6 contre les consommateurs actuels, distinguer la portée NA des voies communes. Ne pas traiter les anciens écarts comme encore présents sans preuve. |
| 1.9 | activation-protocole-1.9/RAPPORT_ACTIVATION_PROTOCOLE_MEMS_1.9.md (662 lignes), mems19protocol.h, mems19_field_facts.h (faits documentaires, pas liste d'éligibilité), branche firmware | Réveil, cartographies et test guidé déjà étudiés. Reprendre les défauts de capteurs, effacement et captures banc ; aucune certification nouvelle. |
| 2J | SUIVI_MEMS2J/REGISTRE.md 882 lignes, INDEX_PREUVES.md 709 lignes ; entrées 853–879 : réglages, C1/C2 raccordés, comparaison Mapper, position ralenti chaud +/- non démontrée ; lots 134/154 et C8 du lot 17 | C1/C2 déjà confrontés aux outils tiers ; vérifier écarts de preuve et résultats, P10 reste ouverte pour matériel. Les recherches TestBook complémentaires ne sont pas un nouveau raccordement. |
| 3 | mems3protocol.h (332 lignes) : session, mesures, DTC, effacement ; mems3protocol_test.cpp (199 lignes) : vecteurs synthétiques et conservation des réponses partielles ; rapport RoverMEMS 14 | Pilote déjà présent, ne pas refaire l'étude initiale. Vérification détaillée des DTC, variantes et chemin écran restant à faire, pas de validation physique démontrée. |
| Lucas 5AS | SUIVI_LUCAS5AS_CONFIGURATION.md, 1267 lignes : tableau cumulatif 27 lignes, titre lots 01–19 ; 75 titres de forme « ## Lot N » recensés, 1 et 75 absents de cette forme ; le premier bloc est collectif, le saut 74→76 est réel et aucune mention « lot 75 » dans ce registre | Rechercher le lot 75 dans les commits et conversations ; ne pas inventer son contenu ni prétendre qu'il est perdu. Les confirmations physiques sont distinctes des cases de raccordement. |
| RC5 | Lot 17 et RC5_TESTBOOK_INTEGRATION_20261214.md | Lecture code-barres déjà présente ; ordre des quatre octets à vérifier sur preuve originale. |
| DLL | docs/AUDIT_DLL_STATIQUE_20261129.md : D01–D08/V01, état historique 253/254 ; branche dll-manager : librosco-x64/SUIVI_CORRECTIONS_DLL.md et PLAN_DEBRIDAGE_FIRMWARE.md | 5/6 étapes de débridage statique documentées, 71 scénarios de session préparés pour l'étape 06, run x64 47 annoncé dans le registre ; interrogation API run 47646440142 retourne 404 dans cette passe, résultat non revérifié. Confronter les neuf anomalies historiques au code et à l'artefact réellement utilisé, sans présumer qu'elles persistent. |
### Défauts de reprise transversaux
- MEMS_RESEARCH_RULES.md et ETAT_RECHERCHE.md contiennent encore le périmètre historique 1.2/1.3/1.6/1.9 et la branche ui-rebuild. README du chantier 1.9/2J renvoie à fix-documentary-additive-session-161-20261118 et contient des états historiques explicitement dépassés. Pour la reprise actuelle utiliser les commits figés ci-dessus et AGENTS.md ; ne pas prendre un état ancien pour un état actuel. Les règles historiques sont conservées intactes pour l'instant.
- Cartographie ROSCO : conflits déjà documentés (0F, FA, F4, etc.) ; ne jamais déduire une fonction du seul octet sans contexte de génération et de session.
- research/16_inconnues/ETAT_2026-08-21.md : 16 champs anciennement non documentés, signification à confronter aux décodeurs actuels, pas 16 nouvelles lacunes démontrées.
- database/research/MEMS_RESEARCH_REPAIR_501.md : ancien enrichissement zlib invalide et workflow qui ne reconstruisait que quatre seeds ; réparation documentée et contrôles historiques. Les quatre seeds et enrichissements ultérieurs sont présents dans l'arbre programme, mais la SQLite courante n'a pas été reconstruite dans ce lot. Ne pas annoncer une intégrité actuelle ni une perte actuelle sur cette seule base.
- Branche firmware : README instruments-integral rapporte corpus 483 binaires/ROM/HEX dont 449 Rover MEMS et 34 autres, et distingue 56 profils des candidats. README diagnostic-integral rappelle que l'absence de signature ne démontre pas l'absence d'une fonction. Ce sont des comptes de campagnes historiques, pas des résultats recalculés.
### Suite ordonnée / critère de clôture
1. Récupérer les preuves non conservées (TestBook 05,08,13–15 ; 5AS lot 75 ; autres écarts identifiés par comparaison historique), sans transformer les bilans de chat en preuves techniques.
2. Pour chaque génération 1.3/1.6/1.9/2J/3 puis auxiliaires RC5/5AS, produire une matrice par fonction et DTC : source constructeur, preuve firmware, code actuel, tests compilés existants, essai matériel, conflit et action. Recouper en priorité les capteurs, circuits, actionneurs et défauts réellement distincts. Vérifier également l'intégration déjà réalisée, ne pas répéter les recherches résolues.
3. Reconstituer la base de référence complète et comparer les enregistrements à ces preuves ; vérifier la DLL indépendamment et son artefact effectivement déployé. Aucun run CI sans accord.
4. Mettre à jour ce point de reprise à chaque lot, avec chemins, révisions et résultats vérifiés. Ne pas déclarer la reprise terminée avant couverture complète ou inventaire explicite de tous les éléments indisponibles.
Bilan : inventaire interbranches et première comparaison documentaire effectués ; audit exhaustif fonction par fonction, récupération des preuves originales, nouvelle analyse binaire et validation matérielle restent ouverts. Documentation uniquement ; aucun code, firmware, DLL, affichage, workflow modifié et aucun run demandé/lancé. Commit [skip ci].

## Intégration 15 décembre 2026 — cartes constructeur et fonctions raccordées
Lecture directe des ressources ISO9660 originales, morceaux 1 et 2 : DDBR5913.TSG v1.15, LBA 4747, 5883 octets, nœuds RESULTS4/RESULTS6, limites 1300–8400 µs, deux/trois bobines ; DDBR4101.TSG v1.12, LBA 5539, 7108 octets, tests successifs, confirmation auditive et répétition ; DDBR4406.TSG v1.8, LBA 2363, 2358 octets, possibilité de recommencer après un résultat d'échec. Intégration des trois procédures : 4cd3271a80e405e12d595a572bf3e7a5b345a4dc, synthèse injecteurs et raccordement des réponses avant émission : 9ee727ae6710afe79687a24559df0e3fa02373f7.
DDBR5904.TSG v1.12, LBA 4069, 4638 octets : test acoustique VIS/VVC 1 puis 2. DDBR5905.TSG v1.8, LBA 234, 98 octets : uniquement STARTNODE, aucune instruction textuelle supplémentaire. Le test guidé acoustique utilise la transaction temporisée existante, sans prétendre reproduire une temporisation constructeur non décodée.
MEMS 3 : DAVP0078.DLL, offset ISO 33675264, export ECUS_READVIN ordinal 5, segment 1:29FA, appel à ECUS_READECUIDENT 0D0F avec identifiant 87 ; copie de 11 caractères à partir de l'offset 2 de la réponse, conversion hexadécimale des trois octets suivants par 68B8. DAXX0030, KW_READECUIDENT 1DFB : service d'identification. Lecture facultative du VIN et conservation de l'identification brute intégrées, avec les vannes, dans 912085da660040bfd272f34c2927c715acae2c5e. Réponses non reconnues préservées, absence de VIN sans blocage de connexion.
Les cartes DDBR4702 (contact), DDBR5702 (climatisation), DDBR6901 (mesure de courant par pince externe) ont également été relues : ne pas confondre commande de sortie et mesure de courant constructeur. La mesure externe et les séquences complètes restantes ne sont pas raccordées par ces commits. Les résultats C1/C8 demeurent potentiellement historiques ; aucune validation matérielle ou compilée. Aucune DLL, aucun workflow, aucun run modifié/lancé.


## Lot TestBook 121 — Index Rover, chaîne de communication et DDBR8002 (16 décembre 2026)
Relecture directe des deux premiers fragments ISO0008 (20 000 000 octets chacun, base64 décodé par plages). Catalogue ISO9660 : 4 508 entrées dont répertoires ; 191 entrées sous BIN. Les offsets ci-dessous sont absolus dans l'ISO, non dans les fichiers. L'intégrité SHA256 complète de l'ISO n'a pas été recalculée.
- ROVER/DREG008Y/GERMAN/ROVER.HLT, LBA 3213, 3450 octets, RIFF toc : Rover 800 MOD2 ; Rover 600 MOD5 ; nouveau Rover 200 MOD4 ; nouveau Rover 400 MOD1 ; Rover 200 MOD3 ; Rover 400 MOD9. Le TOC MOD2 (LBA 723, 426 octets) pointe vers ROVER.IDX, TOPIC1.IDX et l'archive commune ROVER.DAT (LBA 18785, 147667300 octets, en-tête RIFF key lu). ROVER.IDX et TOPIC1.IDX MOD2 (LBA 4834 et 4843, 6144 octets chacun) sont identiques octet pour octet. Ce sont des index d'aide ; ils ne démontrent pas la sélection du pilote de communication. Les index généraux de fin d'ISO et le contenu complet de ROVER.DAT restent à exploiter.
- DAXX0009.DLL (LBA 11074, 20480 octets) : exports ECUS_Initialise, ECUS_ReadDataByGlobalID, ECUS_GetScaledValue, ECUS_GetProtocol, ECUS_GetIniName, entre autres. DAVP0027.DLL (LBA 13632, 37888 octets) : identification MEMS 1.6 / 1.9 / Dragonfly, symboles MEMS16_Init, MEMSISO9141_Init, MEMS_Initialisation, MEMS_ReadID et import ROSCO_INITIALISE, ROSCO_COMMAND via DAXX0033. DAVPA027.EXE (LBA 5959, 7680 octets) : support de fin/abandon de carte, imports MEMS_SHUTDOWN et ECUS_STOPPING. DAXX0033.DLL (LBA 7658, 10752 octets) : traces ROSCO_InitExe, ROSCO_Initialise avec paramètre Atask, erreurs de chargement XADS et de fonction XADS absente, fonctions TxPacket/RxPacket ; le choix initial du pilote par véhicule et le point de remontée final de -10 ne sont pas prouvés. DAVV0013.INI (LBA 14406, 45807 octets) est la configuration BCM P38A, pas celle des MEMS ; écarter cette fausse piste.
- DDBR8002.TSG v1.9 (LBA 4726, 5838 octets) : 88 nœuds, dont 29 noms DEPEND* et 38 nœuds entre INJTEST et TESTSCOMPLETE (borne exclue), incluant tests et sous-étapes. Présence de MAPTEST, CRANKSENSOR, CAMSENSOR, THRTPOTTEST, THRTPOTSTEST, STEPPERTEST, STEPPERADJ, COILTEST, SYNCLOSSTEST, FUELPRESSURE et de conditions ENGOFF, ENGON, ENGWARM, CLAMP, GASANAL, ENGANAL, ROLLROAD, ainsi que sorties LINKERR, TACTICERROR, MAPERROR, RETEST. Les textes indiquent contrôle des dépendances, répétition, et équipements externes pour certains tests. TSG textuel uniquement : aucun graphe d'exécution ou ordre conditionnel démontré par la succession des nœuds. Pas de nouvelle trame ECU validée. Le fichier testbook2jsensors.h de la branche fix/session380-traductions-integrales comporte déjà des diagnostics indépendants et distingue résultats constructeur et signaux en direct ; aucun raccordement du scheduler démontré dans ce fichier.
- Le registre consulté sur main ne contenait pas de section TestBook 120 ; les comptes rendus historiques de chat ne sont pas assimilés à des preuves enregistrées. Le présent lot est distinct du LOT_121 du registre SUIVI_MEMS2J. Suite : extraire les index généraux et les cartes exécutables liées aux identifiants de DDBR8002 ; remonter l'appel ROSCO_Initialise et le chargement XADS sans confondre aide et pilotage. Documentation uniquement, aucun code/DLL/UI modifié, aucun run demandé. [skip ci].
