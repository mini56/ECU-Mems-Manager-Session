# Audit correctif lot 19
Base ad354fd90858b2d198cb2e54b6c79e9bbc7cb9d5.
- Découverte des ports COM : contrôle des limites de la réponse QueryDosDeviceW avant lecture des chaînes. Un tampon tronqué n'est plus parcouru au-delà des caractères retournés. Le résultat SetupAPI reste disponible en cas d'échec DOS. Tests source des listes valides, vides et tronquées. Aucun changement du classement des adaptateurs ni des protocoles essayés.
- Vérificateur PE : bornes de la table d'import et des chaînes vérifiées ; fin de table obligatoire ; plus de troncature silencieuse à 512 descripteurs ou 4096 imports ; indices ordinaux et RVA contrôlés. Les noms de bibliothèque et d'exports ne peuvent plus traverser une section physique. Aucun changement des exports.
- Vérification sur les exécutables physiques reste nécessaire, notamment les deux DLL historiques et l'exécutable courant. Tests C ajoutés non exécutés. Aucun run, aucune compilation, aucune modification Manager ni workflow.
