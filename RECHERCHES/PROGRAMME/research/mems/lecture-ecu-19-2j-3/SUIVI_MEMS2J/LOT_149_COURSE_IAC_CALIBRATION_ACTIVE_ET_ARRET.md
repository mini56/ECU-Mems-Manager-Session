# Lot 149 — limites IAC réellement appliquées et clôture des pistes 32

05/12/2026. Base 839da4b85465f4349bd011b277d0613cc1937f86. AGENTS.md, registre, index, lots 48, 50, 126–128, 137–140, 147–148 et 87 consultés. Ordre utilisateur : terminer les recherches avant de préparer l'intégration. Ce lot est strictement documentaire. Sources ASM et BIN complets, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Résultat nouveau : saturation de la position et de la vitesse après sélection

Les neuf désassemblages montrent une routine située après le sélecteur normal/forcé/verrouillé, appelée dans l'état sans recalage de l'automate de référence. Elle lit la position sélectionnée signée, la compare au mot de calibration signé, puis impose une borne basse de zéro avant de stocker la demande de déplacement. Elle effectue la même opération pour la vitesse. Ainsi, dans ce chemin, position demandée = max(0,min(position sélectionnée,calibration de course)). Vitesse demandée = max(0,min(vitesse sélectionnée,calibration de vitesse)). Les étapes de recalage utilisent d'autres consignes et ne sont pas couvertes par cette formule. Ce résultat complète et rectifie la lacune du lot 148 : les copies précédentes ne saturent pas, mais cette routine aval applique bien une limite propre à la calibration, distincte des limites dynamiques de ralenti.

| ROM | Routine | Offset course / vitesse (a5) | Position sélectionnée / demandée RAM | Pointeur actif RAM (lot 137) |
|---|---|---|---|---|
| ADJMP002 | 1051E4 | 0022 / 0018 | 00CC / 00E8 | 0028 |
| ADJMP003 | 1051E4 | 0022 / 0018 | 00CC / 00E8 | 0028 |
| KMJ7P003 | 1066F6 | 0026 / 001C | 00E8 / 0104 | 0030 |
| KMJ7V001 | 1067EA | 0026 / 001C | 00E8 / 0104 | 0030 |
| KSJBI009 | 1053CA | 0026 / 001C | 011E / 013A | 007C |
| KSJBP005 | 1053A6 | 0026 / 001C | 00CC / 00E8 | 0028 |
| KSJBP007 | 1053CA | 0026 / 001C | 00CC / 00E8 | 0028 |
| KSJ3P008 | 1053F6 | 0026 / 001C | 00CC / 00E8 | 0028 |
| KSJ3P010 | 1053CA | 0026 / 001C | 00CC / 00E8 | 0028 |

La calibration de course est également soustraite à la position courante lors du calcul de la première cible de recalage (ADJMP002 1051AE, KMJ7V001 1067B4, KSJ3P008 1053C0), corroborant son rôle. Position en demi-pas (lot 110), vitesse en pas/s d'après les XF3. La limite est une course logicielle calibrée, non une mesure de butée mécanique, ni une garantie de montage correct.

## Découverte sans nom firmware

Scan effectif des neuf BIN à tous les offsets pairs, motif de 54 octets :
`32 2d 00 ?? 30 38 ?? ?? b2 40 6c 02 30 01 0c 40 00 00 6c 02 42 40 31 c0 ?? ?? 32 2d 00 ?? 30 38 ?? ?? b2 40 6c 02 30 01 0c 40 00 00 6c 02 42 40 31 c0 ?? ?? 4e 75`.
Une seule occurrence par BIN, aux neuf adresses du tableau. Extraire offsets de calibration à +2/+28, positions à +6/+24 et vitesses à +32/+50. Les deux positions et vitesses sont des mots consécutifs (adresse vitesse = position +2). La signature a été construite sur ces neuf images : aucun dixième firmware indépendant ne valide son universalité. Le pointeur actif peut être retrouvé par les motifs B/C du lot 138, avec contrôle du lien sémantique et des plages. Le service 23 permet la lecture de ce pointeur RAM puis des deux mots de calibration à adresse 24 bits (plage prouvée 100000–11FFFF, lot 137). Ne pas utiliser une base par défaut comme base active; contrôler la stabilité du pointeur et la corrélation des réponses. Aucun scan automatique du calculateur proposé, aucune écriture. Les valeurs de calibration réelles ne sont pas présentes dans les neuf BIN de code archivés; la recherche ciblée des MM2 MKC104290/MKC104292 dans les fichiers accessibles n'a renvoyé aucun résultat. Le lot 87 atteste leur analyse antérieure, pas leur disponibilité actuelle. Les valeurs actives restent à mesurer.

## Arrêt individuel : fermeture de la piste du service 32

KMJ7V001 10DF48–10DF82 et KSJ3P008 10C95E–10C998 : le service 32 ne traite que les sélecteurs C3 et C4, avec effacement des bits 64D.4/64F.0 ou 594.6/596.1. Ces bits sont les deux états également effacés par le nettoyage global (KM 10E088/10E08E, KS 10CA9E/10CAA4). Aucun appel du helper IAC ni effacement de la demande interne ou du masque B2 sur les branches 32. Cette voie ne constitue donc pas une solution d'arrêt individuel du pas-à-pas. Les autres sélecteurs suivent le chemin d'erreur. Pas d'essai de commande.

Conclusion : sept répartiteurs à tables ont un chemin individuel de libération établi (lot 50); les deux répartiteurs directs conservent la dépendance au registre d6 hérité, le format court n'efface que le masque (lot 126). Le service 31 n'a pas fourni d'alternative prouvée (lot 147), et 32 ne convient pas. La libération globale par changement de session existe sur neuf ROM (lot 127), mais reste une opération différente, avec effet sur d'autres états. Elle ne doit pas être appelée arrêt individuel. Aucune preuve nouvelle de libération individuelle universelle. La course logique est désormais localisée sur neuf variantes, sa valeur active et sa correspondance mécanique doivent encore être vérifiées. Ne pas imposer arbitrairement 180 ou 999 pas, ni autoriser/refuser une fonction commune par nom de firmware. Les retours de contrôle des lots 147–148 permettent de constater la libération logique si la carte est démontrée, pas de la provoquer.

## Limites et statut

Recherche statique seulement. Aucun code de production, test, bouton, DLL, affichage ni workflow modifié; aucune compilation, aucun run, aucun échange ECU. Le chantier d'arrêt individuel n'est pas déclaré terminé. Pour lever la lacune restante, il faut une preuve d'exécution de la libération sur les deux répartiteurs directs ou une autre voie individuelle démontrée, ainsi que des valeurs de course calibrées effectivement lues et une qualification matérielle. Ne pas reproduire les scans négatifs sans nouvelle piste.
