# Lot 118 — préparation des traductions complémentaires MEMS 2J

04/12/2026. Base `7d4871241d7ac4dcbe8b64ff2bc1e23079ec2dfd`. AGENTS.md, registre, index, lots 116–117, 111–112 et rapport 45 consultés. Aucun nouveau balayage des firmwares.

Le [catalogue documentaire](LOT_118_CATALOGUE_TRADUCTIONS_2J_PROPOSITION.json) contient exactement les 147 clés supplémentaires de additional2JFields, leurs unités, paquets et libellés français copiés à l'identique du code. Pour chacune, proposition en anglais, allemand, espagnol, italien et portugais (735 traductions, 882 libellés au total français compris). Extraction et assemblage contrôlés : 147 lignes uniques, 80 champs RAM, cinq traductions non vides par clé, ordre de référence conservé. La présence et le sens des termes ont été examinés pendant la rédaction; pas de validation par des traducteurs externes ni de contrôle visuel. Les distinctions données acquises/traitées, demande/retour, défaut présent/mémorisé, mesure/valeur brute et forçage/libération restent intentionnelles. Les codes techniques, unités et noms de clés restent inchangés.

## Raccordements à préparer après accord sur les libellés

- CMakeLists.txt 117–119 : ressources JSON embarquées; i18n.cpp 80–93 et i18n.h : chargement par identifiant numérique des six langues.
- mems_structured_sample_qt.h 327–393 et 500–525 : cinq groupes de défauts/observations et lignes de données construits depuis les libellés directs; conserver les helpers de données sans dépendance de traduction à la couche protocole.
- summarytab.cpp 688 et rawpage.cpp 99 : tableaux alimentés par received2JDisplayRows; ecupages.cpp 1375–1405 : cinq groupes de la page Erreurs; diagnosticpanel.cpp 773–778 : libellés du rapport.
- logger.cpp 117 : catalogue des clés techniques; ne pas traduire les clés du journal ni changer les colonnes. Les anciennes lignes summarytab.cpp 789–795 et leurs libellés hors catalogue complémentaire doivent rester intacts.
- Après accord explicite : réserver des identifiants sans collision dans les six catalogues, connecter uniquement les nouvelles clés, maintenir les libellés français exacts et tester les six langues. Les autres chaînes françaises directes (états Oui/Non, références MM2, texte hors catalogue) ne font pas partie des 147 et devront faire l'objet d'un contrôle distinct. Aucun changement de présentation sans accord.

## Limites avant run

Catalogue non chargé par le logiciel : propositions seulement, pas de traduction intégrée ni validée visuellement. Les commandes actives et adaptations demeurent non qualifiées matériellement (lots 111–112). Gain de cadence non mesuré, réponse RAM définitivement absente non résolue. Aucun changement de source de production, DLL, affichage, commande, workflow, Setup ou publication; aucun run ou test compilé/exécuté.
