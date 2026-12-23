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
