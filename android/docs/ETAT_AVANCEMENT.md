# Avancement Android — après A56 (23/12/2026)

Ce tableau représente une **estimation de couverture du code**, par 60 jalons fonctionnels définis pour le portage. Tous les jalons ont le même poids ici ; ils ne représentent pas la durée restante, le nombre exact de commandes ou la parité complète du logiciel PC. Un [x] signifie qu'un chemin fonctionnel est raccordé au code Android et à son écran, même si sa validation matérielle reste à faire. Les jalons restants peuvent être subdivisés au fur et à mesure. Aucun run ou test unitaire exécuté ; aucun APK validé ; aucune validation USB/ECU sur Android. Ne pas confondre 67 % de couverture de cette grille avec un pourcentage de validation réelle.

| Domaine | Codés | Cible | Pourcentage indicatif |
|---|---:|---:|---:|
| Base commune / USB | 7 | 8 | 88 % |
| ROSCO direct 1.3/1.6 et MEMS 1.9 | 11 | 12 | 92 % |
| MEMS 2J | 11 | 12 | 92 % |
| MEMS 3 | 3 | 8 | 38 % |
| Lucas 5AS | 2 | 6 | 33 % |
| SRS RC5 / EC5 | 3 | 6 | 50 % |
| Interface, aide, présentation | 3 | 8 | 38 % |
| **Total** | **40** | **60** | **67 %** |

## Base commune / USB (7/8)
- [x] Projet Android natif et dépendances
- [x] Énumération USB Host et permission
- [x] Adaptateur USB série et interface de transport
- [x] Worker série exclusif
- [x] Annulation, retrait et fermeture
- [x] Journal local, mesures CSV
- [x] Export ZIP
- [ ] Préparation de la chaîne de packaging APK pour premier run avec accord

## ROSCO direct 1.3/1.6 et MEMS 1.9 (11/12)
- [x] Connexion directe ROSCO
- [x] Connexion K-Line 1.9
- [x] Identification D0/D1 et profils documentés, sans condition de firmware
- [x] Mesures et conversions 80/7D
- [x] DTC0–5, variantes et distinctions de qualification
- [x] Effacement CC et relecture
- [x] Tests sorties historiques/instruments raccordés
- [x] Test borné pas-à-pas et libération
- [x] Observations capteurs, ralenti et entrées documentées
- [x] Réglages à chaud, adaptations, réinitialisation FA
- [x] Cycle contact, correction réversible, récurrence température, assistant relevés courant
- [ ] Inventaire de parité détaillé restant : toutes variantes et fonctions PC non encore portées, notamment réglages individuels et essais propriétaires non transposés ; intégrer ces fonctions avant certification

## MEMS 2J (11/12)
- [x] Connexion K-Line et session normale
- [x] Identification ROM facultative (A37)
- [x] Mesures de base
- [x] Groupes de mesures complémentaires (A35)
- [x] Interprétation DTC présents/détectés/historiques
- [x] Effacement des historiques CB et relecture (A36)
- [x] Réinitialisation/gestion des adaptations, relectures associées (A39–A40)
- [x] Tests actifs de sorties, C1/C2 et libérations selon preuves disponibles (A41/A43 — état physique non certifié)
- [x] IAC et retour au mode normal : observation/calibration A48, déplacement relatif court B2, libération longue et relecture logique A49, purge A43. Cibles absolues et fractions de course disponibles en essai court A51. Renouvellement qualifié, maintien prolongé et parcours actif de ralenti/B5 PC restent à porter.
- [x] Fonctions atelier capteurs et essais constructeur : batterie, ECM/ROM, résultat bobine A42 ; MAP DDBR5101 A45, TPS DDBR5704 A46, vilebrequin DDBR5305 A47. A52 mise en température et ralenti passif, A54 lambda, A55 cycles B7/BA, A56 courant externe avec relevés opérateur. Les parcours actifs et branches électriques/mécaniques supplémentaires de TestBook restent dans l’audit de parité.
- [x] Lecture d'état et observations spécifiques, gestion des équipements réels : moteur arrêté/tournant, demande relais, FANSWI6, DRIVESW6, climatisation ON/OFF, synthèse DTC A53 ; profils et topologie confirmés A52/A54/A56. Les cycles de coupure/reconnexion et autres observations spécialisées restent à compléter.
- [ ] Données avancées et audit de parité complet (incluant cartographies RAM qualifiées, tests constructeur actifs DDBR5201/5203 et B2 maintenu, C1/C2 résultats associés et séquences répétées, DDBR4702/3908 reconfiguration liaison, bilan véhicule guidé et branches électriques supplémentaires).

## MEMS 3 (3/8)
- [x] Connexion K-Line
- [x] Lecture de mesures principales
- [x] Décodage initial DTC
- [ ] Mesures complémentaires spécifiques
- [ ] Effacement avec relecture
- [ ] Commandes de sortie
- [ ] Adaptations
- [ ] Tests atelier et audit de parité

## Lucas 5AS (2/6)
- [x] Connexion indépendante USB
- [x] Lecture d'état initiale
- [ ] Lecture de configuration complète
- [ ] Lecture et gestion des historiques
- [ ] Fonctions atelier autorisées et scénarios de remplacement
- [ ] Audit de compatibilité des versions et parité

## SRS RC5 / EC5 (3/6)
- [x] Connexion indépendante USB
- [x] Identification, informations reçues
- [x] Lecture défauts et records complémentaires
- [ ] Décodage exhaustif des variantes documentées
- [ ] Gestion défauts selon procédure et relectures
- [ ] Audit parité et rapport SRS

## Interface, aide, présentation (3/8)
- [x] Écran natif avec sections et états de connexion
- [x] Aide hors ligne FR
- [x] Fiches contextuelles par fonction atelier et capteur
- [ ] Courbes temps réel et analyse/relecture de sessions
- [ ] Instruments graphiques et adaptation ergonomique téléphone/tablette
- [ ] Rapport atelier lisible
- [ ] Traductions de l'interface et de l'aide
- [ ] Bases documentaires et parité globale hors ligne

## Validation distincte
- Compilation : non lancée.
- Tests unitaires : sources ajoutées ; non exécutés.
- Validation physique : non réalisée.
- Premier run : uniquement sur demande explicite de Claude, après communiqué d'avancement.
- Pas de fusion avec la branche PC, modification de DLL, réseau Wi-Fi/Bluetooth ou publication automatique.
