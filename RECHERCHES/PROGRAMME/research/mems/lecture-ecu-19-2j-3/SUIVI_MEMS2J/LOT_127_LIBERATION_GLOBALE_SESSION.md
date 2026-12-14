# Lot 127 — libération globale par changement de session

04/12/2026. Base 5efa2a139381349982078327cb470727dfcbc26d. AGENTS.md, registre, index, lots 45–52, 109, 113, 125–126 consultés (preuves de session et réception déjà établies aux lots antérieurs, non recomptées). Sources primaires : neuf désassemblages ASM du commit archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Objectif ciblé : résoudre la différence signalée au lot 113, rechercher une voie de libération globale indépendante du registre d6. Analyse statique uniquement.

## Rectification de l'analyse du lot 113

Le bit 4 de 065A dans KMJ7V001, examiné au lot 113, n'est pas le signal de cancellation du forçage. C'est le **bit 5** du même octet qui est testé à 10E02C et 10E068. Les trois producteurs homologues aux autres ROM sont 10EAC6, 10EB46, 10EB72 (classes 0, 2 et 1). Le bit 5 est consommé à 10E076 puis effacement du masque entier à 10E07E et appel direct du gestionnaire IAC à 10E082. La différence d'architecture ne supprime pas ce mécanisme. Les opérations mémoire BTST/BSET/BCLR sur ces adresses portent sur un octet, indépendamment de la notation d'adresse absolue courte .w ou longue .l.

## Preuve comparative : sortie de la session étendue

Les neuf tables de service contiennent 20/06 : session partielle ou totale (lot 49 pour la sémantique du masque). Après le contrôle de permission, le classificateur compare le service 20 puis le drapeau de session par défaut; si ce drapeau est absent, il attribue la classe 2. La branche 2 construit la réponse, lance sa transmission puis pose le bit de cancellation avant de passer à l'état 9 de l'automate de communication. Les adresses de classe 2 et les consommateurs sont distincts et vérifiés ci-dessous.

| ROM | Comparaison 20 / écriture classe 2 | Bit cancellation RAM | BSET classe 2 | Test en forçage actif | Libération globale |
|---|---|---|---|---|---|
| ADJMP002 | 10C952 / 10C96C | 057D.4 | 10CDE6 | 10C4FA | 10C512 -> 112498 |
| ADJMP003 | 10CA5A / 10CA74 | 0587.4 | 10CEEE | 10C602 | 10C61A -> 11258A |
| KMJ7P003 | 10DCCA / 10DCE4 | 0652.4 | 10E15E | 10D872 | 10D88A -> 113A12 |
| KMJ7V001 | 10E6C4 / 10E6DE | 065A.5 | 10EB46 | 10E068 | 10E082 -> 10F030 |
| KSJ3P008 | 10CEEE / 10CF08 | 05A1.6 | 10D370 | 10CA7E | 10CA98 -> 10D904 |
| KSJ3P010 | 10CF08 / 10CF22 | 059F.6 | 10D39C | 10CAB0 | 10CAC8 -> 112C5C |
| KSJBI009 | 10CB0C / 10CB26 | 05E1.6 | 10CFA0 | 10C6B4 | 10C6CC -> 112844 |
| KSJBP005 | 10CAE6 / 10CB00 | 058D.6 | 10CF7A | 10C68E | 10C6A6 -> 1127FC |
| KSJBP007 | 10CB0C / 10CB26 | 058D.6 | 10CFA0 | 10C6B4 | 10C6CC -> 11285A |

Les trois producteurs de chaque bit ont été contrôlés; ceux associés à 10/80, 10/90 et 10/A0 (selon le niveau courant et la classe) ne constituent pas une commande individuelle. Le service 20 est un changement de session, pas un service d'arrêt d'actionneur isolé. Dans les deux variantes directes, les routines de communication appelées par le cycle principal exécutent le dispatch avant l'automate de forçage (KM 10CAFA puis 10CB00; KS 10BB42 puis 10BB48). La branche de forçage actif donne priorité à un éventuel réarmement avant de tester expiration/cancellation; ne pas en déduire une garantie absolue de délai ou de consommation du signal. Le nettoyage global affecte aussi les deux drapeaux d'inhibition et d'autres états, et n'est pas un arrêt mécanique. Dans les sept variantes à tables, la routine commune de libération était déjà établie au lot 45; le présent lot relie le service de sortie de session à cette routine dans les neuf architectures. Le constructeur générique de réponse courte est confirmé dans les neuf ASM : ADJMP002 10BD48, ADJMP003 10BE50, KMJ7P003 10D0C0, KMJ7V001 10D542, KSJ3P008 10C2C0, KSJ3P010 10C2FE, KSJBI009 10BF02, KSJBP005 10BEDC, KSJBP007 10BF02. Il écrit longueur 1, ajoute 40 au service, calcule checksum = 1 + service positif. Le format calculé de sortie de session est donc requête 01 20 21, réponse générique positive 01 60 61. La réponse est construite avant le signal de cancellation; un ACK 60 ne constitue pas une confirmation de libération. Le routage intégral du constructeur de réponse pour chaque condition d'erreur n'est pas requalifié ici.

## Conséquence pour le logiciel

La voie globale de retour à la gestion normale peut être qualifiée sans dépendre de d6 ni de la valeur effective du délai de forçage. Elle doit rester distincte d'un arrêt individuel, qui reste non démontré pour B2 dans les deux variantes directes. Ne pas forcer d'autres actionneurs, ne pas utiliser la commande de changement de session comme substitut silencieux au bouton d'arrêt individuel. Une future intégration de récupération globale doit distinguer acquittement, lecture de niveau de session (61/18) après transition, et lecture fraîche des états de forçage (lot 109), sans effacer ni réécrire les journaux PC. Une lecture indisponible n'est pas une confirmation. La fermeture actuelle de Session::close() dans mems2jprotocol.h (1623–1630 sur la base) ne fait que fermer le port et vider les caches de la session; memsinterface.cpp 783–788 l'appelle en fin de boucle. Aucune commande de sortie de session 20 n'est actuellement raccordée à cette fermeture. Ne pas la remplacer d'office ni envoyer de commande lors d'une rupture du transport. Aucun bouton d'actionneur 2J opérationnel n'est ajouté par ce lot.

## Limites

Nouvelle preuve de voie de libération globale, pas de validation physique, pas de garantie de libération individuelle ou de délai universel. Pas de modification des sources, de l'affichage, de la DLL, des autres familles ou des journaux PC. Aucune commande envoyée, aucun run ni compilation. Les corrections documentaires de l'erreur du lot 113 et l'inscription du présent rapport sont les seules modifications.
