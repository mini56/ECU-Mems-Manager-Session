# Lot 132 — attribution des commandes actives aux sorties et instruments du MEMS 2J

05/12/2026. Base f83aff512c245414dde01e7ef54a24690af48417. Reprise demandée par l'utilisateur après constat de la page Actionneurs vide dans SESSION 353. AGENTS.md, registre, index, lots 43–52, 109, 113, 127–128 consultés. Sources primaires : neuf ASM et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Aucune commande envoyée.

## 1. Correspondances nouvellement établies

Les neuf tables 30 contiennent les mêmes associations identifiant/index ci-dessous. Le masque de forçage et le mot de valeur sont deux mots longs distincts. Le bit d'index n est à l'octet base+3-floor(n/8), bit n%8 (big endian). Les chemins des sorties testent le masque puis la valeur; en absence de forçage, ils testent la demande normale. Les sept XF3 permettent de nommer la demande normale; les KSJ3 sans XF3 ont des séquences homologues, et non une preuve symbolique indépendante.

| Commande 30 | Index (hex) | Sortie / fonction | Lecture de demande normale 61/15 |
|---|---|---|---|
| A0 | 00 | Maintien alimentation | 0001 |
| A1 | 01 | Pompe carburant | 0002 |
| A3 | 03 | Climatisation | 0008 |
| A4 | 04 | Ventilateur radiateur | 0010 |
| A5 | 05 | Ventilateur auxiliaire | 0020 |
| A6 | 06 | Chauffage lambda 1 | 0040 |
| A7 | 07 | VIS 1 ou électrovanne VVT 1 | 0080 |
| A8 | 08 | VIS 2 ou électrovanne VVT 2 | 0100 |
| A9 | 09 | Ventilateur compartiment moteur | 0200 |
| AA | 0A | Désactivation régulateur vitesse | 0400 |
| B9 | 19 | Sortie information carburant consommé | Non établie ici |

A7/A8 : ADJMP et KMJ portent do_vis_valve_1/2_req ; KSJBI et KSJBP portent do_vvt_solenoid_1/2_req. Pas de transposition aveugle du nom VIS à un véhicule VVC. Le masque 61/15 exprime une demande ECU normale, pas le niveau électrique physique ni le masque de forçage. AA désactive le régulateur; A0 et B9 ne sont pas assimilés à un test ordinaire à proposer sans étude des effets.

## 2. Adresses des preuves

Chaque colonne indique l'adresse ROM du premier BTST de masque; les branches suivantes testent la valeur et la demande normale. Les bases RAM sont des preuves locales, jamais une liste d'autorisation par firmware.

| ROM | Base masque | Table 30 | A1 | A3 | A4 | A5 | A6 | A7 | A8 | A9 |
|---|---|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 0230 | 111976 | 102ADC | 1028B4 | 102A80 | 1029C8 | 102B38 | 1060F4 | 106150 | 102A24 |
| ADJMP003 | 0230 | 111A68 | 102ADC | 1028B4 | 102A80 | 1029C8 | 102B38 | 1060F4 | 106150 | 102A24 |
| KMJ7P003 | 02B0 | 112DBE | 1031D4 | 102FAC | 103178 | 1030C0 | 103230 | 1073F6 | 107452 | 10311C |
| KMJ7V001 | 02AC | 113756 | 1032E6 | 1030BE | 10328A | 1031D2 | 103342 | 1075D8 | 107634 | 10322E |
| KSJ3P008 | 0240 | 112248 | 102AC6 | 10289E | 102A6A | 1029B2 | 102B22 | 1062D6 | 106332 | 102A0E |
| KSJ3P010 | 0248 | 11213A | 102ADE | 1028B6 | 102A82 | 1029CA | 102B3A | 10630A | 106366 | 102A26 |
| KSJBI009 | 0290 | 111D28 | 102ADE | 1028B6 | 102A82 | 1029CA | 102B3A | 1062AE | 10630A | 102A26 |
| KSJBP005 | 023C | 111CE0 | 102ACC | 1028A4 | 102A70 | 1029B8 | 102B28 | 106288 | 1062E4 | 102A14 |
| KSJBP007 | 023C | 111D3E | 102ADE | 1028B6 | 102A82 | 1029CA | 102B3A | 1062AE | 10630A | 102A26 |

ADJMP002 : A1 102ADC–102B36, demande normale 0574.0 nommée do_fuel_pump_request ; A3 1028B4–10290E, 057A.3 do_air_con_req ; A4 102A80–102ADA, 0577.7 do_radiator_fan_req ; A5 1029C8–102A22, 057B.2 do_auxiliary_fan_req ; A6 102B38–102B92, 0579.5 do_oxy_heater_1_req ; A7 1060F4–10614E, 0579.3 do_vis_valve_1_req ; A8 106150–1061AA, 0571.1 do_vis_valve_2_req ; A9 102A24–102A7E, 0576.7 do_eng_bay_fan_req. A0 10296C/1029B0, AA 102910/102954, B9 102B94/102BD8. Dans les chemins A3 etc., l'absence de forçage sélectionne la demande normale, et non un arrêt forcé. Polarité physique et présence d'un périphérique dépendent du montage.

## 3. Instruments et variantes

B7 index 17 : les neuf tables contiennent l'entrée. Le bit 7 de base+1 sélectionne une routine qui alterne le bit de sortie tachymètre, avec compteur, écritures de sortie et branche de niveau bas; la génération normale est ignorée tant que le forçage est actif. ADJMP002 100F58–100FB4 initialise les durées à partir de mc_tacho_on_int / mc_tacho_off_int (XF3 009A/009C) et 100FB6–10101C produit l'alternance. Les deux valeurs FF/F0 sont donc un test de signal et un niveau forcé, pas un choix libre de régime. L'initialisation contient aussi deux écritures successives vers la même destination dans la branche 6 : ne pas inventer un régime ou une durée. Validation de la fréquence et correspondance régime affiché à faire.

| ROM | B7 début alternance | B7 exclusion commande normale |
|---|---|---|
| ADJMP002/003 | 100FB6 | 10109C |
| KMJ7P003 | 1016AE | 101794 |
| KMJ7V001 | 101682 | 10175C |
| KSJ3P008/KSJBP005 | 100FB2 | 10108C |
| KSJ3P010/KSJBI009/KSJBP007 | 100FB8 | 10109E |

BA index 1A : présente dans ADJMP002/003 seulement parmi les neuf tables. Le bit 2 de base du masque sélectionne des rapports PWM de 2000/385 unités sur 10000 (20 % / 3,85 %), puis multiplie par la période de calibration ms_clnt_pwm_period et divise par 10000 (ADJMP002 10F2E0–10F326 ; ADJMP003 10F3E8–10F42E). XF3 ADJMP002 : ms_clnt_pwm_high RAM 0526, do_temp_gauge RAM 056D bit 0, calibration 02D0. C'est une preuve de test de sortie de jauge et de deux consignes PWM, pas une preuve de deux températures affichées déterminées ni de disponibilité sur les autres ECU. Les sept autres ASM ne présentent pas ce consommateur homologue au bit 2 de la base de masque ; ne pas leur envoyer BA en supposant une compatibilité universelle. Ne pas utiliser une liste de firmwares comme autorisation : traiter la réponse du calculateur et les conditions du protocole.

A2 index 02 : seulement trois tables (KMJ7V001, KSJ3P008, KSJ3P010). KMJ7V001 10339E–1033E2 : la demande normale est do_mi_lamp_request ; KSJ3P008 102B7E et KSJ3P010 1062AA pilotent le même bit de port matériel dans leurs variantes. Les autres tables n'exposent pas A2 : la demande MIL 61/15 peut néanmoins être lue. Proposer le test si le calculateur expose une commande compatible, sans déduire une présence matérielle de la seule famille.

## 4. Proposition de présentation et raccordement (non réalisé)

Utiliser les cartes existantes de la page Actionneurs, commandes visibles mais inactives hors connexion. Huit sorties usuelles A1, A3–A9 : test temporisé, forçage marche, retour à la gestion normale ; distinguer explicitement forçage OFF et libération. Purge B1 : réglage 0–100 %, retour normal. IAC B2 : consigne en pas réels, arrêt manuel et temporisé, sans inventer course commune. B7 : essai du signal compte-tours ; BA : deux niveaux PWM de jauge si commande compatible ; A2 : MIL si commande compatible. Ne pas créer de fausse simulation de succès. Injecteurs/bobines : B5/B6, AF/B0 et services 31 à qualifier; aucune attribution nouvelle de ces identifiants dans ce lot. Les inhibitions C3/C4 et leur retour normal déjà documentés ne sont pas des tests de déclenchement individuel.

Pour les sorties discrètes, format court contenu 30 ID FF/F0/00, ACK 70 ID, masque session totale (lots 46–50). Ne pas confondre ACK avec action physique. Pour B1/B2, continuer la qualification de la longueur et de la libération individuelle (d6, lots 126–128), de la course, de l'arrêt et des lectures de confirmation. Session 20 est un arrêt global de forçages, non un arrêt mécanique individuel. Avant raccordement : valider session effectivement accordée, corrélation des ACK tardifs, absence de réarmement après un arrêt, confirmation du retour à la normale par états effectivement lus, limites matérielles et gestion d'une perte du lien. Aucune écriture directe RAM proposée, aucun contournement de la sécurité ECU.

Résultat : 11 attributions de sorties discrètes communes, B7 qualifié sur neuf ROM, BA sur deux, A2 sur trois. Ces 14 identifiants ne sont pas 14 nouveaux tests opérationnels ; 8 sorties usuelles prioritaires, fonctions auxiliaires et variantes à qualifier selon le montage. B1/B2, acquittements et temporisation déjà étudiés ne sont pas recomptés. Aucun DTC, aucun code de production, aucun changement affichage, DLL, tests ou workflow, aucun run ni validation matérielle. Chantier non terminé : preuve des impulsions injection/allumage, des arrêts et de l'accès de session à finaliser avant intégration.
