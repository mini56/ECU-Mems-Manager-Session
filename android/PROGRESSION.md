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
