# Parité Android — Windows 400 (audit du run Android 27)

Lot préparatoire du 01/01/2027, branche port/android. Référence Windows `132c7b35b166e87bf239b5941f48b417db53de7d`. Base Android `886a1565d4d5dbe7dfc5206d63b03eea25d04794`.

- Actionneurs : commandes directes sorties et injection/allumage à gauche ; commandes IAC et essais instruments à droite. Les sélecteurs, confirmations, résultats et arrêts existants restent accessibles ; état et arrêt/fin du test également visibles en haut des pages Actionneurs et Tests atelier.
- Erreurs : groupes mémorisés DTC 0–5 ou rapport KWP à gauche ; signaux lus en direct distincts à droite.
- Diagnostic automatique : tableau de réception des mesures, indicateur DTC et accès aux rapports enregistrés. Le moteur de diagnostic et le score Windows ne sont pas reproduits.
- Analyse : commandes regroupées, sélection jusqu'à huit mesures ; superposition de séries de même unité connue, axe temporel commun, autres unités en graphiques distincts.
- Toutes les mesures : tables parallèles, libellé et aide, octet brut lorsqu'une correspondance est établie, valeur interprétée. Détails et courbe directe conservés.
- Tests atelier : groupes de commandes et boutons directs ; contrôles et confirmations existants.
- Toutes les données : lecture offset / HEX / DEC des octets de trames ROSCO et des seules réponses KWP présentes ; texte d'origine conservé.
- Mode interactif : libellé du bouton personnalisable et copie de réponse. Aucun changement de classification de commande ni de protection.
- Test USB : liste des pilotes, identifiants VID/PID et ports, choix du port, trois commandes sur une rangée.
- Tests de connexion : choix 1.9 / 2J, état et données réels de la liaison, accès aux essais existants. Le banc automatique Windows complet n'est pas reproduit.

Aucun protocole, source Windows, DLL, cadran existant, permission ou workflow modifié. Les nouvelles chaînes ont huit traductions ; les libellés historiques restent inchangés. L'aide contient des indications sur les nouveaux contrôles. Les onglets IA MEMS et Base de données restent masqués. Validation visuelle complète et compilation Android à réaliser lors du prochain run demandé par Claude.
