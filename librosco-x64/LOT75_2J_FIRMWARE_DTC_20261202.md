# Lot 75 — correction documentée de la cartographie 21 19 MEMS 2J
Base 560e6e26e182a9b8075a3f9023e7b925fbc84140. AGENT.md relu.
Archive de référence ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J.

## Preuves directes
Dans ADJMP002.asm, blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb, dispatch 10BA94 (service 21), 10BACA (table 11177E), recherche par identifiant, saut 4+4*N, sous-routine 10BDF4 (10BE16 compte, 10BE28 sélecteur base, 10BE4E adresse, 10BE5A taille, 10BE6C copie octet, 10BE9E longueur). Le sélecteur 0 donne base RAM zéro. Pour les neuf BIN, parcours direct de la table pointée par le dispatch ASM, jusqu'au terminateur FF. Les neuf lignes 19 ont neuf descripteurs, permission documentaire 07, sélecteurs 0, longueurs 4,4,4,4,4,2,2,1,1. Somme 26 octets, payload 61 19 + 26 = 28, hors framing et checksum. Les tables des neuf BIN ont des adresses variables ; aucune lecture réelle envoyée. ADJMP003 correspond aux adresses RAM commentées dans RoverMEMS (594/590/14/228/598/374/5B0/513/5B8), mais certains offsets historiques de son décodeur ne correspondent pas à ces blocs (23 présent2, 25 historique, 26 présent, 28 historique). Ne pas traiter les anciens 44 emplacements comme la preuve d'une cartographie universelle.

| Firmware | Ligne ROM 19 | Bases des 9 blocs RAM | Blob BIN | Blob XF3 |
|---|---|---|---|---|
| ADJMP002 | 1118c6 | 58c, 588, 14, 228, 590, 36a, 5a8, 509, 5b0 | 3c642b22c1bda885440c5e9f96f43a279abf29f0 | 38ebfa26bab99893678cebe2dfe541cd1849a0e2 |
| ADJMP003 | 1119b8 | 594, 590, 14, 228, 598, 374, 5b0, 513, 5b8 | dd5d2a5f37b3f5996a257f121df5f372c8fc9832 | e189b1c685ad0ea19d285812320d6889619b3730 |
| KMJ7P003 | 112cfe | 660, 65c, 14, 2a8, 664, 412, 67c, 5d3, 686 | c55c61fb17fae54f3d6b140f2bc714d49ca9bc9f | 8e7d29a854b499692dd0ea9aa3550852ca552c2b |
| KMJ7V001 | 113648 | 668, 664, 14, 2b8, 66c, 422, 684, 5e0, 68e | 1a990e2fdb1fd1f068baca3bf5e2869e69f0e49c | 427297dd799014197301152e2c59660d6a2070d8 |
| KSJ3P008 | 112194 | 5b0, 5ac, 14, 248, 5b4, 382, 5cc, 52c, 5d4 | ee27a86a8f3304735c3141d84849d5b1a7f2713a | absent |
| KSJ3P010 | 112076 | 5ac, 5a8, 14, 240, 5b0, 382, 5c8, 52a, 5d0 | ff70d943f39bc28aafb965d91b66509dbeb10a07 | absent |
| KSJBI009 | 111c64 | 5f0, 5ec, 68, 288, 5f4, 3c8, 60c, 56d, 614 | 524ac58bee331f509419c95d2c6e34d6440ade9c | 46ca2475915e9edd8fc1c4eaee493586bf8f2d4f |
| KSJBP005 | 111c1c | 59c, 598, 14, 234, 5a0, 374, 5b8, 519, 5c0 | 54e61e6eaf4e76b147613784acd461c417565684 | 7b9646d1b48a65ab4c5f35a9ef3fb3bd4c7f6812 |
| KSJBP007 | 111c7a | 59c, 598, 14, 234, 5a0, 374, 5b8, 519, 5c0 | 75533dd76d3220d391537427d55fb602801342e5 | caf379013c0cf0efcd0896cb179b649ac81873fb |

Ancres des tables ASM : ADJMP002 11177E; ADJMP003 111870; KMJ7P003 112B9E; KMJ7V001 113540; KSJ3P008 11204C; KSJ3P010 111F2E; KSJBI009 111B1C; KSJBP005 111AD4; KSJBP007 111B32. Les cinq dernières utilisent aNunu+4 dans le dispatch.

Sept XF3 : correspondances des groupes à leurs adresses RAM projetées, 39 symboles communs aux sept descriptions. Ordre des lignes XF3 cohérent avec bit 0..7 pour les bits MAP/IAT/papillon/batterie, et low/high documentés dans le décodeur Mini. Corroboration partielle supplémentaire ADJMP003 ASM 1014B2 bset #1 sur 5B0, 10DCD6 bset #0 sur 513 et 10DCDE bset #0 sur 5B8. Les positions des autres symboles restent documentaires, pas une preuve matérielle de toutes les sémantiques. Les groupes génériques ai_fault_high_log/low_log non interprétés, et autres octets sans groupe qualifié restent bruts. KSJ3P008/010 sans XF3 : projection des adresses seulement, pas de labels hérités d'un autre firmware.

## Développement
Export mems_manager_mems2j_decode_firmware_faults @207, qui fournit données brutes, adresses, présence, symboles documentaires, masque décrit, état du bit et exactitude de longueur pour les neuf tables. Un firmware inconnu ou absent conserve le brut ; une réponse plus longue que 28 conserve le brut sans interprétation selon cette table. Une réponse courte conserve la présence des seuls octets disponibles. Aucun changement de l'ancien décodeur ni de son ABI, pour éviter de modifier silencieusement le contrat des clients. Nouvelle interface à privilégier pour les profils indépendamment établis. Aucun nouveau service ECU.

Tests ajoutés : 9 références × 29 longueurs × 8 bits, cas inconnus, absence et invalides. Non exécutés. Contrôle statique DEF : 203 anciens noms/ordinaux identiques, 204 uniques. Correction du garde source : quatre en-têtes ajoutés depuis lot 69 n'étaient pas inclus dans la liste exhaustive des déclarations ; intégrés maintenant. Aucun run ou compilation lancé manuellement. J09 avancé substantiellement, couverture physique et sémantiques non documentées restent à valider. L06 et ROM non déclarés clos.
