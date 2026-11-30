# Lot 68 — catalogue des profils DTC MEMS 1.6 NA

Source : Session 298, mems16na_profiles.inc, blob 2f83d9b2a08a33837306415c23c5e8ca4a912ed1. Conversion directe des 123 lignes, sans sélection d'une seule variante. Famille NA et nom exact obligatoires ; identité D0 vérifiée si fournie. Une identité seule ne sélectionne aucun profil. Aucun impact sur l'ouverture de session, aucun I/O. Les profils non qualifiés restent en brut via le décodeur existant.

Nouvel export @175 ; 172 exports actifs ; 33 tests CTest déclarés. ABI Manager inchangée.

GCC et Clang C11 -Wall -Wextra -Werror -fsanitize=address,undefined : DTC_PROFILES 39608/39608 chacun, avec en-tête local minimal reproduisant la structure et la signature publiques. Couverture : toutes les lignes, toutes les paires d'identités, mutations de chaque bit, paramètres invalides et conservation de sortie. Le catalogue est extrait mécaniquement du fichier source ; le test vérifie la sélection, pas la validité physique des cartographies. Aucune compilation Windows ou mesure sur ECU.
