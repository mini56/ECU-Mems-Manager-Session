# Lot 79 — intégrité des régions MEMS3 essence EU3/EU4
Base b3d91cfb13d1fbc91abf8ed6bb68ac39312c57ee. AGENT.md relu. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Sources techniques : https://andrewrevill.co.uk/MEMS3ChecksumCalculations.htm (désassemblage des routines, firmware 0x110000–0x139FFF, marqueur +0x410, map 0x13C000–0x13FFFF, marqueur +0x12, somme big endian modulo 65536); https://andrewrevill.co.uk/MEMS3SupportNNN000830.htm (EU4 essence, firmware 0x110000–0x16FFFF, map 0x170000–0x177FFF, constante map C5A5). Le texte introductif du premier document contient une borne map incohérente (13CFFE); les paramètres ASM et le tableau mémoire établissent 13FFFF. Aucun accès de programmation utilisé.

Contrôle direct des fichiers BIN essence (octets décodés de base64, addition effective des mots). La somme normalisée = somme brute moins marqueur plus FFFF, modulo 65536. Tous les 12 fichiers EU4 de l'archive et 7 des 83 EU3 vérifiés dans ce passage. Les 7 EU3 font 172032 octets et les 12 EU4 393216. Aucun fichier diesel testé.

| Fichier | Blob | Marqueur | Somme brute | Normalisée |
|---|---|---|---|---|
| EU3/cs73p001.bin | 4541e0b8384ca6be750a888b2720acf63447311d | 5AA5 | 04FB | AA55 |
| EU3/dcatp001.bin | f537a6f41a6ba6e05e45a21be3a304364dd03826 | FFFF | AA55 | AA55 |
| EU3/dzrtp006.bin | 96291885b0ff76c8e492169cda41625b9d9133e7 | 5AA5 | 04FB | AA55 |
| EU3/klrei019.bin | 52925bdad0c9a801eca38358a1fa0074180942e7 | 5AA5 | 04FB | AA55 |
| EU3/klrhi018.bin | 0ef9f080ed67a6425069d7e6ed2f6fc09991d5ea | 5AA5 | 04FB | AA55 |
| EU3/ksr3p004.bin | e97393eced7ee129478f0adceff924916b610b64 | 5AA5 | 04FB | AA55 |
| EU3/kwrhp003.bin | 0e93ce1a4732ef552c72d29f87ec4e20ac70f372 | 5AA5 | 04FB | AA55 |
| EU4/dl43i032.bin | b3a5165d1e1d9e9e5e28b42018193f893e1e6218 | 5AA5 | 04FB | AA55 |
| EU4/dl43p014.bin | be5823e0f4737ddebbb644596603192c01d4dc03 | 5AA5 | 04FB | AA55 |
| EU4/ds43i003.bin | 376349c1447ec17fbae38ed7cbb1ba52bf7944f9 | 5AA5 | 04FB | AA55 |
| EU4/ds43i165.bin | 7f37ed102009af64e161082dd7d6508f2197b9e1 | 5AA5 | 04FB | AA55 |
| EU4/ds43p016.bin | 7e39ffaf80fb3ea2fd634736c92ebfc6c6001578 | 5AA5 | 04FB | AA55 |
| EU4/dw43i016.bin | 8d36e59b1843ad119e46603997d4d323949d0b8f | 5AA5 | 04FB | AA55 |
| EU4/hl43i003.bin | 4e8da77f5b116ed901f3d2d2db7c0616e8c39b16 | 5AA5 | 04FB | AA55 |
| EU4/kl43i001.bin | 10eb05bbbc944536cb54fa61c568a826a949c4d0 | 5AA5 | 04FB | AA55 |
| EU4/kl43i002.bin | 69652b44108c5d2efd9a7407e8b56ce2bc1c2d1f | 5AA5 | 04FB | AA55 |
| EU4/kl43p001.bin | 28e03f11c7eb9ed27e5464b4f07b3dc6925ba1b5 | 5AA5 | 04FB | AA55 |
| EU4/kl43p002.bin | 7e16e8270fefd46b2957553c6c1d309995abf770 | 5AA5 | 04FB | AA55 |
| EU4/kl4cp001.bin | e93ba188113e6a06be5f11831f23345dcd456b5a | 5AA5 | 04FB | AA55 |

mems_manager_mems3_region_checksum @210 : quatre contrats explicites, région complète exacte, somme brute/normalisée/attendue, mot de vérification, marqueur valide et conformité indépendante. Un marqueur 5AA5 seul ne prouve pas l'intégrité. Pas de modification des octets, pas de remplissage supposé des maps tronquées, pas de liste de références firmware, pas de déduction de disposition mémoire personnalisée. Cartographies EU3/EU4 : algorithme documentaire, pas d'image cartographique complète vérifiée dans ce lot ; offset marqueur EU4 repris du contrat général MEMS3, non vérifié sur une carte EU4 réelle. 40 assertions C ajoutées (4 régions x 10), non exécutées. 206 anciennes entrées DEF conservées, 207 noms et ordinaux uniques vérifiés statiquement. Déclarations, ABI et contrôles PE adaptés. CMake utilise déjà ces sources. Aucun changement de programme principal, de workflow, de binaire ou lancement manuel de run. Workflow DLL dédié limité au changement du fichier workflow, non modifié ; [skip ci].

Q11 avancé pour 2J et MEMS3, anciennes générations et accès ROM Mode 4 restent à qualifier. Les six propositions partielles historiques ne sont pas déclarées closes. Compilation et tests Windows requis avant toute validation finale.
