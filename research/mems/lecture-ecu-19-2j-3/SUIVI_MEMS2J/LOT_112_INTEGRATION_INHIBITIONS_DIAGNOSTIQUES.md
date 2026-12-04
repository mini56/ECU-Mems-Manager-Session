# Lot 112 — retour des inhibitions de diagnostic et qualification des adaptations

04/12/2026. Base `ffd31c4150d4de2bd802e9277af0d509825fbe6d`. AGENTS.md, registre, index, lots 44–52, 85 et 111 consultés. Réutilisation des preuves du lot 46. Objectif : retour d'état indépendant pour les futures commandes actives et distinction avec les inhibitions normales du moteur. Aucun envoi de commande.

| ROM | Injection RAM/masque | Allumage RAM/masque | Preuve |
|---|---|---|---|
| ADJMP002 | 0570/20 | 0572/01 | XF3 1904/1854 ; 11244A/112452 |
| ADJMP003 | 057A/20 | 057C/01 | XF3 1913/1863 ; 11253C/112544 |
| KMJ7P003 | 0645/10 | 0647/01 | XF3 2061/2012 ; 1139C4/1139CC |
| KMJ7V001 | 064D/10 | 064F/01 | 10DF62/10DF74, homologues |
| KSJBI009 | 05D4/40 | 05D6/02 | XF3 1917/1876 ; 1127F6/1127FE |
| KSJBP005 | 0580/40 | 0582/02 | XF3 1921/1880 ; 1127AE/1127B6 |
| KSJBP007 | 0580/40 | 0582/02 | XF3 1922/1881 ; 11280C/112814 |
| KSJ3P008 | 0594/40 | 0596/02 | 10C978/10C98A, homologues |
| KSJ3P010 | 0592/40 | 0594/02 | 112C0E/112C16, homologues |

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Six XF3 relus, preuves homologues du lot 46 pour trois autres. Les neuf BIN relus selon les tables du rapport 36 (295 entrées, sentinelles FF FF) ne donnent aucun descripteur RAM direct couvrant les deux octets. Pas de conclusion sur une éventuelle copie indirecte. Ces bits concernent la désactivation diagnostique, non l'état électrique des sorties, non l'immobilisation, non une panne ni une confirmation physique du rétablissement de l'injection/allumage.

Deux champs intégrés à la fenêtre 21 octets déjà lue, à +4/+6, masques exacts des cartes documentées. Pas de nouveau trafic, 13 fenêtres, 34 ID, 117 requêtes nominales. Catalogue commun et garde de preuves complémentaires, aucune modification de l'affichage ancien. 81 DTC inchangés. Tests sources de 9 x 256 vecteurs, distinction des stratégies et immobilisation, visibilité, journal JSON et invalidation après effacement. Tests non compilés ni exécutés. Aucun nouveau DTC. Aucun changement de DLL, autres familles, workflow, Setup, publication ou déclenchement de run.

## Adaptations et commande active
Les descriptions publiques PSCAN (https://pscan.uk/features/mems2j.html) et Blackbox SM072 (https://tmsmini.com/old_content/cooper/BlackBox/LUCAS%20MEMS%202J%20%28SM072%29.htm) confirment l'existence de la remise à zéro des adaptations en diagnostic MEMS 2J, mais ne fournissent pas la trame ni la procédure interne. ADJMP002, XF3 lignes 115,633,793, et ASM 106504–10656A : l'automate fa_frc_init_sv passe de 1 à 2 si le mot de calibration a5+00EA est non nul; appelle 10655E qui charge l'offset depuis a5+0540 vers RAM 05AE. La valeur de départ n'est donc pas nécessairement zéro. Ceci ne prouve pas une commande diagnostique de remise à zéro générale ni sa persistance. Ne pas substituer une écriture calibration/RAM à une procédure de diagnostic. Aucun ordre actif ajouté. Incertitudes sur B2 et libération manuelle (lots 49–52), disparition définitive d'une réponse RAM, traductions et validation matérielle restent ouvertes.
