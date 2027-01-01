# Suivi du portage Android

Base : Windows f6ea70d003e846ffb9d2734b38247c3a9c96d279. Branche port/android exclusivement. Aucun changement de DLL, de sources Windows ou de workflows historiques.

## 23/12/2026 — Lot A01
- Projet Android natif séparé, configuration SDK et dépendances.
- Contrat indépendant de transport série et codec de données ROSCO 80 / 7D.
- Sources de référence réutilisées : rosco.h, mems80_reply.h, mems_partial_values.h, mems219_units.h, mems19protocol.h.
- État : code ajouté et relu ; interface utilisateur et transport USB restent à raccorder. Aucun build lancé.

## File de travail
- [x] A01 — structure et codec commun ROSCO
- [x] A02 — raccordement code USB OTG, réveil 1.9, acquisition et interface (non compilé, non testé sur ECU)
- [ ] A03 — MEMS 1.3 / 1.6, prise en charge complète des variantes et DTC
- [ ] A04 — MEMS 2J (transport, acquisition, défauts)
- [ ] A05 — MEMS 3 (transport, acquisition, défauts)
- [ ] A06 — Lucas 5AS et SRS RC5 (sessions indépendantes)
- [ ] A07 — fonctions atelier, courbes, sessions et rapports
- [ ] A08 — huit langues, aide, bases de données, parité avec le bureau
- [ ] A09 — validation compilée / matériel et APK (sur ordre)

Les cases ne valent que pour le périmètre écrit ; aucun test matériel ni compilation n'est validé. Les fonctions encore non portées sont à réaliser, non supprimées du logiciel d'origine.

## 23/12/2026 — Lot A02
- Ordre de Claude : uniquement USB ; aucun Wi-Fi ni Bluetooth, pas de permission réseau.
- Énumération USB Host, autorisation Android, FTDI/CH34 via bibliothèque USB-série, gestion retrait et fermeture sur arrêt.
- Session exclusive sur thread dédié, réveil 0x16 à 5 bauds via BREAK ; clés variables, confirmation E9, écho local, CA/75/F4/D0 sur le même port. Identité D0 non cataloguée acceptée.
- Reçoit 80 et 7D à leur longueur annoncée, qualification des champs présents ; six groupes DTC restitués bruts (interprétation complète à porter).
- Interface native : états gris/orange/vert, identification, mesures, groupes DTC et trames. Un échec arrête la session ; jamais de faux état connecté après ouverture USB.
- Contrôles de code ajoutés pour bits slow-init, complément, repos et décodages partiels. Pas de compilation ni exécution des tests.
- Références : mems19protocol.h, memsinterface_dispatch.cpp, DLL protocole.c (lecture seule), Android USB Host, API UsbSerialPort v3.9.0. Aucun changement de DLL.
- Restent notamment : validation réelle du BREAK FTDI/CH340, journal des sessions, détection/qualification des variantes ROSCO, décodage DTC complet et autres familles. Aucun APK produit.

## 23/12/2026 — Lot A03 (premier raccordement 2J / 3)
- Sélecteur de familles moteur : ROSCO direct 1.3/1.6, 1.9, 2J et 3. USB seul.
- 2J : 10400 8N1, repos puis FAST INIT 25/25, réponse C1 D5 8F, session 10 A0 et dialogue diagnostic correspondant au code de référence. Encodeur/decodeur longueur et somme modulo 256.
- MEMS 3 : 9600 8E1, en-tête B8 13 F7 à l'émission, XOR, identification 1A9A, session authentifiée selon le chemin de diagnostic existant.
- Lecture des principaux blocs ordinaires et des défauts, conservation des refus, trames et champs partiels. Distinction timeout/refus/pending ; aucun autre envoi si attente prolongée expirée. Aucun filtre de firmware.
- Le diagnostic 2J/3 est raccordé à l'écran avec unités déjà établies ; code et statut SRS/DTC non déduits d'octets inconnus. Le décodage intégral et tous les tests atelier restent à porter. Seules les familles explicitement choisies sont interrogées.
- Sources : mems2jprotocol.h, mems3protocol.h et tests correspondants. Tests de codec et projections partielles ajoutés, pas exécutés.
- Limites : fast-init Android/USB et tolérance des variantes à valider physiquement, stratégie de reconnexion et acquisition exhaustive à compléter. A04/A05 restent ouvertes ; aucun build ni run ni APK.

## 23/12/2026 — Lot A04 (journalisation et revue ciblée)
- Correction du paramètre de sélection de famille dans le chemin USB déjà autorisé ; le chemin avec permission différée utilise le même index.
- Enregistrement local hors ligne par répertoire de session : traces communication.log et mesures.csv. Les champs absents ne sont pas transformés en zéro ; panne de stockage signalée séparément de la communication.
- Aucun accès réseau, fichiers privés de l'application, export utilisateur encore à raccorder.
- Relecture des trois premiers lots : API driver vérifiée dans UsbSerialPort v3.9.0, signatures et ressources contrôlées par inspection. Aucun test exécuté, aucun build.
- Prochain lot : sessions indépendantes Lucas 5AS et SRS RC5.

## 23/12/2026 — Lot A05 (Lucas 5AS et SRS RC5 / EC5)
- Deux blocs de diagnostic auxiliaire avec barres d'état indépendantes ; sélection du seul adaptateur USB et propriété exclusive du transport. Aucun trafic moteur simultané.
- Lucas 5AS : 9600 8N1, adresse 1C à 5 bauds, réponse 55 83 76, lecture 83 avec qualification de longueur et d'écho. État de connexion uniquement après réception de l'état. Niveau électrique, modèle et compteurs disponibles conservés ; aucune invention de polarité.
- RC5 / EC5 : 2400 8N1, réveil et ping validé par réponse C2 00 3D, lecture EE identifiant/configuration/code-barres, 33 défauts, 3C complément (association par nombre de records concordant). Les codes inconnus et réceptions partielles sont conservés.
- Sources de référence : lucas5asreader.h, lucas5asprotocol.h et rc5protocol.h. Tests de framing ajoutés mais non exécutés.
- Les interventions atelier, apprentissage/association et opérations d'effacement ne sont pas encore portées. A06 reste ouverte. Aucune modification du programme bureau ou de sa DLL. Aucun run ni build.

## 23/12/2026 — Lot A06 (défauts ROSCO et état USB)
- DTC 0–5 affichés avec distinction défaut commun reconnu, réception non qualifiée et donnée absente. Portage de ordinaryFaultMask/circuit de mems16na_decoder.h : DTC0 01/02 ; DTC1 02/20/80. Rouge si défaut commun reçu, vert uniquement pour absence de bit commun dans un groupe 0/1 qualifié, orange en cas d'interprétation partielle sans défaut confirmé, gris si absent. Aucun état global « sans défaut » déduit ; les groupes spécifiques au firmware restent à porter.
- Ajout des températures huile, ambiante et carburant déjà décodées par le moteur de lecture 2J/3. Les valeurs non reçues restent indisponibles.
- Correction du retour d'échec de demande de permission USB sur le bloc concerné (moteur, 5AS ou RC5) et remise à zéro de l'état de sélection.
- Trois tests de décodage ajoutés, non exécutés. Aucun build ni run ni modification de la DLL ou des sources Windows.

## 23/12/2026 — Lot A07 (export des acquisitions)
- Sélecteur des sessions locales terminées, export ZIP comprenant communication.log et mesures.csv via le sélecteur de fichiers Android (Storage Access Framework), sans permission de stockage générale ni réseau.
- Export hors du thread d'affichage, connexion ECU et export mutuellement exclusifs. Rejet des dossiers invalides et des sessions incomplètes ; retour explicite en cas d'échec. Pas d'effacement des sessions d'origine.
- Tests unitaires de contenu ZIP et de chemins invalides ajoutés, non exécutés. Aucun build ni run. Le rapport lisible, courbes et fonctions atelier restent à réaliser.

## 23/12/2026 — Lot A08 (interprétation des défauts 2J / 3)
- MEMS 2J : portage des 81 correspondances octet/masque de mems2jprotocol.h (faultBitLabels, faultBitRole), avec défauts présents, détections et historiques distincts ; octet 28 facultatif, trames courtes acceptées et signalées partielles. Les bits inconnus restent signalés sans inventer leur sens. Aucune condition d'identité firmware.
- MEMS 3 : 21 identifiants documentés de mems3protocol.h et états présents/historiques/test incomplet. Les codes ou états inconnus restent lisibles. Aucun DTC supposé en cas de refus, absence, troncature.
- Projection dans la zone défauts déjà existante et journal de communication ; trames brutes conservées. Quatre tests ajoutés (non exécutés). Aucun build ni run. Aucun changement de programme PC ou de DLL.

## 23/12/2026 — Lot A09 (priorité MEMS 1.6 et MEMS 1.9)
- Demande Claude : revenir sur 1.6/1.9. Portage de conversions ROSCO communes et complémentaires à partir de mems_partial_values.h, mems_partial_state.h, mems16na_received.h, mems217_passive.h, mems219_units.h et mems220_measurements.h. Sans exigence de firmware : températures optionnelles qualifiées, tension papillon, angle 0,6°/unité en ROSCO direct générique et 0,5°/unité en 1.9, avance, états lambda et vilebrequin, position de base IAC et correction de ralenti signée, rapport air/carburant et rapports cycliques valides.
- 1.9 : correction injection et lambda, données d'apprentissage et IAC, correction ralenti, quatre références TPS indépendantes, entrées électriques et contact avec contradiction détectée. Inversion exacte du quantificateur de correction d'avance, intervalle conservé si ambigu. Aucun nom de firmware n'est nécessaire pour ces conversions démontrées du transport ordinaire. Les 1.6 NA spécialisés restent à qualifier par l'identité complète D1.
- Les 28 mesures complémentaires sont accessibles dans un bloc repliable Android ; aucune requête supplémentaire (mêmes trames 80/7D). Les valeurs absentes ne sont pas créées et les octets non interprétés sont conservés dans le journal ; DTC0–5 bruts ajoutés au CSV.
- Trois tests ciblés ajoutés, non exécutés. Reste à porter identification D1 et variantes, DTC spécifiques, effacements, fonctions atelier et validation matérielle. Aucun build ni run ; PC/DLL inchangés.

## 23/12/2026 — Lot A10 (identification facultative D1, MEMS 1.6/1.9)
- Premier cycle 80/7D acquis et publié avant une unique tentative D1. Réception brute bornée (silence 350 ms / limite 750 ms) selon sendRoscoReadCommand dans memsinterface.cpp, normalisation de l'écho et validation du record 8 caractères + 4 octets D0, répétitions identiques conformément à mems16na_session_evidence.h.
- D1 absent, non catalogué ou incomplet n'interdit pas la connexion ni la reprise des lectures ordinaires si la ligne est revenue au repos. Une ligne restant occupée après fenêtre supplémentaire est une erreur de transport, non un refus par firmware. D0 vérifié et éventuel nom D1 affichés et journalisés ; aucune réinterprétation d'un ancien échantillon.
- Trois tests ciblés ajoutés (nom non catalogué, répétitions, écho, D0 discordant, réponse tronquée). Non exécutés. Prochain lot : exploiter D1 pour les DTC spécifiques sans bloquer la lecture générique. Aucun run ni build, aucun changement DLL/PC.

## 23/12/2026 — Lot A11 (DTC spécifiques MEMS 1.6/1.9)
- Portage des 123 profils documentaires NA de mems16na_profiles.inc. Sélection exclusivement après D1 validé contre D0, et uniquement en ROSCO direct ; la connexion 1.9 l'emporte sur un éventuel identifiant numérique commun. Un profil absent ne supprime ni mesure, ni groupe DTC.
- DTC0/1/2 NA : masques et libellés de circuit spécifiques, distinction défaut/état du contact papillon ; DTC3–5 réservés FF uniquement pour ce profil confirmé. Pour les autres variantes, portage de memsextendeddtc.h : pression, synchro, sorties électriques, ventilateurs, HDC, régulateur, variantes turbo et 1.3 ; indicateurs non attribués, bits inconnus et octets constants restent séparés des défauts. Un zéro effectivement reçu dans les groupes étendus sans profil réservé signifie qu'aucun bit n'est levé, pas que le véhicule est indemne de défauts.
- L'écran Android réutilise ses six groupes ; gris pour non utilisé/non reçu, rouge pour défaut reconnu, orange pour interprétation partielle, vert pour groupe qualifié sans bit de défaut. Données brutes et masques défaut/état/inconnu, qualification et non-utilisation journalisés. Tests supplémentaires et assertion zéro mise en conformité avec le code de référence (aucune exécution).
- Aucune modification du PC ou de la DLL. Pas de run, ni compilation. Les conversions spécifiques de mesure 1.6 NA restent le prochain raccordement, suivi des fonctions atelier.

## 23/12/2026 — Lot A12 (mesures spécifiques 1.6 NA et 1.9)
- Les 123 profils NA validés D1/D0 enrichissent désormais les conversions en acquisition : papillon 0,5°/unité et 5 V/255, correction injection, correction lambda sauf transmission alternative documentée, IAC chaud/base, écart signé et amplitude ralenti, apprentissage et quatre références TPS, polarité P/N, contact et états. Mesures génériques inchangées en cas d'identité inconnue ou discordante.
- 1.9 : portage des faits documentaires de mems19_field_facts.h (températures optionnelles constantes, demande ventilateur sur 22 noms confirmés, polarité P/N) sans extrapoler aux autres variantes. Les données brutes non interprétées restent dans le CSV ; l'identité seule n'autorise jamais la communication. Les variantes compatibles KBHBG009/010 et KBHBV001/002 reconnues en ROSCO direct profitent des conversions d'injection/lambda déjà démontrées dans mems217_passive.h, sans condition pour le reste des lectures.
- Deux champs complémentaires (position P/N qualifiée et demande ventilateur) et trois tests ciblés ajoutés. Non exécutés. Aucun changement dans les sources Windows, DLL, workflows. Aucun run ni build. Priorité suivante : opérations atelier avec acquittement/relecture et arrêt explicite.

## 23/12/2026 — Lot A13 (effacement des DTC ROSCO)
- Bouton explicite dans la section DTC 1.x, confirmation utilisateur, demande sérialisée sur le même worker USB que les acquisitions. Disponible après une lecture de défauts ; aucune action implicite, aucun envoi simultané, aucune condition de firmware. Les autres familles n'envoient jamais CC ROSCO.
- Portage de la commande CC avec écho ECU/local et octet de réponse (librosco-x64/protocol.c, memsinterface_dispatch.cpp), sans modifier la DLL. Pas de répétition automatique. La réponse atteste seulement de l'échange ; une lecture distincte 80/7D suit. Les bits de défaut reconnus disparus et encore signalés sont comparés aux vrais octets reçus, groupes partiels/inconnus explicitement comptés. Une disparition ne prouve pas une réparation ou un effacement durable.
- Échec ou interruption : indication non confirmée et fin d'échange sans seconde commande. Deux tests de comparaison enregistrés, non exécutés. Aucun run ni build. Les tests actionneurs et autres réglages atelier restent à porter.

## 23/12/2026 — Lot A14 (test atelier moteur pas à pas 1.x)
- Test actif sur demande confirmée de l'utilisateur, sur USB ROSCO direct/1.9 uniquement. Portage de runLegacyStepperCycle (mems222_sensor_observation.h) : FB position initiale, FD/FE par étapes, maximum trois commandes à l'aller et trois au retour (0–180), progression vérifiée avec FB, nouvelle mesure 80 du régime/vilebrequin/TPS après chaque pas ; aucune dépendance au nom de firmware.
- Contrôles moteur arrêté, données de sécurité réellement reçues, TPS non saturé et fraîcheur <=400 ms ; durée totale 30 s, arrêt manuel, interruption sans nouveau déplacement. Libération F4 avec écho et réponse 00 même après demande d'arrêt ou échange incertain. Nettoyage borné sur le worker USB ; si libération ou retour non confirmé, fin de session et résultat non concluant. Aucun acquittement présenté comme preuve de déplacement mécanique. Compteurs, positions et plage TPS journalisés.
- Le bouton actif partage l'exclusion du worker avec l'effacement DTC et l'acquisition ; pas de polling concurrent. Sur destruction de l'activité, annulation puis fermeture ordonnée du worker pour laisser la tentative de libération se terminer. Quatre tests de simulation ajoutés sans exécution. Aucun run ni build, aucun changement DLL/PC.

## 23/12/2026 — Lot A15 (tests temporisés des sorties ROSCO)
- Neuf sorties historiques de librosco-x64/rosco.h raccordées : pompe à carburant, relais PTC, relais climatisation, purge, chauffage lambda, suralimentation et ventilateurs 1/2/3. Sélecteur et démarrage confirmé, même bouton d'arrêt que le test IAC. Aucune condition de firmware ; dialogue 1.x normal et arrêt moteur vérifié sur nouvelle trame 80, pas simplement la dernière mesure de l'interface.
- Paires ON/OFF distinctes, temporisation logicielle limitée à 1 seconde à compter de l'émission (hors délais de communication et d'arrêt) (convention du test PC, borne conservatrice), arrêt anticipé possible, OFF puis libération F4 même si la réponse ON ou OFF est perdue. Pas d'interrogations concurrentes, ni de répétitions automatiques. Si échange ou libération incertain, fin de session et résultat non confirmé. La réponse ne garantit pas le fonctionnement électrique ou mécanique de la sortie.
- Actions et réponses journalisées, quatre nouveaux tests simulés ajoutés sans exécution. Les injecteurs/bobines et instruments nécessitent leur transaction/topologie spécifique et restent à raccorder. Aucun build ni run ; aucune modification DLL/PC.

## 23/12/2026 — Lot A16 (tests atelier des instruments)
- Jauge min/max (00/10) en ROSCO direct et compte-tours (6B) en MEMS 1.9, selon instrumentSupported/instrumentCommand de mems218_tests.h. La compatibilité est celle du dialogue, pas une liste de firmwares. Les autres commandes restent disponibles. Sélection dans le même bloc atelier et confirmation utilisateur.
- Contrôle frais 80/7D (<=400 ms), régime et vilebrequin nuls, contact reçu selon les règles de référence (1 ou 64 avec contact OFF nul pour 1.9 ; contrôle du compagnon OFF si NA identifié). Une seule commande, réponse 00 nécessaire, temporisation logicielle 1,5 s, observation périodique dédiée à l'interverrouillage (deadline commune 80/7D <=400 ms et bornée par le temps restant), aucun autre polling. Arrêt manuel/automatique et tentative F4 en toute circonstance après émission ; libération non confirmée ou réponse initiale non acceptée implique fin de session.
- Retour de réception et libération journalisés, aucun mouvement physique supposé : l'utilisateur observe l'instrument. Trois tests ciblés ajoutés, pas exécutés. Aucun run, build ni modification de DLL/PC.


## Lots A17 à A37
Les lots intermédiaires sont sauvegardés dans l'historique de port/android et documentés dans android/docs. Derniers lots : A29 cycle de contact, A30 exercice correction réversible, A31 récurrence température, A32 FA, A33 aide Android, A34 courant actionneurs, A35 mesures 2J, A36 effacement historiques CB, A37 identification ROM 2J. Bilan chiffré dans [ETAT_AVANCEMENT.md](docs/ETAT_AVANCEMENT.md) : 35 jalons codés sur 60 (58 % indicatifs, non validés). Pas de run sans accord.

## Lots A39 à A43
- A39 : C9 remise à zéro adaptations et historiques 2J, acquittement/relectures.
- A40 : six réglages correction, sauvegarde et remise à zéro des corrections seules.
- A41 : tests C1/C2 avec topologie confirmée et fin de session 20.
- A42 : tension DDBR3907, résultat ECM DDBR4406, demande de checksum ROM et lecture du résultat mémorisé bobine.
- A43 : sorties discrètes et purge proportionnelle, arrêt manuel et libération, état logique optionnel par adresse qualifiée.
Aide FR mise à jour, tests sources ajoutés mais non exécutés. 37/60 jalons (62% indicatifs), dont 8/12 pour 2J. IAC 2J, MAP/TPS/vilebrequin et parité des tests constructeur restent à réaliser. Aucun run ni modification PC/DLL.


## Lots A45 à A49 — tests atelier 2J
- A45 : DDBR5101, sept profils véhicule et tranches de distance en miles, série exclusive 61/0F, 61/19, 61/09, 61/07 pendant au moins 10 s ; moyenne/kPa, conditions et défaut MAP vérifiés. Correction DDBR3907 : second mot de 61/10 (tension acquise), test source adapté.
- A46 : DDBR5704, acquisition 61/19 → 61/09 → 61/08, moteur arrêté, défaut TPS absent, mesure directe pendant un cycle de pédale ; bouton de fin distinct de l'annulation, critère constructeur 85° sur la montée observée avec descente, délai maximal 30 s.
- A47 : DDBR5305 : 61/14 → 61/09 → 61/11, rotation confirmée par l'opérateur, branche brute 4051 (quatre échantillons) / 4052 (premier échantillon moteur démarré) distincte de l'observation de la synchronisation primaire. Aucune commande démarreur.
- A48 : observation du pas-à-pas 61/12 en demi-pas, même sans ROM identifiée ; neuf dispositions corroborées pour les lectures mémoire et pointeur de calibration active, bornes, timer, positions et état normal. Lecture 23 strictement exclusive, aucune nouvelle requête 23 après réponse non résolue.
- A49 : premier déplacement relatif B2 ±1/2,5/5 pas, arrêt moteur/niveau 3, contrôle de la course, pointeur stable, aucun autre forçage, position et timer initiaux cohérents. Une commande seulement, fenêtre hôte 1 s maximum, sans renouvellement ; observation de position, libération longue 30 B2 00 00 00 et relecture logique finale obligatoire. Pas de certification physique. Pas de cibles absolues ni de maintien/renouvellement ou de parcours de ralenti complet à ce stade.
Aide intégrée FR synchronisée pour les cinq lots ; tests sources ajoutés, non exécutés. Bilan A50 : 39/60 (65 % indicatifs) dont 10/12 MEMS 2J (83 %). Pas de compilation/run, pas de changement PC/DLL, aucun réseau Wi-Fi/Bluetooth.


## Lots A51 à A56 — extensions MEMS 2J
- A51 : cibles IAC absolues en demi-pas, ou fractions 0/25/50/75/100 % de course active ; contrôle de la cible et de la course, même fenêtre courte sans renouvellement que A49. Cible estimée atteinte/non atteinte distincte de l'observation physique ; maintien prolongé non porté.
- A52 : DDBR4301 mise en température véhicule (85/88, 88/70, 85/80 °C LDR/huile), séquence de lectures 14/09/01/02, délai huile 240 secondes lorsque LDR cible atteint mais huile insuffisante ; observation live et arrêt manuel. DDBR5201 passif : température, défauts courants, position IAC, correction nulle, boucle fermée, conditions et écart signé ±50 rpm, sans forçage.
- A53 : DDBR3905 (moteur non démarré, régime zéro répété), DDBR3906 (4050 brut, 600 rpm minimum), DDBR3900 (DTC actuels), DDBR7910 (demande de prolongation alimentation), FANSWI6 (grande vitesse ventilateur), DRIVESW6 (variation contacteur boîte automatique sans déduction de polarité) et DDBR5702 (lecture ON puis OFF climatisation après confirmation utilisateur).
- A54 : DDBR5405 test lambda, statut courant 61/19 octet 26, topologies réellement équipées 4/6 cylindres, tensions internes 4016/4019, boucle 4056/4057, seuils et transitions indépendantes par banc. Rupture de série après perte des conditions ; absence de commutation ne prouve pas une panne.
- A55 : instruments B7 compte-tours (2 s) et BA température (2 ou 45 s), attente initiale, F0/FF puis libération 00, régime revérifié entre phases, masque logique 23/26 contrôlé, retour normal requis. Arrêt manuel et retour logique incertain imposent sécurisation physique/reconnexion. Aucun état d'aiguille déduit.
- A56 : DDBR6901 sept sorties et quatre choix véhicule, saisie I0, activation bornée de la sortie et libération, saisie I1 et confirmation physique, comparaison ΔI aux références documentées à 1 mA ; aucune référence inventée. Consignation des mesures par le propriétaire du worker dans le journal de la session ; pas de deuxième commande après saisie I1. Relais régulateur : protocole de mesure sur banc isolé uniquement.
Aide FR intégrée synchronisée ; tests sources ajoutés, non exécutés. Bilan A57 : 40/60 (67 % indicatifs) dont 11/12 MEMS 2J (92 %). Plusieurs parcours et commandes spécifiques demeurent dans le jalon de parité, lequel ne peut pas être validé à ce stade. Aucun run ou build, aucune modification PC/DLL, aucun réseau Wi-Fi/Bluetooth.


## Lots A58 à A64 — cycles, mesures internes et résultats C1
- A58 (717842e): DDBR3904 / DDBR2905 ; suspension du port USB, maintien de la sélection du même adaptateur, réouverture effective et négociation d'une nouvelle session 2J. En cas d'annulation ou de dialogue non résolu, arrêt sans état connecté fictif.
- A59 (637ca74): DDBR4702 et DDBR3908 : indications contact OFF/ON, fenêtres de lecture fraîches de l'état 61/0F, attente dix secondes DDBR3908 après fermeture, reprise après confirmation ; aucune réponse absente convertie en état OFF.
- A60 (5efd210): cinq fenêtres 23 documentées pour injection corrigée, minimale, de base, électrique, démarrage, asynchrone, correction transitoire et avancés allumage. Signes, résolution et topologie de banc conservés.
- A61 (68771b6): cinq fenêtres 23 pour secours air/MAP, synchronisation vilebrequin/arbre à cames, demandes IAC, indicateurs internes, états bruts et pile CPU32. Différence entre indicateur logiciel, DTC et constat physique.
- A62 (84c6ae5): cinq fenêtres 23 pour défauts/présence lambda selon dispositions prouvées, phases et écarts de l'autotest ralenti, position IAC, base apprise, PWM de purge calculée. Les 15 fenêtres de documentedRam2JReads sont maintenant raccordées aux trois groupes Android ; seules les fenêtres du groupe choisi sont demandées, avec les mesures communes. Refus terminal mémorisé par session, réponse non résolue impose reconnexion. Aucun filtrage de la connexion sur firmware.
- A63 (7960d59): une lecture 33 C1 après acquittement exact du test bobine C1, comparaison optionnelle au mot RAM documenté, résultat reçu/absent/refusé explicitement séparé. Jamais de nouvel envoi C1 pour la lecture, jamais de preuve d'étincelle.
- A64 : mise à jour du bilan et des sous-jalons. Aide intégrée FR synchronisée et tests sources ajoutés. Le jalon de parité complète reste ouvert (B2 maintenu/B5, parcours actifs de ralenti, etc.). 40/60 = 67 % global indicatif, MEMS 2J 11/12 = 92 %. Aucun run, build, exécution de tests, APK ou validation matériel. Aucun changement de sources PC/DLL, aucun réseau Wi-Fi/Bluetooth.


## Lots A65 à A71 — commandes B2/B5 et essais actifs de ralenti
- A65 (471a926) : règles de budget nominal compteur (10 ms par tick, coût de lecture, marge 100 ms), vérification de remontée du compteur et admission en fonction du mouvement estimé ou de la cible. Tests de règles ajoutés.
- A66 (0b98f1e) : fonction distincte maintien B2 fraction calibrée, 3 s côté hôte et huit renouvellements au plus. Contrôle du masque exclusif, niveau 3, régime nul, position et compteur. Lecture RAM/échange bornés, pas de réarmement du délai, aucun renouvellement après ambiguïté. Arrêt manuel et retour logique vérifié. Les essais courts d'origine restent accessibles.
- A67 (9dd0610) : DDBR5203 butée de papillon au ralenti, B5. Contrôle des conditions et du masque avant/durant forçage, régime 501–1000 tr/min (garde hôte), 15 s et 60 échantillons maximum. Perte des conditions ou du masque = arrêt, pas de réarmement. B5/00, attente d'expiration, masque réellement nul requis puis vérification du ralenti deux secondes après. Aucun réglage automatique.
- A68 (e5cc1db) : DDBR5201 actif distinct du mode passif. Limites 13/25/50 pas à sélectionner selon procédure réelle ; 10 échantillons de référence, calibration active et timer, ouverture B2 progressive d'un pas, intervalles minimaux 150 ms, garde hôte 500–1300, contrôle exclusif et budget natif. Hausse de 200 tr/min distincte de l'atteinte de la limite. 15 s d'actionnement maximum, libération/naturalité vérifiées ; 2 s de stabilisation puis dix échantillons finaux si possible, comparaison moyenne et correction. Test non concluant si observations incomplètes ; aucune preuve de déplacement physique.
- A69 (5ecc914) : modes relatifs et absolus supplémentaires avec un seul renouvellement possible dans la fenêtre initiale de 1 s, uniquement si progression estimée avant la cible, régime nul, masque exclusif, état mouvement et budget suffisant. Remontée du compteur requise ; information de progression au fil des réponses.
- A70 (364bcf8) : retour naturel après forçage exclusif et nouveau masque nul/état normal effectivement observés ; ne pas émettre de libération inutile. Ambiguïté de renouvellement ne peut devenir une libération acquittée. Tests sources de retour naturel et modes de maintien.
- A71 : suivi et aide Android consolidés. Le sous-jalon des fonctions B2/B5 et parcours actifs est raccordé (4 des 6 sous-jalons du dernier jalon 2J codés). Il reste les séquences répétées C1/C2, observations spécialisées, bilan véhicule guidé et branches électriques/contrôle de parité. 40/60 = 67 % global indicatif (jalons entiers), MEMS 2J 11/12 = 92 %. Aucun build, run, exécution de tests ni validation matérielle. Les limites hôte et observations logiques ne garantissent pas la durée ni le fonctionnement physique. Aucun changement de programme PC ou DLL ; USB exclusivement.


## 24/12/2026 — Lots A72 à A79 : parcours atelier et bilan véhicule MEMS 2J
- A72 (507b7e8) : logique des parcours C1/C2 ; ordre C1 4 cylindres 1,2 / 6 cylindres 3,1,2 ; voie C2 individuelle ou toutes les voies, qualification charge 1300–8400 µs, gate de confirmation, tests sources.
- A73 (45307f7) : parcours DDBR5913 et DDBR4101 raccordés à l'écran et au worker exclusif, une impulsion par confirmation, observation auditive saisie par opérateur, répétition volontaire uniquement, 60 s au plus par attente, contrôle de session et régime nul pendant l'attente. Journalisation par voie ; arrêt/annulation sans rejouer une commande active.
- A74 (af69a8d) : décodage constructeur C8 par valeur exacte et lecture qualifiée des indicateurs de démarrage RAM documentés ; comparaison avant/après uniquement si nouvelle réponse et session cohérente. Aucune adresse supposée pour une identité inconnue, aucune preuve de fraîcheur du contenu.
- A75 (e3ad764) : DDBR3901 bilan initial, trois lectures tension, contrôle moteur arrêté, consentement distinct C8, lecture des défauts ; états par étape, orientation manuelle après le bilan, jamais de lancement automatique de la suite ni verdict global.
- A76 (70f22b2) : DDBR3600 orientation par circuit avec nouvelle lecture complète 61/19 ; défauts présents, détections et historiques distincts ; orientation LASTPOST pour les quatre circuits documentés et détail non établi signalé pour les autres.
- A77 (71b3d31) : fiche LASTPOST, saisie externe et consignation par circuit (fusibles, tensions, masses, faisceau et isolation). Seuils de comparaison 11,7 V et 10 kΩ, statut non vérifié conservé. Aucune commande ECU ; les mesures externes ne deviennent pas des mesures automatiques ni un diagnostic certifié.
- A78 (4d47a4d) : références DDBR3902 Mini MPI / PR3-MGF / R17-KV6 et tranches kilométriques d'origine (miles) ; température, MAP et position/limite de parcours du pas à pas. Consultation et journal sans écriture ni sélection de profil firmware.
- A79 : aide Android FR et suivi cumulatif synchronisés. Dernier jalon 2J : 5 des 6 sous-jalons codés, parcours supplémentaires et audit de parité PC encore ouverts. Grille globale inchangée : 40/60, 67 % indicatif ; 2J 11/12, 92 %. Aucun run, build, exécution de tests, APK ou validation matérielle. Aucun changement de programme PC/DLL ; USB seul.


## 24/12/2026 — Lots A80 à A91 : chemins complémentaires et audit catalogue MEMS 2J
- A80 (456df80) : DDBR2907 / 3906 / 4301 moteur chaud, preuves typées synchronisation et cibles thermiques, confirmation finale puis nouvelle lecture réelle avant MAP/B2/B5. Résultat du test enfant indépendant.
- A81 (df4e109) : DDBR5202 correction absolue C6, boîte manuelle 0–200 ou automatique 0–50 tr/min par 25, lecture 61/3A avant/après, aucune répétition ou preuve EEPROM.
- A82 (4a0018e) : DDBR3913 consommation guidée, batterie puis moteur arrêté, confirmation distincte du relevé externe et forçage court DDBR6901, retour physique et saisie I1.
- A83 (f4b6344) : DDBR8002 cinq ordres de dépendance K 19/22/23/35/36 ; tension et arrêt moteur avant proposition manuelle du test. Pas de scheduler intégral ni d'envoi automatique du test final.
- A84 (b971692) : DDBR9200 relevés externes du circuit pas à pas, tension nominale 12 V sans tolérance documentée, continuité selon schéma, LASTPOST complémentaire. Aucun échange ECU, saisie de relevés précédents.
- A85 (90e2db5) : DDBR5904 deux voies VIS/VVC, DDBR5501 cinq cycles de purge à 50 % et clics déclarés, DDBR5502 un test 50 %. Confirmation, libération après chaque activation, retour physique demandé si relecture logique indisponible, arrêt en cas d'incertitude. Répétition volontaire et LASTPOST proposé pour purge non confirmée.
- A86 (981f49f) : DDBR5604 comparaison externe I0/I1 de banc isolé, sans AA, ou accès au test actif existant sur banc isolé ; référence 0,5–5 A connue selon profil, aucune certification du régulateur.
- A87 (971bdb3) : DDBR2907 menu des douze cartes, dispatch des chemins K/moteur chaud/directs, présence réelle climatisation/lambda à confirmer. Aucun ordre interne transmis comme commande.
- A88 (b68f7ec) : références IAC DDBR5201/5203 par motorisation et kilométrage ; position initiale comparée après cycle qualifié B2, cible nominale ±5 pas sous B5 et série consécutive ; les modes sans référence sont conservés.
- A89 (133de25) : transfert de la référence de kilométrage aux chemins guidés moteur chaud ; fin manuelle B5 distincte de l'arrêt, contrôle de libération et du retour de ralenti.
- A90 (9fe422f) : précision de la qualification de fin manuelle, ne transforme pas une perte de conditions en résultat conforme.
- A91 : audit des 45 entrées atelier Windows (PARITE_ATELIER_2J.md), aide FR et suivi cumulatif synchronisés. 45/45 ont un point d'entrée de code ou une adaptation Android ; ce n'est pas une parité intégrale. Reste notamment la reproduction de certaines branches correctives et le scheduler complet. 40/60 = 67 % global indicatif, MEMS 2J 11/12 = 92 %. Aucun run, build, exécution de tests, APK ou validation matérielle. Aucun changement de programme PC/DLL, USB exclusivement.


## 24/12/2026 — Lots A92 à A99 : correctifs guidés et catalogue MEMS 1.x
- A92 (019f38b) : B2 orientation DDBR9200 après cycle, hausse insuffisante et libération qualifiée ; B5 MEMSREJECT3 après perte de fermeture, conseil en fin de cycle et proposition distincte C9, y compris parcours chaud. Aucun réglage automatique.
- A93 (b22d217) : DDBC3906/3904/5901/3903/4701, observations passives, trois réceptions fraîches consécutives sur ≥500 ms ; preuve de réception distincte d'un verdict.
- A94 (e4bbd9b) : 15 références DDBC/F/G/W/K3902 et trois tranches ; MAP/IAC/température/TPS/ralenti, SML brut, journalisation, aucune commande.
- A95 (f685c3c) : DDBC2906, 14 choix manuels raccordés aux tests correspondants et contrôle de session actuel.
- A96 (a3ee281) : DDBR8002, dix choix manuels PC, cinq K et cinq directs, pompe DDBR5401 via pince externe, équipement climatisation à confirmer.
- A97 (778aa06) : DDBC4601 / DDBC4101 et instruments, constats physiques/acoustiques déclarés uniquement après échanges et libération complets, non observé conservé.
- A98 (8b74538) : DDBC6901, 8 sorties avec mesure initiale réelle, confirmation séparée de l'essai court et mesure I1 seulement après libération confirmée et retour physique déclaré. Comparaison externe conservée, deux ventilateurs ensemble exclusivement externe.
- A99 : audit des menus 1.x (27/27) et mise à jour 2J (45/45). Achèvement du dernier jalon de la grille 2J pour les chemins PC connus ; non équivalence intégrale SML. 41/60 = 68 % de couverture indicative, 2J 12/12, 1.x 11/12. Aide FR mise à jour à chaque lot, sources de tests ajoutées mais **aucune compilation/exécution/test matériel**. Aucun run ni APK, aucune modification du programme PC ou DLL ; USB uniquement.


## 24/12/2026 — Lots A100 à A109 : réglages 1.x, MEMS 3 et SRS
- A100 (401c661) : corrections individuelles ± injection, ralenti et avance ROSCO, six commandes PC, relecture spécifique de l’octet 7D, une demande sans sauvegarde ni inverse automatique.
- A101 (1f01c9d) : IAC ±1 et cible 0–180, progression FB/FD/FE, contrôle moteur arrêté et TPS, durée hôte 30 s, F4 et relecture après libération ; pas de maintien ou sauvegarde automatique.
- A102 (3340c00) : MEMS 3, ping facultatif, identification VIN, bobines séparées et écart régime brut.
- A103 (ba883e4) : effacement MEMS 3 14 0000 puis relecture 18 ; distinction réponse et effet, pas de répétition automatique.
- A104 (90ed0fa) : six observations exclusives 61/00,06,0A,0B,21, TPS stationnaire avec confirmation cycle ; plages, disponibilité, délai, sans verdict constructeur.
- A105 (2b55a53) : interface, statut, annulation et aide de ces six contrôles, journal de session.
- A106 (77186cc) : RC5/EC5 description et masque circuits déclarés, 41 codes normalisés du catalogue PC, états connus/inconnus, 3C lié seulement sur décompte égal et structure valide.
- A107 (bcef9d5) : effacement normal RC5 C3 après confirmation de réparation et lecture complète, acquittement exact puis relecture. Aucune programmation, effacement des données de choc ou actuation.
- A108 (151a8ba) : Lucas 5AS 11 entrées électriques supplémentaires d'après descripteurs du 83, niveaux distincts des états physiques ; aide contextuelle.
- A109 : aide et audits de parité 1.x et 3, grille de code 46/60 = 77 % global (2J 12/12, 1.x 11/12, 3 6/8, SRS 5/6, 5AS 2/6). Deux jalons 3 restent ouverts faute de preuve PC pour sorties et adaptations, tâches spécialisées 1.x encore ouvertes hors catalogue. Aucune compilation ou exécution de tests, aucun matériel validé, ni APK ni run. Toutes modifications dans android/ seulement.


## 24/12/2026 — Lots A110 à A118 : Lucas 5AS, configuration et sorties
- A110 (9dbf95f) : modèle des six paramètres nommés, double lecture, cadence LED et compteur de télécommandes.
- A111 (373c7d6) : session configuration USB séparée, échafaudage conforme au chemin PC, relecture normale obligatoire, pas d’écriture ni mémoire générique.
- A112 (6d745e4) : raccordement à l'écran 5AS, exclusivité du worker, statut de lecture et aide.
- A113 (0c50f32) et A114 (6920a69) : trois essais de sorties non motorisées, 900 ms nominales, arrêt manuel, tentative STOP après annulation ou échec, nouvelle lecture d’état. Aucune affirmation d’acquittement ou action physique.
- A115 (dc58750) et A116 (78135bf) : temporisations et contrôle de complémentarité, lectures indépendantes sans déduction de l’état activé ; correction syntaxique.
- A117 (c3a3a93) : sauvegarde locale de la dernière lecture confirmée des six paramètres, format PC nommé, export ZIP, sans données brutes ni identité ni diagnostic informatif dans ce fichier.
- A118 : test de source pour export de la sauvegarde et mise à jour de la grille. 47/60 = 78 % de couverture indicative, 5AS 3/6 = 50 %. Le jalon atelier n'est pas coché : seuls trois essais sont raccordés ; historique, verrouillage, apprentissage, remplacement et audit restent ouverts. Aucune compilation, aucun test exécuté, aucun matériel validé, aucun APK ni run. Toutes modifications dans android/ seulement. USB uniquement.


## 24/12/2026 — Lots A119 à A132 : analyse, 5AS, rapport
- A119 (52f4c9a)–A120 (8c82f55) : lecture CSV locale par famille et mesure, streaming, min/max/moyenne/dernière valeur, séries bornées, lignes invalides, horloge régressive signalée ; cas de contrôle source.
- A121 (6c67fb4)–A122 (844154a) : courbe native temporelle sans interpolation, sélection session/mesure, résultats hors connexion et aide.
- A123 (5149160)–A124 (3082a78) : courbe moteur en direct, 60 s et 600 points au plus, dix mesures sélectionnables, aucune requête supplémentaire. Réinitialisation à la sélection, déconnexion ou recul de l’horloge.
- A125 (d34489f)–A126 (b8715d2) : échantillon 83 structuré, 11 entrées dérivées des descripteurs et 4 niveaux historiques, clés CSV stables, journal/analyse locale ; aucun historique d’erreurs interne au boîtier déduit.
- A127 (0fcebcb)–A128 (36bb89c) : observation guidée des 11 entrées, 15 s, fin manuelle ; comptes haut/bas/absent et transitions entre réceptions adjacentes, sans interprétation de polarité ni commande. Atelier 5AS partiel.
- A129 (031f327)–A131 (216266f) : rapport TXT à la fermeture de session, six familles, dernières acquisitions horodatées séparément, raison de fin et derniers résultats, lecture hors ligne et ZIP ; compatibilité anciennes sessions, cas de contrôle source et graphique à valeur constante.
- A132 : 49/60 = 82 % de couverture indicative, interface 5/8 = 63 %. 5AS 3/6 : les jalons historiques ECU, atelier complet et compatibilité restent ouverts ; SRS 5/6 (rapport disponible, audit non achevé). Aucune compilation ou exécution des tests, pas d’APK ni run, aucune validation matérielle. Aucun changement de source PC ou DLL. USB uniquement.


## 24/12/2026 — Lots A133 à A146 : instruments, configuration et apprentissage 5AS, localisation
- A133 (b0823b6)–A134 (d9f51df) : six cadrans natifs avec plage visuelle distincte des seuils constructeur, données absentes sans aiguille, grille 2/3 colonnes, raccourcis vers les sections. Aucun retrait des tableaux numériques.
- A135 (9af4452)–A136 (7182fec) : modèle et transaction d’application des six réglages nommés 5AS du logiciel PC, double contrôle original/cible, préservation des bits non concernés et récupération du dialogue normal. Aucun accès mémoire générique.
- A137 (ca2fd99)–A138 (668e2ba) : sauvegardes distinctes avant modification, export ZIP, éditeur nommé avec différences et confirmation explicite, journalisation, aucune répétition d’écriture automatique.
- A139 (5223a8b)–A140 (e4f08b9) : lecture stricte de sauvegarde locale identifiée, sélection hors connexion, comparaison au boîtier de remplacement après nouvelle lecture, cible nécessairement confirmée. Pas de transfert d’identités ou d’association automatique.
- A141 (f61a511)–A142 (ec0df9d) : apprentissage des télécommandes atelier selon la session PC, confirmation propriétaire/réparateur, perte possible des anciennes associations, fin volontaire, tentative de sortie à la clôture, lectures normales suspendues. Transmission sans preuve de réussite physique.
- A143 (fad5b30) : contrôle d’écriture locale et synchronisation de la sauvegarde, cas de contrôle source, invalidation de l’ancienne configuration après apprentissage.
- A144 (95af7c7)–A145 (5d39828) : ressources natives huit langues, 31 chaînes chacune, navigation/commandes communes/instruments et aide dédiée, libellés de cadrans ajustés. Le reste de la traduction est ouvert.
- A146 : couverture 50/60 = 83 %, interface 6/8 = 75 %. 5AS reste 3/6 : apprentissage et configuration nommée raccordés, mais commande motorisée, association moteur, historiques ECU et audit restent ouverts. Aucun run, aucune compilation ou exécution des cas de test, aucune validation matérielle. USB uniquement ; branches/sources Windows et DLL inchangées.


## 24/12/2026 — Lots A147 à A151 : préparation APK, écrans auxiliaires et périmètre MEMS 3
- A147 (67dfc9b) : version APK explicite, SDK/Build Tools et Gradle fixés, script manuel de construction avec contrôles prévus (identité, permissions réseau interdites, signature de test, somme SHA-256) et sortie distincte par version/source.
- A148 (3728dd3) : modèle GitHub Actions manuel non activé, documentation de préparation. Le modèle reste dans android/ci ; aucun workflow actif ajouté, aucun changement de branche PC. Wrapper et chaîne réelle non validés.
- A149 (e67dc0e) : 59 ressources RC5/EC5 dans chacune des huit langues ; affichage localisé de 46 textes de défaut, trois états et informations d’association 3C, sans changer le diagnostic ni le journal canonique.
- A150 (b3a8a44) : 20 ressources auxiliaires dans chacune des huit langues, commandes principales et confirmation d’apprentissage 5AS et guides courts 5AS/SRS ; aide détaillée FR toujours accessible. Localisation globale encore partielle.
- A151 : MEMS 3 strictement limité au programme PC, six jalons codés sur six applicables, sorties et adaptations génériques N/A sur consigne explicite de Claude ; aucun changement du protocole/code MEMS 3. Grille historique 51/60 = 85 %, grille applicable 51/58 = 88 %. Base commune 8/8 préparée uniquement, 1.x 11/12, 2J 12/12, 5AS 3/6, SRS 5/6, interface 6/8. Pas de compilation, test exécuté, run, APK, validation matérielle ou modification Windows/DLL. USB uniquement.


## 24/12/2026 — Lots A152 à A160 : lecture Mode 4 sur banc et suivi PLIP
- A152 (a85e979) : catalogue de 296 références exactes et adresses RAM brutes du PC, 132 directes et 164 1.9, pas de filtre de connexion ni de profil inventé.
- A153 (9bc9593)–A154 (e97ccd8) : lecture ponctuelle RAM Mode 4 exclusive sur banc 1.x, régime nul fraîchement reçu, F0/14/1E et sélection DC confirmés, mot 0000 brut si firmware inconnu, journal CSV et écran atelier, arrêt manuel, aide contextuelle. A155 (6e2901e) : neuf cas de contrôle source, non exécutés.
- A156 (678ba0d)–A157 (b13bd48) : suivi des quatre PLIP, valeurs brutes journalisées, start/stop/reset local sans programmation ou commande supplémentaire ; variations entre réceptions adjacentes uniquement, aucune preuve d'association. A158 (e8518e8) : 14 chaînes d'interface par langue dans les huit langues, journal canonique FR conservé.
- A159 (d24a4cb) : contrôle strict de la récupération Mode 4 : aucune reprise si mode ambigu, masquage des données ordinaires pendant l'acquisition ; délimitation USB prévue et 3 cas de contrôle source PLIP, non exécutés.
- A160 : aide générale et spécifique mise à jour, docs de parité. Grille applicable 51/58 = 88 %, historique 51/60 = 85 % (pas de jalon entier supplémentaire déclaré). Le Mode 4 ponctuel et le suivi PLIP sont raccordés mais le dynamique d'injection, le test rapide, les historiques internes 5AS, les autres scénarios atelier/compatibilité et la traduction exhaustive restent à compléter. MEMS 3 inchangé, aucun code Windows/DLL modifié. Pas de run, compilation, test exécuté ni APK. USB exclusivement.


## 24/12/2026 — Lots A161 à A172 : injection dynamique, capture rapide et serrures 5AS
- A161 (9357346) : 296 cartes PC Mode 4 avec stratégies de calcul et échelles, onze adresses RAM de régime exactes ; calcul des durées avec traitement conditionnel 1.3/1.6/1.9. Pas de profil inventé.
- A162 (f4ca2a5)–A164 (53a476e) : acquisition dynamique exclusive, mode contrôlé périodiquement, régime RAM connu ou relecture normale fraîche avant réentrée, données brutes si régime indisponible ou nul ; courbes, CSV, masque des données ordinaires et aide. A163 (46b4bfb) raccorde le transport commun et le régime normal.
- A165 (1dfa32b)–A167 (2719bb2) : capture rapide en deux phases pour les 125 cartes ROSCO 1.6 à compteur événementiel sur octet, fenêtre phase 1 1,5 s au ralenti, phase 2 8 s nominale, même session et D1 frais, données brutes et cadence mesurée par réception. A166 (83505fc) raccorde la session et invalide le droit à phase 2 en cas d’autre commande. A167 : écran, confirmation, résultat et aide. Pas d’extrapolation aux autres cartes, pas de performance matérielle prouvée.
- A168 (b5d9d0f)–A169 (70cd35b) : trois commandes de sortie motorisée du PC, verrouillage/déverrouillage/superverrouillage, START et STOP distincts, arrêt prioritaire et tentative même après transmission incertaine ou annulation. Lecture normale fraîche après STOP, autres échanges suspendus pendant activation possible. Pas de durée sûre présumée ni de preuve de mouvement physique.
- A170 (60ea912) : douze cas de contrôle source (calcul, dynamique/rapide, sorties 5AS), non exécutés.
- A171 (a944097) : quatorze chaînes d’avertissement, état, commandes et aide des serrures dans chacune des huit langues, y compris conditions du PC et usage d’indicateurs lumineux adaptés si la durée sûre n’est pas connue.
- A172 : aide et suivi de parité synchronisés. Dernier jalon 1.x coché pour les points d’entrée de code identifiés, 12/12, sans affirmation de parité intégrale des variantes. Grille applicable **52/58 = 90 %** (historique 52/60 = 87 %). 5AS reste 3/6 : les trois essais motorisés sont raccordés mais association moteur et historiques internes, compatibilité restent ouverts ; SRS 5/6 et interface 6/8. MEMS 3 strictement limité au PC, pas de changement dans ses sources. USB uniquement ; sources Windows/DLL inchangées. Aucun run, build, exécution de test, APK ni validation physique.


## 24/12/2026 — Lots A173 à A180 : parité RC5 et préparation du premier run Android
- A173 (b7c9f53) : identification EE structurée avec type, configuration, quatre octets de code-barres et longueur partielle ; ping exact 00 et disponibilité de lecture volontaire. A174 (428d816) : écran de consultation EE/33 à la demande après lecture initiale, ping de repos, fermeture après deux pings non confirmés, rapport et aide avec 21 chaînes dans les huit langues. Aucun effacement automatique et aucune commande d’allumeur.
- A175 (ce3d08d) : audit des points d’entrée de code PC (PARITE_RC5.md) et six cas de contrôle source non exécutés. Le jalon RC5 est atteint pour les fonctions connues, pas pour la validation de chaque variante matérielle.
- A176 (62e3940) : Claude choisit de conserver uniquement port/android. Ajout du workflow GitHub de demande de run à cette seule branche, sans création du fichier de demande. 296 workflows hérités examinés : 282 push, tous limités à des branches autres que port/android ; 14 manuels sans push. Pas de modification de la branche principale ni de déclenchement.
- A177 (65bac66) : remplacement de String.join (API Android 26) par une fonction compatible API 24/25, mêmes résultats textuels, cas de contrôle source non exécuté ; aucun changement de protocole ou de fonction MEMS 3.
- A178 (7ea7805) : actualisation USB au branchement/retour à l’écran et conservation du port détecté, toujours sans connexion automatique ni réseau. Aide USB actualisée.
- A179 (34d3a9c) : confirmation d’effacement SRS et aide rapide traduites dans les huit langues. Contrôle statique : 163 clés natives par langue, formats identiques, aucune référence R.string nouvelle manquante. Les écrans spécialisés restent partiellement localisés ; rendu non validé.
- A180 : grille applicable **53/58 = 91 %** (historique 53/60 = 88 %). RC5 6/6 pour les chemins PC identifiés, 5AS 3/6 et interface 6/8. Priorité au premier run pour vérifier compilation et APK avant d’élargir le périmètre. Association moteur/5AS, historiques internes et audit des variantes 5AS, traduction et documentation hors ligne restent ouverts. Aucun run, build, exécution de test ou APK. MEMS 3 périmètre inchangé, aucun fichier Windows/DLL ou branche principale modifié.

- Run Android nº 1 (51593658779), source A180 : échec infrastructure SDK avant compilation (sdkmanager absent), aucun APK.
- A181 : installation explicite du SDK Google Linux avec archive versionnée et empreinte SHA-256, packages exacts et variables d’environnement pour le runner ; branche Android seulement. Couverture inchangée 53/58 = 91 %.

- Run Android nº 2 (51593908287), code 201, source A181 : SDK installé et ressources traitées, Javac arrêté sur un seul appel de temporisation dans Mems2jWorkshop (ligne 126).
- A182 : correction de l’appel au callback Pause pour les trois relevés de tension, sans changer l’intervalle, le dialogue ou le périmètre. Couverture 91 % ; nouveau numéro au prochain run.

- Run Android nº 3 (51594194485), code 301, source A182 : compilation Javac et packaging debug réussis, 327 tests exécutés, 326 réussis. Échec unique de RoscoElectricalObservationTest (un test confondait les libellés DTC positif et négatif par sous-chaîne). Aucun APK distribué, lint non terminé.
- A183 : vérification plus précise du test, ligne Carburant à 30 °C et état DTC non qualifié, absence de l’état positif exact, présence de l’état négatif ; aucune modification du comportement de diagnostic. Couverture 91 %.

- Run Android nº 4 (51594566688), code 401, source A183 : compilation, assemblage APK et 327 tests réussis ; lint bloque la livraison sur une erreur de déclaration du récepteur USB, 147 avertissements. Aucun APK distribué.
- A184 : enregistrement via AndroidX ContextCompat (Core 1.13.1), RECEIVER_NOT_EXPORTED sur toutes versions prises en charge ; pas de désactivation lint, pas de permission réseau ajoutée. Couverture 91 %.

- Run Android nº 5 (51595033478), code 501 / version 0.1.0-test-5.1, source A184 (719a329dbaa41da535962843f3806c429f342d1f) : **VERT**. Compilation, assemblage, suite unitaire et lint, contrôle de l'APK (identité, aucune permission réseau/Wi-Fi/Bluetooth, certificat debug et SHA-256) et dépôt d'artefact réussis. Aucun résultat de test matériel. Lint et outils peuvent encore émettre des avertissements non bloquants ; le run nº 4 en avait signalé 147 avant correction de l’unique erreur.
- A185 : résultats consignés sans lancer de nouveau run. Grille code 53/58 = 91 %. Artefact 17772132412 [télécharger le ZIP privé](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51595033478/artifacts/17772132412), échéance 07/01/2027. La branche principale, les sources et DLL Windows, le périmètre MEMS 3 restent inchangés.


## 24/12/2026 — Lots A186 à A190 : 5AS côté moteur et mise à disposition du premier APK
- A186 (ce47458) : contrôle du signal sécurité et association normale d’un calculateur 2J de remplacement selon les chemins existants du PC, résultats séparés des opérations directes sur le 5AS, pas de désactivation ni de répétition automatique.
- A187 (dd0c773) : intégration de la séquence exclusive à la session atelier 2J, échange borné, traitement distinct des refus et des réponses incomplètes ; aucun nouveau chemin MEMS 3.
- A188 (9e242e1) : accès dans le bloc 5AS et les essais atelier 2J avec confirmations de conditions, affichage de l’état et arrêt manuel.
- A189 (86aee1a) : huit cas de contrôle source (non exécutés), état du contact obligatoirement confirmé avant le départ, documentation détaillée mise à jour. La grille reste **53/58 = 91 %** : les fonctions 5AS moteur 1.x, les historiques internes et l’audit de variantes ne sont pas clos. Ce code postérieur à 501 n’a pas encore été compilé.
- A190 : Claude demande de rendre les APK validés disponibles sur le site de mises à jour existant (mini56/ECU-Mems-Manager-Session-MAJ). Publication du build 501 comme préversion de test distincte, jamais en remplacement de la release ou du manifeste Windows. Workflow public spécifique, contrôle de l’artefact exact du run 5 vert et des empreintes, run de publication 51597401444. Signature debug temporaire, validation physique non réalisée ; définir une clé durable avant diffusion de mises à jour installables par-dessus. Sources Windows/DLL, périmètre MEMS 3 et branche principale du dépôt source inchangés. Aucun nouveau run de compilation.
- A191 : publication **VERTE et disponible** sur MAJ, run 51597401444. Release publique distincte [Android test 501](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/tag/mems-android-test-501), [APK](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/download/mems-android-test-501/ECU-MEMS-Android-test-501.apk), SHA-256 `27be6fca9745c66852dfef1c01a4bcf4a0a1578bebb7f5041615f6ca520e935e`. Assets vérifiés via API, préversion non brouillon, deux fichiers. Release latest Windows restée mems-session-build-322 ; le README MAJ présente une section Android séparée. Aucun nouveau run Android après le nº 5. Code local postérieur à 501 en attente du prochain run.

## 24/12/2026 — A192 à A195 : test indépendant de l’APK 501 publié

- A192 (e624c5c) : tâche de smoke test sur émulateurs API 24/35/36/37, APK public exact téléchargé (SHA-256 `27be6fca9745c66852dfef1c01a4bcf4a0a1578bebb7f5041615f6ca520e935e`), sans recompilation. Premier run [51599531010](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51599531010) rouge uniquement à cause du test de libellé SDK (`minSdkVersion` émis par aapt2 au lieu de `sdkVersion`). Signature v2, identité et empreinte correctes.
- A193 (465678a) : [51599714161](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51599714161), **API 24 (Android 7.0), 35 (Android 15), 36 (Android 16) : VERTS**, chacun 24 assertions ; API 37 bloquée avant installation par la nomenclature des images SDK.
- A194 (e11c71a) : relance ciblée avec image SDK stable `android-37.2;google_apis;x86_64`. [51600430326](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51600430326), **Android 17 API 37 : VERT**, 24 assertions.
- A195 : bilan consolidé **96/96 assertions sur quatre versions Android**. Installation, écran initial, absence d’adaptateur et désactivation des connexions, actualisation USB sans périphérique, sélection des catégories 1.x/2J/3, index et fiche d’aide USB, navigation 5AS, sessions vides, retour arrière-plan, absence de crash du processus. Captures/hiérarchies et logs disponibles dans les artefacts des runs (14 jours). Vérification réitérée du manifeste (minSdk 24, targetSdk 35) et de la signature debug ; aucune permission réseau/Wi-Fi/Bluetooth.
- Inspection visuelle sur Android 16 : libellés français encore visibles en interface anglaise ; après le raccourci 5AS, le titre de section est partiellement superposé à la barre d’état. Points à corriger au prochain lot, non corrigés ici. Ne pas confondre les 96 assertions de démarrage et navigation avec une validation des protocoles : aucun adaptateur, calculateur, transfert série, test actionneur, effacement ou association physique. Toutes les versions intermédiaires et tous les formats d’écran ne sont pas individuellement testés. Pas de nouveau APK ; 501 reste identique et disponible sur MAJ. Grille développement **91 %** inchangée. Aucun changement de programme PC, DLL, MEMS 3, branche principale ou manifeste MAJ.

## 24/12/2026 — A196 : corrections d’interface suite aux émulateurs
- Insets des barres système et découpes appliqués au viewport du ScrollView, non au contenu qui défile ; le titre des sections ne doit plus passer derrière la barre système lors d’un raccourci. Marges et structure des écrans inchangées.
- 79 clés natives de plus dans les huit langues : connexion, identification, états, sessions, libellés entrées/sorties 5AS, commandes et aide rapide. Les sélecteurs 5AS conservent leurs objets enum, seuls les textes sont traduits. Les fiches techniques détaillées et certains textes dynamiques demeurent en français, signalés dans l’aide. Aucune modification protocole ou fonction MEMS 3. Aide 5AS et USB actualisée.
- Phase smoke intégrée au run explicitement demandé : installation de l’APK exact, contrôle de 24 assertions historiques et nouveaux contrôles de langue et de position du titre sur API 24/36/37. APK publié uniquement si run vert. Grille de réalisation **53/58 = 91 %** (des traductions détaillées et chantiers 5AS restent ouverts). Sources PC/DLL, branche principale inchangées.

- A197 : **run Android nº 6 (51613056278) VERT intégralement**. Source A196 `6ec5c357fce83dd356e90a938e2db9a01882fd36`, version 0.1.0-test-6.1 code 601, assembleDebug, unitaires, lint et contrôle APK réussis. API 24 / 36 / 37.2 : **29 assertions réussies chacune, 87/87**. Captures vérifiées (API 36 : titre entièrement sous la barre d’état, état Disconnected et sélection Horn traduits). APK seul artefact 17779099161, archive SHA-256 `4eafaa3df50738dd38d64b95edafc2be99412831f1f8ec382c68e047219b0d64`. Publication MAJ [run 51614102501 vert](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/actions/runs/51614102501), [APK 601](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/download/mems-android-test-601/ECU-MEMS-Android-test-601.apk), SHA-256 APK `a04fa300cdd540472f7bb3210c326e9d7cce2f3b43b4c102478451c362e72217`. Préversion publique distincte ; README MAJ actualisé, téléchargement 501 conservé. Certificat debug 601 `3587ebc89a57a8bc4dc269e8899074bc4ab09606985a00b1c818f25cb1d7a42e` différent de celui de 501 ; installation par-dessus 501 impossible, sauvegarder/exporter les sessions avant toute désinstallation. Aucune validation physique. Les huit jeux de ressources ont compilé ; les tests de langue vérifient l’anglais, les fiches techniques complètes et résultats dynamiques restent partiellement français. Couverture de réalisation 91 %, pas d’ajout de fonction MEMS 3, PC ou DLL.

## 24/12/2026 — A198 : aide hors ligne et référence 5AS depuis le PC
- Recherche locale par mots-clés dans l’index d’aide existant, catalogue atelier et capteurs, fiches 5AS/SRS ; accents ignorés, correspondances titre prioritaires. Pas de connexion réseau ; les textes techniques non traduits restent en français.
- Ajout de l’import de la sauvegarde JSON nommée (six paramètres, format et schéma exacts) via le sélecteur Android. Lecture bornée à 4096 octets, format inconnu ou brut refusé, ancienne référence conservée en cas d’erreur. Référence dans la mémoire de l’application pour comparaison, aucune écriture ni commande automatique. Connexion/export/import mutuellement exclusifs. Sept libellés natifs traduits dans chaque langue.
- Cinq nouveaux tests unitaires source ; validation de compilation à venir sur demande. Grille confirmée précédente 53/58 = 91 % ; pas de hausse avant validation et clôture des jalons. Les opérations 5AS 1.x et historiques internes non établies, base documentaire protégée, traduction technique complète, signature durable et essai matériel restent à traiter. Aucun ajout MEMS 3, aucune modification PC/DLL, USB seulement.

- A199 : lecture du résultat du signal 5AS côté MEMS 1.3/1.6/1.9 depuis l’atelier ROSCO, selon Mems19Protocol::observeSignalCycle et le chemin D2 existant du PC. Lecture 80 récente moteur arrêté, contrôle des limites de réception et de l’écho connu, délai 5 s après admission, arrêt manuel, aucune commande de protection ni association. Réponse terminale, attente, absence, réponse inconnue ou mal formée distinctes. Fermeture du dialogue après tentative (reconnexion manuelle volontaire). Aide détaillée et six cas de contrôle source. Pas de modification MEMS 3. Grille confirmée précédente 91 %, jalons encore ouverts et validation matérielle absente.


## 26/12/2026 — Navigation Android alignée sur Windows (après le run 13)
- Demande Claude : retrouver les 16 pages du PC et les icônes du menu rétractable. Référence exacte : `f6ea70d003e846ffb9d2734b38247c3a9c96d279`, `uishell.cpp` (`kTabs`, `translatedTitle`, `iconForRank`), traductions Windows dans les huit langues.
- 16 conteneurs de page indépendants, ordre et noms Windows, sélection visible et menu latéral développé (icône + intitulé) ou réduit (icône seule, intitulé accessible), état de page et réduction restaurés lors de la recréation de l'activité. Mode paysage, icône du programme, thèmes et À propos préservés.
- Répartition des vues Android existantes et projections en lecture seule des valeurs déjà reçues. Les panneaux de commandes ROSCO et 2J restent des instances uniques (sélecteurs, confirmations, arrêt et résultats) réutilisées sur les pages concernées. Aucun nouveau dialogue ECU, changement de DLL, ajout de fonction MEMS 3, nouveau flux ou accès réseau. Pages hors connexion adaptées à la famille moteur sélectionnée, sans envoi de commande. Les blocs 5AS/SRS conservent leurs sessions et états distincts ; les exports restent disponibles sur Analyse.
- Test câble USB : inventaire réel des adaptateurs via l'énumération existante, pas encore un banc de test électrique Windows. IA MEMS et Base de données identifiées comme non portées ; le contenu complet de chaque page Windows (notamment le mode interactif et les bancs de connexion) reste à porter. Ne pas assimiler le menu à une parité fonctionnelle complète.
- Aide paysage complétée dans les huit langues. Smoke test adapté pour vérifier les 16 entrées et leur ordre, chaque page distincte, l'état sélectionné, le menu réduit puis développé, l'accès Erreurs et 5AS par icône, ainsi que les assertions existantes. Aucun run ni compilation déclenché ; validation visuelle et matérielle à venir sur autorisation.

## 27/12/2026 — Menu Android : IA MEMS masquée sur demande de Claude
- IA MEMS masquée dans le menu développé et réduit ; les 15 autres pages (dont Base de données) restent visibles dans le même ordre Windows, avec leurs icônes d'origine. Le code et les rangs de pages sont conservés ; un ancien état enregistré sur IA MEMS ramène à Aperçu. Aucun changement de fonctionnalité, de protocole ou du programme Windows/DLL.
- Aide du menu corrigée dans les huit langues. Smoke test mis à jour pour vérifier les 15 pages, la disparition de IA MEMS dans les deux modes, la présence de Base de données et l'accès 5AS. Compilation et tests émulateurs à effectuer sur autorisation ; aucun run déclenché par cette modification.

- Complément demandé par Claude le 27/12 : Base de données masquée également sur Android. Les 14 autres pages et leurs icônes restent accessibles dans l'ordre Windows ; anciens états sauvegardés sur l'une des deux pages masquées redirigés vers Aperçu. Les deux pages demeurent dans les sources, sans suppression de fonction. Aide des huit langues et smoke test adaptés, avec contrôle d'absence des deux entrées en menu développé et réduit. Aucun changement Windows/DLL, aucun run déclenché.

## 27/12/2026 — Options Android et alarme sonore
- Reprise des options utiles du programme Windows (`optionsdialog.cpp`, `mainwindow.cpp` et aide de la référence `f6ea70d003e846ffb9d2734b38247c3a9c96d279`). Nouveau bouton Options dans l’en-tête, distinct des réglages ECU. Choix de l’adaptateur USB présent ou automatique, ECU par défaut (1.9 ; 1.3/1.6 partagent le mode ROSCO direct, comme déjà dans Android ; 2J ; 3), °C/°F, thème, langue de l’appareil ou huit langues, alarme sonore et valeurs par défaut. Validation OK, Annuler sans écriture ; stockage privé. Les options Windows propres au bureau et à la barre des tâches ne sont pas transposées. Thème sombre et langue de l’appareil restent les défauts Android historiques ; MEMS 1.9, Celsius, alarme activée. Aucune connexion automatique. Si plusieurs adaptateurs identiques sont présents, le choix mémorisé ne prétend pas identifier physiquement l’un d’eux.
- Alarme moteur sur nouvelles preuves DTC reconnues : historique de session local, référence initiale silencieuse, absence/lecture partielle ne vaut pas effacement, défaut inchangé non répété, bit/identité nouvelle signalée. MEMS 1.x, 2J, 3 via les lectures déjà existantes ; aucune nouvelle requête. Activation/désactivation immédiate sans déconnexion, notification visuelle préservée, volume/son soumis au système Android. °F limité à l’affichage des cadrans et tableaux ; données, courbes, journaux et procédures techniques restent en °C.
- Aide des huit langues mise à jour ; tests unitaires de l’historique, smoke prévu pour choix ECU, persistance, Annuler et rétablissement des valeurs par défaut. Aucune compilation/run sans demande ; validation matérielle et écoute réelle encore nécessaires. Pas de modification Windows, DLL, protocole ni ajout de fonction diagnostic MEMS 3. Les 14 entrées visibles restent inchangées.
- Complément demandé : bandeau de connexion fixe sur les 14 pages avec boutons USB/Connecter/Déconnecter, libellé et voyant d'état ainsi que barre grise/orange/verte issue du même état réel. Voyant DTC général et six voyants DTC0–5 sur Erreurs ; gris hors connexion, rouge défaut reconnu, orange réception/interprétation partielle, vert uniquement lorsque les lectures le permettent. Les sessions auxiliaires conservent leurs contrôles dédiés ; aucun envoi supplémentaire ni état inventé.

## 27/12/2026 — Rétablissement des cadrans Windows
- Reprise native Android du véritable `overviewpage.cpp` Windows (référence `f6ea70d003e846ffb9d2734b38247c3a9c96d279`), et non des anciennes jauges Qt ou des six mini-cadrans simplifiés : 11 cadrans + carte système, ordre d’origine, carte 188×226, bezel radial, échelle sur 270°, graduations, zones colorées, valeur et unité, aiguille orange et trace 120 s bornée à 600 points. Les traces ne rejoignent pas les données absentes. Le système est orange si déconnecté/non confirmé, rouge si défaut reçu, vert uniquement avec lecture exploitable sans défaut. Mise en page responsive à six colonnes sur tablette suffisamment large, moins de colonnes et défilement sur téléphone paysage pour rester lisible. Absence de mesure = -- et aiguille absente, pas de photographie fixe ni valeur simulée.
- Sources par famille reprises des données déjà décodées : ROSCO papillon selon tension, IAC selon IAC_MAXIMUM 180 uniquement en affichage ; 2J MAP acquis (jamais valeur de secours comme mesure), lambda interne / 4,5, Dwell 1 et durée d’injection calculée 1, IAC en pas. 2J : deux lectures séquentielles 61/0C et 61/12 déjà établies, uniquement si Aperçu affiche les cadrans ; aucune commande ni requête parallèle. MEMS 3 : les quatre cartes non disponibles sont masquées comme Windows. Pas de nouvelle fonction MEMS 3, pas de modification des DLL, du PC ni d’effacement automatique. Les libellés, aides et états sont traduits dans les huit langues. Tests modèle et smoke d’accessibilité des 12 cartes, contrôles du bandeau sur toutes les pages. Run demandé par Claude après cette correction ; validation matérielle toujours nécessaire.

## 27/12/2026 — Runs Android 15/16 et correction de validation API 24
- Run 15 : conflit de nom Java entre la constante de rayon `R` et les ressources Android ; renommage `DIAL_RADIUS` seul dans le code des cadrans. Run 16 : APK compilé et installé ; smoke API 36 et 37 réussis, notamment les 11 cadrans, carte système, paramètres persistants et navigation. API 24 : échec sur le libellé Horn/Avertisseur sonore ; journaux et archive de diagnostic n°17970320174 montrent six arbres identiques : capture 640×320, arbre UI 1280×640, défilement envoyé dans le bandeau fixe au lieu de la page `[322,281][1280,640]`.
- Correction du smoke uniquement : défilement dans les limites effectives du ScrollView de la page, hors menu et bandeau, recherche jusqu’à progression arrêtée, même mécanisme pour les cadrans. Aucun contrôle supprimé et le libellé traduit reste obligatoire. Syntaxe Python et cinq contrôles locaux avec l’arbre UI du run 16 réussis. Aucune modification du binaire applicatif, de la DLL ou de Windows pour cette correction ; run 17 demandé par Claude pour confirmer sur les trois niveaux d’API. Validation matérielle ECU toujours à effectuer.

## 27/12/2026 — Aiguilles visibles hors connexion (demande de Claude)
- Les aiguilles orange des cadrans restent visibles au repos dès l’ouverture, pendant la connexion et après la déconnexion : zéro si l’échelle le permet, sinon butée de l’échelle (batterie 12 V). Le numérique reste --, les traces restent vides et l’état Déconnecté reste affiché. La position de repos est un calcul de dessin, pas une mesure simulée. En connexion, les aiguilles suivent les mesures reçues ; pour une mesure absente, le comportement précédent est conservé.
- Rendu, description accessible et aide des huit langues corrigés ; tests de position pour les quatre modes moteur, limites d’échelle et mesures manquantes ; assertions smoke maintenues. 325 vérifications locales du modèle réussies ; 3 sources Java, 16 XML et syntaxe Python validés (compilation Android complète non effectuée). Aucun changement de communication ECU, DLL, Windows ou fonctions MEMS 3. Run 17 vert (API 24/36/37) pour la version précédente ; cette nouvelle correction est à compiler à la prochaine demande de run.

## 27/12/2026 — Mode Simulation Android à la demande de Claude
- Bouton Simulation dans le bandeau supérieur, utilisable hors connexion et sans câble, reprend le MEMS sélectionné (1.9, ROSCO 1.3/1.6, 2J ou 3). Transition visuelle orange puis verte, bandeau SIMULATION permanent sur les 14 pages, identité fictive explicite, aiguilles et tableaux animés, courbes en mémoire, exemple de défaut et voyants simulés. Aucune trame brute inventée. Bouton Simulation ou Déconnecter pour arrêter ; arrêt automatique au passage en arrière-plan et au changement d’activité. Les aiguilles reviennent au repos, valeurs --.
- Générateur distinct et déterministe de mesures fictives en Java pur ; aucun état de session réel (active/activeFamily), aucune commande ou ouverture USB, aucun accès ECU, aucune alarme de défaut réelle ni archive/export de simulation. Connexion réelle et auxiliaire, tests physiques, commandes atelier et exports désactivés pendant la simulation. Les tables/courbes existantes reçoivent exclusivement les valeurs visuelles synthétiques, sans passer par les décodeurs ou gestionnaires de défauts réels. Pas de modification de Windows, DLL ni fonction diagnostic MEMS 3. Aide hors ligne et recherche dans les huit langues.
- Tests modèle sur toutes les familles et plages, défaut fictif et cycle ; smoke prévu pour lancement sans USB, indication persistante, mouvement, DTC, arrêt et absence d’archive. 3768 contrôles locaux réussis sur le modèle pur ; syntaxe des 4 sources Java, 8 XML et smoke Python validée. Compilation Android et validation émulateur à effectuer sur demande explicite ; pas de run automatique.

## 27/12/2026 — Parité Windows Android : câble USB et journaux de communication
- Référence Windows `f6ea70d003e846ffb9d2734b38247c3a9c96d279` : `usbcablediagnostictab.h` (8 VID/PID, inventaire, surveillance 15 s, ouverture/fermeture 9600 8N1 sans dialogue) et `analysistab_impl_part3.inc` (consultation des fichiers de communication). Port Android : test explicite, permission USB distincte (ouverture différée jusqu’au retour au premier plan), confirmation de débrancher le câble de l'ECU avant l'ouverture ; le test ne transmet aucune donnée et ne vérifie pas les niveaux électriques K/L. Le bandeau de connexion moteur reste déconnecté. La surveillance, le test, les sessions réelles, la simulation et les imports/exports sont mutuellement exclusifs.
- Analyse : consultation en lecture seule du journal communication.log d'une session Android ou d'un fichier texte externe UTF-8 (TXT/LOG) choisi via Android. Pages de 32768 caractères, sans rupture de paire Unicode, copie de texte et reprise au début ; les fichiers originaux ne sont pas modifiés, aucun nouvel envoi ECU. Aucun décodage de CSV Windows ni reconstitution des preuves structurées dans ce lot.
- 18 nouvelles chaînes dans chacune des huit langues et aide USB/Analyse complétée. Dix tests unitaires source (identification du câble, absence de lecture/écriture/break et fermeture même en échec, pages texte, caractères invalides et chemins). Contrôle XML (18 clés et arguments identiques dans huit langues) et relecture source effectués. Compilation, exécution des tests et validation matérielle à venir sur autorisation explicite. Interface existante, 14 pages visibles, cadrans, Simulation, DLL, Windows et périmètre MEMS 3 préservés. Pas de run.
- Restent ouverts : mode interactif Windows (simple/sécurisé, gestion du dialogue et des commandes), import et courbes des CSV Windows avec preuves de fraîcheur/horodatage, essais de connexion et 5AS non encore validés, traductions techniques et validation matérielle. Aucun jalon global déclaré clos au-delà du dernier bilan 53/58 (91 %).

## 27/12/2026 — Parité Windows : interactif, mesures CSV et statut 5AS
- MEMS 2J : requêtes hexadécimales via le gestionnaire USB série existant, session simple/sécurisée explicite, commande unique, session 2J normale ou ponctuelle, aucune communication en simulation. Réponses corrélées, négatives, absentes et ambiguës distinguées ; fermeture/reconnexion si incertitude. Les commandes de maintenance reconnues réutilisent les procédures atelier de temporisation, libération, IAC, pulses, DTC, adaptations et fin de session. Pas de liste d'autorisation par firmware.
- Analyse : import en lecture seule CSV Windows (structuré, NA, numérique horodaté) et format long Android ; traitement en flux, horodatage de réception, dédoublonnage du cache, contrôle des preuves disponibles, séparation des valeurs décodées et enregistrées. Aucun zéro inventé. La restitution exhaustive de toutes les variantes historiques Windows reste à vérifier avec des fichiers réels.
- Lucas 5AS : lecture d'état à la demande et arrêt/reprise de rafraîchissement continu ; raccordement du bouton d'observation du signal MEMS 1.x à la procédure D2 déjà présente. L'association active ou la désactivation de l'antidémarrage 1.x ne sont pas déclarées réalisées sans preuve de commande opérationnelle dans Windows.
- 32 chaînes dans huit langues et sept tests unitaires source. Vérification statique avant commit, compilation et exécution des tests sur autorisation explicite. Cadrans, Simulation, quatorze pages visibles, Windows, DLL et périmètre MEMS 3 inchangés. Validation physique et visuelle à réaliser.

- Run Android 19 (52127766853) : compilation Java interrompue par deux appels à `outputTransport()` sans méthode correspondante. Correctif : extraction du transport déjà employé par les tests atelier, réutilisé sans modifier les échanges, puis nouveau run demandé. Aucun changement de présentation, protocole MEMS 3 ou DLL.

## 28/12/2026 — Parité des onglets Injection / Réglages
- Injection : quatre cadrans permanents, historique des durées finale/base des 120 dernières secondes, données brutes et mode de lecture ; démarrage/arrêt Mode 4 explicites par la procédure existante.
- Réglages : cinq cadrans dont régime central, quatre voyants, quatre lignes de correction −/+, sauvegarde/remise à zéro/réinitialisation. Boutons raccordés aux actions et confirmations existantes ; non disponibles hors connexion, en simulation ou si non prises en charge (dont décroissance 2J et commandes MEMS 3).
- 2J : acquisition séquentielle des seules lectures 21 / fenêtres RAM utiles aux pages. Aucun changement de DLL, de protocole d’écriture, de branche Windows ou de périmètre MEMS 3. Simulation explicitement fictive ; aucune écriture ni journal ECU.
- Contrôle matériel USB et comparaison visuelle sur appareil à effectuer après compilation.

## 28/12/2026 — Fidélité des cadrans Injection et Réglages, agrandissement
- Rendu Android séparé des deux modèles Windows existants : InjectionGaugeCard (188×210) de mappedinjection_runtime_part1.inc et SettingsGauge (petits 176×166, compte-tours central 310×300) de settingspage.cpp. Anneaux, graduations, aiguille polygonale et affichage numérique reprennent les coordonnées et couleurs de ces sources, en thèmes sombre et clair.
- Réglages : proportions Windows 10:18:10 ; hauteur recalculée suivant la largeur réellement disponible (minimum 280 dp au lieu de 210), défilement vertical préservé pour les commandes, menu rétractable inchangé. Échelles usuelles d'avance et lambda rétablies, plages adaptées au 2J conservées.
- Aucune nouvelle commande ni modification du transport, de la DLL ou des sources Windows. Vérification visuelle sur appareil encore nécessaire.

## 28/12/2026 — Réglages : accès aux commandes en paysage
- Cadrans Windows conservés ; hauteur réduite et calculée après mesure de la zone de commandes visible. Maximum 224 dp (ancien minimum 280 dp), adaptation à la hauteur disponible et maintien du défilement pour les plus petits écrans.
- Les quatre groupes de correction gardent leur ordre Windows ; deux groupes par ligne uniquement lorsque la hauteur est limitée et la largeur suffisante. Les boutons sauvegarde, remise à zéro et réinitialisation restent présents et raccordés aux mêmes actions.
- Suppression du seul raccourci Tests atelier de l'onglet Réglages. Onglet Tests atelier et toutes ses fonctions conservés. Aucun changement de DLL, de commandes ECU ou d'acquisition.

## 28/12/2026 — Réglages : taille intermédiaire des cadrans
- D'après la capture du run 23, plafond de la zone de cadrans porté de 224 à 316 dp (jusqu'à +41 % de hauteur) sans toucher au dessin ni au placement des cinq cadrans.
- Conservation du calcul de l'espace réellement disponible après les commandes et réserve supplémentaire de 16 dp ; adaptation aux écrans plus petits inchangée. Aucun retour du raccourci Tests atelier.
- Validation visuelle sur appareil après prochain run.

## 28/12/2026 — Utilitaires Windows en haut de la fenêtre Android
- Quatre commandes immédiatement après Aide Android : début et fin d'enregistrement volontaire, capture PNG de la fenêtre de l'application, galerie des captures avec aperçu et export SAF hors connexion. Icônes Windows adaptées, avec libellés sur écrans larges et info-bulles/accessibilité sur les plus petits ; barre défilable si nécessaire.
- Un enregistrement volontaire produit un CSV distinct, horodaté, des mesures effectivement reçues pendant l'intervalle ; ouverture après connexion confirmée, arrêt manuel ou automatique à la fermeture de session. Le journal de diagnostic automatique, les lectures et la simulation restent indépendants. Aucun échantillon simulé dans une session réelle et aucune lecture ECU supplémentaire. Captures PNG possibles hors connexion et en simulation (nom marqué).
- Export de session ZIP : inclut les CSV volontaires et captures PNG de la session ; les captures hors connexion restent dans la galerie locale et sont exportables séparément. Pas de nouvelle permission de stockage ou d'accès USB.
- Aide : correction du texte obsolète des anciens six cadrans, mise à jour des instructions Injection / Réglages, ajout des nouveaux outils dans l'index et la recherche, huit langues pour ces fiches et boutons. Les fiches techniques historiques restent disponibles en français comme précédemment.
- Test JVM ajouté pour les limites de l'enregistrement, l'arrêt sur fermeture et les fichiers inclus dans le ZIP. Compilation et tests à lancer sur demande ; validation matérielle et visuelle encore requise.


## 01/01/2027 — Autres calculateurs : disposition Windows
- Trois colonnes de même largeur en paysage, de gauche à droite Airbag/SRS RC5, Antidémarrage (Lucas 5AS), Programmation des clés ; titres et aides câble fixes, défilement indépendant des contenus.
- Tableau SRS (code, état, description), tableau des niveaux électriques 5AS issus des échantillons réellement reçus, et quatre emplacements PLIP (octet brut, variations). Valeurs inconnues affichées « -- » ; aucune interprétation supplémentaire. Les détails et journaux existants restent conservés.
- Déplacement des contrôles PLIP et apprentissage vers la colonne dédiée ; connexion 5AS partagée, état repris dans la troisième colonne. Aucun changement de commandes, transport, DLL, sources Windows ou autres pages. Libellés et aide de disposition dans les huit langues.
- Contrôles locaux : syntaxe Java 17 avec analyseur Javac, compilation syntaxique Python du test de navigation, cohérence des XML huit langues, conservation des liaisons de boutons. Test CI étendu pour l'ordre des trois colonnes et le défilement indépendant ; compilation Android et validation visuelle/matérielle pas encore réalisées. Run explicite sur demande.

## 01/01/2027 — Run 26 : correctif de hauteur Autres calculateurs
- APK compilé et tests API 36/37 réussis, échec API 24 sur la visibilité du tableau PLIP. Les XML du run montrent seulement 14 pixels utiles dans les colonnes SRS et clés (titres sur deux lignes + pied de colonne fixe).
- Sous 245 dp disponibles, titre, séparateur et aide câble passent à l'intérieur de chaque zone de défilement indépendante ; sur les grands écrans restent fixes. Tableau PLIP placé directement sous l'état 5AS. Aucune commande, valeur, logique série, source Windows ou DLL modifiée.
- Test renforcé pour exiger une zone utile d'au moins 80 pixels sur chacune des trois colonnes et continuer de vérifier l'accès réel au tableau PLIP. Validation CI à relancer sur demande.
