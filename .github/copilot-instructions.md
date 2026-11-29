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
