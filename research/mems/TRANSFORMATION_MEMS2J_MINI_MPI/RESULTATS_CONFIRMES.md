# Résultats et niveaux de preuve
Confirmé statiquement : 9/9 routines homologues de sélection, 9/9 BIN limités à la frontière de calibration, 7/7 XF3 définissent la cylindrée et les paramètres d'injection, ADJMP002 lit effectivement la cylindrée via A5. Deux groupes de tailles d'intervalles ROM. Aucune validation matérielle.
Documentaire préliminaire : connecteurs et brochages proches Mini/VVC, Tune Select TestBook pour certaines VVC, différence de circuit lambda rapportée. Sources publiques exactes à revalider.
Non démontré : présence d'une calibration Mini dans une autre application, nombre effectif de calibrations, sélection persistante EEPROM, écriture de calibration sur ECU de série, compatibilité matérielle universelle. Les occurrences brutes de 1275 ne prouvent rien sur la cylindrée. L'objectif de transformation n'est pas atteint.

Lot 19 : absence de fichier de calibration 2J séparé identifié dans les deux arbres inspectés ; voie de lecture native documentée antérieurement (lots 137/138), validation matérielle absente.

Lot 20 : index public MM2 confirme trois références Mini associées à ADJMP002/003 ; documentation Andrew confirme l'existence de deux cartographies d'usine sur certains ECU. Contenu des fichiers et conversion inter-application non démontrés.

Lot 21 : NOSELECT et une/deux cartographies moteur d'origine documentées par Andrew ; correspondance avec les tailles de zones plausible, contenu effectif non vérifié.

Lot 22 : fichiers MM2 réels analysés, une/deux cartographies + NOSELECT confirmées sur sept firmwares. ADHME002/005 = 1275 cc, KSH8/KSHB = 1797 cc, KNH/KPH = 2497 cc selon XF3. Aucune calibration Mini dans les zones sélectionnables non Mini du corpus. Deux firmwares absents du ZIP ; cylindrées KSJ3 non extraites. Pas de conclusion universelle.

Lot 23 : Mini et VVC KSJBP partagent les angles des quatre cylindres et corrections 100%, mais la fin de cycle vaut 200 contre 540 degrés. Zones code distinctes ; similarité sémantique non mesurée. Transfert de calibration non validé.

Lot 24 : trois modes d'injection avec mêmes constantes internes et logique de sélection homologue sur quatre ROM Mini/VVC. Le nombre de sorties et la correspondance des canaux physiques restent à démontrer.

Lot 25 : traitement interne de quatre canaux TPU (4–7) dans les routines Mini/VVC comparées ; intervalles 180/360/720 degrés confirmés. Ne démontre pas quatre sorties physiques ni conversion réalisable.

Lot 26 : initialisation identique de quatre canaux TPU dans quatre ASM. Le masque sf_inj_firing_pos n'est pas un masque de présence physique (XF3 + ASM ADJMP002/KSJBP007). Câblage et étages de puissance non démontrés.

Lot 27 : brochages et regroupement externe rapportés dans le compte rendu du 11/12 ; sources primaires exactes non récupérées dans cette session d'enregistrement. Statut documentaire provisoire, pas de validation physique. Correspondance TPU/broches et identité des étages non démontrées.

Lot 28 : regroupement Mini C158-12/13 via SJ3 et 14/35 via SJ1 confirmé sur image Rover ; quatre injecteurs VVC indépendants documentés par Rover ; témoignage Mini retrouvé (non validation indépendante). NXP figure 11 : TPU4/5/6/7 = broches CPU 12/11/10/9 pour boîtier 132. Photo Revill : NND 100520 Issue A, référence ECU non établie. Drivers et correspondance de bout en bout inconnus.

Lot 29 : témoignage direct publié de Revill sur différence de peuplement lambda entre MKC104292 et MKC104001 retrouvé et lu ; validation indépendante absente. Existence d'un extrait de schéma usine et LM1964V rapportés dans un fil indexé, schéma complet non obtenu. Ne démontre pas l'identité des autres étages ni la conversion.

Lot 30 : source primaire Rover 90172, architecture de base commune et modules optionnels documentés pour MEMS 1.2, non transposables directement au 2J. Portman publie le multiplicateur MAP Mini MPI 2J 0,896 (VVC non établi). Schéma interne complet 2J non trouvé dans les inventaires ; PETA bruts non acquis. Pas de nouvelle preuve de tracé TPU.

Lot 31 : six tableaux de 32 mots (backup, limites, multiplicateur/diviseur/décalage) définis dans quatre XF3 ; conversion linéaire commune 100F0A–100F22 dans quatre ASM, exceptions non linéaires ; MAP index 0 confirmé par chemin du canal 1 dans ADJMP002/KSJBP007. Configuration multiplexage/ventilateurs/vitesse lue dans ces deux ASM. Valeurs réelles non extraites. KSJBP005/007 ne correspondent pas à MKC104001 (KSJ3P010).

Lot 32 : KSJ3P008/010 étendent à six firmwares la conversion analogique linéaire commune 100F0A. Offsets des six tableaux retrouvés dans les ASM (taille 32 mots par homologie), index MAP 0 et chemin acquisition identiques ; configuration multiplexage/ventilateurs/vitesse localisée. Aucune valeur de production ni compatibilité matérielle supplémentaire démontrée.

Lot 33 : quatre VVC avec automate électrovannes à cinq états et appels effectifs ; deux Mini avec fonction vide à l'emplacement homologue selon IDA. Conditions immédiates KSJBP007 vvt_drive_to_min/vvt_cam_status sont des états RAM, KSJ3 homologues. Désactivation permanente par calibration non démontrée. Aucune validation physique.

Lot 34 : six ASM confirment correction de remplissage VVC 4/4 et copie directe Mini 2/2, sortie consommée par injection. Deux paramètres de ralenti existent également dans Mini et sont lus par le code ; ne pas les classer comme exclusifs VVC. Coupure carburant haut régime dépendant de période caméra KSJBP007 et indicateur interne vvt_fault_active établis. Valeurs des calibrations, sélecteur général et équivalence fonctionnelle non démontrés.

Lot 35 : reconnaissance angulaire des dents paramétrée 6/6 ; deux Mini effacent explicitement la demande d'élévation de ralenti VVC ; seuil de coupure haut régime fixe Mini 2/2 et table/constante de repli VVC 4/4. Pas de preuve de cible physiquement compatible ni de sélecteur global.

Lot 36 : constructeur et Revill confirment mémoire OTP AT27C1024 (128 Kio) habituelle sur 2J et absence de réécriture ROM usine. Revill documente adaptation flash et chargeur autonome pour programmation K-Line ultérieure ; programmation externe après remplacement mémoire également documentée par rovermems.com. Mémoire exacte du donneur et compatibilité firmware Mini non validées.

Lot 37 : démarrage ROM et VBR ROM confirmés dans ADJMP002/KSJ3P010, RAM interne 2 Kio ; sélection externe 2006 ne prouve pas peuplement. Retour d'expérience Revill : mode développement 2J obtenu avec RAM ajoutée (hors périmètre). Bibliothèque EEPROM sérielle : dumps donneur et Mini 512 octets. Aucune voie de chargement de firmware complet sur matériel intact établie.

Lot 38 : comparaison binaire à adresse identique sur huit paires, 55208 à 56273 octets nécessitant passage 0->1. Une mémoire OTP programmée ne peut recevoir exactement les images cibles ; identification mémoire du donneur réel et variantes usine restent ouvertes. Source indépendante SAWS corrobore PROM non réinscriptible sur plusieurs VVC, sans nomenclature exhaustive.
