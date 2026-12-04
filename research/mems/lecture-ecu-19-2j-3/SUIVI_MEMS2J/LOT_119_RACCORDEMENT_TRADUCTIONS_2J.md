# Lot 119 — raccordement des traductions complémentaires 2J

04/12/2026. Base `a4fe00ed61bb0c5b645d970fb64811538fc0fe95`. AGENTS.md, registre, index et lot 118 consultés. Autorisation utilisateur explicite du raccordement des traductions préparées, pas du run.

147 entrées contrôlées contre additional2JFields (dont 80 RAM) : clé, unité, paquet et français exacts ; 735 traductions non vides. Six fichiers JSON embarqués dans le mécanisme CMake GLOB_RECURSE existant. Choix d'un espace séparé de clés techniques plutôt que de réserver des identifiants numériques : aucune collision possible avec les anciens catalogues, chargement explicite depuis les ressources, réinitialisé à chaque changement de langue, repli sur le français original si absent. Aucun changement de la liste des champs ni de leur format. Pas d'appel i18n depuis le décodeur; seule une clé de traduction est transmise avec la ligne.

Consommateurs raccordés : summarytab.cpp, rawpage.cpp, ecupages.cpp (cinq groupes), diagnosticpanel.cpp (entrées complémentaires uniquement). Les champs historiques de summarytab.cpp et mainwindow.cpp, les clés du journal, les valeurs, unités et géométrie restent inchangés. Les intitulés de groupe, Oui/Non des lignes brutes et références MM2 ne faisaient pas partie des 147 traductions préparées et ne sont pas modifiés dans ce lot.

Vérification statique des 882 chaînes. I18n::verifyEmbeddedCatalogues contrôle maintenant les six ressources, leur couverture exacte, la résolution effective de chaque clé, l'identité française et le repli inconnu. Tests du décodeur vérifient la clé de présentation RAM et ordinaire sans dépendance i18n. Pas de compilation, test exécuté, contrôle visuel ni validation externe des traductions. Pas de changement DLL, commande ECU, cadence, workflow, Setup, publication ou run.

Restent : qualification des commandes actives et adaptations (lots 111–112), contrôle final statique et validation réelle de la cadence lors d'un essai autorisé. Pas de prétention à une parité PSCAN complète.
