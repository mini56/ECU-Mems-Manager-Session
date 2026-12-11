# File de recherche
1. Chercher dans toute l'archive GitHub les fichiers de cartographies séparés, images ROM complètes, formats de calibration et index.
2. Associer les fichiers aux firmwares par identifiants, taille, en-tête et références documentées.
3. Extraire la cylindrée et les paramètres réels depuis les zones validées, identifier chaque calibration Mini et les alternatives.
4. Déterminer le nombre effectif de calibrations et la provenance/persistance du sélecteur à l'initialisation.
5. Documenter les possibilités natives de lecture et sélection K-Line, puis vérifier si un transfert permanent est possible sur matériel d'origine.
6. Comparer les cartes et brochages restants, particulièrement lambda et injection ; validation sur banc seulement après accord.
Ne pas refaire les scans bruts ni lire les offsets XF3 comme offsets ROM. Pas d'intégration, DLL, affichage ou CI sans ordre.

Lot 19 : recherche dans les deux arbres terminée. Prochaine cible : bibliothèque externe et images complètes, puis éventuelle acquisition sur banc en lecture seule. Ne pas refaire les lots 137/138.

Lot 20 : source MM2 retrouvée. Priorité au format et contenu réel des MM2 Mini/VVC, puis vérification des calibrations présentes et du sélecteur. Ne pas reprendre les inventaires déjà effectués.

Lot 21 : récupérer les MM2 réels (téléchargement utilisateur si accès direct indisponible), analyser conteneur et calibrations ; ne pas répéter les tentatives de lecture brute des BIN code.

Lot 22 : acquisition MM2 terminée pour les 13 fichiers fournis. Comparaison moteur : identifier les écarts de code et paramètres Mini/VVC, origine et persistance du sélecteur, voie de transfert native éventuelle. Ne pas répéter l'inventaire des blocs MM2. Deux firmwares restent sans image complète.

Lot 23 : paramètres de base comparés ; poursuivre par comparaison des tables et routines moteur homologues, et provenance/persistance du sélecteur. Ne pas répéter le comptage de blocs exacts sans question nouvelle.

Lot 24 : ne pas répéter la comparaison des états 1/2/3 ; poursuivre vers les tables de canaux et routines TPU, vérifier l'échelle de correction 1000/10000 avant interprétation.

Lot 25 : poursuivre sur initialisation TPU, masques d'activation et correspondance physique ; distinction matériel/configuration non résolue.

Lot 26 : comparer documentation matérielle et faisceaux Mini/VVC ; ne pas assimiler sf_inj_firing_pos à un masque de peuplement. Écriture permanente de calibration toujours non démontrée.

Lot 27 : retrouver les références exactes des schémas et du témoignage, comparer photographies des cartes et références des composants de puissance, tracer TPU 4–7 vers C158. Ne pas traiter les brochages provisoires comme instructions de câblage validées.

Lot 28 : sources Mini et témoignage retrouvés, ne pas refaire. Lot 29 : vues recto/verso complètes de cartes Mini/VVC identifiées ; références drivers, tracé TPU vers C158, fil original différence lambda. Schéma VVC capture indisponible ; numérotation individuelle à vérifier.

Lot 29 : fil lambda original retrouvé, ne pas refaire. Lot 30 : chercher le schéma usine MEMS 2J cité par Revill ; compléter par vues identifiées des cartes si disponibles. Références drivers et tracé TPU/C158 toujours ouverts.

Lot 30 : recherche du schéma complet sans résultat dans les sources consultées ; ne pas répéter sans nouvelle source. Lot 31 : cibler les paramètres MAP et configuration E/S des calibrations Mini/VVC déjà acquises, sans refaire les lots 19–26. Schéma ou cartes physiques nécessaires à la preuve de câblage interne.

Lot 31 : structures analogiques identifiées ; ne pas refaire. Lot 32 : extraction des valeurs des MM2 si disponibles, sinon comparaison du chemin MAP KSJ3P010. Ne pas transposer les offsets KSJBP à MKC104001.

Lot 32 : chemin MAP KSJ3 et offsets analogiques identifiés ; ne pas refaire. Lot 33 : rechercher la sélection ou la spécificité du code de stratégie VVC dans KSJ3 par comparaison Mini, sans reprendre les lots injection/TPU. Valeurs MM2 à extraire si images disponibles.

Lot 33 : automate et conditions immédiates étudiés, ne pas refaire. Lot 34 : impacts VVC sur charge, ralenti et diagnostics de phase même si électrovannes inactives ; rechercher sélection amont par calibration. Valeurs MM2 restent à extraire.

Lot 34 : correction de remplissage et consommation injection établies sur six ROM ; ne pas répéter. Lot 35 : origine du bit d'élévation de ralenti Mini, comparaison de la synchronisation arbre à cames et des seuils de coupure haut régime sur six ROM ; configuration amont éventuelle et valeurs MM2 réelles si accessibles. Indicateur VVC interne distinct d'un DTC lisible.

Lot 35 : synchronisation, ralenti et seuils haut régime comparés. Recentrage utilisateur : priorité lot 36 à la faisabilité concrète de transfert de calibration ou remplacement du firmware complet sur ECU 2J de série par K-Line, type mémoire, compatibilité matérielle MKC104001/Mini. Ne pas poursuivre les détails VVC sans lien direct avec la conversion. Réutiliser lots 6–7, 16–18, 22, 27–30 ; ne pas répéter les recherches closes.

Lot 36 : voie de remplacement permanent par K-Line seule sur ROM OTP écartée ; ne pas répéter recherche de commandes d'écriture ROM sans preuve d'autre matériel. Lot 37 : compatibilité matérielle précise MKC104001 vers Mini, photo/références de cartes, lambda et sorties, retour de conversion réel. Comparer programmation externe unique versus adaptation reprogrammable Revill. Images MM2 originales non présentes dans le dossier documentaire.

**Priorité rectifiée par l'utilisateur après lot 36 (11/12/2026) :** aucune modification physique admise. Annuler la priorité lot 37 telle que proposée dans le lot 36. Rechercher exclusivement les possibilités natives de sélection, chargement, substitution de firmware ou configuration persistante sur le matériel de série intact, notamment via K-Line. Vérifier type et rôle des mémoires présentes et distinguer ROM OTP, RAM volatile et mémoire persistante. Ne pas confondre calibration en RAM avec remplacement permanent de firmware. Si aucune voie native ne peut être démontrée, le constater sans proposer une modification matérielle comme solution à cet objectif. Ne pas reprendre les automates VVC.

Lot 37 : recherche RAM interne et externe, EEPROM sérielle et documentation mode usine effectuée. Lot 38 : vérifier voie native de transfert de code exécutable, éventuelle sélection de banque exécutable au démarrage et variantes de mémoire d'origine réinscriptibles ; aucune modification physique, aucune comparaison de stratégie moteur. Ne pas conclure universellement à partir de l'absence de preuve.

**Périmètre impératif lot 38 : remplacement du firmware à son emplacement ROM d'origine sans modification physique, PAS AUTRE CHOSE.** Annuler les pistes RAM/substitution/redirection et calibration seule du lot 37. Recherche suivante exclusivement sur variantes de mémoire principale montées d'usine et, si réinscriptible démontrée, mécanisme natif d'effacement/écriture de cette mémoire. Ne pas répéter le test de transitions 0->1 ni proposer une solution matérielle.
