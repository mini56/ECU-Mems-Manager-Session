# MEMS 2J — durée restante au démarrage et gains transitoires
03/12/2026. Base 8c0321126423cdb128ebbf98e811f21d5cae58e3. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Sept XF3, section VOLATILE STORAGE : sf_pw_crkg_remain (SL/SD, ×0,001 ms), ts_mp_gain_fast (SW ×0,01), ts_mp_gain_med et ts_mp_gain_slow (SW ×0,001), ts_async_fine_gain (SW ×0,001 ms/deg). Neuf ASM : décrément 32 bits puis remise à zéro de la durée restante, quatre multiplications signées 16 bits et quatre écritures homologues des gains. Les deux KSJ3 n'ont pas de XF3 : unités homologues, à valider sur véhicule. Les gains sont des coefficients et non des pourcentages de correction.

| ROM | Durée RAM / décrément-écriture | Gains RAM (rapide, moyen, lent, asynchrone) | Instructions de multiplication | Instructions d'écriture |
|---|---|---|---|---|
| ADJMP002 | 0244 / 10F256 | 042A,042C,042E,0430 | 1111BC,1111FE,111240,11139E | 111480,111496,1114AC,1114BE |
| ADJMP003 | 0244 / 10F35E | 0434,0436,0438,043A | 1112AE,1112F0,111332,111490 | 111572,111588,11159E,1115B0 |
| KMJ7P003 | 02C4 / 110722 | 04D2,04D4,04D6,04D8 | 1125E0,112622,112664,1127C2 | 1128A4,1128BA,1128D0,1128E2 |
| KMJ7V001 | 02C8 / 111180 | 04D8,04DA,04DC,04DE | 112FA8,112FCE,112FF4,11310E | 1131F0,113206,11321C,11322E |
| KSJBI009 | 02A4 / 10F2BE | 0484,0486,0488,048A | 11111A,111140,111166,11128C | 11136E,111384,11139A,1113AC |
| KSJBP005 | 0250 / 10F298 | 0430,0432,0434,0436 | 1110F4,11111A,111140,11125A | 11133C,111352,111368,11137A |
| KSJBP007 | 0250 / 10F2BE | 0430,0432,0434,0436 | 111130,111156,11117C,1112A2 | 111384,11139A,1113B0,1113C2 |
| KSJ3P008 | 025C / 10F812 | 0440,0442,0444,0446 | 11166C,111692,1116B8,1117D2 | 1118B4,1118CA,1118E0,1118F2 |
| KSJ3P010 | 025C / 10F6BA | 043E,0440,0442,0444 | 11152C,111552,111578,11169E | 111780,111796,1117AC,1117BE |

Fenêtres de 16/32,28,10,2,30 octets : cinq requêtes, longueurs distinctes, maximum 32. 22 octets supplémentaires par cycle, dont 12 décodés et 10 intermédiaires bruts. Aucun changement de la voie 21, des cadrans, de la DLL ni des protections d'adresses absolues. Cinq champs ajoutés en fin de registre partagé (tableaux, Analyse, CSV, historique via mécanisme existant). Le compteur du prochain échantillon et les mots intermédiaires ne sont pas interprétés ici (échelle/usage non suffisamment établis). Les durées finales par cylindre ne sont pas ajoutées à cette étape. Tests sources: adresses des neuf variantes, tailles distinctes, facteurs, valeurs signées et brutes, réponse courte, identités inconnues. Pas de compilation ni test matériel.
