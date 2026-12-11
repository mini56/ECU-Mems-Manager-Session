# Lot 34 — Influence VVC sur le remplissage, le ralenti et les diagnostics
11/12/2026. Suite lot 33. Analyse statique des ASM ADJMP002/003, KSJBP005/007 et KSJ3P008/010, et des XF3 des quatre premiers, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J. Adresses ROM hexadécimales ; offsets RAM et calibration distincts.

## 1. Correction du rapport de remplissage et consommation par l'injection
| Firmware | Routine correction/copie | Résultat RAM | Consommateur multiplication indexée |
|---|---|---|---|
| ADJMP002 | 110998 (copie indexée) | 04BE | 110F48 |
| ADJMP003 | 110A8A (copie indexée) | 04C8 | 11103A |
| KSJBP005 | 110814–1108C8 | 04CE | 110E60 |
| KSJBP007 | 110850–110904 | 04CE | 110E9C |
| KSJ3P008 | 110D8C–110E40 | 04DE | 1113D8 |
| KSJ3P010 | 110C4C–110D00 | 04DC | 111298 |

Les XF3 Mini nomment sf_delivery_ratio[1] et sf_dr_final[1] ; copie directe constatée aux sites ci-dessus. Les quatre VVC ont le même calcul supplémentaire, et sa sortie est réellement consommée par multiplication indexée. Noms KSJ3 par homologie (XF3 absents).
KSJBP007 : appel 110DBA depuis 110DAE, sans condition à ce site. En entrée, bit 6 RAM 0586 (XF3 vvt_inner_deadband) autorise la copie directe 04D0 vers 04CE, sinon branche de correction. Ce n'est pas un sélecteur de variante. Si bit 2 RAM 022E (vvt_cam_status) absent, 110870–11088A évalue la période à pleine charge via identificateur 1D8E, pression calibrée ms_manpres_full_load A5+0300 et régime RAM 00B4 ; sinon période mesurée RAM 0450. 110890–1108A8 évalue le coefficient mesuré/de substitution (table identificateur 1D76, XF3 vvt_dr_coeff, axes régime et période) et remplace zéro par 1. 1108AC–1108C8 évalue le coefficient demandé à partir de RAM 045E (vvt_reqd_period) et remplace FFFF par 0. 1108CE–110900 calcule le rapport final. Les KSJ3 présentent les mêmes chemins de remplacement et de copie, avec adresses propres.
Algèbre sur valeurs brutes signées (hors débordement/arrondi) : M = coefficient mesuré effectif, R = coefficient demandé effectif, B = rapport de base ; résultat = [B*R*(M+10)+4000*(M-R)]/[M*(R+10)]. Si M=R et dénominateur non nul, résultat=B. C'est une identité mathématique, non une calibration validée : le zéro et FFFF reçoivent des traitements asymétriques, et les valeurs réelles des tables n'ont pas été vérifiées. Ne pas en déduire une valeur à écrire, ni neutralisation générale du VVC.

## 2. Ralenti : fonctions communes et automate spécifique
KSJBP005/007 : A5+019C id_vvt_no_cam_ofst (rpm) ajouté à la consigne aux sites 109A2E/109A54 ; A5+01DA id_vvt_elevate_rline (0,5 pas/unité) ajouté à la position de ralenti aux sites 10A026/10A04C. Les deux additions sont conditionnées par bit 1 RAM 058B (vvt_elevate_idle, XF3). KSJBP007 automate 111A9A : lit A5+034A vvt_isc_jack_enbi, teste état caméra et compare erreur de période 0460, démarre compteur A5+034E vvt_id_jck_chck_rev si condition atteinte. Absence de signal caméra peut engager ce chemin. Suite de l'automate partiellement mal décodée par IDA ; ne pas affirmer les transitions restantes à partir de ces lignes.
Correction importante : ADJMP002/003 Mini possèdent aussi les deux paramètres de ralenti et leurs additions conditionnelles : A5+019A à 10989A, A5+01D8 à 109E92 ; bits testés respectivement 057A.7 / 0584.7 selon ROM. Leur présence n'est donc pas un discriminant VVC ; valeurs réelles et provenance du bit Mini à vérifier. Les seuils de l'automate spécifique ne figurent pas dans les XF3 Mini.

## 3. Coupure carburant à haut régime
KSJBP007 routine 11102E : bit 3 RAM 022C (cam_signal_status) actif -> lecture table 1D38 selon période mesurée 0450 ; sinon constante A5+031C sf_hispfco_min_perd. Résultats 03E6/03E8 (sf_hispfco_active/enbi), lus dans 10FDE6, 10FE56, 10FEA0, 10FEEE, 10FF34, 10FF6E, 10FFAE, 10FFEA. XF3 KSJBP définit sf_hispfco_upper comme table fonction de vvt_meas_period ; Mini ADJMP002/003 le définit comme constante A5+0320/0326. Ne pas confondre seuil de coupure avec limite mécanique ; aucune valeur réelle vérifiée.

## 4. Indicateur interne de défaut et synchronisation
KSJBP007 1119DA–111A0E : bit 4 RAM 058E (vvt_fault_active) positionné si signal VVT absent, ou hors bande interne (0586.6 à zéro), ou élévation de ralenti demandée (058B.1). Sinon effacement. 108942–108954 teste cet indicateur et empêche la mise à 1 de 0588.3 dans cette routine. La signification fonctionnelle précise de ce dernier bit et la correspondance avec DTC lisible restent à établir. Ne pas assimiler indicateur interne à défaut mémorisé.
Automate ot_vvt_diag_sv RAM 01C2, 1040CE–10419C : états inactif/attente premier trip/vérification trip, indicateur 022A.0 (ot_1st_trip_seen, mismatch VIS/VVT). C'est distinct du défaut de période ; conditions électriques et voie diagnostic à compléter.
Synchronisation : XF3 définit cam_tooth_int_limit, cam_change_sync_disi, cam_check_sync_disi et cam_change_spd_disi ; leur présence ne prouve pas sélecteur global. Pas de nouvelle preuve de compatibilité de la cible d'arbre à cames ni des conditions complètes de synchronisation. 

## 5. Conclusion
Correction de remplissage spécifique confirmée sur quatre VVC, copie directe sur deux Mini ; ralenti partiellement commun, coupure haut régime dépendante du signal caméra sur KSJBP007, et indicateur interne VVC établi. L'état inactif des électrovannes n'est pas un mode non-VVC. Aucun sélecteur général de présence VVC identifié dans les définitions ciblées ni dans les entrées de ces routines ; absence universelle non démontrée. Valeurs MM2 des paramètres et cartographies VVC non relues dans ce lot. Aucune modification du programme/DLL/affichage, aucune écriture ECU ni validation matérielle, aucun run demandé ou déclenché manuellement.

## Suite lot 35
Suivre l'origine du bit d'élévation de ralenti Mini, comparer la synchronisation arbre à cames et les seuils de coupure carburant des six ROM. Rechercher une éventuelle configuration amont commune plutôt que répéter la correction de remplissage. Si les MM2 complets sont disponibles, comparer les valeurs réelles des tables et constantes (ne pas déduire les valeurs depuis les offsets XF3 seuls).
