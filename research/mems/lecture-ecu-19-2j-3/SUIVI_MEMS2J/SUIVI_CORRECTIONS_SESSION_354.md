# Suivi permanent des corrections après les essais voiture — SESSION 354

## Règles de reprise entre discussions
Lire AGENTS.md, ce dossier de suivi, REGISTRE.md et INDEX_PREUVES.md avant toute nouvelle intervention. Les corrections des régressions sont prioritaires sur les recherches nouvelles. Ne pas répéter les travaux terminés. Pour chaque lot, compléter ce rapport avec les fichiers et lignes concernés, preuves, SHA des commits, tests réellement exécutés, résultats, limites et prochaine action. Aucun run sans ordre explicite. Aucun changement de DLL, aucune régression des autres familles, notamment du MEMS 1.6 fonctionnel selon l'utilisateur. Conserver les protections d'intégrité et de sécurité ; aucun filtrage par identité de firmware. Les corrections de présentation portent sur les défauts signalés et les propositions explicitement approuvées ; ne pas remanier les autres écrans. Ne pas reconstruire les bases pour une livraison EXE.

## Référence et éléments transmis (05/12/2026)
- SESSION 354, commit 6d0ef568dbed6ac69523867263b5ff8dbb070ef7, run GitHub 47525971496 vert ; artefact 15935347428 EXE x64 + traductions. Le run vert ne valide pas les essais physiques.
- Archive utilisateur Session.7z, journaux de la Mini MPI MEMS 2J ADJMP002, et captures 1247 à 1261. Ces pièces restent dans la conversation d'origine ; non copiées au dépôt dans ce lot. Les constats chiffrés ci-dessous proviennent des analyses rapportées dans cette conversation, à reproduire sur les pièces avant de considérer les chiffres comme preuve indépendante.
- Utilisateur : aiguilles tombant régulièrement à zéro, mesures semblant fausses, décalages incessants dans Toutes les données et Toutes les mesures, points isolés en relecture Analyse ; MEMS 1.6 fonctionnait bien. Seul essai physique effectué : compte-tours dans Test 2J, aiguille immobile. Aucun autre actionneur testé.

## Inventaire de travail (aucune correction source enregistrée au début du lot 158)
| ID | Priorité | Défaut / travail | État initial |
|---|---|---|---|
| R01 | Critique | Décodeur de réception 2J : trame RAM corrompue, blocage apparent du tampon, perturbation des réponses ordinaires | Défaut de conception localisé ; reproduire sur les octets réels et corriger |
| R02 | Critique | Contexte 23/63 reste en attente indéfiniment après perte de réponse ; rotation RAM arrêtée | Confirmé par lecture du code ; stratégie de récupération à établir |
| R03 | Critique | Aiguilles à zéro / indisponibles ; dissocier cadence normale, échec réel et historique | Rapporté ; audit producteurs et consommateurs à faire |
| R04 | Critique | Valeurs incohérentes : températures extrêmes, angles 709,2/529,2°, etc. | Captures signalées ; vérifier octets, unités, valeurs de substitution et applicabilité |
| R05 | Haute | Toutes les données : décalage dynamique des lignes/colonnes | Rapporté ; cause exacte dans widgets à démontrer |
| R06 | Haute | Toutes les mesures : décalage dynamique | Rapporté ; cause exacte à démontrer |
| R07 | Haute | Analyse : points isolés, interruptions et paramètres vides | Rapporté ; vérifier cadence, vraie perte et reconstruction des séries sans inventer d'échantillons |
| R08 | Haute | DTC nombreux / cohérence présent-historique | Rapporté ; vérifier décodage et fraîcheur, ne pas effacer de DTC réels |
| R09 | Haute | Page Erreurs : regrouper tension haute/basse et autres défauts par composant sous un voyant ; afficher toutes les natures actives, conserver présent/historique, données indisponibles, DTC bruts et aide utile | Proposition de l'utilisateur ; regroupement à préparer sans perdre d'information |
| R10 | Haute | Fichiers session : noms longs, horaires contradictoires, dossiers de reconnexion multiples | À vérifier ; regrouper par session sans écraser d'historique |
| R11 | Haute | CSV volumineux, colonnes vides, JSON répétitifs et encodage | À vérifier ; conserver mesures, trames, provenance et métadonnées ; compatibilité relecture existante |
| R12 | Haute | Noms techniques non traduits dans Analyse | À vérifier dans les six langues réellement distribuées |
| R13 | Haute | Compte-tours B7 acquitté mais aiguille immobile sur Mini MPI | Échec physique confirmé par utilisateur ; rechercher cause, ne pas annoncer réussite sur ACK |
| R14 | Haute | Lectures expérimentales IAC/calibrations/C1 non disponibles | Liées possiblement à R02 ; vérifier après correction transport |
| R15 | Obligatoire | Non-régression MEMS 1.3/1.6/1.9/2J/3, firmware inconnu, mode moteur tournant normal, journaux et DTC | À contrôler ; 1.6 référence utilisateur |
| R16 | Différé | Tests actifs B2/C1/C2 et auxiliaires non sécurisés | Conserver désactivés ; pas de nouvelle recherche avant stabilisation |

## Éléments techniques repérés avant correction
- Journal : arrêt des demandes RAM rapporté vers 14:54:41 après réponse commençant par 67 au lieu de 63 et checksum invalide ; communication ordinaire poursuivie jusqu'à 15:01:17. Ne pas considérer une trame corrompue comme une réponse valable.
- Analyse rapportée : 36,25 s, 54 lignes, 379 colonnes, 48 entièrement vides, environ 2,29 Mo, 91,6 % de blocs JSON répétitifs ; régime 52 réceptions distinctes (médiane 541 ms), batterie et position ralenti 23 (environ 1,14 s), injection RAM non rafraîchie. Les chiffres seront revérifiés sur l'archive.
- mems2jprotocol.h (blob ddca9d3ca4daa768373c480238836a0ff4bc8104) : takeFramedPayload lignes 759–778 retire un octet après checksum invalide, puis peut interpréter un octet du contenu comme longueur d'une trame incomplète et attendre ; receive lignes 2329–2375 et consumeBeforeRam 1343–1351 utilisent ce parseur. Un paquet valide suivant peut rester derrière ce préfixe. Ne pas supprimer arbitrairement une trame fragmentée valide ni accepter un checksum incorrect.
- Ram2JTracker lignes 1163–1338 : un seul contexte RAM (adresse non répétée dans réponse 63) ; readCycle 1843–1870 conserve l'attente après expiration avec envoi possible. Une réponse perdue peut donc interdire toutes les futures lectures RAM jusqu'à nouvelle session. Ne jamais associer une réponse tardive à une autre adresse. Ne pas réinitialiser simplement le tracker après un délai.
- beginMeasurementAttempt 1039–1048 invalide les champs de la source en échec ; pas de zéro physique inventé. Vérifier comment les consommateurs réagissent. readCycle publie par cycle et utilise un plan de 8 demandes ordinaires puis au plus une RAM ; examiner les conséquences sur latence et cadence.
- mems_structured_sample_qt.h : fieldAvailableForDisplay, métadonnées _measurement_available et _measurement_field_sequence ; contrôler les consommateurs des cadrans et de la relecture. Ne pas conclure que toutes les régressions ont une seule cause avant preuve.

## Lots réalisés dans cette campagne
### Lot 158 — Création du suivi et audit initial
AGENTS.md, registre et index consultés. Sources transport, tests, interface et métadonnées relues. Aucun fichier source modifié à ce stade. Aucun test compilé ni run lancé.


### Lot 159 — R01 : correction ciblée d'une enveloppe RAM corrompue
- Archive originale `Session.7z` et journal extrait relus. SHA-256 archive : `c929ff61d3ec557c3b80557e4b47b30ea4bc3f5b5992986c360f25cbfae99661`. SHA-256 du journal Communications_ECU : `92aae8ab90abeb9bcaf2b684ccac6e972c2a97b23d4b7e8a942ce850eabcfe4a`. Les fichiers utilisateur restent hors dépôt.
- TX 14:54:41.453 : `05 23 00 04 14 1E 5E` (30 octets RAM demandés). RX 14:54:41.498 après écho : `1F 67 FF CD FF 1B 00 86 00 12 01 CE 00 00 00 34 00 05 02 46 00 1C 00 E5 01 76 07 41 01 10 1B 58 94`. Longueur réelle 33, longueur déclarée 31+2, checksum calculé 98 et reçu 94. La substitution de 63 par 67 explique cet écart de quatre, mais la cause physique n'est pas prouvée.
- 103 demandes RAM émises avant cet événement, aucune ensuite ; 3323 demandes ordinaires 21 après. Ces comptages sont confirmés dans le journal.
- Rejeu hors ligne en Python du comportement du parseur ancien et corrigé sur les octets TX/RX à partir de la requête incriminée, avec prétraitement des données déjà reçues avant le TX et arrêt de l'attente au premier retour correspondant. Ancien : 2762 réponses 61 et 67 refus 7F 21 reconnus ; corrigé : 2778 réponses 61 et 67 refus reconnus. Première réponse ordinaire correspondante à 14:54:48.562 avant et 14:54:41.951 après. Gain 16 réponses, 6,611 s de récupération initiale. Simulation du parseur seulement, pas une exécution du transport Qt ni une mesure de cadence du futur EXE. Les deux rejeux conservent 184 octets en fin de tampon : d'autres cas de resynchronisation restent à traiter.
- `mems2jprotocol.h`, takeFramedPayload : lorsqu'une enveloppe complète échoue au checksum et que sa longueur concorde avec le nombre d'octets de la dernière requête RAM 23 validée, rejeter l'enveloppe entière plutôt que relire ses octets internes comme longueurs. Ne pas accepter les octets endommagés, ne pas fabriquer de mesure, conserver la trace brute et ne pas libérer le contexte RAM sur cette seule preuve. Portée limitée à ce cas de taille concordante ; une taille corrompue, une trame tronquée ou une autre perte de synchronisation nécessitent un complément.
- `mems2jprotocol_test.cpp` : cas tirés des octets réels, toutes les coupures possibles de l'écho et de l'enveloppe corrompue, réponses RPM et DTC suivantes, trame valide accolée, conservation des fragments valides et indépendance du contexte RAM avec la même demande 23.
- Commits : `95ee7859faffd753ca66caa580099ee08dd5b551`, `4938939bdd1f9e2511dab05aee27a20e556422a3`, `d3e14d600ce2704126f4384b1a4cb66b07b8691e`. Diffs relus. Tests C++ ajoutés mais non exécutés ; seuls le contrôle des checksums, les comptages et le rejeu Python ont été effectués. Pas de compilation ni run ni modification DLL, affichage ou autres protocoles.
- État : R01 corrigé partiellement et vérifié par simulation sur le cas réel ; R02 non corrigé. Ne pas considérer le défaut des cadrans comme résolu avant contrôle acquisition/affichage et validation. Autres R03–R16 inchangés.

## Prochaine action
Compléter R01 : traiter les autres pertes de synchronisation, en particulier longueur incohérente ou fragment bloqué, sans accepter des octets internes comme une réponse ni perdre une réponse fragmentée valide. Identifier les autres pertes dans le même journal, tester les frontières d'écho et de requête. R02 : rétablir les lectures RAM par un mécanisme sûr de fin ou de réinitialisation de contexte, sans attribuer un retour tardif à une adresse différente. Puis R03/R07, R04, R05/R06, R08/R09, R10/R11/R12, R13 et contrôles R14–R16. Ne pas refaire le rejeu déjà effectué sans nouvelle modification.
