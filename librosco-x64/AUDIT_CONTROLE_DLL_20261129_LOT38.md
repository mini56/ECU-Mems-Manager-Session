# Lot 38 — validation exhaustive IAC et équivalence du décodage Manager 264

Base DLL : 42a18bde9a442913f925306a1f97c564a05f0a3b. Manager de référence : 6da14d2910af94f4265ffa60b6a5e203cd069653.

## Contrôles exécutés

- Comparaison directe des corps de mems_decode_frames dans protocol.c (blob 8f7c5c06a979405e05e0d51243c2f21946289e84) et mems_raw_decode.h (blob 516a7b333af15ddb3fa0de98811ed3d6c61a5f26) : identiques après suppression des espaces et commentaires ; 56 affectations directes, mêmes conditions et calculs.
- Les six structures communes de rosco.h ont des déclarations de champs identiques ; les 41 constantes MEMS communes ont les mêmes valeurs. Contrôle statique, pas une mesure de disposition binaire Windows.
- Test GCC C11 -O2 -Wall -Wextra -Werror -fsanitize=undefined réellement exécuté sur les deux fonctions IAC copiées du code de production et un transport simulé. 589824/589824 cas réussis : 256 positions initiales x 256 consignes x 3 modes simulés (réponse actuelle, réponse retardée, blocage) x 3 modes d'appel (ROSCO, K-Line sans/avec écho). Vérification de résultat, position finale, nombre de pas et de lectures et libération du verrou simulé. L'identité des deux extraits utilisés avec les sources a été contrôlée : longueurs 1320/1192, FNV-1a 119296030/1097730445 respectivement. Le test reproductible iac_exhaustive_selftest.py (commit fd01e88b078c79bf64c69b96b0d945f03d6b8ce7) extrait les fonctions directement et reprend le banc utilisé ; le script enregistré lui-même n'a pas été exécuté ici.
- Recontrôle du lot 37 : 10/10 tests effectivement exécutés maintenant sous GCC avec UBSan sur les trois fonctions de normalisation, longueur totale 986, FNV-1a 3239683099, identiques au blob c65cd732a266fb2a3cc48b3743c64c5579e9beb6. Le compte de tests avait été annoncé prématurément au lot 37 ; ce contrôle fournit la preuve d'exécution manquante.

## Limites

Aucun accès COM/ECU ; la simulation n'éprouve ni l'écho électrique, ni les vrais délais, ni les pilotes, ni les autres types de réponses. Aucun run GitHub lancé, pas de compilation Windows ni de validation complète de la DLL. Aucun changement de production, de Manager, de commandes ou d'exports dans ce lot.
