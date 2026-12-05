# Lot 137 — lecture diagnostique de la calibration active du test injecteur C2

05/12/2026. Base a7c22859b2038c5ea228963c1351ecfd3416ffc8, branche fix-documentary-additive-session-161-20261118. AGENTS.md, registre, index, lots 128, 132, 134–136 consultés. Sources primaires : neuf ASM du commit ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Aucun échange ECU.

## Preuve ciblée

Les neuf routines 23 acceptent un intervalle dont les deux extrémités se trouvent entre 100000 et 11FFFF (hex), indépendamment du chemin RAM. Les comparaisons de la zone de calibration plus étroite qui suivent ne sont pas un contrôle supplémentaire du chemin positif de cette première plage : dans les deux ASM détaillés (ADJMP002 et KMJ7V001), le saut rejoint directement le traitement positif/longueur. La lecture de quatre octets du pointeur actif est dans la fenêtre RAM autorisée. Les sites d'initialisation et d'écriture du pointeur sélectionné sont relus sur neuf variantes. Les offsets C2 sont ceux du lot 134.

| ROM | Pointeur RAM (4 octets) | Initialisation / stockage sélection | Base par défaut | Offset C2 | Adresse C2 par défaut (indicative) | Contrôles plage 100000–11FFFF |
|---|---|---|---|---|---|---|
| ADJMP002 | 0028 | 1017D8 / 101820 | 116400 | 0236 | 116636 | 10BF24–10BF3C |
| ADJMP003 | 0028 | 1017D8 / 101820 | 116600 | 023C | 11683C | 10C02C–10C044 |
| KMJ7P003 | 0030 | 101ED0 / 101F18 | 119900 | 025E | 119B5E | 10D29C–10D2B4 |
| KMJ7V001 | 0030 | 101E98 / 101EE0 | 119500 | 025E | 11975E | 10D71E–10D736 |
| KSJ3P008 | 0028 | 1017C8 / 101810 | 116B00 | 0248 | 116D48 | 10C49C–10C4B4 |
| KSJ3P010 | 0028 | 1017DA / 101822 | 116C00 | 024C | 116E4C | 10C4DA–10C4F2 |
| KSJBI009 | 007C | 1017DA / 101822 | 118F00 | 0238 | 119138 | 10C0DE–10C0F6 |
| KSJBP005 | 0028 | 1017C8 / 101810 | 118600 | 0238 | 118838 | 10C0B8–10C0D0 |
| KSJBP007 | 0028 | 1017DA / 101822 | 118600 | 0238 | 118838 | 10C0DE–10C0F6 |

ADJMP002 : 10BF44 valide la plage code/calibration, 10BF4A rejoint 10BF72. KMJ7V001 : 10D73E valide, 10D744 rejoint 10D76C. 10D784 puis 10D79C–10D7C8 construisent 63 et copient les octets. Les neuf comparaisons de bornes ont été contrôlées ; construction détaillée relue sur deux variantes. Les bases par défaut sont toutes dans cette plage, mais ne doivent pas être supposées actives. Les autres écritures explicites de a5 dans KMJ7V001 (101F40, 10EF60, 10EFB6 notamment) renforcent la nécessité de lire le pointeur et non de figer une adresse.

## Raccordement à qualifier

Lecture seule : sur carte démontrée, récupérer le pointeur actif big endian dans le contexte exact de la demande, contrôler la base, l'addition de l'offset et les deux octets de destination, lire le mot de calibration par le service 23/63 avec une adresse sur 24 bits. La réponse ne contient pas l'adresse ; maintenir la corrélation, refuser une valeur ancienne ou incohérente, ne pas réutiliser le helper RAM 16 bits en tronquant l'adresse. Vérifier la stabilité du pointeur avant de considérer la valeur exploitable. L'existence de la plage de lecture ne prouve pas l'acceptation de toute session ou la présence de tout contenu. Aucun accès hors de la carte établie, aucune écriture. L'identification n'est pas une condition de connexion, ni d'acquisition commune.

Cette preuve complète le lot 135 : le mot C2 est potentiellement récupérable sur l'ECU même si absent du fichier BIN code. La valeur active n'a pas été lue, l'unité matérielle, la durée physique, la fin de l'impulsion, la sécurité de C1 et l'arrêt individuel IAC demeurent non démontrés. Ne pas annoncer une durée en ms ni un test fonctionnel. Pas de modification des sources, DLL, affichage, tests ou workflow, aucun run.
