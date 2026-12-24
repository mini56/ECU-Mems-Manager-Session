# Avancement Android — après A99 (24/12/2026)

Ce tableau représente une **estimation de couverture du code**, par 60 jalons fonctionnels définis pour le portage. Tous les jalons ont le même poids ici ; ils ne représentent pas la durée restante, le nombre exact de commandes ou la parité complète du logiciel PC. Un [x] signifie qu'un chemin fonctionnel est raccordé au code Android et à son écran, même si sa validation matérielle reste à faire. Les jalons restants peuvent être subdivisés au fur et à mesure. Aucun run ou test unitaire exécuté ; aucun APK validé ; aucune validation USB/ECU sur Android. Ne pas confondre 68 % de couverture de cette grille avec un pourcentage de validation réelle.

| Domaine | Codés | Cible | Pourcentage indicatif |
|---|---:|---:|---:|
| Base commune / USB | 7 | 8 | 88 % |
| ROSCO direct 1.3/1.6 et MEMS 1.9 | 11 | 12 | 92 % |
| MEMS 2J | 12 | 12 | 100 % |
| MEMS 3 | 3 | 8 | 38 % |
| Lucas 5AS | 2 | 6 | 33 % |
| SRS RC5 / EC5 | 3 | 6 | 50 % |
| Interface, aide, présentation | 3 | 8 | 38 % |
| **Total** | **41** | **60** | **68 %** |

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
- [ ] Parité au-delà du catalogue atelier : audit individuel des fonctions et variantes PC restantes. A93–A98 ajoutent DDBC3906/3904/5901/3903/4701, références DDBC/F/G/W/K3902, les 14 chemins DDBC2906, constats DDBC4101/4601 et mesure active DDBC6901. Les 27 entrées de catalogue atelier ont désormais une adaptation Android (PARITE_ATELIER_1X.md) ; ne pas assimiler cette cartographie à une parité intégrale de toutes les commandes et profils.

## MEMS 2J (12/12, grille de code)
- [x] Connexion K-Line et session normale
- [x] Identification ROM facultative (A37)
- [x] Mesures de base
- [x] Groupes de mesures complémentaires (A35)
- [x] Interprétation DTC présents/détectés/historiques
- [x] Effacement des historiques CB et relecture (A36)
- [x] Réinitialisation/gestion des adaptations, relectures associées (A39–A40)
- [x] Tests actifs de sorties, C1/C2 et libérations selon preuves disponibles (A41/A43 — état physique non certifié)
- [x] IAC et retour au mode normal : observation/calibration A48, déplacement relatif court B2, libération longue et relecture logique A49, purge A43. Cibles absolues et fractions de course disponibles en essai court A51. A65–A70 : modes supplémentaires de renouvellement B2 court (1 s, un renouvellement) et fraction de course maintenue (3 s, huit au plus), marge du compteur natif, état exclusif, progression et remontée du compteur contrôlés. Retour naturel frais ou libération et relecture logique. Les essais courts sans renouvellement restent disponibles.
- [x] Fonctions atelier capteurs et essais constructeur : batterie, ECM/ROM, résultat bobine A42 ; MAP DDBR5101 A45, TPS DDBR5704 A46, vilebrequin DDBR5305 A47. A52 mise en température et ralenti passif, A54 lambda, A55 cycles B7/BA, A56 courant externe avec relevés opérateur. A67–A68 : parcours actifs DDBR5203 (B5) et DDBR5201 (B2), préconditions et masque frais, limites de temps et de course, libération, retour du ralenti. Les branches électriques/mécaniques supplémentaires de TestBook restent dans l’audit de parité.
- [x] Lecture d'état et observations spécifiques, gestion des équipements réels : moteur arrêté/tournant, demande relais, FANSWI6, DRIVESW6, climatisation ON/OFF, synthèse DTC A53 ; profils et topologie confirmés A52/A54/A56. A58–A59 : cycles DDBR3904/2905 et DDBR4702/3908, réouverture effective du même USB et nouvelle session. Les autres observations spécialisées restent à compléter.
- [x] Données avancées et audit du catalogue PC complet (couverture des points d’entrée, non équivalence intégrale). Sous-jalons suivis séparément (ne modifient pas le dénominateur de 60) :
  - [x] Cycles de coupure et reconnexion USB réellement raccordés (A58–A59).
  - [x] Fenêtres RAM injection/allumage, stratégies/indicateurs internes, lambda/ralenti/purge (A60–A62) : 15 fenêtres au total réparties en trois groupes de cinq ; les neuf identités documentées sont utilisées uniquement pour interpréter les adresses. L'identité inconnue reste autorisée au dialogue standard.
  - [x] Test C1 et résultats de charge constructeur/RAM associés au même test, issus de nouvelles réponses ; sans certification de fraîcheur du contenu ni d'étincelle (A63).
  - [x] Renouvellement B2 court et maintien de fraction de course avec règles nominales de temporisation, observations et libération ; parcours actifs DDBR5201/5203 (A65–A70). Code raccordé, preuves physiques et comportement du timer à valider sur matériel.
  - [x] Séquences C1/C2 guidées (A72–A73), ordre de voies documenté, confirmation et répétition manuelles, distinction charge/observation externe ; lecture C8 et deux indicateurs de démarrage documentés (A74). Toute ambiguïté (notamment résultat non résolu) impose arrêt ou reconnexion selon le cas.
  - [x] Bilan véhicule guidé, chemins électriques supplémentaires identifiés et audit des 45 entrées PC : A75–A90 raccordent les fonctions correspondantes ; A92 propose les suites correctives documentées B2/B5 après preuves qualifiées sans lancement automatique ; A96 complète les dix choix manuels de DDBR8002 dont les cinq chemins K. **6/6 sous-jalons codés pour ce périmètre** (PARITE_ATELIER_2J.md).
  La grille n'exige pas de reproduire un ordonnanceur SML non établi également côté PC ; ni la mécanique, ni l’intégralité des variantes, ni la compilation ne sont validées. 12/12 ne signifie donc pas 100 % du calculateur ni parité intégrale.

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
