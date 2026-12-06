# Plan de travail — débridage par firmware

Base : `96b9c63d2f1e4a2c2073388a7e76d41d4612477a`, branche `dll-manager`. Ordre du 6 décembre 2026. Exclusivement les bridages par firmware : pas de correction générale, pas de nouveau développement. 267 exports actifs à préserver (270 ordinaux dont 67, 70, 71 réservés).

| Fait | N° | Travail | Critère de clôture |
|---|---|---|---|
| [x] | 01 | Connexion et identification | Aucun refus par nom, catalogue ou valeur D0 dans les voies de connexion des familles compatibles. Contrôle statique effectué, voir ci-dessous. |
| [x] | 02 | Acquisition et décodage commun | Aucun filtrage de réception, de conservation ou de projection commune par nom/identité/profil, sur tous les chemins et dépendances. |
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

Une seule ligne ouverte à la fois, preuve enregistrée avant de la cocher ; pas de répétition des contrôles déjà démontrés sans changement de la source concernée. Les lignes 03–05 sont ouvertes : ne pas les déclarer terminées sur une simple recherche de mots-clés. Les listes documentaires restent disponibles ; aucune interprétation ou adresse spécifique ne doit être inventée pour un firmware inconnu. Les checksums et toutes les corrections sans rapport avec le débridage par firmware sont mis de côté. Aucun changement de programme, nouvelle fonction, compilation ou run. La liste ne déroge pas aux protections ni à la condition préalable de compilation d'AGENT.md.

**Avancement : 2/6 lignes, exclusivement statique. Étape suivante : 03.**


## Preuve 02 — acquisition et décodage commun

Contrôle sur `b7f8cb6655a2be4fb3c25a0ae620acd2c4a6d94e` (mêmes sources C que la base initiale). Examen des chemins d'appel et des branches de décision, non simple comptage de mots :

- `protocol.c` (ef1d915594a6558b542eca4d9e51eb545a4d0f62) : mems_packet lit la longueur annoncée non nulle et le corps complet ; read_frame, read_frames, read_partial, decode_partial, project_frames ne consultent aucune identité. mems_read/mems_read_kline19 conservent le contrat historique de structures complètes, indépendant du firmware ; l'API partielle expose les champs présents et le brut. Une paire incomplète conserve le 80 valide.
- `auto_connect.c` (74d974367157a89326d44bd7bb3bf7526fdefab5) : begin_operation vérifie le transport reconnu et les arguments ; read_legacy_pair, auto_read_legacy_frame, auto_read_measurement_impl, record_read, retain_raw_reply, recover_positive_read et auto_read_faults n'utilisent ni valeur D0 ni catalogue. Les capacités observées proviennent des réponses réellement reçues. Le cache brut et les observations ne dépendent pas de la réussite du décodage optionnel.
- `mems2j_session.c` (be0c2feeaf5e08ecb7f3ffa8b817c68c420ba660), `mems3_session.c` (696508374aa559b5ea98c9aaa1829b9bf5fee096) : read_id accepte les 256 IDs ; read_measurement conserve le brut même lorsque le compact ne connaît aucun champ. receive_expected, read_cycle_impl et get_last_reply n'examinent aucun nom de firmware. Les plans de cycles sélectionnent les requêtes à ordonnancer et non les variantes admissibles.
- `protocol_catalogue.c` (f346c448485be60c1b4238e9186dc0f90a7d19ad) : les décodeurs compacts et complets utilisent ID, longueur et octets. Les contextes optionnels lambda/layout ne requièrent pas une référence. Les cas de layout non établi gardent le brut et la projection commune. Les deux recherches documented_ram_diagnostics/scalars sont des consultations de cartes d'adresses, sans I/O ; decode_ram_fields accepte les descripteurs du client sans identité. Les adresses de RAM spécifiques ne peuvent pas être extrapolées d'un firmware à l'autre. decode_identity_evidence conserve les paquets bruts et les conflits sans liste de noms autorisés. Le transport des lectures qualifiées dans mems2j_transaction.inc est indépendant du catalogue.
- `diagnostic_reads.c`, `transient_injection.c`, `family.c`, `legacy_trace.c`, `rc5_session.c`, `lucas5as_session.c`, `lucas5as_codec.c` : lectures et projections génériques contrôlées dans les lots précédents, confirmées par relecture ; seuls protocoles, réponses, mode, longueurs, capacités et attribution sont utilisés. La qualification des adresses/profils d'injection et les commandes actives relèvent de 04 ; la signification des DTC de 03.

Conclusion limitée à la réception, conservation et projection commune : aucune condition de référence firmware résiduelle établie sur ces voies. Pas de modification C artificielle en l'absence de bridage identifié sur cette ligne. Les tests existants ne sont pas déclarés exécutés. La vérification finale des dépendances/export reste 05.


## Étape 03 — correction 01 : DTC NA communs sans référence obligatoire

Sur `7a22454e2d2eaaaf24691e746028d4a491f5aca7`, mems_manager_rosco_decode_catalogued_dtc utilisait un profil exact pour les trois significations communes DTC1/10 (purge canister), DTC2/10 (synchronisation), DTC2/40 (état contact papillon). Sans nom connu, elles étaient toutes classées inconnues même lorsque la famille NA était confirmée indépendamment. Preuve : branches qualifiées et non qualifiées de mems_manager_rosco_decode_variant_dtc, et 123 entrées de dtc_profiles_data.inc, blob 032f343abf14f1e58aa2415a5e1510316b6d5af7. Les champs variables 04/08 et 04 restent dépendants d'un layout réellement établi ; les groupes constants FF ne sont pas extrapolés aux inconnus.

Correction à la source dans l'export existant : sur NA confirmé sans profil correspondant, conserver les trois significations communes documentées si les octets sont présents, sans déclarer un groupe complet ni déduire une carte d'adresses. Nom absent, inconnu et identité contradictoire ne bloquent plus ces trois champs. NA non confirmé et profils exacts inchangés. Aucun changement de structure, signature, ordinal, transport ou programme. Tests sources : 256 valeurs × 3 cas de nom, comparaison avec chacune des 123 cartes connues, 255 longueurs, groupes absents, contrôle hors NA. Tests non compilés ni exécutés. Étape 03 encore ouverte pour contrôler les décodeurs DTC restants ; pas de nouvelle recherche firmware.


## Étape 03 — correction 02 : suppression du profil obligatoire dans les preuves DTC génériques

Le responsable a relevé à juste titre que la DLL ne détermine pas NA à partir d'une connexion : auto_connect.h regroupe 1.2/1.3/1.6 dans ROSCO_1X. La correction 01 ne démontre donc pas une interprétation universelle des trois bits NA. Ne jamais fixer confirmed_na à vrai faute d'identité ; la confirmation éventuelle est facultative et indépendante, et les trois significations NA ne sont pas prouvées pour toutes les variantes. Les masques réellement communs 03/A2 sont documentés par ordinaryFaultMask dans mems16na_decoder.h du programme, sans confirmation NA. Le décodeur qualifié les masquait auparavant en absence de description explicite. Correction à la source : en absence de règle ou règle vide valide, utiliser le moteur ordinaire commun existant pour chaque groupe. Aucun nom, identité ou sous-type requis. Une règle réellement contradictoire ou alternative conserve son comportement antérieur ; aucune extrapolation d'une disposition à une autre.

Second bridage établi : mems_manager_mems2j_decode_firmware_faults remplissait present[] seulement lorsqu'une référence connue et une longueur <=28 permettaient une carte RAM. La présence d'un octet reçu ne dépend pas de son adresse mémoire. Désormais les 26 indicateurs de présence décrivent uniquement les positions filaires réellement reçues, y compris firmware absent, inconnu ou trame longue ; raw intégral inchangé. Les adresses RAM et les symboles spécifiques restent documentaires, sans invention d'attribution. Aucun nouvel export, aucune fonction supprimée, ABI inchangée. Tests sources : 768 cas de décodeurs génériques avec indépendance des deux trames ; 762 cas de présence 2J sans catalogue, et adaptation des cas des neuf références existantes. Tests C non exécutés. Étape 03 reste ouverte : les trois bits NA ne sont pas déclarés universels et les interprétations spécifiques restantes doivent être justifiées, non supprimées aveuglément.
