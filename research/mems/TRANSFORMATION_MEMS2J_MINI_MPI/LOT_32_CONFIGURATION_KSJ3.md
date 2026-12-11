# Lot 32 — Configuration analogique KSJ3P008 et KSJ3P010
11/12/2026. Suite lot 31. Sources statiques : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/ksj3p008.asm et ksj3p010.asm ; comparaison ADJMP002, KSJBP007 et résultats lot 31. Pas de XF3 pour les deux KSJ3 dans cette archive.

## Tables retrouvées par homologie de code
Offsets hex relatifs A5, pas des adresses absolues.
| Firmware | backup | lower | upper | divisor | mult | offset |
|---|---|---|---|---|---|---|
| ADJMP002 | 03B4 | 03F4 | 0434 | 0474 | 04B4 | 04F4 |
| ADJMP003 | 03BA | 03FA | 043A | 047A | 04BA | 04FA |
| KSJBP005/007 | 03B8 | 03F8 | 0438 | 0478 | 04B8 | 04F8 |
| KSJ3P008 | 03CE | 040E | 044E | 048E | 04CE | 050E |
| KSJ3P010 | 03CC | 040C | 044C | 048C | 04CC | 050C |
Les quatre premières lignes firmware du lot 31 sont rappelées seulement pour comparaison. Pour KSJ3 : routine 100E26, lecture limite haute 100E2E, limite basse 100E48, index d4-1, comparaison signée et pose des bits. Historiques haut/bas RAM 05AC/05B0 (008), 05A8/05AC (010). État courant à RAM 0014. Conversion linéaire 100F0A–100F22 : multiplication 100F10, division 100F16, addition 100F1C. Valeurs de secours : références 105D42/105D98 (008), 105D16/105D6C (010), sélection index 11 et 14 selon bits de défaut, homologues à 105B30/105B86 ADJMP002. Les espacements de 0x40 sont compatibles avec des blocs de 32 mots ; taille et signification des tables KSJ3 établies par homologie, non par XF3 d'origine. Ne pas traiter les six tableaux comme des valeurs réelles extraites.

## MAP
100B16 lit la liste des canaux (A5+03B6 pour 008, +03B4 pour 010) ; 100B20 lit la valeur ADC. Canal 1 détecté à 100B24 ; valeurs brutes min/max RAM 0086/0088 converties par la routine 100E64, enregistrées en RAM 006E/0070 ; écart en 0072 (100B52–56). Sélection de l'échantillon MAP RAM 0074 selon bit 0 de 023C (KSJ3) ou lecture ADC. Contrôle limites 100B78 puis conversion 100B7C puis résultat en RAM 0048+2*(canal-1) à 100B8C. MAP utilise index 0 du multiplicateur/diviseur/décalage, comme Mini. Preuve de chemin logiciel homologue, pas preuve de même coefficient électrique, même ADC physique ni même valeur de production.

## Equipements
| Paramètre homologue | KSJ3P008 | KSJ3P010 |
|---|---|---|
| Nombre canaux multiplexés | 0082 | 0082 |
| Configuration ventilateur | 0108 | 0104 |
| Configuration capteur vitesse | 027C | 027A |
Multiplexage : 100A74, borne de boucle et remise à zéro identiques. Ventilateurs : 1068DA (008), 10690E (010) ; comparaison à 1, bascule drapeau et état 3, homologues au lot 31. Vitesse : 10E210 (008), 10E0B8 (010), test 0 et état 2 homologues ; sens complet des valeurs non redémontré pour KSJ3. Ne pas supposer l'existence physique des sorties sur chaque référence.

## Limites et prochaine recherche
Les images MM2 complètes ne sont pas présentes dans le dossier GitHub ; elles n'ont pas été réacquises dans ce lot (blocage du lot 31). Valeurs usine du MAP, des 192 mots et des équipements toujours non comparées. Référence MKC104001/KSJ3P010 selon index Revill documenté au lot 31. Le lot 32 étend les mécanismes analogiques à 6/6 firmwares ; ne démontre pas une conversion opérationnelle, une écriture permanente, ou l'identité des cartes. Lot 33 : cibler la structure de calibration KSJ3 propre au mécanisme VVC et à l'absence de VVC Mini ; vérifier l'existence d'une condition de sélection de la stratégie VVC ou d'un chemin spécifique au code, plutôt que répéter les recherches MAP. Si les MM2 redeviennent disponibles, extraire d'abord les valeurs de production et séparer NOSELECT. Aucune commande ECU, modification de programme, DLL, affichage, aucun run.
