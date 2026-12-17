# ROVER.DAT — validation globale des adresses candidates de ROVER.IDX
17 décembre 2026. Reprise ciblée après relecture de ISO0008/SUIVI_ANALYSE.md (blob a3f4d2cc4347c8ddbfd6d99b7546457cb327ecca), notamment la correction du lot 121 et le lot 159. Pas de nouveau balayage firmware.

Sources : ISO0008/part-0002.bin à part-0010.bin (20 000 000 octets chacun), arbre main complet. ROVER.DAT commence à 38 471 680, longueur 147 667 300, fin exclusive 186 138 980. ROVER.IDX principal commence à 186 945 536, longueur 5 820 416, dans part-0010 (blob 8ed71e6d0861561332570c460dbfc6e0ffaac50c). Fragments lus en base64 et décodés en mémoire. Aucun SHA256 global ISO recalculé.

Méthode reproductible (offsets relatifs IDX, LE32 u(p)) : chercher les motifs ASCII [A-Z0-9_]{1,8}\.[A-Z0-9]{2,3}\x00 ; 60 654 occurrences brutes. Pour chaque début de nom p, tester v=u(p-9), u(p-10), 130 <= v < 147667300. Retenir v si (octet p-5 vaut 0x63/0x64 et v=u(p-4)) OU (octet p-4 vaut 0x63/0x64 et v>>>8=u(p-4)>>>8). Dédupliquer les candidats par référence. Vérification indépendante : comparer le nom à ISO[38471680+v+6], sans franchir une limite de fragment. Ce filtre n'est pas un décodeur complet de l'index. Le rapprochement valide le nom, pas la longueur, le contenu ou la fonction.

| Fragment | Références candidates | Noms confirmés | Adresses distinctes confirmées |
|---|---:|---:|---:|
| 2 | 178 | 177 | 142 |
| 3 | 2318 | 2310 | 1909 |
| 4 | 2614 | 2604 | 2227 |
| 5 | 3728 | 3718 | 3258 |
| 6 | 2018 | 2017 | 1823 |
| 7 | 1135 | 1135 | 1070 |
| 8 | 628 | 628 | 586 |
| 9 | 316 | 316 | 294 |
| 10 | 323 | 323 | 306 |
| Total | 13258 | 13228 | 11615 |

30 références candidates non confirmées. Exemples IDX p/nom/v : 964267 DDCC0095.SS 1311732 ; 294570 DDAF1020.SS 12770913 ; 279210 DDBJ5501.SS 30488554 ; 93866 DDDB0002.NSG 41644092 ; 104125 DDBE8005.NSG 63509165. Ne pas traiter les adresses erronées comme preuves.

En-tête archive : RIFF taille 0x7A, type key ; trois sous-entrées nommées DFN, TITLE, LINK ; premier enregistrement candidat à +130, nom DDAQ0000.SS à +136, signature SMA et Hewlett-Packard SML Version 5.00m. LE32 +130 = 3684, mais la tentative de suivre directement ce champ (avec ajustements 0,2,4,6,8) n'aboutit pas à un en-tête valide suivant : ne pas considérer ce champ comme longueur totale démontrée.

Suite : résoudre les 30 discordances, décoder formes abrégées et autres index, caractériser limites et longueurs des enregistrements à partir des adresses confirmées, produire catalogue exploitable et rapprocher des fonctions déjà intégrées. Les 11615 adresses ne prouvent ni l'exhaustivité de l'archive ni l'analyse de leur contenu. Honda III hors priorité. Aucun code de production, DLL, UI ou workflow modifié ; aucune nouvelle commande ECU, aucun déclenchement CI demandé, aucune compilation ou validation matérielle.
