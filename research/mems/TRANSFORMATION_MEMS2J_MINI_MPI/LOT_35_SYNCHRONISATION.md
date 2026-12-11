# Lot 35 — Synchronisation configurable, ralenti Mini, recentrage
11/12/2026. Analyse statique six ASM et quatre XF3, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Aucun essai physique.

## Reconnaissance des dents
| ROM | Routine de recherche | Base table A5 | Tolérance A5 |
|---|---|---|---|
| ADJMP002 | 1057F0 | 057C | 0346 |
| ADJMP003 | 1057F0 | 0582 | 034C |
| KSJBP005 | 1059B2 | 0588 | 0342 |
| KSJBP007 | 1059D6 | 0588 | 0342 |
| KSJ3P008 | 105A02 | 059E | 0358 |
| KSJ3P010 | 1059D6 | 059C | 0356 |
XF3 des quatre premiers : cam_teeth_posn[0..10], résolution 0,1 degré ; vvt_cam_teeth_range. Code Mini ADJMP002 1057F0–10585E et KSJBP007 1059D6–105A44 : conversion de la position brute par 100, comparaison de deux hypothèses séparées de 360 degrés, distance circulaire sur 720 degrés, arrêt de parcours à une entrée >=7200. Recherche de proximité commune ; paramètres et structure KSJ3 par homologie, valeurs réelles non extraites. Nombre effectif de dents, compatibilité physique de la cible non démontrés.
Les quatre XF3 définissent aussi cam_tooth_int_limit, cam_change_sync_disi, cam_check_sync_disi, cam_change_spd_disi, vvt_ivc_tooth et vvt_ivo_tooth, tous lus par les ASM. ADJMP002 offsets A5 033E/0340/0342/0344/0348/034A, ADJMP003 0344/0346/0348/034A/034E/0350, KSJBP005/007 033A/033C/033E/0340/0344/0346. Code homologue de vérification 105860 Mini et 105A46 KSJBP007. Ce n'est pas une preuve de commutation générale VVC.

## Ralenti
ADJMP002 routine 11176E efface 057A.7 (vvt_elevate_idle XF3), appelée 10D7DE ; ADJMP003 111860 efface 0584.7, appelée 10D8E6. Les deux effacent un autre drapeau également. Recherche des références directes bit-à-bit : deux tests et un effacement par ROM, aucune instruction bset directe identifiée ; écritures indirectes non exclues. Les deux paramètres de ralenti communs relevés au lot 34 ne suffisent donc pas à établir une équivalence de stratégie. 

## Coupure carburant haut régime
Mini ADJMP002 1110DC/ADJMP003 1111CE : copie directe de constante A5+0320/0326 vers seuils RAM. VVC KSJBP005 110FF2 et KSJBP007 11102E : sélection table 1D38 selon période 0450 si signal caméra valide 022C.3 ; sinon constante A5+031C. KSJ3P008 11156A : table 1D4E et période 0460 ou constante A5+0332, seuils 03F6/03F8. KSJ3P010 11142A : table 1D4C et période 045E ou constante A5+0330, seuils 03F4/03F6. Les deux KSJ3 testent 0235.3 (nom par homologie). Aucune valeur de régime de production vérifiée. 

## Recentrage demandé par l'utilisateur
Objectif : convertir un MEMS 2J donneur (notamment MKC104001) en Mini MPI 1275, si possible par diagnostic K-Line sans modification électronique. Ne plus multiplier les détails de fonctionnement VVC sans bénéfice pour la faisabilité. Les lots 33–35 montrent du code spécifique et des paramètres communs, mais ne prouvent ni impossibilité ni faisabilité de conversion par calibration.
Priorité lot 36 : distinguer transfert de calibration et remplacement du firmware exécutable, vérifier le type de mémoire et les mécanismes d'écriture réellement disponibles sur le 2J de série. Rechercher la preuve de reprogrammation native du firmware complet, sans extrapolation depuis MEMS 3 ou un ECU de développement. Vérifier la compatibilité matérielle du donneur, dont la différence lambda déjà documentée. Réutiliser les résultats du lot 22 (images MM2 complètes, empreintes) ; ZIP non importé dans le dépôt, valeurs détaillées non relues dans ce lot. Aucune modification du programme/DLL/affichage ni run.
