# Plan de travail — débridage par firmware

Base : `96b9c63d2f1e4a2c2073388a7e76d41d4612477a`, branche `dll-manager`. Ordre du 6 décembre 2026. Exclusivement les bridages par firmware : pas de correction générale, pas de nouveau développement. 267 exports actifs à préserver (270 ordinaux dont 67, 70, 71 réservés).

| Fait | N° | Travail | Critère de clôture |
|---|---|---|---|
| [x] | 01 | Connexion et identification | Aucun refus par nom, catalogue ou valeur D0 dans les voies de connexion des familles compatibles. Contrôle statique effectué, voir ci-dessous. |
| [ ] | 02 | Acquisition et décodage commun | Aucun filtrage de réception, de conservation ou de projection commune par nom/identité/profil, sur tous les chemins et dépendances. |
| [ ] | 03 | DTC historiques et 2J/3 | Supprimer les conditions de firmware qui masquent des interprétations communes démontrées. Préserver les données brutes et les distinctions réellement spécifiques aux layouts. |
| [ ] | 04 | Commandes existantes, tests, réglages, effacement, RAM et injection | Aucun droit d'accès basé sur la seule référence ou présence au catalogue. Examiner les dépendances des profils d'injection et de l'interlock instruments. Conserver la compatibilité des commandes, la qualification des adresses et la sécurité matérielle. |
| [ ] | 05 | Contrôle final des 267 exports et de leurs dépendances | Recenser chaque condition liée au firmware, établir sa suppression ou sa justification documentaire/technique, vérifier qu'aucun résultat de catalogue ne devient un droit d'accès. Préserver ABI et exports. |
| [ ] | 06 | Non-régression et validation | Cas connu, absent, inconnu, contradictoire sur les fonctions concernées. Tests préparés puis compilés/exécutés x64 et x86 seulement dans le cadre des autorisations et conditions préalables existantes. Validation matérielle au stade convenu. |

## Preuve 01 — connexion (contrôle statique sur la base indiquée)

- `protocol.c` : mems_init_link et mems_init_link_kline19 valident CA/75/F4, statut nul et réception D0 de quatre octets ; les quatre octets sont copiés sans comparaison à une liste ni valeur attendue.
- `auto_connect.c` : try_protocol choisit le transport, vérifie le résultat de la connexion native, puis conserve D0 ; pas de lookup firmware ni de condition portant sur la valeur de D0.
- `mems19_wakeup.c` : connect_identify vérifie le réveil et l'échange réel D0, pas une référence. Les clés de réveil ne constituent pas une liste de firmwares.
- `mems2j_session.c` / `mems3_session.c` : connect qualifie les réponses protocolaires et la session ; les sondes facultatives ne refusent pas une variante qui répond négativement à un service. Aucun nom ni profil exigé.
- `family.c` : dispatch historique selon le protocole 1.2/1.3/1.6/1.9, sans référence firmware.
- Périphériques existants : `rc5_session.c` et `lucas5as_session.c` qualifient leurs propres échanges, pas un catalogue firmware.
- Ce constat ne vaut pas validation matérielle ou garantie de compatibilité de chaque ECU. Les tests de non-régression existants restent à valider à l'étape 06.

## Règles d'exécution

Une seule ligne ouverte à la fois, preuve enregistrée avant de la cocher ; pas de répétition des contrôles déjà démontrés sans changement de la source concernée. Les lignes 02–05 sont ouvertes : ne pas les déclarer terminées sur une simple recherche de mots-clés. Les listes documentaires restent disponibles ; aucune interprétation ou adresse spécifique ne doit être inventée pour un firmware inconnu. Les checksums et toutes les corrections sans rapport avec le débridage par firmware sont mis de côté. Aucun changement de programme, nouvelle fonction, compilation ou run. La liste ne déroge pas aux protections ni à la condition préalable de compilation d'AGENT.md.

**Avancement initial : 1/6 lignes, exclusivement statique. Étape suivante : 02.**
