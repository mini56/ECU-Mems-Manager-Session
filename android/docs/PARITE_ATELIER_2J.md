# Audit de couverture atelier MEMS 2J — Android A91

Base : catalogue `DiagnosticPanel::workshopCatalog("2J")` (45 entrées, indices 0–44) et chemins `dispatchWorkshopTest`, `runTestBookIdleWorkshop`, `runTestBookValveClicks` du fichier `diagnosticpanel.cpp`, branche Android au commit 9fe422f0ec7335f9b749c9feede805d45587a8ea. Code de référence PC lu, non modifié. Ce tableau vérifie les points d'entrée Android et les limites identifiées, pas l'intégralité des commandes SML, pas un test compilé ni une validation matérielle. Tous les chemins énumérés ont une entrée ou adaptation de code ; certains restent partiels. L'indice est celui du catalogue PC, jamais une commande ECU.

| Indice | Fonction PC | Entrée Android | Périmètre / différence |
|---:|---|---|---|
| 0 | DDBR5101 MAP | MAP / parcours moteur chaud | Lecture et moyenne 10 s, profils |
| 1 | DDBR5704 papillon | TPS / K 23 | Balayage et seuil 85° |
| 2 | DDBR5305 vilebrequin | CRANK | Observation du démarrage/synchronisation |
| 3 | DDBR4406 ECM | SELF_TEST_READ / ROM_TEST | Résultat stocké, checksum et témoins RAM documentés ; autotest complet récent non certifié |
| 4 | DDBR4101 injecteurs | INJECTOR_SEQUENCE / K 19 | Parcours individuel/toutes voies, observation opérateur |
| 5 | DDBR3907 batterie | BATTERY | 3 mesures, 500 ms, référence 11 V |
| 6 | DDBR5405 lambda | LAMBDA | Une/deux sondes, condition équipement/activité |
| 7 | DDBR5202 correction | IDLE_CORRECTION | C6 absolu 0–200/0–50, relecture |
| 8 | DDBR5201 ralenti/pas à pas | IDLE_STEPPER / moteur chaud | B2 actif, référence initiale/limite/retour ; DDBR9200 disponible en choix séparé |
| 9 | DDBR5203 butée | IDLE_B5 / moteur chaud | B5, cible ±5, fin opérateur ; corrective mécanique MEMSREJECT3 et branche adaptation post-réglage non portées en parcours |
| 10 | DDBR5913 bobines | COIL_SEQUENCE / K 36 | Ordre, charge, observations |
| 11 | DDBR5904 VIS/VVC | VIS_ACOUSTIC | Deux voies, clics déclarés, répétition |
| 12 | DDBR4702 contact | IGNITION_SWITCH / K 35 | Cycle contact et réouverture USB |
| 13 | DDBR5702 climatisation | AC_SWITCH / K 22 | Deux états, équipement confirmé |
| 14 | DDBR6901 courant | CURRENT_TEST / CURRENT_REPORT | Pince externe I0/I1, comparaison |
| 15 | DDBR5502 purge 50 % | PURGE_HALF | Demande et libération |
| 16 | DDBR5501 purge acoustique | PURGE_ACOUSTIC | Cinq cycles, retours, répétition, LASTPOST |
| 17 | DDBR5401 pompe | CURRENT_TEST — A1 | Sélection sortie, intervalle de référence |
| 18 | DDBR5402 chauffage lambda | CURRENT_TEST — A6 | Sélection sortie et profil ; référence KV6 non établie |
| 19 | DDBR5601 ventilateur 1 | CURRENT_TEST — A4 | Sélection sortie |
| 20 | DDBR5601 ventilateur 2 | CURRENT_TEST — A5 | Sélection sortie |
| 21 | DDBR5602 embrayage AC | CURRENT_TEST — A3 | Sélection sortie |
| 22 | DDBR5604 relais régulateur | CRUISE_EXTERNAL / CURRENT_TEST AA | Externe ou actif sur banc isolé ; fonctionnalité régulateur non certifiée |
| 23 | DDBR5300 capteur AAC | CAM_CHECK / menu sous-systèmes | 4050, régime et synchronisation |
| 24 | DDBR9200 circuit pas à pas | STEPPER_CIRCUIT / LASTPOST_REPORT | Fiche externe : pas d'échange ECU ; saisie en session des relevés déjà effectués |
| 25 | DDBR4301 température | WARMUP | Cibles par profil, attente huile |
| 26 | DDBR3908 contact OFF | IGNITION_CYCLE | 10 s et réouverture USB |
| 27 | DDBR3600 orientation capteurs | FAULT_GUIDANCE | Rôles DTC distincts, LASTPOST |
| 28 | DDBR8002 sélection manuelle | SCHEDULER_K | Cinq ordres K seulement, propositions manuelles ; ordonnanceur complet non reproduit |
| 29 | DDBR3902 références | REFERENCE_3902 | Motorisation, mileage, positions ; références courant dans DDBR6901 |
| 30 | DDBR3906 moteur tournant | CAM_CHECK | Synchronisation observée |
| 31 | DDBR2907 sous-systèmes | SUBSYSTEM_MENU | 12 cartes, routes K/chaudes/directes, condition équipement opérateur |
| 32 | DDBR2907/3906/4301 chaud | WARM_GUIDED | 3 étapes, confirmation finale et relecture |
| 33 | DDBR3905 arrêté | STOPPED_CHECK | 2 réceptions et ≥500 ms |
| 34 | DDBR3900 défauts | FAULT_SUMMARY | Nouvelle lecture complète, aucune suppression |
| 35 | Compte-tours B7 2 s | TACH_CYCLE | F0 puis FF, libération |
| 36 | DDBR3915 jauge 2 s | TEMP_GAUGE 2 s | F0 puis FF, libération |
| 37 | DDBR3901 jauge 45 s | TEMP_GAUGE 45 s | F0 puis FF, libération |
| 38 | DDBR3913 consommation | CURRENT_GUIDED | Tension/arrêt, confirmation externe, test court |
| 39 | DDBR3901 bilan | INITIAL_CHECK | Quatre étapes, suite proposée ; pas de verdict global |
| 40 | DDBR3904/2905 liaison | LINK_RESTART | Même USB fermé/rouvert et session relancée |
| 41 | DDBR7910 relais principal | MAIN_RELAY | Observation passive uniquement, test actif non reproduit (également côté PC) |
| 42 | DDBR5201 ralenti passif | IDLE_OBSERVE | Préconditions, ±50 tr/min |
| 43 | DRIVESW6 transmission | DRIVE_SWITCH | Deux états sans déduire leur polarité |
| 44 | FANSWI6 ventilateur | FAN_REQUEST | Bit reçu, pas de mesure vitesse |

## Reste à compléter avant de déclarer la parité complète

- DDBR5203 : branche corrective MEMSREJECT3 guidée (perte de fermeture papillon après libération confirmée), conseils post-réglage et proposition distincte de réinitialisation d'adaptations. DDBR5201 : orientation directe conditionnelle vers DDBR9200 après une insuffisance observée, sans substitution d'une observation externe à une preuve ECU. Les tests et fiches séparés existent déjà.
- DDBR8002 : ordonnanceur SML complet non établi. Cinq dépendances K et sélection manuelle sont disponibles ; distinguer la recette de diagnostic portage et les retours du constructeur. DDBR2907 : prédicats SML de présence d'équipement non établis, confirmation opérateur utilisée.
- DDBR7910 : pas de commande active reproduite côté PC/Android. Pour les références RAM non corroborées, laisser le dialogue normal disponible sans supposer d'adresses ; les vérifications physiques restent distinctes des acquittements/logiques.
- DDBR9200 et LASTPOST : Android consigne les relevés déjà effectués en sécurité (sans intervention sur un faisceau connecté). L'édition d'un rapport hors session et reprise d'une session après déconnexion sont à compléter.
- Test compilé, appareil Android réel, comportement de l'adaptateur USB/K-line, 1.6/1.9/2J sur banc et véhicule : non effectués. Pas d'APK ni de run avant ordre de Claude. Aucune modification du programme PC ou DLL.

**Bilan : 45/45 entrées représentées, 11/12 jalons MEMS 2J entiers, 40/60 jalons globaux.** Ce n'est pas 100 % de parité ou de validation.
