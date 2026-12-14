# Lot 22 — Analyse binaire des MM2 fournis
10/12/2026. Source : ZIPMM2.zip transmis par l'utilisateur, 13 fichiers MM2 lisibles de 131744 ou 131756 octets. Les premiers 131072 octets sont analysés comme image ROM, base 0x100000 : vecteurs cohérents, identifiants présents aux offsets déterminés par ASM. Les suffixes MM2 ne sont pas interprétés. 8 images distinctes par SHA256 des premiers 131072 octets.
| Firmware | Base fichier | Taille bloc (mot BE) | Identifiant 1 | Identifiant 2 | NOSELECT offset | Cylindrée sélectionnable (cc) |
|---|---|---|---|---|---|---|
| adjmp002 | 14600 | 1de0 | adhme002 | — | 16400 | 1275 |
| adjmp003 | 14700 | 1e7e | adhme005 | — | 16600 | 1275 |
| ksj3p008 | 14d00 | 1da8 | ksh3e005 | — | 16b00 | non extraite |
| ksj3p010 | 14e00 | 1da6 | ksh3e007 | — | 16c00 | non extraite |
| ksjbp005 | 14a00 | 1d92 | ksh8e005 | kshbe005 | 18600 | 1797/1797 |
| ksjbp007 | 14a00 | 1d92 | ksh8e008 | kshbe008 | 18600 | 1797/1797 |
| kmj7p003 | 15c00 | 1e78 | knh7e012 | kph7e012 | 19900 | 2497/2497 |
Les identifiants ASCII sont à base+2 ; le deuxième bloc est à base+taille du premier, et l'identifiant à +2 de ce bloc. Pour les fichiers à une cartographie, la zone avant NOSELECT après le premier bloc est du remplissage au début, pas un deuxième identifiant. Les offsets cylindrée proviennent des XF3 (lots 9–12). NOSELECT contient 2497 aux offsets cylindrée connus dans les cinq firmwares disposant des XF3 étudiés ici. Cette valeur ne prouve pas une compatibilité moteur de secours. Les deux KSJ3 n'ont pas de XF3 fourni ; ne pas inventer l'offset de cylindrée. KMJ7V001 et KSJBI009 absents du ZIP.
Groupes ROM identiques : Mini MKC104290/291 ; MGF MKC104000/104001 et Lotus standard ; Rover 200 Coupé/Vi ; Rover 825 MKC103990/991. Lotus Kumschick distincte. Aucune calibration ADHME002/005 dans les zones sélectionnables identifiées des ROM non Mini du ZIP. Une simple sélection d'une calibration Mini préexistante ne permet donc pas la conversion de ces images non-Mini. Pas de conclusion universelle sur d'autres ROM. Prochaine recherche : comparer les différences du code moteur et les paramètres de calibration, déterminer le sélecteur persistant et la faisabilité de transfert sans modification matérielle.
## Empreintes SHA256 des images ROM
- Lotus Kumschick : 196b07054e92fd5a4d8c9411baf9e07d259675e444da16e466ae164d8ea9dadd
- Lotus standard / MGF KSJ3P010 : 2cd2e24bf5e6844f56862759e9ca84da8f7e51451df50a14788368d7960e0630
- KSJ3P008 : 36ae1a761da6d4ef2d761adde80ab2ad6987fd3cc56b3fb06fd7a0b734383bbc
- KSJBP005 : 89a7f851b6f633a5a91d38356781cfd6890e4356758070a99a7784a49aff90f8
- KSJBP007 : 8cb51e16b1ca6bfc040ca7acd2e29f3c051f918c6915c44ab0017edc113e9b0f
- KMJ7P003 : 0bd937eda98a72ea471a53abc8495291d88f1f1f0eb1487fca55aeb35d78200a
- ADJMP002 : 969bfb7a2f310a49ce1022080e07000e94bf93b01e75407540009bf99724abe5
- ADJMP003 : 214eabae807f068e69e9b78e90ffc12770655311edef97a7722e907658734baf
Aucune modification de code/DLL, aucun essai ECU, aucun run. ZIP non importé dans le dépôt ; résultats et empreintes seuls archivés.
