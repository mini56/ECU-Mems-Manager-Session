# ROVER-DAT-05 — DDBR2901 lecture des équipements MEMS 2J
17/12/2026. Suite du lot ROVER-DAT-04, registre 0c58d375954e25b30973363fafb0400a2d11e848. La carte 2901 est nouvelle dans le registre sous son ID complet ; 61/20 et les indicateurs ROM existaient déjà. CD0008 seulement.
## Preuve directe SML
part-0003.bin blob f864717f4b42e6a7e7f91f5bfad48838562eaf08, payload 48505524, taille7146. VEHFEATURES NOD 48505730, DAVP0059.EXE 48505756, PAR 48505890, texte 7 à 48505896 ; NCYLINDERS NOD 48506540 ; ASN 48506670, 22 affectations consécutives de 14 octets (indices destination 2,4,...44, sources 3,5,...45). VAR noms à 48509404 et suivants, 22 octets par entrée, index à partir de 1. Les noms et les affectations sont vérifiés ensemble et non déduits d'un simple voisinage de chaînes.
| Variable résultat DAVP0059 | Variable SML | Bit du long hôte après lecture (octet local 0 = faible) | Comparaison au décodeur actuel si ordre BE confirmé |
|---|---|---:|---|
| 0_0 | IOXS1FITTED | 0 | absent |
| 0_1 | IOXS2FITTED | 1 | feature_two_banks : distinction présence sonde/banc |
| 0_2 | IMILFITTED | 2 | feature_bay_warning : divergence |
| 0_3 | IAUTOGBFITTED | 3 | feature_automatic |
| 0_4 | IVVTSUPPORT | 4 | feature_vvc |
| 0_5 | IVISSUPPORT | 5 | feature_vis |
| 1_1 | IOILTMPSUPPORT | 9 | feature_oil_sensor |
| 1_2 | IFRTSUPPORT | 10 | feature_fuel_sensor |
| 1_3 | IAAIRTSUPPORT | 11 | feature_ambient_sensor |
| 1_4 | IFMASUPPORT | 12 | feature_full_adaptation ; signification FMA à confirmer |
| 1_5 | IEVAPSUPPORT | 13 | feature_purge |
| 1_6 | IEBAYFSUPPORT | 14 | feature_bay_fan |
| 2_0 | IACSUPPORT | 16 | feature_twin_speed_fan : divergence |
| 2_1 | IFANSUPPORT | 17 | feature_radiator_fan |
| 2_2 | IAUXFANSUPPORT | 18 | associé à bit16 sur les neuf ROMs selon code actuel |
| 2_3 | IRDSPDSUPPORT | 19 | feature_speed_sensor |
| 2_4 | IEGRSUPPORT | 20 | absent |
| 2_5 | IAMBPRSUPPORT | 21 | absent |
| 2_6 | IFLUSEDSUPPORT | 22 | absent ; interprétation fuel used candidate |
| 2_7 | ITEMPGSUPPORT | 23 | feature_pwm_gauge ; nuance support/commande PWM |
| 0_7 | IBIT7 | 7 | non projeté |
| 0_6 | IBIT6 | 6 | feature_six_cylinders |
ASN expressions 48506996 et 48507022 calculent 2*bit7+bit6. NCYLINDERS initialise INCYLINDERS à 4 (48507036) ; branches valeur 0 vers SETFLAGS (index6), 1 vers SIXCYLINDERS (index7), autre vers UNKNOWNCYLS (index8) selon table NTB 48509222–48509376. Ne pas traiter les combinaisons restantes comme un nombre de cylindres certain. SETFLAGS (48507706) mélange des copies de résultats et constantes d'initialisation, donc ses autres noms ne constituent pas des équipements lus.
## Chaîne exécutable et pilote
part-0006.bin d0589f2c86048792fbf70559f4aab6da26725b6c. DAVP0059 MZ109539459, NE+1024, code+2048 longueur20943, DS+24576. Table de dispatch code 0228 index7 -> 01D1, appel 0F40. 0F45 push 0x1019 (4121), fixup 0F4F DAXX0009!ECU_GETSCALEDVALUE. Si retour nul, 0F61–0FD7 : quatre octets locaux BP-26, index 0..3, chaque octet 8 masques croissants de 1 à 128, formate $iResults_%d_%d (DS:019B), publie via appel 0808. Aucun résultat fabriqué sur retour non nul dans cette boucle.
part-0002.bin f574d2f74834526d8fdeda66c43f703ea3c20bb2. DAVP0046 base ISO32397312. Table globale +47476 19 10 FD 00 : 4121 -> 253. Descripteur +38829 01 00 01 00 20 13 00 FF FF FF FF. Sélecteur 13 +35701 00 00 00 00 00 00 80 3F 00 00 80 3F 04 00 00 (facteur1, offset0, longueur4). Groupe 20 contient 01 FD 00 00 00 (un descripteur 253 à déplacement zéro) dans fenêtre +43740..43825. Cela confirme lecture de quatre octets du bloc 61/20. La transformation exacte de l'ordre des octets par le pilote de mise à l'échelle reste à relire avant de présenter la colonne bit hôte comme bit de trame prouvé.
## Code programme
fix/session398-workshop-finish : mems2jprotocol.h blob 5462b0423494eae55a1b2f26e1f3b5c4fae91926 3123–3154 lit le long BE et projette 18 indicateurs d'après les neuf ROMs ; bit16 n'est projeté que si bit18 concorde ; mems_structured_display.h 624090675a8a2ecf55f0e0ee3a9175b8af28f74d 59–77 les catalogue ; mems2jprotocol_test.cpp 0f3c7d7f3e787516e4c54aea4bc7c4a576a05a22 2260–2314 vérifie leur projection, non exécuté dans ce lot. Les tests existants ne prouvent pas l'équivalence des noms TestBook. Ne pas substituer des libellés historiques aux preuves firmware, notamment 2,16,18. Ne pas interpréter les bits 8,15,24–31 non utilisés par cette carte comme inutiles ; ni déduire la présence physique ou bloquer la connexion.
## Suite
Relire la conversion 4 octets de DAVP0046, rapprocher les bits divergents des affectations ROM existantes, puis ajouter les nouvelles données confirmées à la lecture existante et au catalogue sans nouveau trafic ni profil imposé. Pas d'ajout de champ incertain, pas de modification production/DLL/firmware/UI, aucun run ou essai matériel. Honda III écarté.

## Recoupement direct des neuf producteurs ROM — complément du 17/12/2026
Archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, dossier `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Les neuf ASM ont été relus du `clr.l d0` jusqu'au `move.l d0,(adresse).w`, avec correspondance kp_features_info dans sept XF3, homologie pour les deux KSJ3. Le masque fixe est le OU des ORI.L inconditionnels ; le masque variable commun est 000D0008 (bit 3, paire 16/18, bit 19). Ce sont des valeurs construites et non des captures véhicule.
| ROM | Début | Écriture | RAM | Masque fixe |
|---|---|---|---|---|
| ADJMP002 | 10D2D4 | 10D35E | 022C | 00822701 |
| ADJMP003 | 10D3DC | 10D466 | 022C | 00822701 |
| KMJ7P003 | 10E64C | 10E6D6 | 02AC | 0002A763 |
| KMJ7V001 | 10DADC | 10DB66 | 02B4 | 0002A763 |
| KSJ3P008 | 10D856 | 10D8E0 | 024C | 00026F15 |
| KSJ3P010 | 10D88A | 10D914 | 0244 | 00026F15 |
| KSJBI009 | 10D48E | 10D518 | 028C | 00022711 |
| KSJBP005 | 10D468 | 10D4F2 | 0238 | 00022711 |
| KSJBP007 | 10D48E | 10D518 | 0238 | 00022711 |

- Bit 0 constant à 1 dans les neuf, bit 1 à 1 seulement KMJ, bit 7 toujours 0 et bit 6 à 1 seulement KMJ : compatibles avec les noms SML IOXS1FITTED, IOXS2FITTED et le calcul du nombre de cylindres ; la constante bit 0 ne prouve pas une sonde réellement détectée.
- Bits 20/21/22 toujours à 0 dans les neuf producteurs : aucune confirmation positive ROM des nouvelles capacités EGR, pression atmosphérique ou IFLUSEDSUPPORT. Ne pas généraliser à d'autres ROM ni confondre avec l'existence des entrées analogiques ou DTC.
- Bit 2 fixé à 1 seulement dans KSJ3P008/010, en même temps que 11 et 14. Cette corrélation ne tranche pas MIL contre bay_warning. Bits 16 et 18 tous deux activés par le même BTST #0 ; aucune preuve de climatisation indépendante par bit16. Bit 23 fixe à 1 seulement ADJMP. Les noms TestBook restent distincts des noms historiques tant que la conversion du pilote et le sens des drapeaux ne sont pas établis.
- Priorité suivante : conversion 4121 dans DAVP0046, puis textes NSG/conditions d'utilisation des variables IMILFITTED et IACSUPPORT. Ne pas modifier les 18 projections existantes ou ajouter des champs d'équipement non prouvés. Aucun run, aucune modification DLL/UI/production.
