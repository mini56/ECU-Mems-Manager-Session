# `mems_manager_x64.dll` — moteur protocolaire x64 d’ECU MEMS Manager

Cette arborescence construit la **nouvelle DLL Windows x64 native d’ECU MEMS Manager**.

Nom du binaire : **`mems_manager_x64.dll`**.

L’ancienne bibliothèque historique reste distincte :

- `librosco.dll` = DLL historique x86 / 32 bits ;
- `mems_manager_x64.dll` = nouvelle DLL native x64 développée pour ECU MEMS Manager.

Le sous-dossier conserve pour l’instant le nom historique `librosco-x64` et le header public `rosco.h` afin de limiter les régressions pendant la migration. Cela ne change pas le nom du nouveau binaire.

## Référence binaire contrôlée

Ancienne DLL : `prebuilt-librosco/librosco.dll`

- taille : 49 672 octets ;
- SHA-256 : `a5ad466f8f1a198a6f8259a5ea5ab59775815c8cbc9637aa584db9e9c811d38f` ;
- architecture : PE32 / x86 ;
- version retournée : 0.1.12 ;
- structure `mems_data` : 60 octets ;
- 22 exports nommés.

Le header utilisé par ECU MEMS Manager est le header Haro/MEMS-Scan étendu, pas le header Colin 0.1.12 d’origine.

## Compatibilité conservée

`mems_manager_x64.dll` conserve les 22 noms exportés historiques nécessaires à la compatibilité, la structure Haro de 60 octets et les commandes directement confirmées par désassemblage :

- initialisation `CA 75 F4 D0` ;
- polling `80` (28 octets) puis `7D` (32 octets) ;
- position IAC `FB` ;
- effacement défauts `CC` ;
- heartbeat `F4` ;
- reset ECU `FA` ;
- reset adjustments `0F` ;
- primitive générique `mems_test_actuator()` ;
- primitives basses lecture/écriture/envoi de commande.

## Différences volontaires de sûreté

Le chemin de succès normal reproduit le comportement utile du binaire historique. Deux comportements erronés de l’ancien code ne sont pas reproduits :

- une trame `0x7D` tronquée est refusée au lieu d’être acceptée à cause de l’ancien test de longueur mal parenthésé ;
- `clear/reset` renvoient réellement l’état de l’échange série au lieu de forcer un succès après acquisition du mutex.

Ces différences concernent uniquement les chemins d’erreur et ne doivent pas être confondues avec une différence de protocole.

## Architecture de migration

Le target CMake interne reste momentanément nommé `rosco` pour que le code existant puisse être lié sans réécriture massive. La propriété `OUTPUT_NAME` impose toutefois le nom physique **`mems_manager_x64.dll`** et le fichier d’exports est `mems_manager_x64.def`.

La future bibliothèque doit rester extensible et distinguer explicitement :

- MEMS 1.2 / 1.3 / 1.6 / 1.9 ;
- mode diagnostic courant ;
- Mode 4 / RAM / calibration / programmation ;
- commandes validées, expérimentales et ambiguës ;
- transport série et logique protocolaire.

La cartographie détaillée est conservée dans `ROSCO_COMMAND_CARTOGRAPHY.md`.

## Validation automatique

Le workflow `build-librosco-x64.yml` doit vérifier :

- production exacte de `mems_manager_x64.dll` ;
- PE32+ / AMD64 ;
- tailles ABI `frame80=28`, `frame7d=32`, `mems_data=60` ;
- les 22 exports historiques de compatibilité ;
- test ABI natif ;
- publication du marqueur `MEMS_MANAGER_X64_DLL_VALIDATION.txt`.

Le workflow `build-ecu-mems-x64-link-smoke.yml` doit ensuite vérifier que l’exécutable x64 d’ECU MEMS Manager importe **`mems_manager_x64.dll`** et n’importe plus l’ancienne `librosco.dll` 32 bits.

## Correction du 29/11/2026
Les 22 exports historiques et quatre exports K-Line restent présents ; un export additif mems_read_frames rend disponibles les deux trames intégrales (255 octets maximum chacune, longueur dans le premier octet). Les deux API mems_read/mems_read_kline19 ne peuvent pas représenter une mesure absente dans leur structure historique de 60 octets : elles refusent une paire trop courte sans altérer le résultat de l'appelant. Le chemin brut permet de lire les variantes courtes sans inventer de valeurs. L'intégration applicative des données partielles doit utiliser cette API et distinguer les champs absents ; ne pas prétendre que les affichages partiels sont déjà restaurés. Les trames longues sont consommées intégralement. Les appels série historiques de plus de INT16_MAX octets sont refusés avant E/S (ABI conservée). Les comportements erronés historiques ne sont pas réintroduits.

## SESSION 258 — référence ROSCO complète
54 noms au total : 27 existants + 24 manquants du PE de 45 exports + 2 alias du contrat ROSCO 3 de 43 noms + 1 fonction explicite pour distinguer le reset ECU AF de l'historique FA. Les ordinaux 1–27 restent stables. Les fonctions nommées utilisent le transport historique, sans remplacer la voie K-Line ni les gardes applicatifs. Les retours de commande ne prouvent pas l'effet physique. Conversion Fahrenheit corrigée pour les valeurs négatives (pas de wrap unsigned). Voir le rapport 258 pour les écarts et limites.

## 02/12/2026 — suppression des minima de réception brute
`mems_read_frames` accepte chaque longueur annoncée non nulle (1–255), sans minimum par commande ou firmware. Le transport vérifie les échos et lit exactement le corps annoncé ; un échec ne modifie pas la sortie de l'appelant. `mems_read_raw` conserve les longueurs dans les structures historiques de capacité fixe ; seuls les octets présents et représentables sont significatifs. `mems_read` et `mems_read_kline19` conservent leurs contrôles de taille de structure complète (28/32), afin de ne pas inventer de mesure. Les 54 exports et leurs ordinaux, les commandes, les protections matérielles et les structures ABI restent inchangés. Tests de transport préparés pour 195 075 paires (65 025 par mode), réception fragmentée, erreurs et compatibilité historique ; non exécutés.
