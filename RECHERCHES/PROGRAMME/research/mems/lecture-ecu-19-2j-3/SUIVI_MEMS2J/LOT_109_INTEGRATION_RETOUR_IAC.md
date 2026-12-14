# Lot 109 — demandes internes de forçage et verrouillage du moteur pas à pas

04/12/2026. Base `2522b035c322c8e50f259a3f7bffd89b5d6850c8`. AGENTS.md, registre, index, rapports 44–52, 103 et 108 consultés. Reprise ciblée d'une lacune passive nécessaire à la future qualification des fonctions actives PSCAN, sans répéter la recherche des commandes ni envoyer de commande. Sources : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 relus : stp_force_request et stp_lock_request, ordre de bits à partir de zéro; deux ASM sans XF3 relus dans les chemins de libération et sélection. Les deux états sont distincts et ne sont ni des DTC, ni la position physique du pas à pas.

| ROM | Force RAM/masque | Verrou RAM/masque | Lignes XF3 force/verrou ou preuve ASM |
|---|---|---|---|
| ADJMP002 | 0222/04 | 0226/04 | 1694/1559 |
| ADJMP003 | 0222/04 | 0226/04 | 1703/1568 |
| KMJ7P003 | 02A0/08 | 02A5/04 | 1817/1852 |
| KMJ7V001 | 02A3/08 | 02A8/04 | 1685/1720 |
| KSJBI009 | 027F/20 | 0283/40 | 1709/1566 |
| KSJBP005 | 022D/20 | 0231/40 | 1713/1570 |
| KSJBP007 | 022D/20 | 0231/40 | 1714/1571 |
| KSJ3P008 | 0236/20 | 023A/40 | 104BF8, 104CBE / 104CAE |
| KSJ3P010 | 0236/20 | 023A/40 | 104BCC, 104C92 / 104C82 |

Les deux KSJ3 testent d'abord le verrou, puis le forçage dans le sélecteur de mouvement (lot 48, vérification ciblée aux instructions ci-dessus). Le bit de forçage est effacé dans le chemin de commande interne de type 2. Un bit à zéro n'établit pas à lui seul un arrêt mécanique, ni la réussite d'une demande de libération : une lecture ultérieure à la commande et une qualification matérielle restent nécessaires. Le verrou est un état indépendant, pas la preuve que le moteur ne bouge pas. Les positions demandée, forcée, sélectionnée et courante (lot 48) restent distinctes; les sept XF3 donnent leurs adresses, mais elles ne sont pas ajoutées ici car une nouvelle fenêtre serait nécessaire et l'acquisition de position 61/12 existe déjà. Aucun remplacement de la mesure historique.

## Intégration
Deux champs ajoutés dans la fenêtre de synchronisation 13 octets existante (index 8), tous les octets sont déjà dans ses limites. 12 fenêtres, 34 ID ordinaires, 108 requêtes nominales inchangés. Aucun nouveau trafic. Catalogue commun des données complémentaires, rapport et journal, analyse via les consommateurs génériques existants. Garde complementaryDiagnostic2JField pour les preuves et invalidation après effacement; ne pas les ajouter à complementaryEngine2JField ou aux DTC. Aucun changement de libellé ancien ou géométrie; seules les deux nouvelles lignes des données complémentaires, traductions non françaises à finaliser. Pas d'ajout de bouton ou commande active, pas de déduction de panne. Les adresses absolues sont spécifiques aux cartes démontrées, jamais une liste d'autorisation du diagnostic général.

## Vérification statique
Tests sources adaptés : nombre de champs de la fenêtre, adresses et masques exacts, 9 x 256 x 2 vecteurs de bits, valeurs zéro et données brutes, journal JSON, catalogue, indépendance des DTC et invalidation lors de l'effacement, réponse tardive avant effacement. Non compilés, non exécutés. 81 correspondances DTC conservées. Aucune validation matérielle. L'arrêt individuel B2 sur les deux architectures directes et la course mécanique restent non qualifiés (lots 50–52); pas de commande active ajoutée. Aucune modification DLL, autres familles, workflow, Setup, publication ou déclenchement de run. Reprise RAM définitive sans réponse du lot 108 toujours ouverte.
