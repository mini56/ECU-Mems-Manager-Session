# Lot 41 — annulation lors des erreurs de connexion MEMS 1.9, 2J et 3

Base : c322263e2de2aacd285b36a61dea107c6852ed00.

Le chemin d'échec du réveil 1.9 et les deux chemins d'échec de connexion 2J/3 pouvaient publier une erreur de transport alors qu'une annulation était demandée pendant l'appel au pilote. Correction ciblée : vérifier la demande avant de publier l'erreur et libérer les ressources ; conserver un statut d'annulation déjà acquis. En 2J/3, conserver la durée et effacer le code de réponse négative lorsque le statut devient CANCELLED. Aucun changement des commandes ni du chemin nominal.

Production : 81b2c1e66cf149d479bbb72c32d95dd571587f57 (1.9), 6a9c36138b9cbe4c3ecb1e996c7460540d8d47d4 (2J), 2414dbf21f72fcee0201694956bb6d09a146c1e5 (3).

Tests locaux réellement exécutés avec GCC C11 -Wall -Wextra -Werror -Wno-unused-function -fsanitize=undefined : 176/216 avant, 216/216 après, soit 40 cas corrigés. Le banc isolé combine 3 chemins d'erreur, 9 valeurs de statut non nul, demande d'annulation oui/non, callback présent/absent, pointeur de résultat présent/absent. Il vérifie retour faux, un seul appel de nettoyage, résultat publié, durée et code négatif pour les deux sessions natives. Les statuts sont combinés artificiellement ; tous ne sont pas atteignables dans chaque chemin de production. Ce n'est pas un test de communication complet. Empreintes FNV-1a des extraits avant/après : 1.9 16976916/787655794 ; 2J 3677005326/1102310758 ; 3 1348957563/388213053. Les trois empreintes après ont été vérifiées sur GitHub après enregistrement.

Cinq scénarios supplémentaires ajoutés aux tests Windows existants (échec BREAK 1.9 avec annulation ; échec purge initiale 2J/3 avec et sans annulation) : commits 5f06daffd54881afaa6e7d2ccda07f6a3494028e, c1da0e5e93b8e08f476b807b1ebea94790084fa8, 086eed5e80fef29f929b18e0209608d84b1aa952. Non exécutés sur Windows à ce stade.

Périmètre exclusivement librosco-x64 ; aucun changement des exports, des restrictions par firmware, du programme Manager ou des workflows. Aucun run lancé. DLL Windows non compilée et aucun test matériel effectué dans ce lot.
