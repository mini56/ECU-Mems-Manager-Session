# Avancement Android — après A185 (24/12/2026)

Ce tableau représente une **estimation de couverture du code**, par 60 jalons historiques, dont 58 applicables au périmètre PC confirmé par Claude le 24/12/2026. Tous les jalons ont le même poids ici ; ils ne représentent pas la durée restante, le nombre exact de commandes ou la parité complète du logiciel PC. Un [x] signifie qu'un chemin fonctionnel est raccordé au code Android et à son écran, même si sa validation matérielle reste à faire. Les jalons restants peuvent être subdivisés au fur et à mesure. Premier APK debug construit avec succès au run nº 5 (A184, paquet 501) ; suite unitaire exécutée avec succès et lint sans erreur bloquante. Contrôles de signature, d’identité et d’absence de permissions réseau/Wi-Fi/Bluetooth passés. Aucune validation USB/ECU sur matériel Android. Ne pas confondre 91 % de couverture de la grille applicable avec un pourcentage de validation réelle. Deux jalons génériques MEMS 3 (sorties et adaptations), absents du programme PC examiné, sont retirés de la cible sur demande explicite de Claude, pas déclarés réalisés. Comparaison avec la grille historique inchangée : 53/60 = 88 %.

| Domaine | Codés | Cible | Pourcentage indicatif |
|---|---:|---:|---:|
| Base commune / USB | 8 | 8 | 100 % |
| ROSCO direct 1.3/1.6 et MEMS 1.9 | 12 | 12 | 100 % |
| MEMS 2J | 12 | 12 | 100 % |
| MEMS 3 (périmètre PC) | 6 | 6 (+2 N/A) | 100 % |
| Lucas 5AS | 3 | 6 | 50 % |
| SRS RC5 / EC5 | 6 | 6 | 100 % |
| Interface, aide, présentation | 6 | 8 | 75 % |
| **Total applicable** | **53** | **58** | **91 %** |

## Base commune / USB (8/8, préparation du code)
- [x] Projet Android natif et dépendances
- [x] Énumération USB Host et permission
- [x] Adaptateur USB série et interface de transport
- [x] Worker série exclusif
- [x] Annulation, retrait et fermeture
- [x] Journal local, mesures CSV
- [x] Export ZIP
- [x] Préparation de la chaîne de packaging APK (A147–A148) : version explicite, script manuel, modèle de workflow non actif, contrôles d’identité, permissions, signature et SHA-256 prévus ; wrapper non généré (Gradle 8.9 installé directement par le runner) ; compilation réelle réussie au run nº 5. A176 : sur choix explicite de Claude, workflow de compilation sur demande enregistré exclusivement dans port/android, déclencheur dédié par fichier de demande non créé. Les 296 workflows hérités ont été examinés : aucun déclencheur push ne vise port/android. A177 : jonctions de texte compatibles API 24/25 sans changer le contenu ni les échanges. A178 : actualisation au branchement/reprise d’écran et maintien du même port USB lorsqu’il reste présent. Run nº 5 vert après corrections de l'installation SDK, de compilation, d'assertion et de lint; branche PC inchangée.

## ROSCO direct 1.3/1.6 et MEMS 1.9 (12/12, chemins de code identifiés)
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
- [x] Points d’entrée identifiés au-delà du catalogue atelier (non équivalence intégrale des variantes PC). A93–A98 ajoutent DDBC3906/3904/5901/3903/4701, références DDBC/F/G/W/K3902, les 14 chemins DDBC2906, constats DDBC4101/4601 et mesure active DDBC6901. A100–A101 raccordent les six corrections ± et les déplacements IAC ± et cible. Les 27 entrées de catalogue atelier ont une adaptation Android (PARITE_ATELIER_1X.md) ; A152–A155, A159 : le Mode 4 sur banc est raccordé (296 cartes RAM PC exactes, 132 ROSCO et 164 MEMS 1.9, ou lecture brute 0000 si identité inconnue), régime nul relu avant entrée, dialogue strictement exclusif, valeurs brutes journalisées, sortie F0 50 obligatoire. A161–A164 : acquisition dynamique exclusive, calculs mapped injection selon les cartes et le régime disponible, courbes et CSV ; A165–A167 : les deux phases du test rapide sont raccordées pour les cartes ROSCO 1.6 à compteur événementiel sur octet (125 cartes), sans extrapolation aux autres stratégies, et sans cadence matérielle mesurée. Les variantes et conditions de calcul réelles restent à valider. Voir MODE4_BANC.md.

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

## MEMS 3 (6/6 applicables, 2 N/A)
- [x] Connexion K-Line
- [x] Lecture de mesures principales
- [x] Décodage initial DTC
- [x] Mesures complémentaires spécifiques : deux durées de bobines, mot brut 61/21, identifications 1A9A et VIN facultatif 1A87 (A102)
- [x] Effacement 14 0000 / 54 0000 et 18 000000 avant/après, aucune répétition (A103)
- N/A — Commandes de sortie : absentes du module PC examiné. Sur consigne de Claude, ne pas ajouter de fonction MEMS 3 ni transposer celles de 2J.
- N/A — Adaptations : absentes du module PC examiné ; ne pas développer de fonction supplémentaire.
- [x] Six contrôles atelier PC, observations 61 ciblées avec leurs préconditions et confirmation TPS (A104–A105). Audit du catalogue connu (PARITE_ATELIER_3.md).

## Lucas 5AS (3/6)
- [x] Connexion indépendante USB
- [x] Lecture d'état initiale ; A108 ajoute 11 entrées dérivées des descripteurs du 83, polarité non certifiée
- [x] Lecture de configuration nommée selon le périmètre PC (A110–A112, A115–A117) : six paramètres, LED, nombre de télécommandes, trois temporisations et cohérence superverrouillage. Double lecture, retour normal obligatoire, sauvegarde nommée/export ZIP. Cette lecture n’effectue aucune écriture. A135–A140 : édition distincte et volontaire des six paramètres nommés, référence avant écriture sauvegardée, double contrôle avant et après chaque champ, préservation des bits non modifiés, nouvelle lecture finale et retour normal ; comparaison avec une ancienne sauvegarde nommée. Aucun accès mémoire arbitraire, aucune édition d'identité ni transfert de télécommande.
- [ ] Lecture et gestion des historiques stockés par le boîtier — A125–A126 : enregistrement local des 15 niveaux électriques du 83, distinct des historiques ECU. A156–A159 : quatre octets PLIP supplémentaires dans le CSV, suivi passif du PC, variations, état absent distinct de zéro, remise à zéro locale, arrêt et résultat ; ne prouve pas l’association ni ne lit un historique stocké.
- [ ] Fonctions atelier et scénarios de remplacement — A113–A114 : avertisseur, LED et feux de détresse, impulsion 900 ms nominale et arrêt manuel, STOP tenté même en cas d’annulation. A168–A171 : trois essais motorisés PC (verrouillage, déverrouillage, superverrouillage), START/STOP séparés, arrêt prioritaire même après transmission incertaine et contrôle frais du retour normal. Durée motorisée sûre non présumée, aide et avertissement localisés, indicateurs lumineux adaptés si durée inconnue. Association moteur/5AS reste à compléter. A135–A140 : modification nommée et comparaison de configuration pour préparation de remplacement. A141–A143 : apprentissage atelier volontaire, avertissement de perte de toutes les télécommandes, suspension du dialogue, fin explicite et tentative à la fermeture ; aucune prétention de succès physique. A127–A128 : 11 contrôles d’observation électrique passive, fenêtre 15 s, fin manuelle, compteurs de niveaux et de transitions ; pas de déduction mécanique. A157–A158 : suivi volontaire des quatre emplacements PLIP, en lecture seule sur les réponses habituelles 83, autres commandes suspendues tant que le suivi est actif.
- [ ] Audit de compatibilité des versions et parité

## SRS RC5 / EC5 (6/6, chemins de code connus)
- [x] Connexion indépendante USB
- [x] Identification, informations reçues
- [x] Lecture défauts et records complémentaires
- [x] Décodage des variantes du catalogue PC : configuration d’allumeurs, 41 identifiants normalisés, libellés FR et association 3C par décompte égal (A106) ; A149 : 46 descriptions incluant les variantes et 3 états localisés dans les huit langues à l’écran, journal canonique inchangé
- [x] Gestion défauts normale C3 selon confirmation de réparation, lecture initiale complète puis nouvelle lecture après acquittement exact (A107). Aucune programmation ou remise à zéro de données de choc.
- [x] Points d’entrée et audit du module SRS PC (PARITE_RC5.md) : rapport atelier commun et export ZIP (A130), nouvelle lecture EE à la demande avec structure/type/configuration/code-barres distincts et longueur partielle, lecture 33 initiale puis explicite, surveillance par ping 00 et fermeture après deux échecs (A173–A175). A179 : confirmation d’effacement et aide rapide localisées. Les essais physiques de toutes les variantes ne sont pas validés ; pas de nouvelle commande hors PC.

## Interface, aide, présentation (6/8)
- [x] Écran natif avec sections et états de connexion
- [x] Aide hors ligne FR
- [x] Fiches contextuelles par fonction atelier et capteur
- [x] Courbes moteur temps réel (fenêtre 60 s / 600 points), analyse des CSV locaux par série avec min/max/moyenne/dernière valeur, courbe temporelle par plages min/max (A119–A124). Les 15 niveaux électriques 5AS peuvent être analysés (A125–A126). Aucune interpolation ni réseau.
- [x] Instruments graphiques et adaptation ergonomique téléphone/tablette (A133–A134, A145) : six cadrans, aiguilles uniquement si données fraîches, échelles visuelles, deux/trois colonnes et navigation rapide. Tableaux originaux conservés.
- [x] Rapport atelier TXT horodaté des six familles : identification/dialogue, dernière acquisition, dernier état de diagnostic, raison de fin, derniers résultats ; consultation et export ZIP (A129–A131). Pas de PDF ni certification d’état. Les anciennes sessions sans rapport restent exportables.
- [ ] Traductions de l'interface et de l'aide — A144–A145 : 31 chaînes de navigation, commandes communes, instruments et aide des cadrans pour FR/EN/DE/ES/IT/JA/NL/PT. A149–A150 : 59 chaînes RC5/EC5 (catalogue, états, messages et boutons), 20 chaînes pour 5AS et guides rapides auxiliaires, puis 14 chaînes du suivi PLIP (A158) dans chacune des huit langues ; boutons et confirmation d’apprentissage localisés, aide détaillée française conservée. Les autres écrans spécialisés, statuts et aides détaillées restent à traduire ; rendu réel non vérifié. A154 et A160 : aide atelier Mode 4 et suivi PLIP, mise à jour des indications générales 5AS/SRS. A164/A167 : aide acquisition dynamique et rapide ; A171 : 14 chaînes des essais de serrure dans chacune des huit langues. A174/A179 : 25 nouvelles chaînes SRS par langue et aide rapide actualisée ; 163 ressources natives par langue, mêmes clés et formats (vérification statique, rendu non validé).
- [ ] Bases documentaires et parité globale hors ligne

## Validation distincte
- Compilation/assemblage : **réussis** au run nº 5, source `719a329dbaa41da535962843f3806c429f342d1f`, version `0.1.0-test-5.1`, code 501.
- Tests unitaires : suite complète (327 cas, nombre constaté au run précédent, sources de test identiques) réussie. Lint réussi, avertissements non bloquants restant à traiter.
- Contrôles APK : identité, permissions réseau/Wi-Fi/Bluetooth interdites, signature de test et SHA-256 réussis. Artefact : [ECU-MEMS-Android-test-5-1](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51595033478/artifacts/17772132412), disponible jusqu’au 07/01/2027.
- Validation physique : non réalisée, première installation et essais sur banc à effectuer.
- Run déclenché sur demande de Claude, exclusivement port/android. Toute nouvelle compilation reste sur demande ; pas de workflow installé sur la branche principale.
- Pas de fusion avec la branche PC, modification de DLL, réseau Wi-Fi/Bluetooth ou publication automatique.
