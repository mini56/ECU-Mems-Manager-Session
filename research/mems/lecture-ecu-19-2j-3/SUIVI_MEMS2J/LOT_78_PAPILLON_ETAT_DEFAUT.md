# Lot 78 — Papillon : état de défaut et seuils relatifs

04/12/2026. Base ad5f27277274b90e7748e61ef69c11fa973f38d2. AGENTS.md relu intégralement, REGISTRE.md, INDEX_PREUVES.md, README.md, DTC_INTEGRES.md consultés. Contrôle d'antériorité ciblé : rapports 10,11,12,35,36,39,41,53,55,61,63,73,76 et lot 77 (diff). Le lot 76 annonçait ms_thrt_slow_ctrl_sv comme piste ; l'inventaire DTC intègre déjà papillon bas/haut/présent aux offsets 5/9/13, masque 04. Les mesures d'angle, tension et synchronisation déjà exposées ne sont pas de nouvelles découvertes. Contrôle non exhaustif de tous les anciens fichiers du dépôt.

## Preuves sur neuf ROM

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 nomment ms_thrt_slow_ctrl_sv (0 inactif, 1 fermé, 2 ouvert, 3 potentiomètre défectueux). Neuf ASM présentent les mêmes transitions, y compris les deux KSJ3 sans XF3. Les paramètres de calibration sont des déplacements par rapport à a5, non des adresses RAM absolues.

| ROM | RAM état | RAM drapeau/masque | RAM défaut/masque | RAM seuil rapide bas (mot) | Cal. ouverture/fermeture | Instruction entrée état 3 / sortie vers 1 | Ligne ASM de MOVE.W 1388 |
|---|---|---|---|---|---|---|---|
| ADJMP002 | 051C | 0580/10 | 0017/04 | 0392 | 027C/027E | 10E2C6/10E342 | 25428 |
| ADJMP003 | 0526 | 058A/10 | 0017/04 | 039C | 0282/0284 | 10E3CE/10E44A | 25517 |
| KMJ7P003 | 05E6 | 0655/08 | 0017/04 | 043A | 02A4/02A6 | 10F63E/10F6BA | 27668 |
| KMJ7V001 | 05EE | 065D/10 | 0017/04 | 0442 | 02AC/02AE | 110100/11017C | 28921 |
| KSJBI009 | 0580 | 05E4/20 | 006B/04 | 03F0 | 027E/0280 | 10E442/10E4BE | 25695 |
| KSJBP005 | 052C | 0590/20 | 0017/04 | 039C | 027E/0280 | 10E41C/10E498 | 25605 |
| KSJBP007 | 052C | 0590/20 | 0017/04 | 039C | 027E/0280 | 10E442/10E4BE | 25630 |
| KSJ3P008 | 0540 | 05A4/20 | 0017/04 | 03AE | 0294/0296 | 10E996/10EA12 | 26368 |
| KSJ3P010 | 053E | 05A2/20 | 0017/04 | 03AA | 0292/0294 | 10E83E/10E8BA | 26160 |

XF3 lignes de référence état : 846,851,887,875,845,853,853 dans l'ordre des sept ROM nommées ci-dessus. ADJMP002 XF3 lignes 267–268 : seuils relatifs ms_thrt_slow_disd/enbi en volts x0,001 ; lignes 1058–1060 : tension traitée, référence fermée, seuil rapide bas. Les sept références fermées sont 05AC,05B4,0680,0688,0610,05BC,05BC. Les tensions traitées sont 02A8,02A8,0348,034C,0308,02B4,02B4.

ADJMP002 ASM 10E27A–10E36A, lignes 25397–25495. En état 1, bit de défaut analogique actif : positionne le drapeau ms_thrt_sw_slow, écrit 0x1388 (5000, soit 5 V selon l'unité XF3) dans ms_thrt_fst_low et passe à 3. En état 1, défaut absent : compare tension traitée à référence fermée + seuil d'ouverture; si tension supérieure ou égale, passe à 2 et initialise aussi le seuil rapide bas à 5000. Ce n'est pas une tension mesurée de remplacement. En état 2, défaut actif mène à 3; sinon retour à 1 si la tension traitée est strictement inférieure à référence + seuil de fermeture. En état 3, le défaut doit avoir disparu avant retour à 1 (comparaison fermeture) ou 2 (comparaison ouverture); dans la zone intermédiaire, état 3 conservé. Neuf chemins homologues observés.

Le drapeau d'ouverture lente est distinct du défaut électrique et est forcé actif en état 3 : il ne prouve alors pas une ouverture réelle du papillon. ADJMP002 XF3 flag_byte_34 0580 ligne 1916, bit 4 ms_thrt_sw_slow ligne 1921; les six autres XF3 associent le drapeau aux mêmes masques que les instructions du tableau. Ne pas le confondre avec ms_throttle_status, autre drapeau XF3. Ne pas assimiler l'état 3 persistant à un nouveau défaut électrique indépendant. Seuils effectifs et cadence inconnus.

## Export diagnostique

Neuf BIN décodés depuis base64, descripteur initial unique 00 06 00 0A suivi des dix longueurs 0002. Parcours des descripteurs jusqu'au marqueur FF : 87,87,91,88,91,91,91,88,91 champs (805 champs tous types). Bases ROM : 11177E,111870,112B9E,113540,111B1C,111AD4,111B32,11204C,111F2E. Recherche d'intersection des quatre zones du tableau (état, drapeau, défaut, seuil rapide bas sur deux octets) avec les champs directs dont longueur & C000 vaut zéro. Une intersection par ROM : défaut analogique, service 19, champ base 0014 longueur 4 (0068 pour KSJBI009). Le lot 53 établit ce bloc courant à offset 10 de 61/19; le quatrième octet, offset 13, masque 04, est déjà décodé. Aucun export direct des trois autres zones (27 sur neuf ROM). Lecture mémoire 23/63 ciblée candidate, non testée ; copie indirecte possible. Conserver les protections d'adresses RAM, ne jamais restreindre le fonctionnement commun en l'absence de carte mémoire.

Neuf ASM, neuf BIN et sept XF3 examinés. Aucun nouveau DTC intégré, compteur 81 (inventaire antérieur, non recompilé). Nouveauté : état de stratégie papillon, conséquences sur détection d'ouverture lente et récupération, sans double comptage. Suite : cr_miss_tth_valid_failed_sig et ms_failed_start (pistes du lot 76), sans refaire la synchronisation historique du lot 61. Aucun changement de programme, DLL, affichage, test ni workflow. Aucun envoi ECU, aucun run manuel ni validation compilée ou matérielle.
