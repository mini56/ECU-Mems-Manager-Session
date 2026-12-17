# ROVER.DAT — rapprochement catalogue / index
17 décembre 2026. Suite de 88c8b784d43c5249464b340191c6476954abb105. Sources : ROVER_DAT_CATALOGUE.csv (blob f44bdc2e502d86654c4995d73c484c3f75ddee8f), part-0010.bin (ROVER.IDX principal), part-0002.bin (contrôle physique échantillonné).

## Structure
Le catalogue comporte 12 885 lignes de données. Pour chacune, offset_payload_iso = offset_iso + 227 ; pour chacune des 12 884 transitions, le prochain offset_iso = offset_payload_iso + taille_payload. Premier offset relatif 130, fin exclusive du dernier payload 147667300, exactement la taille de l'archive. Ce contrôle de cohérence du catalogue n'est pas une nouvelle extraction intégrale des octets.
Vérification directe dans part-0002 : à +130, +4041, +7276, +1311736, LE32 du début = respectivement 3684, 3008, 3520, 6530 ; nom ASCII à +6 (DDAQ0000.SS, DDAQ0001.SS, DDAQ0002.SS, DDCC0095.SS) ; signature SMA à +227. Le champ LE32 est la taille du payload, et non la taille totale ; saut = 227 + LE32. Cela explique l'échec du test de sauts 0,2,4,6,8 dans la note précédente.

## Index
Rejouer exactement le filtre de la note ROVER_DAT_VALIDATION_INDEX.md et rapprocher par (offset, nom) du catalogue : 13258 références candidates, 13228 correspondances exactes, 11615 offsets distincts. Les 30 divergences sont toutes des références à un nom unique du catalogue, avec les mêmes trois octets de poids fort que l'adresse cataloguée. Les octets p-4..p-1 contiennent 63 suivi de ces trois octets ; le poids faible attendu n'est pas présent dans les 18 octets précédant le nom. Le filtre ne permet donc pas de décoder sans ambiguïté cette adresse. Pour 28 noms/adresses, une autre référence exacte existe déjà ; 2 adresses supplémentaires sont rapprochées seulement par nom et 24 bits hauts, à ne pas classer comme confirmation exacte. Il reste 1270 entrées sans confirmation exacte par ce filtre, dont ces deux rapprochements.

Exemple DDCC0095.SS, IDX p=964267 : candidat 1311732 (0x1403f4), catalogue 1311736 (0x1403f8), en-tête physique confirmé à la seconde adresse. Il ne faut pas utiliser la première adresse.

## Répartition catalogue et couverture du filtre exact
| Extension | Catalogue | Confirmées distinctes |
|---|---:|---:|
| SS | 4215 | 3992 |
| SX | 74 | 35 |
| SB | 2 | 1 |
| NSG | 4215 | 3959 |
| NXG | 37 | 34 |
| NBG | 1 | 1 |
| EXE | 398 | 297 |
| INI | 2 | 2 |
| DAT | 1 | 1 |
| RCP | 86 | 86 |
| BMP | 2 | 2 |
| HTM | 1 | 0 |
| RTG | 976 | 492 |
| TXT | 2 | 2 |
| TFH | 1124 | 1047 |
| TFL | 1749 | 1664 |
| Total | 12885 | 11615 |

## Suite
Le catalogue structurel couvre toute la plage après l'en-tête. Il permet de lire les payloads par nom et offset sans attendre le décodage complet de l'index. Priorité au contenu des cartes/exécutables pertinents pour les MEMS, rapprochement avec les fonctions déjà intégrées et preuves TestBook existantes, puis implémentation des fonctions manquantes suffisamment documentées. Ne pas confondre inventaire complet et analyse fonctionnelle complète ; ne pas assimiler 398 exécutables à 398 fonctions ECU. Honda III et recherche firmware hors priorité. Aucun code de production, DLL, UI ni workflow modifié. Aucun run demandé.
