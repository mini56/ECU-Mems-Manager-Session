# Lot 44 — validation de la liste des alias série DOS

Base : 611ba757aaaa474f727f9273c0ee74b9b2d5c82e.

Défaut : valid_dos_names acceptait un terminateur de liste suivi de données non nulles. L'énumération pouvait alors ignorer silencieusement les entrées suivantes. La correction rejette les suffixes non nuls après la fin de liste, conserve l'acceptation de la fin exacte sur le terminateur d'une chaîne et du remplissage NUL. Aucun changement des règles de sélection des ports valides.

Production : 5ef6ac25f5c98ddde8a76f0114c60c76459c5f64. Trois cas ajoutés au selftest Windows : f4705542e66cad904fc13938393a73ffd60137d8.

Test local réellement exécuté : gcc -std=c11 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined. Comparaison avec un oracle indépendant, pour toutes les séquences de longueur 0 à 14 constituées de NUL ou d'un caractère non nul : 32767 cas synthétiques. Sortie : DOS_LIST_TEST before=2582/32767 after=32767/32767. FNV-1a des fonctions extraites avant/après : 4248592751 / 1904118681, identités vérifiées avec le source GitHub. Aucun diagnostic de sanitizer. Ces entrées artificielles ne représentent pas la fréquence réelle des erreurs de QueryDosDevice. Aucun appel réel à Windows dans ce test.

Uniquement librosco-x64. Pas de modification de Manager, des exports, des commandes ECU ou des workflows. Aucun run déclenché. Compilation Windows et essais matériels non effectués.
