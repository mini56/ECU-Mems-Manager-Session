# Lot 70 — lecture hors ligne et en-têtes PETA — 1 décembre 2026

Base DLL 3be2779c117b48e0a3aad8c8e22872b3bc0a8917, archive de référence ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Sources lues en base64, tailles concordantes : OCLIP000.xf1 (1.6 NA), TAH7V000.xf1 (1.9), dzrtp006.xf1 (3 EU3), ACNMP001.xf3 (1.6 NA), TBP7F015.xf3 (1.9), ksjbp005.xf3 (2J), klrhi013.xf3 (3 EU3), kl43p001.xf3 (3 EU4). EKDMF000.hex (23550 octets) et KBHBV001.hex (32766 octets) sont binaires, et non Intel HEX texte. Les 4 ROM 1.6 Turbo brutes ont été lues au lot 69. L'en-tête XF3 peut contenir un nom sans ID numérique (MEMS3), ou un ID avec nom placeholder (2J). Les tailles XF1 de tune observées sont décimales; XF3 en hexadécimal. Les champs sont décrits comme métadonnées PETA, pas comme une cartographie ROM prouvée.

6 exports @186–191 :
- mems_manager_firmware_read_file
- mems_manager_firmware_sha256
- mems_manager_firmware_identify_bytes
- mems_manager_firmware_compare_bytes
- mems_manager_firmware_parse_xf1
- mems_manager_firmware_parse_xf3

Lecture de fichier Windows Unicode en mode rb, limite 64 MiB et sortie transactionnelle. SHA-256 via BCrypt Windows; comparaison exacte octet par octet; identification par taille et empreinte dans le catalogue. En-têtes XF1/XF3 : analyse bornée, champs présents, identités optionnelles, rejet de valeurs malformées, aucune commande ECU. Pas de décodage des tables de paramètres ni de l'image Intel HEX textuelle dans ce lot. Pas de sélection de banque ni de lecture ROM sur calculateur; pas de checksum constructeur inventé.

Contrôles source réalisés : 182 anciens noms et ordinaux identiques, 188 noms uniques, 6 nouvelles déclarations/définitions et listes de garde ABI correspondantes. CMake et tests PE/DEF/ABI adaptés, 1 nouveau CTest avec vecteurs SHA-256 et extraits d'en-têtes. Tests C écrits mais pas exécutés, pas de compilation DLL Windows, pas d'essai matériel. Dernier binaire historique : 151 exports. Aucun changement du logiciel principal, setup ou workflow. Commit avec [skip ci].
