# Registre unique des recherches
Date : 14 décembre 2026. Ce registre est désormais le point de reprise de toutes les recherches, toutes générations compatibles.
## Obligations
1. Avant tout lot, lire le registre et les rapports du domaine, rechercher si la fonction a déjà été étudiée, vérifier le code et les tests du dernier build autorisé.
2. Ne reprendre un résultat déjà étudié que pour une contradiction, une régression ou une preuve nouvelle explicitement identifiée. Aucun lot purement répétitif.
3. Distinguer documentation, preuve statique, intégration, test logiciel exécuté et essai réel. Conserver les conflits et limites, sans inventer de résultats.
4. Enregistrer toute recherche nouvelle et son état dans RECHERCHES/main ; relire le commit après enregistrement. Les anciennes archives ne sont pas des registres actifs.
5. Aucune modification du programme, de la DLL, des firmwares, de l'affichage ou du workflow, aucun run sans les autorisations existantes.
## État de reprise
| Domaine | Documents de référence | Travail restant |
|---|---|---|
| TestBook | [Lots 1–18](TESTBOOK/ISO0008/SUIVI_ANALYSE.md) | Lots 05,08,13–15 reconstitués, preuves originales incomplètes |
| MEMS 1.3,1.6,1.9 | [Registre](PROGRAMME/research/mems/ETAT_RECHERCHE.md), [preuves firmware](FIRMWARES/research/) | DTC : recherche terminée selon ordre utilisateur du 14/12 ; ne pas reprendre. Autres fonctions réellement manquantes uniquement |
| MEMS 2J | [Registre](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/REGISTRE.md), [index](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/INDEX_PREUVES.md) | C1/C2 déjà intégrés, C8 déjà étudié ; vérifier les écarts et les essais |
| MEMS 3 | [Dossier protocoles](PROGRAMME/research/mems/lecture-ecu-19-2j-3/) | Pilote déjà présent ; DTC hors nouvelle recherche sur ordre utilisateur |
| Lucas 5AS | [Suivi](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_LUCAS5AS_CONFIGURATION.md) | Lot 75 non retrouvé, preuves matérielles à distinguer |
| SRS RC5 | [Rapport](PROGRAMME/research/mems/lecture-ecu-19-2j-3/RC5_TESTBOOK_INTEGRATION_20261214.md) | Code-barres intégré ; ordre des octets confirmé statiquement au lot 19 ; essai matériel restant |
| DLL | [Suivi](DLL/librosco-x64/SUIVI_CORRECTIONS_DLL.md) | Comparer au binaire utilisé, sans modification |
| Bases | [Audits](PROGRAMME/database/reference/audits/) | Reconstruction actuelle non vérifiée |
## Dernier travail
Centralisation des documents existants sans nouveau décodage. Poursuivre par récupération des preuves manquantes, contrôle des branches historiques et vérification des résultats déjà intégrés. Aucun run lancé.

## Lot 19 — 14/12/2026
[Rapport et preuves](LOT_19_REPRISE_PREUVES_RC5.md) : conflit d'ordre du code-barres RC5 résolu par relecture originale de DAVI0021/DAVI0022 et convention de pile ; code 389 conforme. 24 documents historiques supplémentaires récupérés dans 14 branches ; ancien audit TestBook retrouvé. Lots manquants non reconstitués au-delà des preuves disponibles. Prochaine étape : DTC des générations historiques, confrontation aux preuves et décodeurs existants. Aucun run ni changement fonctionnel.

## Lot 20 — 14/12/2026 — audit DTC 1.3/1.6/1.9, premier sous-ensemble
Révision programme figée : 832ee17fe7b05500d062ba3167e739f08e7780e3 (session 389). Comparaison directe des documents centralisés et du code, sans nouveau décodage des ROM ni exécution des tests.
- Contrôle des 123 lignes de [AUDIT_AANMP002_DTC_LAMBDA_123.csv](PROGRAMME/docs/AUDIT_AANMP002_DTC_LAMBDA_123.csv) (blob 11356260727b68bf94f0c5975de2730aebaaf2f4) avec [mems16na_profiles.inc](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/mems16na_profiles.inc) : 123 noms distincts de chaque côté, aucun absent, aucune divergence du champ DTC2_bit04 (122 LambdaHeater, 1 CoolingFans). Exception OCLIP000 : CSV DTC1, masque transmis 04, masque sortie 02, table ROM 0x34B8, branche 0x5829. La comparaison concerne le champ de classification DTC2_bit04, pas une nouvelle validation de la transmission ou de tous les champs ROM.
- [Audit historique T2/T3](HISTORIQUE/RAPPORT/AUDIT_TESTBOOK_MEMS_CODES_PINOUTS.md) lignes 47–105 : codes 1,2,10,16 observés sur Mini SPi ; code 23/7D:05 bit 6 non documenté. [Audit final 1.6 NA V0.53](PROGRAMME/research/mems/lecture-ecu-19-2j-3/Suivi_MEMS16_NA_V0.53_Audit_Final.md) ligne 32 : 123 profils, bit 40 informatif. Code 389 mems16na_decoder.h 168–232 : DTC2 faultMask 0x14, stateMask 0x40, circuit ThrottleSwitch ; état, non défaut. memsextendeddtc.h 65–79 : KBHBG009/KBHBV002, masque défaut 0xB4, bit 0x40 non qualifié (indicateur), pas un défaut confirmé. Autres profils non qualifiés : indicateur brut. mainwindow.cpp 4791–4830 neutralise les libellés historiques ; ne pas réintroduire l'attribution universelle à l'antidémarrage. memsextendeddtc_test.cpp 106–110 contient le test bit 40 état et non défaut (lu, non exécuté).
- DTC0/1 : mems16na_decoder.h 179–206, masques communs 0x03 et 0xA2 ; mems_raw_decode.h 81–91 : quatre bits historiques 01,02 et 02,80. memsextendeddtc.h 29–33 : qualification du circuit de pression (bit DTC0/04) limitée à onze identifiants. MEMS1.3 ABEMR002/KBE6R003/MGE7R002 : DTC2 masque 0x03 dans memsextendeddtc.h 17,68 ; tests 62–90 présents. Ces preuves de code ne sont pas une qualification universelle du matériel.
- Point de cohérence à examiner : mainwindow.cpp 2611–2628 et 2671–2699 garde volontairement les bits bruts pour certains profils non qualifiés et les envoie aux voyants ; le chemin structuré mems_partial_state.h 55–79 n'attribue que les bits documentés, avec état inconnu sinon. Un bit brut signalé n'est pas forcément un défaut confirmé. Vérifier la distinction visuelle, le journal et l'alerte sonore avant de décider d'une correction ; aucune modification d'affichage dans ce lot.
- Suite DTC annulée sur ordre utilisateur : recherche déjà terminée. Ne pas refaire les DTC, les 123 correspondances ni le RC5. Les preuves originales manquantes des lots précédents restent ouvertes. Documentation uniquement ; aucun changement programme/DLL/firmware/UI/workflow, aucun run lancé.

## Lot 21 — changement de priorité imposé par l'utilisateur
DTC : arrêt immédiat des recherches répétitives, chantier déclaré terminé par l'utilisateur. Aucun changement fonctionnel. Reprise des fonctions réellement non raccordées et utiles au dépannage. Les rapports du 09/12 concernant la position de ralenti chaud 2J établissent que les deux boutons +/- restent sans commande prouvée ; ne pas reprendre le balayage des neuf ROM ni celui de MEMS Mapper déjà effectué. Prochaine source distincte : carte TestBook DDBR5203 (réglage de butée) et DDBR5202 (correction ralenti), pour rechercher un éventuel complément par rapport à la procédure mécanique B5 déjà documentée. Ne pas confondre cette procédure avec une écriture du mot appris. C1/C2 et RC5 déjà raccordés ; C8 non prioritaire selon ordre antérieur. Aucun run.

### Inventaire des apports TestBook à raccorder (demande utilisateur)
- Priorité : lecture constructeur du résultat C1 MEMS2J (33 C1, réponse 73 C1 et données), conversion du temps de charge démontrée côté outil au lot ISO09 (assemblage des deuxième/troisième octets du tableau et facteur 2 ; confirmer longueur, signe et fraîcheur côté ECU avant raccordement). Code 389 : mems2jprotocol.h 684,3869,4305 et lot 154 utilisent une lecture RAM 23/63 avec adresse connue, sans conversion temporelle ; aucun constructeur 33 C1 retrouvé dans ce fichier. Ne pas refaire les tests actifs C1/C2 déjà raccordés.
- C8 : décodeur et séquence interne présents (mems2jprotocol.h 1534–1562,1921,3640), non raccordés à l'interface d'après le registre 2J ; faible priorité sur ordre antérieur.
- TestBook DDBR5202/5203 et DDBR4200 : documents de fonction, pas de nouvelle requête complète établie pour la position de ralenti à chaud ni l'état interne distinct ; assistant de butée à distinguer du réglage +/-.
- RC5 : identification, code-barres, configuration et lecture complémentaire 3C déjà intégrés dans 389 ; sens des données 3C non établi. DTC clos sur ordre utilisateur, ne pas reprendre. Aucun nouveau raccordement réalisé dans ce lot, aucun run.

## Lot 22 — raccordement effectif TestBook C1 (14/12/2026)
Code programme : [commit 98737a5d7698336c7c4d7ddb10805af4650226d5](https://github.com/mini56/ECU-Mems-Manager-Session/commit/98737a5d7698336c7c4d7ddb10805af4650226d5), branche fix/session380-traductions-integrales, parent 3a1f0ff75a09bf7dc25e4a3a3c3347e14b74a6e8. 
- Preuves existantes T01-B/C du PLAN_RECHERCHE_TESTS_ACTIFS_2J.md : 33 C1 retourne 73 C1 xx HH LL, cinq octets dans les neuf ROM ; recoupement TestBook DAVP0050 (ISO lot 09) : HH LL assemblés puis multipliés par deux sur 16 bits signés, résultat en microsecondes selon le constructeur. Le premier octet demeure non interprété. Ni âge du résultat ni effet électrique établis.
- Intégration dans mems2jprotocol.h : lecture unique sur propriétaire série existant, après ACK C1 et lecture RAM historique si disponible, sous préflight et annulation existants. Réponse exacte, refus, interruption, absence et malformation distingués ; aucune nouvelle activation ni répétition, aucun appel C2 ni interrogation périodique, aucun filtre firmware. Résultat brut signé, conversion constructeur et état enregistrés dans le journal existant via le rapport coil_testbook_result. Valeur RAM historique et affichage inchangés.
- mems2jprotocol_test.cpp : contrôles synthétiques des 65536 mots, six réponses malformées, sept scénarios d'échange et d'annulation. Diff additif vérifié avant commit, deux blobs relus à l'identique et branche mise à jour. Aucun test compilé ni exécuté, aucun run, aucun changement DLL, affichage, DTC, workflow ou numéro de session. Validation matérielle et affichage de la conversion (sur autorisation explicite distincte) restent ouverts. P10/P12 non clôturées. Ne pas répéter cette recherche.

## Lot 23 — C1 : raccordement de l'affichage terminé (14/12/2026)
Autorisation utilisateur de terminer cette fonction dans la zone de résultat existante Actionneurs. [Commit programme c07256a8f3acad95fd4cf228a96feda38ca43c24](https://github.com/mini56/ECU-Mems-Manager-Session/commit/c07256a8f3acad95fd4cf228a96feda38ca43c24), parent 98737a5d7698336c7c4d7ddb10805af4650226d5.
- ecupages.cpp : le résultat constructeur reçu et non interrompu est affiché en µs, avec mention résultat mémorisé d'âge inconnu. Zéro reçu conservé. Si indisponible, refusé, malformé ou interrompu, aucune durée inventée ; ancienne valeur RAM brute conservée et identifiée si présente. Huit langues FR/EN/DE/IT/ES/PT/NL/JA. Avertissement de sécurité existant prioritaire ; C2 et autres fonctions inchangés. Aucun widget, bouton ou changement de disposition.
- uishellsmoketest.cpp : cas synthétiques injectés via le signal de résultat existant, huit langues, résultat 200 µs, zéro, refus avec valeur brute, interruption, non-attribution à C2 ; aucune commande ECU dans ces cas. Deux fichiers seulement modifiés, diff contrôlé et blobs relus à l'identique avant mise à jour de la branche.
- Statut C1 : intégration complète sur sources (lecture constructeur, conversion, affichage, journal). Ne pas reprendre la recherche ni le raccordement. Tests préparés mais non exécutés ; compilation et essai réel restent à effectuer lors de la validation autorisée. P10/P12 restent ouvertes pour les essais. Aucun run, modification DLL, DTC, protocole, workflow ou autre fonction dans ce lot.

## Lot 24 — extraction nouvelle des trois tests de capteurs TestBook (14/12/2026)
Ordre utilisateur : traiter DDBR5101, DDBR5305 et DDBR5704, non intégrés ; ne pas refaire C1 ni les DTC. Sources ISO originales relues, part-0001/0002/0003/0006, offsets absolus base zéro.
| Carte | TSG original (offset, taille) | SS compilée (nom interne) | Appel DAVP0051 (offset de l'argument ASCII) |
|---|---|---|---|
| MAP DDBR5101 | 6473728, 3338 | 48735293 | 48736910 : 3 10000 4010 |
| Vilebrequin DDBR5305 | 7675904, 4234 | 48797400 | 48798539 : 4 0 4051 ; 48800857 : 1 0 4052 |
| Papillon DDBR5704 | 6559744, 3414 | 48850742 | 48852377 : 3 0 4012 |
- MAP : carte TSG lue intégralement, test inhibé en présence du défaut actif du capteur ; ralenti, papillon fermé, climatisation et consommateurs coupés ; durée environ 10 s. SS utilise @fValueAvg1 et différences avec $fManPresLow/$fManPresHigh aux offsets 48737776/48738080. Dans DDBR3902.SS (48578235), table des variables à 48588634, enregistrements 22 octets, $FMANPRESLOW à 48589668 (index 48 à partir de 1), $FMANPRESHIGH à 48589690 (49). Affectations SML de type 04 aux indices 30/31 hex, valeurs IEEE754 simple précision little-endian : R17KV6 48584228/48584242 = 30/50 kPa (00 00 F0 41 / 00 00 48 42), R3R8 48585400/48585414 = 34/44 (00 00 08 42 / 00 00 30 42), MINI 48586592/48586606 = 32/48 (00 00 00 42 / 00 00 40 42). Profils véhicule, pas de limites universelles ni de filtre firmware.
- TPS : carte TSG lue intégralement, pédale lentement à fond puis relâchée ; ouverture minimale annoncée 85 degrés ; séparation ouverture insuffisante et absence de mouvement signalée par opérateur. SS @FTHROTTLEDISP et @FVALUEMAX1 ; noeud CHECKDISP 48853227 et enregistrement BRN voisin contient 54 hex (84 décimal), sémantique exacte du comparateur encore à établir pour les valeurs fractionnaires. Ne pas inventer seuil de variation ou test de linéarité. 
- CKP : carte TSG lue intégralement : frein de stationnement, point mort, essai de démarrage, cycle contact selon carte, si échec lancement environ 3 s puis lecture @fvaluemin1 (48799435), si démarrage lecture des données mémorisées et @fValueAvg1 (48801753) pour perte intermittente de synchronisation. Les identifiants 4051/4052 ne sont pas des SIDs ; ne pas les envoyer sur K-Line.
- Nouveau module original DAVP0051.EXE : nom ISO 109351793, MZ 109352014, NE 109353038 (offset MZ+1024), nom résident 109353143. Imports constatés ECU_READDATABYGLOBALID, ECU_GETABSMAXVALUE, ECU_GETABSMINVALUE, ECU_VALUETOSTRING, DAXX0009. DAVP0046.DLL ISO 32397312 : export ECUS_READDATABYGLOBALID ordinal 37, segment 3 (+15360) offset 27D4 ; résolveur interne 00E1, table 4 octets triée, comparaisons [BX+2D5C], index renvoyé [BX+2D5E]. Table physique : offset fichier 47036 : AA 0F 0A 00 (4010->10), 47044 AC 0F 0C 00 (4012->12), 47196 D3 0F 32 00 (4051->50), 47200 D4 0F 33 00 (4052->51). Ce sont des indices internes et non des identifiants locaux KWP. Correspondance exacte des descripteurs de données à poursuivre, en particulier CKP. Les descripteurs apparents trouvés ne suffisent pas à attribuer un local ID.
- Programme de référence c07256a8f3acad95fd4cf228a96feda38ca43c24 : mems2jprotocol.h 2837–2843 expose MAP en kPa et TPS en degrés, lectures 21/06, 21/07, 21/08 ; 2949–2953 expose primary_sync, secondary_sync et sync_loss_logged, mais équivalence 4051/4052 à vérifier. diagnosticpanel.cpp 973–974 contrôle seulement plausibilité MAP <=160, pas le test TestBook de ralenti. Ces mesures déjà présentes ne constituent pas les trois procédures guidées. Aucune nouvelle fonction ajoutée à ce stade ; aucune modification d'affichage, de DLL ou de DTC, aucun run.

## Lot 25 — raccordement des tests guidés capteurs (14/12/2026)
Ordre explicite utilisateur : intégrer les trois tests DDBR5101, DDBR5704, DDBR5305. [Commit programme d60673bca562f34302491b9dde533fb16cf662a9](https://github.com/mini56/ECU-Mems-Manager-Session/commit/d60673bca562f34302491b9dde533fb16cf662a9), branche fix/session380-traductions-integrales, parent c07256a8f3acad95fd4cf228a96feda38ca43c24. Quatre fichiers : testbook2jsensors.h, diagnosticpanel.h/.cpp, mems2jprotocol_test.cpp ; diff additif et quatre contenus relus à l'identique avant mise à jour de la branche.
- DDBR5101 : assistant accessible dans Diagnostic automatique MEMS2J ; sélection explicite du véhicule et conditions de ralenti confirmées par l'opérateur, inhibition défaut MAP ou lecture des défauts incomplète, moyenne des lectures 61/06 ou 07 distinctes pendant au moins 10 s, seuils Mini 32–48, R3R8 34–44, R17KV6 30–50 kPa ; données périmées, rupture de réception ou perte de connexion ne donnent pas de conclusion. Comparaison indicative inclusive ; adaptation avec la mesure existante, pas une preuve d'identité du global ID 4010 ni du comparateur TestBook exact.
- DDBR5704 : assistant contact mis moteur arrêté, cycle complet pédale confirmé par opérateur, maximum sur nouvelles lectures 61/06 ou 08, >=85° dans la référence, <=84° hors référence, intervalle 84–85° non conclu ; aucune qualification de linéarité inventée. Adaptation, pas preuve d'identité du global ID 4012.
- DDBR5305 : assistant et observation complémentaire du régime et des trois états 61/11 raccordés ; le résultat est explicitement incomplet. Les identifiants 4051/4052 et leurs comparateurs exacts restent non établis ; aucune assimilation ni verdict de panne artificiel. Ne pas déclarer ce test constructeur terminé.
- Bouton dédié et dialogues dans Diagnostic automatique pour MEMS2J seulement ; aucune modification des widgets antérieurs, des DTC, DLL, trames ou acquisition. Instructions principales dans huit langues ; indications techniques min/max et champs CKP en anglais. Aucun run ni compilation ni essai matériel. Tests synthétiques ajoutés (durée, dédoublonnage, profils, défaut, fraîcheur, seuil ambigu, interruption), non exécutés. Reste à confirmer sur matériel la cadence, l'équivalence des mesures et à terminer la correspondance 4051/4052 ; P12 non clôturée.

## Lot 26 — inventaire de raccordement des 28 entrées TestBook MEMS 2J (14/12/2026)
Liste fournie par l'utilisateur, 28 entrées (RTI4/RTI6 groupées). Révision code inspectée : d60673bca562f34302491b9dde533fb16cf662a9. I = fonction existante raccordée (pas parité exhaustive avec la carte), A = adaptation guidée raccordée, P = partiel, N = assistant absent. Aucun état ne vaut compilation ou validation matérielle. Aucun nouveau décodage DTC ni changement programme.
| Carte DDBR | Fonction | État | Preuve / manque |
|---|---|---|---|
| 3902 | Identification ECM | I | Identification existante ; acquisition des identifiants 0E/32/33 |
| 3907 | Batterie | P | 61/10 et cadran mainwindow.cpp 2236–2237 ; procédure constructeur non intégrée |
| 3915 | Sorties | I | ecupages.cpp 903–968 ; couverture des sorties déjà qualifiées, pas de preuve de parité exhaustive |
| 3990 | DTC | I | Lecture et présentation existantes ; recherche DTC close |
| 3600 | Actif/intermittent | I | mems2jprotocol.h 1324–1399 rôles distincts ; détecté non assimilé à présent |
| 4101 | Injecteurs | P | ecupages.cpp 1003–1045 C2, choix 4/6 voies ; répétition et confirmation auditive guidées non raccordées |
| 4200 | Sécurité ECM | P | mems2jprotocol.h 3703 et suivants ; lecture de ligne, état interne distinct non démontré |
| 4403 | Adaptations | I | memsinterface.cpp 256–299 ; C9 et contrôle retour |
| 4406 | Autotest | P | mems2jprotocol.h 1534–1562,3677–3697,4665 ; route commandes arbitraires C8, assistant absent |
| 4703 | Avance | I | memsinterface.cpp 1684/1695 C5 +/- |
| 4704 | Richesse | I | memsinterface.cpp 1614/1627 DB +/- |
| 5101 | MAP | A | Lot 25 : adaptation guidée ; comparateur/identité exacte du global ID non établis |
| 5201 | IAC | P | ecupages.cpp 1097 ; position/forçage moteur arrêté ; test régime guidé distinct |
| 5202 | Correction ralenti | P | memsinterface.cpp 1661/1673 C6 +/- consigne régime ; boutons position de base 1637–1658 sans route 2J ; ne pas assimiler les opérations |
| 5203 | Butée papillon | N | Assistant constructeur absent ; procédure B5 existante à vérifier avant raccordement |
| 5305 | Vilebrequin | P | Lot 25 : observation ; 4051/4052 non résolus |
| 5401 | Pompe et relais | I | ecupages.cpp 903 A1 |
| 5402 | Chauffage lambda | I | ecupages.cpp 907 A6 |
| 5405 | Sonde lambda | P | mems2jprotocol.h 2847–2870 mesure et correction ; assistant absent |
| 5501 | Purge | I | ecupages.cpp 912–968 B1 |
| 5502 | Rapport cyclique | I | mems2jprotocol.h 3007/579 ; commande et mesures |
| 5601 | Ventilateurs | I | ecupages.cpp 905–911 A4/A5/A9 |
| 5602 | Climatisation | I | ecupages.cpp 904 A3 |
| 5704 | Papillon | A | Lot 25 : adaptation guidée ; comparateur fractionnaire et global ID exact non établis |
| 5904 | VIS/VVC | P | ecupages.cpp 908–909 A7/A8 ; parité exacte de la carte non vérifiée |
| 5905 | Vannes VVC | P | A7/A8 et mesures 61/25, mems2jprotocol.h 3042–3054 ; procédure exacte non prouvée |
| 5913 | Bobines | I | Lots 22–23 ; ecupages.cpp 1154, 33 C1 et conversion µs ; effet matériel non établi |
| RTI4/RTI6 | Mesures 4/6 cylindres | P | mems2jprotocol.h 2860–2920 ; décodage 4/6 présent, parité exhaustive affichage et cartes non vérifiée |
Bilan : 14 fonctions existantes raccordées, 2 adaptations guidées intégrées, 11 partielles, 1 assistant absent. Priorité proposée : DDBR4406 (routine existante), DDBR4101 (répétition/confirmation), DDBR3907 et DDBR5405 (procédures et seuils exacts à extraire), DDBR5203, DDBR5201/5202, DDBR5305, DDBR4200 (lecture seule), DDBR5904/5905 et RTI6. Ne pas refaire les fonctions I/A ; compléter uniquement leurs limites établies. Aucun run.
