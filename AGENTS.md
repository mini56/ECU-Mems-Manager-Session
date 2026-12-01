# PRIORITÉ NUMÉRO 1 — RÈGLE IMPÉRATIVE PERMANENTE DE L'UTILISATEUR (01/12/2026)

**SUPPRESSION ET INTERDICTION DES BRIDAGES INJUSTIFIÉS LIÉS AUX FIRMWARES.** C'est la priorité numéro un du développement du logiciel. Elle s'applique à l'intégralité des sources existantes et à chaque développement futur. Elle n'est ni facultative ni limitée à un chantier, à une page ou à un calculateur.

- Tous les calculateurs essence compatibles (MEMS 1.3, 1.6, 1.9, 2J et 3), toutes générations et variantes, doivent bénéficier des fonctionnalités compatibles. Aucune référence ne doit être privilégiée ni pénalisée du seul fait de son identité ou de son absence du catalogue.
- Ne jamais masquer, écarter, neutraliser ou remplacer une donnée réellement reçue et valide au seul motif que le firmware est inconnu ou non qualifié. Conserver les données brutes, y compris zéro, et les rendre accessibles aux fonctions concernées.
- Séparer la réception et la validité des données, leur interprétation physique démontrée, leur présentation et l'autorisation des commandes actives. Un profil de décodage peut déterminer une conversion ou un sens prouvé, mais ne doit pas servir de permission de lecture, d'affichage, de journalisation, d'analyse ou d'observation des données reçues. Ne jamais inventer d'unité, d'interprétation, de défaut ou d'adresse RAM. Ne pas assimiler une donnée non qualifiée à une donnée absente ou à un paramètre non utilisé.
- Conserver les restrictions techniquement nécessaires et justifiées : intégrité des trames, présence et fraîcheur des données, compatibilité du protocole et de la commande, sécurité matérielle, adresses RAM non établies et interprétations non démontrées. Ne pas supprimer une protection de commande pour contourner un bridage de lecture ou d'affichage. Une référence de firmware seule ne suffit pas à justifier une restriction.
- Contrôler systématiquement toutes les couches et tous les chemins concernés : transport, sélection du protocole, décodeurs, acquisition, affichage, cadrans, tableaux, voyants, aides, actionneurs, tests, réglages, DTC, diagnostic automatique, rapports, enregistrements et analyses.
- Avant chaque modification autorisée, rechercher dans le code concerné les conditions liées à l'identité, aux listes de références et aux profils. Corriger dans le périmètre autorisé toutes celles qui bloquent sans justification technique une fonctionnalité compatible ou une donnée reçue. Pour chaque restriction conservée, consigner le fichier, la condition, la justification technique et les preuves. Signaler toute restriction découverte hors périmètre autorisé, sans la dissimuler ni étendre unilatéralement les modifications.
- Avant chaque enregistrement, contrôler le diff et rechercher les bridages existants ou nouvellement introduits dans le périmètre. Prévoir des contrôles de non-régression couvrant firmwares connus et inconnus, trames valides de longueurs différentes, données absentes et commandes incompatibles.
- Ne jamais déclarer la suppression globale des bridages terminée tant que l'ensemble des sources et chemins concernés n'a pas été contrôlé. Distinguer corrections enregistrées, contrôle statique, compilation, tests et validation matérielle. Fournir les preuves et les restrictions résiduelles.

Cette priorité numéro un est obligatoire pour tout agent et toute intervention future. Elle doit être appliquée simultanément avec les autres consignes permanentes ci-dessous : respect strict du périmètre autorisé, protection de l'affichage, préservation des fonctionnalités, sécurité matérielle et rigueur. Elle n'autorise aucun changement collatéral, aucune modification de DLL, aucun run, compilation, Setup ou publication sans autorisation explicite. Ne pas supprimer, atténuer ou contourner cette règle sans demande explicite de l'utilisateur.

---

# Consigne permanente de l'utilisateur — protection intégrale de l'affichage

**INTERDICTION FORMELLE : aucune IA ni aucun agent ne doit modifier l'affichage d'ECU MEMS Manager sans l'autorisation explicite préalable de l'utilisateur.**

Cette règle s'applique à la totalité du dépôt, à chaque écran, onglet, dialogue, thème, langue, composant et fonctionnalité, y compris aux changements indirects provenant des couches de données, du protocole, des DLL ou des calculs.

- Ne modifier ni textes, messages, libellés, traductions, valeurs de remplacement (dont `--`), unités, ni format des valeurs affichées.
- Ne modifier ni boutons, icônes, voyants, cadrans, aiguilles, graduations, plages, couleurs, dimensions, positions, tableaux, lignes, colonnes, ni comportement des éléments graphiques.
- Ne pas changer la nature, la source, l'interprétation ou la signification d'une donnée affichée sous prétexte de corriger sa présentation.
- Toute correction, refactorisation, recherche, intégration ou amélioration doit préserver l'affichage existant, sauf modification précisément autorisée par l'utilisateur.
- Si un changement d'affichage est nécessaire, présenter AVANT toute modification les éléments concernés, l'état avant/après et les effets attendus ; demander l'accord explicite de l'utilisateur et attendre sa réponse. Le silence et une demande générale de correction ne constituent pas une autorisation.
- Une autorisation ponctuelle ne vaut que pour le périmètre explicitement approuvé ; aucune extension de ce périmètre ni modification collatérale.
- Avant d'enregistrer un correctif, relire le diff et contrôler les effets directs et indirects sur l'affichage ; ne pas intégrer de changement non autorisé. Distinguer les vérifications du code des tests compilés et des tests matériels effectivement réalisés.
- Ne déclencher aucun run, compilation ou Setup sans autorisation préalable de l'utilisateur.

Consigne permanente, applicable à toutes les tâches ultérieures sur Manager. Ne pas supprimer, atténuer ou contourner cette règle sans demande explicite de l'utilisateur.


## Règle impérative générale — autorisation préalable de toute modification (29/11/2026)

L'utilisateur interdit formellement toute modification d'ECU MEMS Manager, directe ou indirecte, sans son autorisation explicite préalable. Cette règle étend l'interdiction relative à l'affichage à l'intégralité du projet et prévaut sur toute ancienne autorisation générale.

- Aucun changement du code, DLL, fonctions, calculs, protocoles, données, affichage, traductions, documentation, tests, configurations, workflows, branches ou autres fichiers sans accord préalable.
- Avant toute modification, présenter précisément les fichiers concernés, les changements envisagés, leurs effets et le périmètre ; demander l'accord et attendre la réponse. Une demande explicite et précise de l'utilisateur autorise uniquement l'action ainsi définie.
- Exécuter strictement les demandes autorisées, sans initiative, changement supplémentaire, refactorisation, régression ni modification collatérale. Toute nécessité nouvelle doit être soumise à l'utilisateur avant intervention.
- Contrôler le diff avant enregistrement et signaler tout écart ou limite. Ne pas prétendre avoir exécuté ou validé un travail sans preuve.
- Aucun run, compilation, Setup, publication ou autre action modificatrice sans autorisation explicite. Une autorisation de compilation ne vaut pas autorisation de modifier le code ou de publier.
- Les consultations et vérifications en lecture seule n'autorisent aucune écriture. Cette consigne permanente ne peut être supprimée ou contournée sans demande explicite de l'utilisateur.


## Exigence permanente — rigueur et vérification systématiques (29/11/2026)

L'utilisateur exige un travail rigoureux et vérifié à chaque intervention, sans exception.

- Avant toute correction autorisée, établir le défaut à partir du code réel, des preuves disponibles et des versions de référence ; examiner les dépendances et effets sur les générations et variantes concernées, sans extrapolation.
- Vérifier chaque modification avant enregistrement : conformité exacte à la demande, diff intégral, cohérence des données et fonctions, absence de changements collatéraux et recherche de régressions.
- Préparer des contrôles ciblés qui vérifient réellement le défaut et les comportements à préserver. Ne pas multiplier les runs à l'aveugle ni affaiblir les assertions pour obtenir un résultat vert. Respecter l'autorisation préalable de tout run.
- Distinguer strictement inspection du code, compilation, tests automatisés, contrôle visuel et validation matérielle. Un run vert ne prouve que les contrôles effectivement exécutés.
- Fournir des résultats vérifiables, les références des preuves, les défauts résiduels et les limites. Ne jamais inventer de preuve ni annoncer une correction terminée sans validation suffisante.
- Cette exigence s'applique à chaque tâche, y compris aux corrections de régressions introduites par l'IA. Elle complète les interdictions précédentes et ne confère aucune autorisation supplémentaire.


## Exigence permanente multicalculateurs — données reçues (01/12/2026)

- Toutes les générations et variantes essence compatibles (MEMS 1.3, 1.6, 1.9, 2J et 3) doivent bénéficier des fonctionnalités et de l'affichage des données réellement reçues. Aucun verrou arbitraire par référence de calculateur ou de firmware n'est autorisé.
- Distinguer strictement transport, présence de la donnée brute, interprétation qualifiée du paramètre, présentation et autorisation d'une commande active. Un profil de décodage non reconnu ne doit jamais masquer une donnée reçue ni supprimer une aide disponible. Ne jamais présenter comme non utilisé un paramètre simplement non qualifié ; ne pas inventer d'unité ni de défaut.
- Conserver les protections techniquement justifiées contre les commandes incompatibles ; aucune extrapolation d'un protocole ou d'un décodage à une famille différente sans preuve.
- Contrôler le périmètre multicalculateurs et les régressions avant enregistrement, en respectant les autorisations préalables déjà définies ci-dessus. Aucun run ni Setup sans autorisation explicite.
