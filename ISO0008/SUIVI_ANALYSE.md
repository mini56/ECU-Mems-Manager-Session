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
