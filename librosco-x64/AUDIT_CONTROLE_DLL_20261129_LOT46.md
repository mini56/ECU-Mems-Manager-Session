# Lot 46 — validation exhaustive des erreurs IAC

Base fd15b802a97ba457733bbda2c8eb5159de846a38, protocol.c blob c1c06e72cbfff34f5c3b43dcd92accc34e22d061. Les deux fonctions IAC ont été recopiées dans un fichier local réduit à ces deux extraits ; leurs longueurs et FNV-1a concordent avec GitHub (1320/119296030 et 1192/1097730445).

Nouveau banc reproductible iac_failure_selftest.py : commit ed3947a0220803d9b5ab59fa0897ebd75c85afe4, blob 93221441961562b95c20a26fe13a7297eaab7455, identique au fichier local (git hash-object).

Exécutions réellement effectuées sous GCC puis Clang, C11 -O2 -Wall -Wextra -Werror -fsanitize=undefined : chacun retourne IAC_FAILURE_PASS: 12055686/12055686. Toutes les paires de positions initiales et cibles 0..180, trois modes d'appel, refus du verrou, échec de lecture initiale, échec de chaque pas possible et échec de chaque relecture après réponse retardée. Vérification du retour false, de l'arrêt immédiat des commandes, de la position simulée, des compteurs et de la libération du verrou. Les modes avec et sans écho sont des appels distincts mais le mock ne simule pas l'écho électrique.

Le script existant iac_exhaustive_selftest.py, blob 4fd4a12ad9a38d66a248861992fd5535bc446e01 identique au fichier local, a également été exécuté cette fois-ci avec chacun des deux compilateurs : IAC simulated cases 589824/589824. Ces résultats sont désormais confirmés par l'exécution des scripts eux-mêmes. Aucune anomalie détectée dans ce périmètre ; aucun changement de production nécessaire pour ces cas.

Uniquement librosco-x64. Aucun changement de Manager, des exports, des commandes, des workflows ou des limites de déplacement existantes. Aucun run GitHub lancé. Pas de compilation DLL Windows, pas d'essai physique ni de garantie de position mécanique réelle.
