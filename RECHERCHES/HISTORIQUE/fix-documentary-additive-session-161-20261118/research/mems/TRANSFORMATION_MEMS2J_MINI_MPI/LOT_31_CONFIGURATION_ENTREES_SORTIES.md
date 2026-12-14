# Lot 31 — Paramétrage des entrées analogiques et équipements
11/12/2026. Suite lot 30. Sources : quatre ASM/XF3, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J. Analyse statique, aucune commande ECU.

## Tables de calibration
Offsets hex relatifs A5, chaque tableau contient 32 mots signés de 16 bits, index 0..31 vérifiés dans XF3. Ne pas confondre offsets RAM des variables avec offsets de calibration.
| Firmware | backup | lower | upper | divisor | mult | offset |
|---|---|---|---|---|---|---|
| ADJMP002 | 03B4 | 03F4 | 0434 | 0474 | 04B4 | 04F4 |
| ADJMP003 | 03BA | 03FA | 043A | 047A | 04BA | 04FA |
| KSJBP005 | 03B8 | 03F8 | 0438 | 0478 | 04B8 | 04F8 |
| KSJBP007 | 03B8 | 03F8 | 0438 | 0478 | 04B8 | 04F8 |
Noms XF3 ai_backup, ai_limit_lower, ai_limit_upper, ai_scale_divisor, ai_scale_mult, ai_scale_offset. La routine de conversion commune à 100E64, branche 100F0A–100F22, indexe d4-1 ; multiplication signée d2*mult, division signée par divisor, addition de offset. Pour les canaux qui suivent cette branche (pas tous : 0/15/11/12/2/13 branches spécifiques dans le code), mise à l'échelle linéaire par calibration. La routine 100E26 compare les limites et renseigne les drapeaux haut/bas (vérifié ADJMP002). Dans ADJMP002 et KSJBP007, 100B24 traite le canal 1 spécialement : conversion des extrema MAP RAM 86/88, résultats 6E et autres ; stockage des mesures dans le tableau à RAM 48. XF3 confirme ai_man_abs_pres_1 à RAM 0048, facteur 0,01 kPa, et ai_map_tdc_scl_min à RAM 006E. Donc index 0 des trois tables linéaires correspond au canal MAP 1. Le coefficient électrique Portman 0,896 ne doit pas être assimilé directement au ratio de conversion pression ADC sans preuve.

## Équipements configurables
| Paramètre XF3 | ADJMP002 | ADJMP003 | KSJBP005/007 |
|---|---|---|---|
| ai_no_chnl_per_mux | 0080 | 0080 | 0082 |
| fan_1_4_sng_2_4_twn | 0102 | 0102 | 0104 |
| vs_0_4_sensor_fitted | 0264 | 026A | 0266 |
| id_0_4_auto_gearbox | 01C2 | 01C2 | 01C4 |
Code vérifié ADJMP002 et KSJBP007 : 100A74/100C48 lit le nombre de canaux multiplexés et adapte la boucle (0..8 selon XF3). Ventilateur : comparaisons 1 et 2 dans 1066FE–106818 Mini et 1068B8–1069D2 VVC, changement d'état ; XF3 fan_no_of_fans_sv et fan_twin_drives distinguent configurations simple et double vitesse. Capteur vitesse : comparaisons 0 et >1 à 10DB40/10DB7A Mini et 10DCBC/10DCF6 VVC. Boîte auto : définition XF3 seulement, consommation non vérifiée dans ce lot. Valeurs réelles de production non extraites.
VVT : Mini possède trois constantes de mesure de phase (vvt_cam_teeth_range, vvt_ivc_tooth, vvt_ivo_tooth), VVC possède ces trois plus quatre constantes de commande supplémentaires (vvt_db_wdw_inner, vvt_drive_min_revs, vvt_id_jck_chck_rev, vvt_isc_jack_enbi), et tables vvt_outer_db, vvt_nudge, vvt_wait, vvt_period, vvt_dr_coeff, non présentes sous ces noms dans les index Mini consultés. Cela établit une différence de structure de calibration, non un simple interrupteur unique ni une preuve de peuplement.

## Limites et distinction des références
ZIPMM2.zip non présent dans le runtime actuel, recherche Files par nom sans résultat ; le lot 22 indique que le ZIP n'a pas été importé sur GitHub. Les BIN disponibles s'arrêtent avant les calibrations. Index public https://andrewrevill.co.uk/MapFirmwareLibrary/Rover%20MEMS%202J/ accessible ; téléchargement MM2 Mini et VVC via navigateur de recherche non accessible. Pas de nouvelles valeurs de calibration extraites. Correction de périmètre : KSJBP005 correspond au MKC103860 MGF VVC et KSJBP007 au MKC103981 Rover 200 VVC ; MKC104001 MGF/Lotus VVC est KSJ3P010, sans XF3 dans l'archive étudiée. Ne pas généraliser les offsets à MKC104001. ADJMP002 = MKC104290/291, ADJMP003 = MKC104292.
## Suite
Lot 32 : récupérer les MM2 déjà fournis, si disponibles, pour extraire les six tableaux et les paramètres d'équipement des calibrations de production ; distinguer valeurs de repli NOSELECT. Si indisponibles, poursuivre par le chemin d'acquisition MAP dans KSJ3P010 et comparer les références de calibration à partir du code seul. Aucune modification programme/DLL/affichage, aucun run.
