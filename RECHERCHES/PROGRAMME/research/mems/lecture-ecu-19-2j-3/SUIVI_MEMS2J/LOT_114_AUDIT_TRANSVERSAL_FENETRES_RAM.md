# Lot 114 — contrôle transversal des raccordements RAM 23/63

04/12/2026. Base `7691265fa8e941bae39ca19e1e88fec23e9495ae`. AGENTS.md, registre, index, lots 104–108 et 109–113 consultés. Aucun redémarrage des recherches de firmware. Les ajouts 109–113 étendent la rotation à 14 fenêtres ; le contrôle transversal du lot 104 portait sur l'état antérieur (68 clés).

## Contrôle statique réellement effectué

Extraction des clés de documentedRam2JReads dans mems2jprotocol.h (développement des clés paramétrées %1 pour les deux bancs) et comparaison avec les entrées 63 de additional2JFields dans mems_structured_display.h : **80/80 clés potentielles présentes, zéro manquante, zéro supplémentaire, zéro doublon de clé RAM dans le catalogue**. Ce décompte est l'union des champs potentiels du code, pas le nombre de mesures reçues par un seul calculateur. Le contrôle statique ne prouve pas l'exécution des cartes ni la justesse physique des facteurs.

## Tests sources ajoutés

mems2jprotocol_test.cpp : pour chacune des neuf cartes, rotation complète de 14 fenêtres, rejet d'une réponse tronquée puis réception de tous les octets à FF, contrôle par champ de l'adresse, conversion signée/non signée/masque, octets bruts, séquence, disponibilité et entrée unique au catalogue. Conservation des valeurs et séquences précédentes, mesure ordinaire 61/09 indépendante, absence de DTC fabriqué. Contrôle du passage JSON et de la ligne réellement construite par received2JDisplayRows pour chaque clé. Deuxième rotation avec refus 7F 23 31 : seules les fenêtres tentées deviennent indisponibles, leurs valeurs brutes et séquences restent conservées, les autres fenêtres restent disponibles. 126 fenêtres positives prévues, 126 réponses tronquées et 126 refus synthétiques ; **aucun de ces tests C++ n'a été exécuté ni compilé**. Les tests n'ajoutent aucune requête de production. Vérification des correspondances par lecture des sources, pas de test matériel.

## Limites et prochaines étapes

Pas de changement des sources de production, de DLL, anciens libellés, affichage, cadence, workflow, Setup ou publication. 81 correspondances DTC inchangées. Le refus terminal ne résout pas la disparition définitive d'une réponse : maintenir le contexte tant qu'aucune preuve de désambiguïsation n'est disponible. Les fonctions actives non qualifiées et traductions restent ouvertes ; pas de commande ajoutée. Pas de parité PSCAN certifiée ni de gain de vitesse mesuré.
