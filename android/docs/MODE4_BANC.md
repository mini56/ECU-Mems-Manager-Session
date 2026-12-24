# Mode 4 — lecture RAM sur banc et acquisition Android, A152–A172

Périmètre : MEMS 1.3, 1.6 ROSCO et 1.9 K-Line, USB uniquement. Référence PC de la branche Android : `mappedinjection_runtime_part4.inc` (runMode4BenchProbe), `mappedinjection_helpers.inc`, `mems_mode4_word_reply.h`, `mappedinjection_profiles*.inc` et `mappedinjection_maps.inc`.

- Le menu atelier offre « Mode 4 — lecture RAM sur banc », distinct des commandes actionneurs et des adaptations.
- Contact stable ; moteur arrêté, véhicule immobilisé ou banc sécurisé. Aucun autre contrôle simultané. Le mode normal F0 50 doit être reçu, puis un nouveau 80 prouve le régime nul. Un moteur tournant ou régime absent ne permet pas cette lecture de banc.
- F5 puis F0 14 ; C4 puis F0 1E. Les lectures ordinaires 80/7D ne sont pas envoyées durant le Mode 4. Sélection DC puis numéro de bloc et écho ECU exact. Lecture du mot par commande dérivée de l'adresse paire ; octets extraits du mot aligné, little endian. L'écho du câble seul ne qualifie pas la réponse.
- 296 identités exactes issues du PC : 132 ROSCO 1.x et 164 MEMS 1.9. Adresses fixes de base, source, état lorsque présentes ; deux états MEMS 1.3 en mots entiers, les autres en octets. Pas de firmware supposé, aucune adresse manuelle arbitraire et aucune écriture mémoire. Si aucune carte du type de session ne correspond à D1, un seul mot brut 0000 est lu, comme sur le PC.
- Journalisation indépendante par horodatage de réception et clé ram_XXXX_word / ram_XXXX_byte ; les données partielles sont conservées même si la lecture suivante échoue. Statut / rapport distinguent données reçues et retour normal. Durant la lecture, les instruments et mesures ordinaires ne conservent pas d'ancienne valeur présentée comme fraîche.
- Arrêt manuel : pas de nouvelle lecture demandée après annulation ; si une transition a été tentée, récupération bornée du dialogue. F0 confirme le mode réel ; F5 si Mode 4 confirmé ; F4 seulement après F0 14. F0 50 obligatoire pour reprendre. Mode ambigu ou retour non confirmé : fermeture du dialogue, nouvelle connexion manuelle. Aucune répétition ou déconnexion implicite du câble.
- Les fenêtres USB de réception sont bornées et adaptées à l'hôte Android, pas des performances mesurées du câble. Le mode banc lui-même ne calcule pas de durée et reste distinct des deux modes ci-dessous.

Neuf cas de contrôle source sont ajoutés pour les cartes exactes, l'écho, la lecture brute, les blocs, l'état absent, le moteur non arrêté, l'interruption et la récupération incertaine. Aucun test exécuté, aucun build, aucune validation physique. Le MEMS 3 n'est pas concerné.

## Injection cartographiée en direct (A161–A164)

- Les 296 cartes exactes reprennent les stratégies, échelles et politiques du PC. Onze adresses RAM de régime exactes documentées ; sinon retour confirmé au dialogue normal et nouvelle lecture 80 avant reprise. Si le régime manque, est nul ou périmé, seules les valeurs brutes sont conservées. Firmware inconnu : mot 0000 brut.
- Acquisition exclusive, contrôle du mode environ toutes les deux secondes, saisie et journal des données partielles. Calculs conditionnels selon descripteur, courbes des quatre durées, arrêt manuel et retour normal obligatoire. Aucune lecture ordinaire parallèle.

## Injection rapide (A165–A167)

- Deux phases volontaires, réservées aux cartes ROSCO 1.6 documentées à compteur événementiel sur octet (125). Phase 1 : fenêtre de 1,5 s sous régime stabilisé 500–1500 tr/min. Phase 2 : fenêtre nominale 8 s, accord explicite, même session et D1 relu ; pas de dialogue normal dans la fenêtre. Journal des événements, valeurs voisines et mots complets ; cadence calculée d’après les réceptions, jamais présumée.
- Pas de transposition automatique sur les états en mots MEMS 1.3, stratégies sans ce compteur ou MEMS 1.9. Les lectures de banc et les acquisitions dynamiques adaptées restent distinctement accessibles.
- Résultats et CSV, aide dédiée et annulation. Aucun test matériel, aucune performance USB réelle mesurée ni compilation exécutée. Les 12 nouveaux cas de contrôle source A170 incluent calculs, acquisition/rapide et sorties 5AS ; ils ne sont pas exécutés.
