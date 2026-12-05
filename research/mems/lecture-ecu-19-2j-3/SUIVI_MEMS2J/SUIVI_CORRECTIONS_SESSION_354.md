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

## Prochaine action
R01 en premier : extraire les octets exacts de la capture si accessibles, construire un test reproductible, corriger la resynchronisation du parseur 2J avec maintien de l'intégrité et protection des fragments, vérifier l'indépendance des réponses 61 et 63. R02 ensuite : récupération du contexte sans mauvaise attribution. Puis R03/R07, R04, R05/R06, R08/R09, R10/R11/R12 et R13. Mettre à jour ce fichier à chaque lot.
