# Lot 117 — optimisation des projections 61 et 63 par trame, avant run

04/12/2026. Base `a0e0e462878ea5c3f875b13a8962dde7e2edc05e`. AGENTS.md, index, registre et lot 116 relus. Pas de nouvelle recherche firmware.

## Défauts de performance établis par lecture des sources

- mems2jprotocol.h (base 733–745, 1031–1038, 1278–1285) : pour chaque champ numérique, cinq QVariantMap partagées étaient extraites, modifiées (détachement Qt) puis réinsérées. Sur un bloc à douze champs, jusqu'à 60 mises à jour de maps au lieu de cinq par bloc. Le lot rassemble les cinq métadonnées par réponse, conserve les mêmes clés, valeurs, séquences, horodatages par champ, source de mesure et état de disponibilité. Un paquet sans projection ne crée aucune map de champ supplémentaire; DATA_00_RAW et DATA_06_RAW conservent leurs métadonnées sans donnée numérique inventée.
- mems2jprotocol.h (base 961–975) : les dates des champs RAM étaient réécrites champ par champ; une extraction et une réinsertion par fenêtre, horodatages individuels conservés.
- mems_structured_sample_qt.h (base 445–452, 495–517) : les adresses, dates, statuts et séquences étaient relus dans les boucles. Extraire les maps une seule fois; arrêter la recherche d'un champ RAM accepté au premier résultat. Le prédicat passif reste identique (statut explicite sinon fraîcheur historique); aucun changement des lignes, libellés, unités, valeurs ou horodatages affichés. Pas de modification des interverrouillages ni des fonctions de fraîcheur de diagnostic.

Les chiffres représentent des opérations de code évitées, pas un gain de temps mesuré. Aucune modification du plan de lecture (34 ID, 8 demandes nominales, 14 fenêtres RAM, au plus une demande RAM par cycle), des délais, commandes, DLL, autres familles ou protections.

## Contrôles préparés

Tests sources ajoutés pour les onze sorties d'un bloc complet, conservation du régime antérieur, réponses tronquées, paquet inconnu sans projection, texte brut 61/00, équivalence du statut passif pour cinq scénarios. Les tests existants des 126 fenêtres RAM restent inchangés. Inspection statique du diff seulement; aucun test compilé ni exécuté, aucun run ou essai matériel.

## Points encore ouverts

Le délai de rotation réel reste à mesurer sur banc. Le problème de réponse RAM définitivement absente reste ouvert (adresse non répétée dans la réponse). Les six catalogues de langue sont fr/en/de/es/it/pt (i18n.cpp verifyEmbeddedCatalogues et dossier translations), mais les 147 nouveaux libellés sont encore en français direct; aucune modification de présentation ou traduction intégrée dans ce lot. Les commandes actives IAC/purge et la réinitialisation d'adaptations demeurent à qualifier.
