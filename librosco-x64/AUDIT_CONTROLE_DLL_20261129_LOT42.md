# Lot 42 — intégrité des trames

Base 50ceace93ef4ab43399834b302ef60949bf9a19d. Test codec_bitflip_test.c (blob afc6436262e25fd862b94a908fadac2d1328d64a), ajouté au CTest par bc96fe4aadb85e8aade3e36c5c03f8204d119256.

Exécution locale confirmée : CODEC_BITFLIP_PASS: 2J=310272 MEMS3=328704 RC5=265856 total=904832 checks=1550944. Cinq fonctions extraites du catalogue de production (blob 813849e5638145520dbdb794fcfe418938e7bea8, FNV-1a des corps 317261229, longueur 2819). Tests des trames valides, corruption d'un seul bit, conservation du tampon de sortie en cas d'erreur 2J/3. Ce test ne prouve pas la détection de toutes les corruptions multiples (sommes et XOR ne le permettent pas), ni la robustesse du transport série. Le banc CTest complet n'a pas été exécuté sous Windows. Aucun changement de production, aucun changement de Manager ni de workflow, aucun run déclenché volontairement.
