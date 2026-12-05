# Lot 142 — socle de raccordement des huit sorties discrètes MEMS 2J

05/12/2026. Base 5717c044c85ff3cbd5dadb31583cc12ddc00b96f. AGENTS.md, registre, index, lots 132 et 141 relus. Analyse des voies existantes dans memsinterface.cpp, memsinterface_dispatch.cpp, mainwindow.cpp et mems2jprotocol.h. La voie ROSCO existante n'est pas réutilisable telle quelle sur le protocole 2J. La page hors connexion masque encore les cartes de tests; aucun changement d'affichage dans ce lot.

## Code ajouté

- mems2jprotocol.h : construction des trois commandes 30 A1/A3–A9 (FF/F0/00), acquittement 70/ID exact, distinction Unknown/Normal/ForcedOff/ForcedOn par masque et valeur. Aucun argument identité dans les commandes communes.
- Lecture logique facultative 23/63 de huit octets aux neuf adresses prouvées au lot 141. Absence d'une carte RAM = retour logique indisponible, jamais une preuve d'incompatibilité de la commande. Pas d'adresse extrapolée.
- Ram2JTracker : voie à la demande utilisant le même contexte exclusif que les lectures ordinaires, sans modifier la rotation; le compteur de rotation n'avance que pour une lecture ordinaire. Une lecture 23 déjà en attente empêche toute nouvelle lecture 23. Le résultat est retourné seulement sur une réponse positive corrélée.
- Session::readDiscreteOutputForcing : lecture à la demande avec traitement des octets déjà reçus, délai borné, aucun renvoi automatique et maintien du contexte si l'émission est incertaine. Cette méthode n'est pas encore appelée par les boutons. Aucune commande active 30 envoyée par ce lot.

## Vérification

mems2jprotocol_test.cpp : vecteurs synthétiques des huit identifiants × trois états, longueur/checksum, distinction ACK/confirmation logique, masque prioritaire, neuf adresses, absence d'identité, coexistence exclusive avec la rotation. Tests ajoutés mais non exécutés. Contrôle du diff avant enregistrement; pas de compilation ni de run.

## Reste à raccorder

Transport actif : session réellement accordée, corrélation des ACK 70, traitement d'un résultat incertain, arrêt manuel et temporisé et absence de réarmement, déconnexion. Puis raccordement des huit sorties aux commandes UI autorisées sans changer les autres générations. Il reste à qualifier le comportement exact en cas de perte du lien et l'arrêt individuel IAC. Confirmation électrique réelle non démontrée. DLL, affichage, workflows inchangés. Aucun essai ECU.
