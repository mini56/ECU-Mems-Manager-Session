# Lot 139 — échelle temporelle du test injecteur C2 par comparaison à l'injection asynchrone

05/12/2026. Base 900a95611f57497165e51396c87902f4c5cfe93b. AGENTS.md, registre, index, lots 126, 128, 138 consultés. Sources primaires : neuf BIN, ASM KMJ7V001, sept XF3 de ef3a6a52844fa535f903e58dc3a177de55db6ac3 (firmwares-extraits/Firmware Archive/Rover MEMS 2J/). Aucun échange ECU.

## Preuve nouvelle : même paramètre et même service TPU

KMJ7V001 : le chemin d'injection asynchrone 11310E–113138 calcule et stocke ts_async_pw en 02DC, limite la valeur puis appelle 104F68. Le chemin de démarrage 111164–11118E sélectionne une fraction de sf_pw_crkg_remain (02C8) puis appelle la même routine. Les deux valeurs sont documentées dans XF3 à 0,001 ms par unité. La routine 104F68 divise la valeur longue par deux (ASR.L #1), sélectionne chaque voie normale et écrit le mot à 2(a0) en 104F8C. Si sf_async_0_4_immed (0276) vaut zéro, elle produit le même masque 1 décalé de deux fois le numéro de canal et l'applique au registre FFFFFE18 (104F9A–104FA0). C2 à 10ED7C–10ED88 écrit le mot de calibration à 2(a0) et applique exactement le même masque HSR sans la division préalable. La division par deux est également cohérente avec l'échelle 0,002 ms du mc_inj_pulsewidth_1 (autre mot TPU, non assimilé à 2(a0)).

L'initialisation 104DF0–104E60 affecte la fonction TPU D aux six canaux injection normaux et efface les paramètres dont 2(a0). La configuration passe par 10690A : affectation des registres HSR, fonction et priorité. Cela rattache l'injection asynchrone et C2 à la même interface matérielle, sans prouver le déroulement du microcode TPU ni la durée électrique mesurée.

## Vérification binaire indépendante sur neuf images

Recherche à tous les offsets pairs dans chaque BIN entier, motif (?? variable) :
`e2 80 3e 3c 00 00 60 04 06 47 00 01 0c 47 00 ?? 6e 2c 41 f8 ff 40 3c 07 e9 46 d0 c6 3c 3c 00 40 e8 46 dc 47 31 40 00 02 3a 2d ?? ?? 0c 45 00 00 66 0a 7a 01 ed a5 ed a5 8b b8 fe 18 60 ca 4e 75`.
Une occurrence unique par image. Dernier indice de boucle extrait à +15; déplacement calibration à +42, big endian. Aucun filtre par nom ou adresse.

| BIN | Routine asynchrone | Dernier indice | Offset sf_async_0_4_immed | Offset test C2 (lot 138) |
|---|---|---:|---|---|
| ADJMP002 | 103B26 | 3 | 0246 | 0236 |
| ADJMP003 | 103B26 | 3 | 024C | 023C |
| KMJ7P003 | 104E5C | 5 | 026E | 025E |
| KMJ7V001 | 104F68 | 5 | 0276 | 025E |
| KSJ3P008 | 103B6C | 3 | 025E | 0248 |
| KSJ3P010 | 103B28 | 3 | 025C | 024C |
| KSJBI009 | 103B28 | 3 | 0248 | 0238 |
| KSJBP005 | 103B16 | 3 | 0248 | 0238 |
| KSJBP007 | 103B28 | 3 | 0248 | 0238 |

Les sept XF3 disponibles confirment tous le nom du déplacement de commande immédiate et les facteurs 0,001 ms des variables ts_async_pw et sf_pw_crkg_remain, ainsi que 0,002 ms de mc_inj_pulsewidth_1. Les deux KSJ3 sont homologues pour la routine binaire; leurs XF3 sont absents. Les producteurs d'entrée ont été directement suivis sur KMJ7V001 uniquement.

## Conclusion et limites

Échelle nominale candidate du paramètre de test C2 : mot brut non signé × 0,002 ms (2 microsecondes/unité), déduite du chemin asynchrone qui convertit des microsecondes en demi-unités avant la même écriture et demande matérielle. Exemple de calcul uniquement : 500 unités donneraient 1 ms. Ce n'est ni la valeur de calibration réelle ni une durée de test mesurée. La division tronque les demi-unités; pas de correction de temps mort ajoutée arbitrairement à C2.

L'échelle nominale est étayée par neuf routines homologues et sept dictionnaires; l'interprétation effective de HSR1 dans le microcode TPU, une éventuelle compensation et la fin physique de l'impulsion restent à établir. Ne pas annoncer une durée électrique confirmée ou utiliser 131,070 ms comme limite de sécurité. Le mot actif demeure à lire (lot 137) sans supposer la base par défaut; la découverte en direct indépendante de l'identité reste ouverte (lot 138). Ne pas utiliser les neuf firmwares comme autorisation de fonctionnement. Ne pas relancer C2 automatiquement après timeout ou ACK ambigu.

Aucun nouvel arrêt individuel IAC démontré. Aucun changement de production, DLL, affichage, test ou workflow; aucun run, compilation ou essai physique. Résultat nouveau : échelle nominale candidate reliée à la voie normale asynchrone, pas validation matérielle.
