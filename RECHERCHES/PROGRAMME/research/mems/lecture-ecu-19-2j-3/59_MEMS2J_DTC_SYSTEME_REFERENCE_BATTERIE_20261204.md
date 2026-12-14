# MEMS 2J — DTC système et référence de correction de tension batterie (lot 59)

04/12/2026. Base 60dc0de2061cfe5dcbc915bdb6a87dd20437d0f5; AGENTS.md relu sur cette base. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM examinés; aucun envoi ECU.

## Voie analogique 8 : défaut courant manquant

Dans huit ASM, la boucle 100DF6–100E24 acquiert les indices d7=0 à 8; d4=d7+1 est transmis à la routine de seuils 100E26 (appel 100E0A) puis à la conversion 100E64. Le résultat est rangé à base + 2*(d4-1), instruction 100E1C. KMJ7V001 possède le même chemin à 100DD0–100DFE, appel des seuils 100DE4 et rangement 100DF6. La routine de seuils soustrait également 1 à d4 et positionne le bit correspondant des masques long bas/haut et courant (lot 58). Le bit 8 est donc celui de la neuvième voie, à base+0x10. Les neuf routines de traitement batterie emploient précisément ce mot comme diviseur dans le calcul (5000*1000 / mot)* acquisition batterie /1000.

| ROM | Base analogique | Mot de correction | DIVS | MULS acquisition batterie |
|---|---|---|---|---|
| ADJMP002 | 0048 | 0058 | 105ADE | 105AE4 |
| ADJMP003 | 0048 | 0058 | 105ADE | 105AE4 |
| KMJ7P003 | 0050 | 0060 | 106A0A | 106A10 |
| KMJ7V001 | 0050 | 0060 | 106AFE | 106B04 |
| KSJBI009 | 009C | 00AC | 105CC4 | 105CCA |
| KSJBP005 | 0048 | 0058 | 105CA0 | 105CA6 |
| KSJBP007 | 0048 | 0058 | 105CC4 | 105CCA |
| KSJ3P008 | 0048 | 0058 | 105CF0 | 105CF6 |
| KSJ3P010 | 0048 | 0058 | 105CC4 | 105CCA |

Les descripteurs du lot 53 et le même indice de bit donnent offsets 4/8/12 masque 01. Les deux premières correspondances historiques portent déjà le libellé Système. La troisième manquait. Ajout du libellé « Système : présent » en cohérence avec les deux libellés existants; aucun renommage. La fonction du mot de correction est démontrée, pas le composant physique exact ni un éventuel défaut interne de référence 5 V.

## Autres registres

Recherche des écritures directes BSET dans les neuf ASM sur les blocs 14–27. Pour le second groupe de capteurs (offset 23 et historique 25), les bits 0,2,3 ont des écritures directes homologues déjà couvertes par les libellés existants; le bit 1 n'a pas été retrouvé par ce mode de recherche. Cela ne démontre ni son inutilisation ni son attribution historique à l'air d'admission. Les écritures indirectes et par masque restent à étudier. Les quatre entrées de commande restent sans attribution physique. Aucun nouveau libellé non démontré.

## Intégration

81 correspondances distinctes offset/masque, dont 78 dans le layout 28 octets. Vérification statique des couples et de la capture antérieure (neuf indications inchangées). Tests ajoutés : bit courant isolé, trame partielle/complète, trois états indépendants et conservation d'un bit inconnu (11/02). Aucune nouvelle commande ni condition de firmware. Les autres générations, DLL, disposition, workflows et anciens libellés sont inchangés. Tests C++ non exécutés; traductions, validation visuelle/matérielle, non-régression globale et autres registres restant à contrôler. Pas de run demandé, [skip ci].
