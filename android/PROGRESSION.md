# Suivi du portage Android

Base : Windows f6ea70d003e846ffb9d2734b38247c3a9c96d279. Branche port/android exclusivement. Aucun changement de DLL, de sources Windows ou de workflows historiques.

## 23/12/2026 — Lot A01
- Projet Android natif séparé, configuration SDK et dépendances.
- Contrat indépendant de transport série et codec de données ROSCO 80 / 7D.
- Sources de référence réutilisées : rosco.h, mems80_reply.h, mems_partial_values.h, mems219_units.h, mems19protocol.h.
- État : code ajouté et relu ; interface utilisateur et transport USB restent à raccorder. Aucun build lancé.

## File de travail
- [x] A01 — structure et codec commun ROSCO
- [ ] A02 — connexion USB OTG réelle, réveil 1.9, acquisition et interface
- [ ] A03 — MEMS 1.3 / 1.6, prise en charge complète des variantes et DTC
- [ ] A04 — MEMS 2J (transport, acquisition, défauts)
- [ ] A05 — MEMS 3 (transport, acquisition, défauts)
- [ ] A06 — Lucas 5AS et SRS RC5 (sessions indépendantes)
- [ ] A07 — fonctions atelier, courbes, sessions et rapports
- [ ] A08 — huit langues, aide, bases de données, parité avec le bureau
- [ ] A09 — validation compilée / matériel et APK (sur ordre)

Les cases ne valent que pour le périmètre écrit ; aucun test matériel ni compilation n'est validé. Les fonctions encore non portées sont à réaliser, non supprimées du logiciel d'origine.
