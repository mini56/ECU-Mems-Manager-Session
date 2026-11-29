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
