# Lot 37 — détection des ports COM sans conversion destructive

Base : 36b5c03d682dd5c5de7972305551fcee13fc8e0f.

Le convertisseur UTF-8 destiné aux descriptions raccourcissait les entrées jusqu'à obtenir un préfixe convertible. Appliqué aux noms des ports issus de SetupAPI et QueryDosDevice, il pouvait donc transformer un identifiant invalide (par exemple COM3 suivi d'un surrogate isolé) en COM3. La correction utilise une conversion ASCII stricte, sans perte, suivie de la normalisation existante. Les tailles de données REG_SZ impaires ou dépassant le tampon demandé sont également rejetées. La conversion des descriptions reste inchangée.

- Production : 6cb81d8dd63191d4f043a2743ea0608a21ad68a3.
- Régression : e21dbdd0a84f3daa0554454b69b9f98a51f60bc8.
- Test local effectivement exécuté : compilation GCC C11 des fonctions de normalisation reprises dans un banc autonome Linux avec -Wall -Wextra -Werror -fsanitize=undefined ; 10/10. Cas ASCII valides, limites 0/65535/65536, suffixes ASCII/non-ASCII, surrogate isolé, nom trop long, NULL et vide.
- Les dix cas sont ajoutés au selftest Windows existant ; ce dernier n'a pas été compilé ni exécuté. Le défaut de l'ancien convertisseur est déduit de son code, non reproduit sur Windows.

Aucun changement des exports, des signatures, des commandes ECU, des restrictions par firmware ou du programme Manager. Aucun run lancé ; DLL Windows et comportement matériel non validés dans ce lot.
