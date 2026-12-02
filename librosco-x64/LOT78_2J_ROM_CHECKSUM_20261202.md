# Lot 78 — checksum interne ROM MEMS 2J, lecture seule
Base f022b782745a45e9b8c51e3b10572afa903817e0. AGENT.md relu. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Preuves directes
ADJMP002 ASM blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb, 103656–103694 : initialise A0 à 100000h, D0.w à zéro, D1.l à 1FFFFh puis décale d'un bit, boucle DBF sur 65536 mots (ADD.W (A0)+,D0), compare à AA55h, positionne un indicateur RAM si différent. Le compteur supérieur est zéro au premier passage et négatif au suivant. Somme big-endian modulo 65536 sur 131072 octets. Vérification des neuf BIN par recherche de la séquence machine complète jusqu'à la comparaison et la branche; les octets de l'adresse RAM du défaut diffèrent.

| Référence | Blob BIN | Adresse routine | Octets fichier | Somme du fichier partiel |
|---|---|---:|---:|---:|
| ADJMP002 | 3c642b22c1bda885440c5e9f96f43a279abf29f0 | 103656 | 83456 | F7FD |
| ADJMP003 | dd5d2a5f37b3f5996a257f121df5f372c8fc9832 | 103656 | 83712 | BF2C |
| KMJ7P003 | c55c61fb17fae54f3d6b140f2bc714d49ca9bc9f | 10498C | 89088 | A192 |
| KMJ7V001 | 1a990e2fdb1fd1f068baca3bf5e2869e69f0e49c | 104A98 | 88064 | ABF1 |
| KSJ3P008 | ee27a86a8f3304735c3141d84849d5b1a7f2713a | 10369C | 85248 | 8EED |
| KSJ3P010 | ff70d943f39bc28aafb965d91b66509dbeb10a07 | 103658 | 85504 | 39A1 |
| KSJBI009 | 524ac58bee331f509419c95d2c6e34d6440ade9c | 103658 | 86784 | 3414 |
| KSJBP005 | 54e61e6eaf4e76b147613784acd461c417565684 | 103646 | 84480 | E044 |
| KSJBP007 | 75533dd76d3220d391537427d55fb602801342e5 | 103658 | 84480 | 3894 |

Séquence commune (hex, du chargement adresse à la branche de comparaison) : 207c001000004240223c0001ffffe289240148420c4200006d1611fc0055fa2711fc00aafa27d05851c9fffc534260e40c40aa556708.
Les neuf fichiers archivés ne couvrent pas la ROM complète; leurs sommes partielles ne démontrent ni corruption ni validité et aucun remplissage supposé n'a été appliqué. Corroboration documentaire externe : https://andrewrevill.co.uk/MEMSMapperEU2.htm (checksum ROM entière). Ne pas transposer les algorithmes MEMS3 ou diesel.

## Code
mems_manager_mems2j_rom_checksum @209 calcule hors ligne la somme d'une image intégrale de taille exacte et distingue calcul réussi et conformité à AA55. Aucun filtre de référence firmware. L'appelant établit indépendamment famille, plage et présence de toutes les données (notamment lecture intégrale lot 76). Aucun accès ECU, remplissage, correction ou écriture de ROM. Déclarations, DEF, ABI, contrôles et tests existants mis à jour. 11 contrôles C ajoutés, non exécutés : taille, pointeurs, somme nulle, endian, dernière position, débordement modulo, corruption. Comparaison statique réellement effectuée : 205 entrées antérieures inchangées, 206 noms et ordinaux uniques. CMake utilise déjà firmware_analysis.c et son selftest. Aucun changement de programme principal, de workflow ou de binaire. Workflow dédié vérifié : déclenchement push limité à son propre fichier, non modifié ; commit [skip ci]. L'inspection exhaustive des autres workflows n'a pas abouti (limite d'appels). Aucun lancement manuel de run.
Q11 avancé pour 2J uniquement, validation d'une image complète réelle et compilation encore requises. Autres familles, Mode 4 ROM et sélection banque Q04 restent ouverts.
