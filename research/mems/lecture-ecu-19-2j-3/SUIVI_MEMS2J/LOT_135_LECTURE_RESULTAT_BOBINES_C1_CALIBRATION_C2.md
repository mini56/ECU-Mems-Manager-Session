# Lot 135 — voie de lecture du résultat C1 et localisation de la calibration C2

05/12/2026. Base 323473c2b042149f671c4ed36aa1c026caccf98e, branche fix-documentary-additive-session-161-20261118. AGENTS.md, registre, index, lots 126–128, 132–134 consultés. Sources primaires : neuf ASM et sept XF3 de ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Inspection statique uniquement.

## 1. Résultat C1 : correspondance intégrale des neuf ROM

La chaîne de sortie de chaque test a été relue directement : appel de restauration de la configuration normale, différence de deux mots de temps, stockage d'un mot résultat. Le service 23 dispose d'un chemin de lecture RAM dont les bornes initiale et finale couvrent les deux octets du résultat. Les adresses sont propres aux cartes démontrées, jamais une liste d'autorisation du test.

| ROM | Restauration (site d'appel) | Calcul (lecture/soustraction) | Écriture | RAM résultat | Service 23 (routine) | Borne RAM inclusive |
|---|---|---|---|---|---|---|
| ADJMP002 | 10B0F4 | 10B0FA/10B0FE | 10B102 | 037C | 10BEBA | 071A |
| ADJMP003 | 10B0FE | 10B104/10B108 | 10B10C | 0386 | 10BFC2 | 0722 |
| KMJ7P003 | 10C46C | 10C472/10C476 | 10C47A | 0424 | 10D232 | 07F0 |
| KMJ7V001 | 10C620 | 10C626/10C62A | 10C62E | 041C | 10D6B4 | 07F8 |
| KSJ3P008 | 10B668 | 10B66E/10B672 | 10B676 | 0398 | 10C432 | 073E |
| KSJ3P010 | 10B6AA | 10B6B0/10B6B4 | 10B6B8 | 0394 | 10C470 | 073A |
| KSJBI009 | 10B2AE | 10B2B4/10B2B8 | 10B2BC | 03DA | 10C074 | 0958 |
| KSJBP005 | 10B288 | 10B28E/10B292 | 10B296 | 0386 | 10C04E | 072A |
| KSJBP007 | 10B2AE | 10B2B4/10B2B8 | 10B2BC | 0386 | 10C074 | 072A |

Six XF3 définissent kp_coil_charge_time : ADJMP002 ligne 1015, ADJMP003 1024, KMJ7P003 1068, KSJBI009 1017, KSJBP005/007 1025. Type SW (mot signé), facteur 1, plage documentaire 0–32767, unité uSec. KMJ7V001 et KSJ3P008/010 : résultat homologue établi par ASM, unité corroborée par analogie et non par leur propre symbole XF3 ; ne pas prétendre avoir vérifié leur échelle physique indépendamment. Les trois adresses de résultat sont désormais qualifiées par la chaîne d'écriture et les bornes de lecture, sans extrapolation de carte. L'unité n'est pas une preuve d'énergie secondaire ni de présence d'étincelle.

### Voie de lecture diagnostique

ADJMP002 10BB2C–10BB3E appelle 10BEBA pour service 23. 10BEBC–10BEE0 reconstruit l'adresse à trois octets, 10BEE6–10BEF4 calcule fin = début + longueur - 1 ; 10BEFC–10BF1C autorise l'intervalle RAM, 10BFC8–10BFDC prépare le retour positif. KMJ7V001 : 10D048–10D05A appelle 10D6B4 ; 10D6B6–10D6EE reconstruit la même adresse et la fin ; 10D6F6–10D716 contrôle les bornes ; 10D784 ajoute 40 au service, 10D79C–10D7C8 copie les octets et 10D7CA–10D7F0 termine la réponse. Les neuf routines de lecture ont été localisées et leurs deux comparaisons de bornes contrôlées ; construction détaillée de réponse relue sur ces deux variantes. Le résultat C1 est donc accessible par lecture 23/63 avec deux octets sur carte RAM démontrée, pas nécessairement par un bloc 61. La réponse ne contient pas l'adresse ; maintenir le contexte exact de la demande.

### Fraîcheur et raccordement

mems2jprotocol.h 381–408 possède déjà la construction et le décodage d'une lecture RAM signée big endian avec facteur ; 1655–1734 possède le transport, le traitement des réponses tardives et le contexte RAM. Ne pas introduire un second décodeur ni un échange RAM non corrélé. À l'issue d'un C1 effectivement achevé, obtenir une lecture dédiée du résultat, invalider l'ancien résultat pour cette opération, distinguer acquittement de commande, résultat frais, résultat absent, valeur négative/incohérente et absence de preuve physique. Un refus ou une attente bloquante ne garantit pas une nouvelle écriture ; ne pas recycler une valeur antérieure ni exiger une variation numérique (deux résultats successifs peuvent être égaux). La lecture passive 23 ne suffit pas à démontrer l'achèvement de C1. Sur identité inconnue, maintenir toutes les données communes et la compatibilité des commandes, sans extrapoler une adresse locale. Aucune valeur mesurée n'a été obtenue, aucun test C1 n'a été envoyé.

## 2. C2 — preuve de la séparation code/calibration

ADJMP002 : en-tête ASM indique plage chargée 100000–114600, longueur 14600h, BIN 83456 octets. 1017D8–1017E2 initialise a5 à 116400 et le sauvegarde en RAM 0028 ; 1017E4–101834 calcule une sélection à partir du bloc situé à 114600 et d'un décalage RAM 008E, contrôle les limites puis charge a5. 103D84 recharge ce pointeur en fonctionnement. Le mot C2 est à a5+0236, hors image code disponible.
KMJ7V001 : plage chargée 100000–115800, longueur 15800h, BIN 88064 octets. 101E98–101EA2 initialise a5 à 119500 et le sauvegarde en RAM 0030 ; 101EA4–101EF4 calcule la sélection depuis 115800 et RAM 00A8, avec contrôle de limites. 1051B2 recharge le pointeur. 10ED7C écrit a5+025E dans le paramètre matériel de voie C2. Le mot C2 est hors image code disponible. Il n'est donc pas possible d'extraire sa valeur active de ces deux seuls BIN de firmware. Les valeurs RAM ou les symboles XF3 portant les mêmes offsets ne constituent pas la calibration C2.

Le service 23 reconstitue une adresse sur 24 bits côté ECU. La fonction applicative actuelle ram2JReadPayload (381–388) est limitée à une adresse 16 bits et préfixe 00 ; ne pas la détourner ni tronquer une adresse de calibration. Une lecture de calibration éventuelle nécessite un chemin distinct validé, lecture seule et résolution du pointeur actif. Recherche des MM2 nommés MKC104290 et de l'archive Rover MEMS 2J dans les fichiers conversation/bibliothèque : aucun fichier binaire pertinent retourné ; ce n'est pas une preuve d'absence ailleurs. Aucune durée en millisecondes inventée ; l'échelle TPU et la durée physique restent à démontrer même avec un mot de calibration.

## 3. État de clôture

Nouvelle preuve : localisation et accessibilité RAM du résultat C1 dans les neuf ROM, dont les trois variantes sans définition XF3 correspondante ; séparation code/calibration C2 démontrée pour deux variantes. Le résultat C1 reste à raccorder au test effectif ; l'échelle indépendante des trois variantes, les préconditions de fin et les attentes matérielles C1, la durée C2 et l'arrêt individuel IAC restent ouverts. La libération globale des lots 127–128 n'est pas un arrêt individuel. Les sorties discrètes déjà qualifiées constituent un chantier séparé de ces tests ponctuels. Aucun code de production, DLL, affichage, test, workflow ou autre génération modifié ; aucune commande, compilation, run ou validation matérielle. Aucun nouveau DTC. Aucun bridage par firmware.
