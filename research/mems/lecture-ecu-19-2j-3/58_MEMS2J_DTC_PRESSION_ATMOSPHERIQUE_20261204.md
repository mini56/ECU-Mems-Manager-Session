# MEMS 2J — DTC de pression atmosphérique (lot 58)

04/12/2026. Base aa9b1e2962849f103b792be7ded5fe59cf59adb9; AGENTS.md relu sur cette base. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM et sept XF3 examinés. Aucun accès matériel ni commande envoyée.

## Attribution du bit 9 des masques analogiques

La routine d'acquisition multiplexée (instructions exactes 100AB2–100AE2 dans les neuf ASM) calcule l'indice de voie d4, transmet cet indice à la comparaison des seuils (100ACE) puis à la conversion (100AD2). L'instruction 100ADC soustrait 1 à d4 et 100AE2 écrit le mot converti à base + 2*(d4-1). La routine de seuils calcule exactement le même indice d3 = d4-1, positionne ce bit dans le registre courant et dans le journal haut ou bas. Le bit 9 de ces mots longs big-endian correspond donc à la valeur convertie à base+0x12, désignée ai_ambient_pressure dans les sept XF3.

| ROM | Base acquisition | Pression atmosphérique base+12 hex | Ligne XF3 | Routine seuils | RAM bas/haut/courant |
|---|---|---|---|---|---|
| ADJMP002 | 0048 | 005A | 879 | 100E26 | 058C/0588/0014 |
| ADJMP003 | 0048 | 005A | 884 | 100E26 | 0594/0590/0014 |
| KMJ7P003 | 0050 | 0062 | 922 | 100E26 | 0660/065C/0014 |
| KMJ7V001 | 0050 | 0062 | 910 | 100E00 | 0668/0664/0014 |
| KSJBI009 | 009C | 00AE | 882 | 100E26 | 05F0/05EC/0068 |
| KSJBP005 | 0048 | 005A | 890 | 100E26 | 059C/0598/0014 |
| KSJBP007 | 0048 | 005A | 890 | 100E26 | 059C/0598/0014 |
| KSJ3P008 | 0048 | 005A | ASM homologue | 100E26 | 05B0/05AC/0014 |
| KSJ3P010 | 0048 | 005A | ASM homologue | 100E26 | 05AC/05A8/0014 |

Dans huit ROM : BSET courant/haut/bas à 100E38/100E3E/100E52, dans KMJ7V001 à 100E12/100E18/100E2C. Les descripteurs du lot 53 donnent 61/19 offsets 4/8/12 masque 02 : tension basse mémorisée, tension haute mémorisée, défaut analogique courant de pression atmosphérique. Ne pas assimiler ce défaut électrique à une pression physiquement trop basse ou trop haute; ne pas affirmer que tous les modèles possèdent un capteur physique indépendant. Les deux KSJ3 n'ont pas de XF3, l'attribution repose sur l'homologie du code.

## Capture et intégration

Trame de référence MKC104290 déjà conservée dans mems2jprotocol_test.cpp : 6119000042800000180000005a000000000000000000000000000000. Les deux bits précédemment non interprétés 4/02 et 12/02 sont désormais décodés. Le contrôle statique de la table donne neuf correspondances sur cette capture contre sept avant; aucun bit positionné ne reste inconnu dans CETTE trame, ce qui ne certifie pas tous les DTC possibles. Ajout de trois correspondances à decodeFaults (80 distinctes offset/masque, dont 77 dans le layout 28 octets). Aucun ancien libellé modifié. Pas de nouvelle lecture ni condition de firmware. Les tests de conservation des bits inconnus utilisent maintenant le bit 12/01 encore non interprété; les tests de capture vérifient les deux états réellement reçus, et l'absence du défaut haut dans cette capture. Test de chaque nouveau bit isolé, réponse partielle/complète. Contrôle statique des couples et de la capture effectué; tests C++ non exécutés. Aucun changement de DLL, disposition, workflow, commande active ou autre génération. Aucun run demandé. Traductions, validation visuelle/matérielle, non-régression globale et autres bits non attribués restent à contrôler.
