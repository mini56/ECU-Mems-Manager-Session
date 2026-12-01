# PRIORITÉ NUMÉRO 1 — INTERDICTION DE BRIDER LE LOGICIEL MULTICALCULATEURS (01/12/2026)

**ORDRE IMPÉRATIF ET PERMANENT DE L'UTILISATEUR : supprimer les bridages par firmware existants et interdire leur introduction dans tout développement futur.**

- Le logiciel est multicalculateurs : toutes les générations et variantes essence compatibles (MEMS 1.3, 1.6, 1.9, 2J et 3) doivent bénéficier de toutes les fonctionnalités techniquement compatibles, sans privilégier une référence.
- **Le catalogue des firmwares est une bibliothèque de connaissances, jamais une liste d'autorisations.** Il enrichit l'identification, le décodage et le diagnostic ; il ne conditionne jamais l'accès aux fonctions compatibles. L'absence d'une référence dans le catalogue ne constitue pas un motif de blocage. Interdiction de créer ou de maintenir des listes de firmwares autorisés pour ouvrir une fonctionnalité.
- Un firmware inconnu, non répertorié, non étudié ou non qualifié ne doit jamais, par ce seul motif, empêcher la connexion, la lecture, l'affichage, les mesures, l'analyse, le diagnostic, les rapports, les enregistrements ou l'accès aux commandes compatibles. Toute donnée valide reçue, y compris zéro, doit être conservée et exploitée. Ne jamais la masquer, l'écarter, la remplacer artificiellement ou la déclarer absente ou inutilisée faute d'identification.
- Utiliser les capacités du protocole et les données effectivement reçues, indépendamment de la présence du firmware au catalogue. Une connaissance spécifique peut préciser une conversion, une unité, un sens ou une adresse RAM, mais ne doit pas servir de verrou global. Si une interprétation n'est pas établie, conserver la donnée brute sans inventer sa signification. L'ajout d'une référence au catalogue doit enrichir les connaissances, non débloquer artificiellement des fonctions.
- Seule une incompatibilité technique réelle ou une nécessité de sécurité matérielle justifie de ne pas exécuter une commande particulière. Préserver la validité et la fraîcheur des données, les protections matérielles et les limites des accès mémoire ; ne pas envoyer une commande incompatible ou inventer une adresse RAM. Ne pas confondre ces protections ciblées avec un bridage par firmware. L'absence de documentation ou de reconnaissance d'un firmware n'est pas en elle-même une incompatibilité.
- Cet ordre s'applique à l'intégralité du programme existant et futur : transport, protocoles, décodeurs, acquisition, affichage, cadrans, tableaux, voyants, aides, actionneurs, tests, réglages, DTC, diagnostic, rapports, enregistrements et analyses. Supprimer directement dans les sources tous les bridages par firmware injustifiés. Ne pas fractionner cet ordre par calculateur, fichier, page ou chantier et ne pas exiger d'autorisations intermédiaires pour son exécution.
- Les contrôles et les preuves servent à vérifier les corrections et à prévenir les régressions ; ils ne constituent jamais des conditions d'accès aux données ni des autorisations par firmware.

Cet ordre global autorise les corrections nécessaires à la suppression des bridages injustifiés dans toutes les sources concernées. Les autres consignes permanentes restent applicables : pas de modification collatérale, de changement de présentation non demandé, de modification de DLL, de run, de compilation, de Setup ou de publication sans autorisation explicite. Ne pas supprimer, atténuer ou contourner cette priorité sans demande explicite de l'utilisateur.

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

L'utilisateur interdit formellement toute modification d'ECU MEMS Manager, directe ou indirecte, sans son autorisation explicite préalable. Cette règle étend l'interdiction relative à l'affichage à l'intégralité du projet. Elle ne remet pas en cause l'ordre global explicite de priorité numéro 1 ci-dessus : les corrections nécessaires à la suppression des bridages injustifiés sont déjà autorisées dans toutes les sources concernées, sans demande d'autorisation intermédiaire.

- Aucun changement du code, DLL, fonctions, calculs, protocoles, données, affichage, traductions, documentation, tests, configurations, workflows, branches ou autres fichiers sans accord préalable.
- En dehors de l'ordre global de priorité numéro 1 et des actions déjà explicitement autorisées, présenter les modifications envisagées et demander l'accord avant toute intervention. Une demande explicite autorise l'action ainsi définie.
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
