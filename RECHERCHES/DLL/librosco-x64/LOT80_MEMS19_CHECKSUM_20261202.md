# Lot 80 — CRC interne MEMS 1.9 essence
Base 89528d897c843be1955a7563de56ef1ceea1e663. AGENT.md relu. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Preuves ASM : KBHBG009 (fb54ca321b3c19b064f677fdc579e2906639f), 42EF–42FF initialise adresse et CRC 4B42; 8266–8279 effectue index octet XOR bas du CRC, décale le CRC et XOR table 3E28, 828F compare à ROM_9FFE; 82A1–82A7 réinitialise seed et adresse. Base paramètres 9400 (30B9), BIN 9420=6, 9422=2000, 9424=9FFE. Table lue en little endian : 0000 C0C1 C181 0140 C301 03C0 0280 C241 C601 06C0 0780 C741 0500 C5C1 C481 0440, polynôme réfléchi A001. CRC sur octets 2000..9FFD; mot stocké à 9FFE.
Autres ASM lus : KLH3G017 (838d7b1ca58185751594403aaaa34dd8a9549732), 837C–8397 table 3E90, 83A5 comparaison, 83B7–83BD seed 4B4C; TFHSV006 (cdd1f587155ff5e5714f1994211c5627e48fc583), 8A64–8A7F table 40DC, 8A8D comparaison, 8A9F–8AA5 seed 5446; FTST0152 (97754771fdb3c788b32dd00fe9169fec8a1614ae), 8640–865B table 3F6E, 8669 comparaison, 867B–8681 seed 4654; REGI1330 (8a145f84fe8b7c446e648e16afe58c74a0f3d29c), 885E–8879 table 3EE2, 8887 comparaison, 8899–889F seed 5245. La relation seed/premiers caractères est corroborée, pas imposée comme règle universelle.

Calcul réel indépendant sur 17 BIN .hex (données binaires, non Intel HEX); seed proposé à partir des deux premiers caractères du fichier, confirmé par le mot stocké pour 12/12 fichiers complets. Cinq fichiers de 32766 octets ne contiennent pas le mot attendu; calcul seul, pas de conclusion de validité.
| Référence | Blob | Taille | Seed | CRC calculé | Mot stocké |
|---|---|---:|---|---|---|
| FTST0152 | 60048ad937868dd932d15dd09ef616e75a136b74 | 32768 | 4654 | 46FD | 46FD |
| KBHBG009 | a59cb2a38f763d4434fa12a4a414001f2ef5afd1 | 32768 | 4B42 | CE23 | CE23 |
| KBHBG010 | da221c587b65fd6d781b1c196d4d4ec586029156 | 32768 | 4B42 | AEA7 | AEA7 |
| KBHBV001 | 5af5f50762aa23753dc398fd283954f88c03225b | 32766 | 4B42 | BB63 | absent |
| KBHBV002 | 461f0d4ed90f466945c0f5634ed670e7b9689630 | 32768 | 4B42 | 1A19 | 1A19 |
| KBHHG008 | e94761ae9fc21bead285057c15e23a4bf0e830b1 | 32766 | 4B42 | 3806 | absent |
| KFHHV002 | e15262bc5351ec71d57fc9d95005bc98549c7f4c | 32766 | 4B46 | 8B7B | absent |
| KLH3G017 | f2f695cefef16dbe6aaac39a83b2c7919992875c | 32768 | 4B4C | 4253 | 4253 |
| KLHBV002 | 7e37bcb8aeffa180ff112596b20a9a9cfa15ff78 | 32768 | 4B4C | 1D1B | 1D1B |
| KRHBG016 | 7e1420b134f4d69bd1a9a060750a0837c0207dc1 | 32768 | 4B52 | CC4A | CC4A |
| KTHBG013 | 26cfe6c34b3e9cb55128e27cc5308b7c206b465c | 32768 | 4B54 | D601 | D601 |
| REGI1330 | 5b70217116def8912e51497a46b5ece147e2c3dd | 32768 | 5245 | 5AC1 | 5AC1 |
| REGI1363 | 25fc83b624fcef89a68314574bb8ae91c55c9564 | 32768 | 5245 | 2123 | 2123 |
| REGI1406 | 827563179d0ac7dcd6f8746b0e6c9f01c63aff82 | 32768 | 5245 | 415B | 415B |
| TAHHV004 | 76a0870be664523a52d8532ca7145ab5ef6cd60f | 32766 | 5441 | 0CBB | absent |
| TFH7V004 | 8d0613496eee2041795a9a69c31c90e5d187820e | 32766 | 5446 | D4B8 | absent |
| TFHSV006 | 530defcecb19a91e7465ebef8455aead31ee3fff | 32768 | 5446 | 2E99 | 2E99 |

mems_manager_mems19_rom_checksum @211 : contrat explicite, seed choisi sur preuve indépendante, données de 32766 ou 32768 octets, présence mot stocké distincte de validité, aucune modification et aucun accès ECU. 11 assertions ajoutées, non exécutées. Vecteurs de calcul indépendants : 32766 zéros seed 4B42 -> 42E4, octets i modulo 256 seed 4654 -> 4F5C. 207 anciens exports identiques, 208 uniques, déclarations et contrôles ABI/PE mis à jour. Pas de nouveau fichier CMake nécessaire. Aucun changement de programme, workflow ni binaire ; [skip ci]. Pas de compilation ni lancement manuel.
Autres anciennes générations : sommes simples sur échantillons 1.3, 1.6 NA et Turbo non constantes ; recherche dans 6 ASM 1.3/1.6 de comparaisons ROM avec XOR voisin sans résultat probant. Ne pas appliquer le CRC 1.9 aux autres générations sans preuve. Q11 avancé 1.9/2J/3, encore incomplet 1.2/1.3/1.6 et validation; Mode 4 ROM et sélection banque ouverts.
