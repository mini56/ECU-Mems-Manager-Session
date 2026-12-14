# Lot 147 — contrôle cohérent de libération IAC et audit des voies alternatives

05/12/2026. Base 3055314f9be59a7a23d9c6ddbf52f72803734a3a. AGENTS.md relu, registre/index et lots 49–52, 109–111, 126–128, 141, 146 consultés. Aucun échange ECU.

## Audit ciblé des deux architectures directes

BIN archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 : KMJ7V001 blob 1a990e2fdb1fd1f068baca3bf5e2869e69f0e49c (88064 octets), KSJ3P008 blob ee27a86a8f3304735c3141d84849d5b1a7f2713a (85248 octets). Recherche à tous les offsets pairs des pointeurs absolus 32 bits vers le gestionnaire IAC, son helper de libération, l'entrée de la sous-machine de forçage et l'instruction d'effacement du drapeau : KM 105EE8/10F030/105F84/105FEC ; KS 104AF4/10D904/104B90/104BF8. Zéro occurrence pour chacune. Recherche de l'instruction immédiate MOVE.W #2,(adresse).w (31 FC 00 02 00 F0 ou 31 FC 00 02 00 D4) : exactement deux occurrences par image, KM 10348C et 10F030 ; KS 102C6C et 10D904. Elles correspondent aux chemins calibration et helper déjà établis. Ce scan ne couvre pas les pointeurs calculés, les autres écritures possibles ni tous les appels indirects. Ne pas déduire une impossibilité absolue de libération indépendante.

Service 31 : table KM 1134D4, 27 pointeurs C0–DA ; table KS 11226C, 26 entrées de 6 octets (sentinelle FF). Aucun pointeur direct vers les quatre cibles ci-dessus. Inspection des appels immédiats des 27 entrées KM : aucun appel direct à ces cibles ; l'audit n'est pas une analyse transitive exhaustive. Le KS contient des blocs de code non désassemblés dans le texte ASM. Aucun nouveau sélecteur d'arrêt individuel sûr établi. Aucun essai de sélecteur non documenté ni écriture RAM.

## Nouveau contrôle à la demande

Une seule lecture RAM 23/63 peut réunir bit 18 du masque général, demande de forçage interne, verrou indépendant et état de mouvement. Réutilisation des cartes documentées des lots 109/111/141 et des plafonds du lot 140. Fenêtres inclusives :
ADJMP002/003 021E–0233 (22), KMJ7P003 029B–02B3 (25), KMJ7V001 029E–02AF (18), KSJBI009 027B–0293 (25), KSJBP005/007 0229–023F (23), KSJ3P008 0232–0243 (18), KSJ3P010 0232–024B (26). Toutes dans les limites RAM démontrées et <=34 octets. L'état de mouvement est une observation logicielle, pas une mesure physique. Le retour de forçage exige masque et demande à zéro ; le retour de sélection normale exige en plus verrou à zéro. Le moteur peut bouger en gestion normale. Une réponse manquante ou tronquée ne confirme rien.

mems2jprotocol.h : nouveau constructeur de fenêtre par composition des cartes existantes, décodeur de quatre états indépendants, contexte unique dans Ram2JTracker et méthode Session::readIacControlState. Vérification des quatre séquences fraîches et de l'identité avant utilisation. Pas d'ajout à la rotation ordinaire et aucune émission active IAC. mems2jprotocol_test.cpp : neuf fenêtres, 144 combinaisons logiques synthétiques, réponses tronquées, exclusivité RAM, absence de carte et états inconnus. Tests ajoutés non exécutés.

## Limites

L'arrêt individuel B2 reste non garanti sur les deux répartiteurs directs et la course mécanique reste à établir. La lecture nouvelle est prête pour une transaction future, pas raccordée à un bouton. Aucun changement de DLL, affichage, autres familles ou workflow. Aucun run ni compilation ni validation matérielle. Ne pas assimiler le changement de session global à un arrêt individuel et ne pas bloquer les commandes communes par identité.
