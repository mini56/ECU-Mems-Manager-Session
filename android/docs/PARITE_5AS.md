# Parité Android — Lucas 5AS (2 janvier 2027)

## Compléments de ce lot
- Documents locaux limités aux six réglages nommés du programme PC : sélection de l'original et de la cible, comparaison, édition hors ligne, sauvegarde JSON relue.
- Vérification indépendante de la référence et contrôle en lecture seule après interruption : original, cible, valeurs mixtes, inattendues, références identiques, lecture indisponible.
- Avant modification autorisée des réglages, sauvegarde vérifiée de l'original et de la cible avec un identifiant commun. Si la préparation échoue, aucune écriture de configuration ne commence. Pas de restauration automatique.
- Sélection des journaux **locaux** 5AS et inclusion des deux documents dans l'archive de session.
- Aide contextuelle et libellés dans les huit jeux de ressources Android.

## Limites de validation
Ces changements ne modifient ni les commandes de communication ECU existantes ni la DLL Windows.
Le logiciel PC ne possède pas de commande validée d'activation/désactivation directe de l'antidémarrage, d'association active 1.x, ni de lecture d'historique interne 5AS. Ces fonctions ne sont donc pas annoncées comme opérationnelles. Le journal local n'est pas un historique interne du calculateur. L'import d'une image EEPROM binaire n'est pas porté dans ce lot.
Les échanges USB, les entrées/sorties, la lecture et les opérations de configuration et d'association déjà présentes nécessitent encore un essai sur matériel réel. La compilation Android complète dépend du prochain run demandé par l'utilisateur.
