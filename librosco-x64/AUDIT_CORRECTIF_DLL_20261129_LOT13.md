# Audit correctif lot 13
Base 6e3aa47977ed4932fe47cc5a619d433dfbdb5396. Comparaison avec Manager e35c9bed4cf6a561c7d0a0def5c3b8e81802e229. Aucun run.
- 2J/3 : transmit interrogeait deux fois la prédication d'annulation en cas de refus, donc pouvait restituer un mauvais statut. Annulation vérifiée une fois avant purge puis de nouveau après purge, avant émission. Aucune modification du protocole, du délai ou des variantes admises.
- Les simulations utilisaient le codec de production pour fabriquer/interpréter les trames de l'ECU fictif (2J émission et réception, 3 interprétation de requête). Elles n'étaient donc pas indépendantes. Remplacé par des encodeurs/décodeurs de test autonomes pour ces chemins.
- Cas de régression écrits pour rupture physique au cours des sondes facultatives de connexion, annulation lors de purge, purge en échec, lecture en échec et rupture en cours de cycle. Aucun test exécuté.
- Le décodage ROSCO historique a été comparé à mems_raw_decode.h actuel : mêmes champs et calculs. Pas de changement de ces calculs.
- Aucun export, Manager ou workflow modifié. Ne pas assimiler ces corrections source à une DLL validée.