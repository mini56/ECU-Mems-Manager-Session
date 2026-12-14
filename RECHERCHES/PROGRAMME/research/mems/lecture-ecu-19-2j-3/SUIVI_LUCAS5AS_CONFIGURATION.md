# Suivi de la configuration Lucas 5AS — lots 01–19 — 12 décembre 2026

Base : branche fix/session380-traductions-integrales, commit 8e31d37c9c24d527f63f612a6c77030adf58af61.
Sources analysées localement, sans exécuter les binaires :
- Lucas5asTools.64.exe SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab
- MemsMapper.EU2.64.exe SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc

Les tables de descripteurs sont concordantes dans les deux fichiers (code partagé, pas deux validations indépendantes).
Le type interne 0A est celui du Lucas 5AS (lecture normale 83); le type 0B relève du 10AS (lecture normale 9B).
Sources complémentaires : registre 31_ARCHIVE_LUCAS5AS_EEPROM_ANDREW_REVILL_20261121.md, documentation Portman diagnostics and configuring.md.
Aucune donnée EEPROM réelle, code de sécurité ou donnée de télécommande enregistrée.

## Tableau de suivi cumulatif (27 lignes)

| Fonction | Preuve | Code métier | Raccordement écran | Tests compilés / banc |
|---|---|---|---|---|
| Clignotants au déclenchement de l'alarme | [x] | [x] | [x] | [ ] |
| Voyant de pile faible | [x] | [x] | [x] | [ ] |
| Double appui en cas de pile faible | [x] | [x] | [x] | [ ] |
| Polarité du contacteur de capot (descripteur 0A/5AS confirmé au lot 14 et preuve Revill) | [x] | [x] | [x] | [ ] |
| Lecture locale d'un fichier 5AS identifié | [x] | [x] | [x] | [ ] |
| Comparaison des six réglages (deux fichiers JSON, worker raccordé au lot 04) | [x] | [x] | [x] | [ ] |
| Numéro de série interne (fichier) | [x] | [x] | [x] | [ ] |
| Numéro de série externe 98MY+ (candidat) | [x] | [x] | [x] | [ ] |
| Semaine de fabrication | [x] | [x] | [x] | [ ] |
| Année de fabrication | [x] | [x] | [x] | [ ] |
| Motif LED armé | [x] | [x] | [x] | [ ] |
| Motif LED désarmé | [x] | [x] | [x] | [ ] |
| Lecture directe des six réglages nommés (transport ajouté, retour normal à vérifier sur banc) | [~] | [x] | [x] | [ ] |
| Configuration du verrouillage centralisé (descripteur 10AS ; tests de sorties 5AS identifiés au lot 14, réglage non identifié) | [~] | [ ] | [ ] | [ ] |
| Cohérence des champs de superverrouillage 5AS (lecture locale ; état activé non conclu) | [x] | [x] | [x] | [ ] |
| Configuration du klaxon (fonction attestée par Faultmate 5AS ; descripteur binaire 10AS) | [~] | [ ] | [ ] | [ ] |
| Lecture locale des trois temporisations (secondes ; lecture directe et édition non réalisées) | [x] | [x] | [x] | [ ] |
| Historique des alarmes 5AS (fonction attestée ; trame et décodage non établis) | [~] | [ ] | [ ] | [ ] |
| Sauvegarde locale des six paramètres nommés (JSON, fichier ou lecture fraîche du boîtier ; bouton dédié lot 11) | [x] | [x] | [x] | [ ] |
| Modification locale des six paramètres nommés (prévisualisation, validation et copie JSON) | [x] | [x] | [x] | [ ] |
| Écriture des six réglages nommés sur boîtier (implémentation à valider sur banc) | [~] | [x] | [x] | [ ] |
| Vérification des six réglages après écriture (double relecture et retour au diagnostic ; persistance après coupure à vérifier) | [~] | [x] | [x] | [ ] |
| Restauration des six réglages sauvegardés (même transaction, référence actuelle et confirmation ; pas de restauration intégrale EEPROM) | [~] | [x] | [x] | [ ] |
| Diagnostic après interruption (six valeurs relues, origine/cible/mixte/écart/indéterminé) | [x] | [x] | [x] | [ ] |
| Nombre de télécommandes enregistrées (diagnostic, sans identifiants) | [x] | [x] | [x] | [ ] |
| Interprétation temporelle des deux motifs LED | [x] | [x] | [x] | [ ] |
| Réouverture et validation de la sauvegarde nommée (locale) | [x] | [x] | [x] | [ ] |

## Résultats
- Les quatre réglages ci-dessus sont décodés dans lucas5asconfiguration.h ; deux polarités directes de pile, polarité inversée des clignotants, polarité du capot. Correction de provenance (lot 03) : les trois premiers descripteurs sont de type 0A; le capot est de type 0B dans les exécutables mais est indépendamment documenté pour le 5AS par Revill.
- Le lecteur local est raccordé au worker 5AS dans lucas5asreader.h, mais aucun contrôle graphique ne l'appelle encore.
- La comparaison ne retourne que les champs modifiés ; aucune copie brute de l'image ni sauvegarde complète.
- Les tests synthétiques du décodeur sont ajoutés au selftest 5AS existant. Non compilés, non exécutés. Aucun essai matériel.
- Éclairage d'accueil, gestion intelligente de l'éclairage intérieur et seuil du capteur volumétrique : descripteurs 0B/10AS retrouvés. Ne pas les attribuer au 5AS sur cette seule preuve.
- Lecture série : début de preuve trouvé dans les binaires (routine distincte du mode normal), mais pas encore intégré. Vérifier séquence complète, sortie du mode et retour au diagnostic normal avant de raccorder une opération physique. Pas de commandes nouvelles dans ce lot.
- Règle AGENTS.md : aucune modification d'affichage, de DLL ou de workflow. Aucun run ni compilation demandé.

Les cases de code métier cochées ne signifient ni fonctionnalité accessible à l'écran ni validation matérielle. Prochain lot : lecture physique limitée aux paramètres de configuration identifiés, contrôle de fin de session et raccordement d'une page après autorisation précise de l'affichage.

## Lot 02 — identification et deux motifs LED

Base : aa2e64396a2d2de35ee44cbc48c147204c9f64d9. Les deux binaires originaux ont été rouverts localement (SHA-256 identiques au lot 01).
Les descripteurs du type 0A se recoupent dans les deux fichiers. Positions des pointeurs de libellés, en offsets de fichiers PE, non en adresses de calculateur :

| Champ | Lucas5asTools.64.exe | MemsMapper.EU2.64.exe | Taille |
|---|---|---|---|
| Internal Serial Number | 0x6B4750 | 0xA1F558 | 3 |
| External Serial Number (98MY+) | 0x6B4790 | 0xA1F598 | 3 |
| Week of Manufacture | 0x6B47D0 | 0xA1F5D8 | 1 |
| Year of Manufacture | 0x6B4810 | 0xA1F618 | 2 |
| LED Flash Pattern - Disarmed | 0x6B4A10 | 0xA1F818 | 1 |
| LED Flash Pattern - Armed | 0x6B4A50 | 0xA1F858 | 1 |

La documentation d'Andrew Revill (https://andrewrevill.co.uk/5ASCloningPart2.htm, sections Alarm Serial Number, Week/Year of Manufacture, LED Pattern Mask) confirme l'ordre des octets et le codage BCD de la date, ainsi que les deux champs LED. Deux numéros différents sont conservés sans supposer un défaut. Le numéro externe reste un candidat tant que la génération 98MY+ n'est pas établie. Les dates invalides ne sont pas interprétées. L'image n'est pas exportée ni journalisée; les identifiants sont séparés des réglages comparables.
Le worker de lecture locale retourne les six réglages et le sous-ensemble identification. La comparaison couvre maintenant les six réglages. Les tests synthétiques couvrent les deux numéros, les semaines 48 et 53, les années 1998 et 2000, les BCD invalides, les longueurs erronées et les deux masques LED.
Bilan cumulatif : 12 lignes de code métier cochées (6 du lot 01 + 6 du lot 02), zéro nouvel écran et zéro validation compilée ou matérielle. La lecture physique de configuration reste non raccordée : les preuves d'une transaction complète et de sa sortie de mode n'ont pas été établies dans ce lot.
Commits code : 57b64100015018182ab6df32765b0e1508d4e0e5, 296352d142578aa47fd3701cec45b5a78d23c3a0, 3f5d2d8851f4051d0a97b507ccf59fbf4db01e83.
Aucun changement d'affichage, de DLL, de workflow ou de version livrable; aucun run lancé.

## Lot 03 — sauvegarde nommée, diagnostic LED, nombre de télécommandes

Base contrôlée : 1a15e764b46f73115ec92b07528afad81322470b. Les quatre fichiers du lot 02 sont présents et les empreintes des deux exécutables locaux sont identiques aux empreintes enregistrées au lot 01. Aucun réenregistrement identique nécessaire.

- Vérification directe des tables PE : Number of Fobs est un descripteur 0A/5AS (Lucas5asTools, offset fichier 0x6B48D0 ; concordance dans MemsMapper). Seul le nombre de télécommandes enregistrées, de 1 à 4, est interprété. Le code ne lit ni ne restitue leurs identifiants.
- Correction de provenance : Bonnet Switch Grounded When Bonnet, offsets fichier 0x6B4C90 et 0xA1FA98, est de type 0B dans les deux exécutables. Revill, https://andrewrevill.co.uk/5ASCloningPart2.htm, section Switch Closed When Bonnet Open, établit indépendamment le même paramètre pour le 5AS. Le décodage existant est conservé sur cette preuve, pas sur une extrapolation 10AS.
- La même source (LED Pattern Mask, Number of Key Fobs) documente la durée du cycle LED et ses états. Le décodeur produit les durées cumulées ON/OFF et le nombre d'impulsions, séparément pour les deux motifs.
- Ajout d'une sauvegarde JSON versionnée de six paramètres nommés uniquement, et de sa réouverture avec validation stricte des champs et types. Ce n'est pas une sauvegarde brute ni une restauration EEPROM. Aucun identifiant n'est exporté. QSaveFile pour écriture locale transactionnelle ; un fichier de destination déjà présent est refusé.
- Raccordement des opérations au worker ; pas d'appel graphique, pas de transaction série supplémentaire. Les fonctions locales restent utilisables après déconnexion série. Tests synthétiques ajoutés (valeurs de compteur, 256 masques LED, aller-retour JSON, types et tailles invalides). Tests non exécutés.
- Code enregistré : 580a563a42a17ab462f35445159396b350d71d6d, ddf3c67d839ef5dcb06b56913a678247159500cd, 1b9b4bca1e387974d4bd9d656d821f3db88483f2.

Bilan : 16/25 lignes code métier (contre 12/22 dans le tableau utilisateur précédent), 0/25 raccordement graphique et 0/25 validation matérielle. L'augmentation du dénominateur correspond à trois fonctions supplémentaires; la sauvegarde locale remplit une ligne déjà existante. Aucune modification DLL, affichage, workflow ou version livrable. Aucun run demandé. Lecture série et écriture sur calculateur non implémentées dans ce lot.

## Lot 04 — discrimination des variantes, entrées électriques en diagnostic normal et comparaison

Base vérifiée : 4c342b9500828fec52945eaa4e236394123385b0. Les deux fichiers joints ont été rouverts et leurs SHA-256 recalculés, identiques au lot 01. Lecture des tables PE par traduction des adresses virtuelles vers offsets des sections et lecture des chaînes UTF-16 avec leurs longueurs, sans exécution des binaires. Les tables des deux programmes sont concordantes, pas des validations indépendantes.

### Configuration et limites de preuve

| Champ | Lucas5asTools, offset du descripteur dans le fichier | MemsMapper, offset du descripteur dans le fichier | Type |
|---|---|---|---|
| Central Door Locking when Alarm Armed | 0x6B5410 | 0xA20218 | 0B/10AS |
| Alarm Sound | 0x6B57D0 | 0xA205D8 | 0B/10AS |
| Superlocking Enabled | 0x6B4C10 | 0xA1FA18 | 0A/5AS |
| Alarm Event 1 (Earliest) | 0x6B44C8 | 0xA1F2D0 | 0B/10AS, live |
| Alarm Event 5 (Latest) | 0x6B4668 | 0xA1F470 | 0B/10AS, live |

Les trois événements intermédiaires sont également du type 0B. Ce constat ne démontre pas l'absence de ces fonctionnalités sur le 5AS. Revill décrit un historique dans sa documentation 5AS ; sa voie de lecture spécifique reste à trouver. Le superverrouillage existe dans la table 5AS, mais la documentation publique contient une contradiction entre les deux polarités annoncées et sa note explicative ; pas d'interprétation activé/désactivé affirmée à ce stade.

### Complément de diagnostic normal (hors compteur des 25 fonctions de configuration)

Les descripteurs Live de type 0A ont été retrouvés dans les deux exécutables. Les offsets ci-dessous sont ceux des descripteurs dans les fichiers PE, non des adresses ECU. Les niveaux électriques candidats sont décodés dans le paquet normal déjà lu, séparément des champs historiques Portman. Les indices candidats sont cohérents avec les champs de compteurs/numéro de série du même tableau mais restent à confirmer par une capture matérielle. Aucune nouvelle commande envoyée.

| Entrée | Lucas5asTools | MemsMapper | Décodeur / worker | Banc |
|---|---|---|---|---|
| Contact | 0x6B35C0 | 0xA1E3C8 | [x] | [ ] |
| Barillet de serrure | 0x6B3628 | 0xA1E430 | [x] | [ ] |
| Porte conducteur | 0x6B3690 | 0xA1E498 | [x] | [ ] |
| Porte passager | 0x6B36F8 | 0xA1E500 | [x] | [ ] |
| Loquet conducteur haut | 0x6B3760 | 0xA1E568 | [x] | [ ] |
| Loquet conducteur bas | 0x6B37C8 | 0xA1E5D0 | [x] | [ ] |
| Loquet passager haut | 0x6B3830 | 0xA1E638 | [x] | [ ] |
| Capot | 0x6B3898 | 0xA1E6A0 | [x] | [ ] |
| Coffre | 0x6B3900 | 0xA1E708 | [x] | [ ] |
| Contacteur à inertie | 0x6B3968 | 0xA1E770 | [x] | [ ] |

Retour dans un sous-ensemble séparé de niveaux binaires candidats ; aucun état ouvert/fermé ou verrouillé/déverrouillé déduit. Les anciennes données, leur interprétation et l'affichage sont inchangés. Si un octet manque, les champs concernés sont absents plutôt que faussement bas.

### Intégration de la comparaison

Le worker sait maintenant charger et valider deux fichiers de sauvegarde nommée, puis retourner seulement les différences entre les six réglages, sans ouvrir de port série. Les tests synthétiques couvrent les dix masques indépendants, les trames partielles et invalides, la conservation des champs historiques et la comparaison de deux sauvegardes. Non compilés, non exécutés.

Sources complémentaires : https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm (distinction Live Diagnostics / Read / Verify, absence de checksum des échanges de configuration) ; https://andrewrevill.co.uk/5ASCloningPart2.htm (propriétés, historique, ambiguïté superlocking).

Commits code : 85544d76f8c18e0158d6bbe32fa312e79deb72fd, 4a9b09ccbd6c4f4c82806a6bc0fae579dff64081, ff2e5ef80d0133662c1c3663c35cbdf1a16694f2.

Bilan configuration : 16/25 lignes code métier (inchangé ; comparaison désormais raccordée au worker), 0/25 écran, 0/25 validation matérielle. Complément diagnostic : dix champs candidats raccordés au worker, zéro confirmé physiquement ; ne pas les additionner aux fonctions de configuration. La transaction série spécifique de configuration n'est pas implémentée : la structure de réponse, la vérification et le retour au mode normal n'ont pas été démontrés intégralement. Aucune écriture sur boîtier. Aucun changement de DLL, écran, workflow ou version livrable ; aucun run lancé.

## Lot 05 — lecture directe des six réglages et vérification

Base : 19bec716364631d5186b5c6175fb7beeac3864b9. Les deux fichiers réellement rouverts et contrôlés le 12 décembre (SHA-256 conformes au lot 01). Analyse statique, sans exécuter les binaires.

Preuves : les métadonnées des méthodes Delphi désignent ReadEepromByte et ReadEeprom dans les deux exécutables. Les corps de ces méthodes concordent : envoi séquentiel, contrôle de l'écho de chaque octet, dernier échange de deux octets dont le second est la donnée, et comparaison lors de Verify. Le mode de configuration est distinct du mode normal ; la documentation de Portman (blob 79290af8887cdc1f069d4d86e6f613ccc9e4a978) et la branche de connexion du binaire Lucas concordent sur l'initialisation et la réponse attendue. Revill (https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm) confirme l'absence de checksum et l'intérêt de vérifier par relecture.

Intégration :
- Nouveau contrat readVerifiedSettings : deux lectures concordantes des cinq champs physiques déjà décodés (six réglages nommés). Aucun résultat partiel et aucun accès mémoire générique proposé à l'utilisateur.
- Transport dédié à ces champs dans Session, avec contrôle d'écho, longueurs exactes, délais bornés et arrêt sur anomalie. Aucune commande d'écriture. Aucune donnée brute ni identité exportée par cette opération.
- Le mode normal existant est fermé avant l'opération. La sortie explicite du mode de configuration n'est pas prouvée : fermeture du port et tentative d'initialisation normale existante. Succès annoncé uniquement si une nouvelle réponse normale complète est réellement obtenue. Si elle manque, signalement de déconnexion et aucune publication du résultat comme réussi.
- Raccordement au worker par readLiveConfiguration, sans appel graphique ni lancement automatique. Tests synthétiques ajoutés pour les dix lectures, les dix points d'échec et les cinq divergences possibles. Aucune compilation ou exécution de tests.
- La ligne de lecture directe est cochée uniquement dans la colonne code métier, preuve de sortie de mode partielle. Les six réglages existants sont le périmètre de cette lecture, pas une lecture complète de l'EEPROM.

Bilan : 17/25 lignes code métier (16 complètement documentées + 1 implémentation de lecture partiellement prouvée) ; 0/25 écran et 0/25 validation matérielle. Aucun changement de DLL, affichage, workflow ou version livrable. Aucun run lancé.

## Lot 06 — temporisations et cohérence du superverrouillage

Base : b02095c30f0f33251504f6a917b261673dfb165d. Les exécutables joints ont été rouverts dans le conteneur le 12 décembre 2026 ; SHA-256 recalculés, identiques à ceux du lot 01. Lecture statique des descripteurs PE : pointeurs UTF-16, type à l'offset relatif 56 et unité. Les adresses de fichiers ci-dessous sont celles des descripteurs, non des commandes de communication.

| Descripteur | Lucas5asTools, offset PE | MemsMapper, offset PE | Type |
|---|---|---|---|
| Passive Arm Timer - No Ignition Cycle | 0x6B4B50 | 0xA1F958 | 0A / 5AS |
| Passive Arm Timer - Ignition Cycled Only | 0x6B4B90 | 0xA1F998 | 0A / 5AS |
| Passive Arm Timer - Ignition Cycled & Door Opened | 0x6B4BD0 | 0xA1F9D8 | 0A / 5AS |
| Superlocking Enabled | 0x6B4C10 | 0xA1FA18 | 0A / 5AS |
| Central Door Locking when Alarm Armed | 0x6B5410 | 0xA20218 | 0B / 10AS |
| Alarm Sound | 0x6B57D0 | 0xA205D8 | 0B / 10AS |

Les trois premiers descripteurs portent l'unité Seconds. La documentation https://andrewrevill.co.uk/5ASCloningPart2.htm, sections Passive Arm Time, confirme deux résolutions à la seconde et une à huit secondes, ainsi que l'interprétation de zéro. Les sections Superlocking Enabled 1/2 se contredisent sur la polarité active mais concordent sur la complémentarité : le nouveau contrôle ne conclut donc pas à un état activé/désactivé. Les deux derniers descripteurs sont confirmés 10AS ; le mode Pulsed/Continuous et le réglage de verrouillage centralisé ne sont pas extrapolés au 5AS.

Intégration : deux sous-ensembles informatifs (trois temporisations et cohérence du superverrouillage) retournés par le worker d'analyse locale. Les six champs du format JSON et la lecture série du lot 05 restent inchangés. Aucun accès mémoire supplémentaire en direct, aucune écriture, aucun changement du mode de protection. Les tests synthétiques ajoutés vérifient les 256 valeurs des compteurs, leur indépendance, les quatre combinaisons de complémentarité, les tailles invalides et la non-régression du schéma de sauvegarde. Non compilés, non exécutés.

Bilan : 19/26 lignes de code métier cochées, dont la lecture directe du lot 05 à preuve partielle. L'augmentation de deux lignes codées correspond à la lecture locale des temporisations (ligne existante, précisée) et à une nouvelle ligne distincte de cohérence du superverrouillage. La configuration complète du verrouillage centralisé, du klaxon et l'édition physique des temporisations restent non réalisées. 0/26 raccordement écran et 0/26 validation matérielle. Aucun changement de DLL, affichage, workflow ou version livrable. Aucun run lancé.

## Lot 07 — historique des alarmes, entrée volumétrique et préparation du banc

Base contrôlée : 82c2ae3bf78abb20c88a31c3232d9e9e726ab3cb. Les deux fichiers joints ont été rouverts dans le conteneur et leurs SHA-256 recalculés, identiques au lot 01. Lecture des tables PE par translation des pointeurs virtuels en offsets de fichier, chaînes Delphi UTF-16 et identifiant 16 bits précédant le pointeur de libellé. Aucun exécutable lancé.

### Historique des alarmes : preuve de la fonction, pas du transport

Les cinq descripteurs Live ont été contrôlés individuellement dans les deux binaires :
| Libellé | Identifiant | Offset Lucas5asTools | Offset MemsMapper |
|---|---|---|---|
| Alarm Event 1 (Earliest) | 0B2D | 0x6B44C8 | 0xA1F2D0 |
| Alarm Event 2 | 0B2E | 0x6B4530 | 0xA1F338 |
| Alarm Event 3 | 0B2F | 0x6B4598 | 0xA1F3A0 |
| Alarm Event 4 | 0B30 | 0x6B4600 | 0xA1F408 |
| Alarm Event 5 (Latest) | 0B31 | 0x6B4668 | 0xA1F470 |

Les cinq champs appartiennent à la table 10AS ; aucune transposition vers le paquet 5AS. La documentation Portman (blob 79290af8887cdc1f069d4d86e6f613ccc9e4a978) laisse indéterminées plusieurs positions de la réponse normale. Il n'est pas démontré que ces positions contiennent l'historique.

Sources indépendantes :
- https://www.blackbox-solutions.com/site/product?sku=SM034 : Faultmate 5AS, version d'aide 1.22, confirme la lecture des cinq causes de déclenchement et le réglage de signal sonore continu/pulsé. Signale deux variantes dont les données disponibles peuvent différer.
- https://andrewrevill.co.uk/5ASCloningPart2.htm : confirme la mémorisation de cinq déclenchements, mais ne donne pas leur décodage.
- https://doczz.net/doc/6117716/diagnosehandbuch---miniscene-unterfranken : tableau Rover 200/400, quatre déclenchements lisibles avec TestBook ; historique MGF mentionné avec une limite de VIN. Ne pas imposer arbitrairement cinq événements à toutes les variantes.
- https://www.the-t-bar.com/forum/pscan-uk-diagnostic-tool-forum/98318-interrogating-lucas-5as : le représentant pscan indique que son logiciel ne fournit pas de lecture d'historique 5AS (témoignage daté, pas vérification de la version actuelle).

Historique et configuration du klaxon : preuve fonctionnelle partielle cochée, code laissé non réalisé. Il manque la commande et la structure de réponse spécifiques au 5AS ainsi que la correspondance des causes. Aucun décodage inventé.

### Complément de diagnostic normal

Le descripteur Volumetric Sensor Input, identifiant 0A12, est présent à 0x6B39D0 dans Lucas5asTools et 0xA1E7D8 dans MemsMapper. Les trois valeurs de description du champ concordent dans les deux fichiers. Blackbox Solutions confirme indépendamment la disponibilité de l'entrée volumétrique en diagnostic 5AS. Ajout du onzième niveau électrique candidat au décodeur existant, sans nouvelle requête. Le worker transmet déjà ce sous-ensemble. Les tests synthétiques du lot 04 sont étendus aux onze entrées et à l'absence de l'octet concerné. Ni la polarité physique ni la présence du capteur sur tous les modèles ne sont affirmées. Aucun test compilé ou matériel exécuté.

### Préparation du banc — proposition utilisateur

Prévoir un tableau de voyants : alimentation permanente, contact, LED d'alarme, clignotants, klaxon, verrouillage, déverrouillage, superverrouillage. Prévoir des interrupteurs pour simuler portes, capot, coffre et, si compatible, capteur volumétrique. Couleurs et disposition à définir avec l'utilisateur. Vérifier la nature électrique et la charge admissible de chaque sortie avant tout raccordement ; protection de l'alimentation par fusible, LED avec limitation de courant ou module adapté, pas de 12 V directement sur une LED nue.

Essais de diagnostic : relever la référence du module et les états de départ ; changer une seule entrée à la fois sur un banc isolé, relever l'état réel et les données de diagnostic ; contrôler le retour à l'état initial. Tester les sorties déjà raccordées séparément. Ne pas confondre les observations du banc avec un historique réellement lu dans le boîtier.

Bilan configuration : 19/26 lignes de code métier (inchangé). Complément diagnostic : 11 niveaux candidats au total, 0 validé sur banc. Le lot 07 ne résout pas la lecture d'historique. Aucune modification de DLL, affichage, workflow ou version livrable ; aucun run lancé.

## Lot 08 — édition locale et validation des propositions

Base : dfb0c800ae5bbf4776f5c5c2342c82f019c34d03. Les six champs du schéma JSON existant, le décodeur, le worker, les tests et AGENTS.md ont été relus directement sur GitHub. Pas de nouvelle analyse binaire revendiquée dans ce lot.

- Ajout de previewLocalSettingsEdit dans lucas5asconfiguration.h : validation d'une proposition de modification à partir du schéma nommé existant, copie indépendante, comparaison avant/après, conservation stricte des champs non modifiés. Les champs inconnus, types incorrects et valeurs de masque hors plage sont refusés. Aucun accès mémoire brut et aucune commande au boîtier.
- Raccordement au worker : prévisualisation de la proposition, sauvegarde dans un nouveau fichier JSON (sans écraser l'original ni un fichier existant), relecture de cette copie et comparaison des six valeurs. Ce contrôle concerne uniquement un fichier local, pas une écriture dans le 5AS. Une proposition identique ne crée pas de nouveau fichier.
- Tests synthétiques ajoutés pour les propositions valides, le maintien de l'original, la sérialisation/relecture, les valeurs limites, les types erronés, les champs inconnus, les propositions inchangées et les destinations nulles. La sauvegarde physique du fichier et le raccordement graphique ne sont pas testés. Aucun test compilé ni exécuté.
- Le schéma reste inchangé à six paramètres. Les temporisations informatives et les champs dont la signification reste incertaine ne sont pas promus en réglages éditables.

Bilan : 20/26 lignes de code métier cochées, dont la lecture physique à preuve partielle. L'édition locale ne constitue pas une reprogrammation du boîtier. Écriture, vérification après écriture physique et restauration sur le 5AS restent non réalisées. 0/26 raccordement écran, 0/26 validation matérielle. Aucun changement de DLL, affichage, workflow ou version livrable ; aucun run lancé.

## Lot 09 — vérification directe et sauvegarde des réglages lus

Base contrôlée : 85429c9c1bee564fe79591afc49456edd5cb86d9. Les deux fichiers joints ont été rouverts le 12 décembre 2026. SHA-256 recalculés identiques au lot 01. Recherche de chaînes ASCII et UTF-16LE sans exécution : ReadEepromByte aux offsets PE 0x4717B3 et 0x49FCD3 ; WriteEeprom aux offsets 0x471903 et 0x49FE23 ; Verifying (UTF-16LE) aux offsets 0x57CFE4 et 0x74E964. Ces chaînes établissent l'existence de noms de méthodes ou textes, pas à elles seules leurs conditions de fonctionnement. Les positions sont des offsets de fichiers, pas des adresses de calculateur.
Source indépendante : https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm, sections Read, Verify, Write et Hex : Verify compare le projet avec les données du boîtier ; les messages n'ont pas de checksum et des données invalides peuvent rendre le module inutilisable. Aucun protocole d'écriture nouveau n'est ajouté dans ce lot.

Intégration :
- verifyReference compare une référence nommée à une acquisition fraîche. Trois résultats distincts : lecture indisponible, divergence (valeurs attendue et lue), concordance. Une lecture échouée ne produit pas de valeurs partielles ni de faux résultat positif.
- Le worker peut vérifier un fichier JSON existant contre les six réglages relus sur le boîtier, en réutilisant la double lecture et le contrôle de retour au mode normal du lot 05. Aucun accès mémoire supplémentaire, aucune écriture physique.
- Le worker peut également sauvegarder directement les six réglages relus dans un nouveau JSON, sans passer par un fichier image, puis rouvrir le JSON pour vérifier les valeurs sauvegardées. Destination existante refusée. Aucun identifiant ni donnée brute exporté.
- Tests synthétiques ajoutés pour les trois résultats de vérification, le contenu des différences, le nombre d'acquisitions et l'absence de faux succès après échec. Pas d'essai de fichier réel ni de transaction physique ; tests non compilés et non exécutés.

Bilan : 20/26 lignes code métier cochées et une ligne supplémentaire partiellement intégrée (vérification après écriture : comparaison fichier/boîtier disponible dans le code, mais aucune écriture ni validation sur boîtier). L'enregistrement de réglages directement lus complète une ligne déjà cochée. Le transport du lot 05 reste non validé physiquement. La séquence complète d'écriture, la préservation des champs non concernés et des données redondantes, ainsi que la récupération après interruption n'ont pas été démontrées dans ce lot. Écriture et restauration physiques non réalisées. 0/26 raccordement écran ; 0/26 validation matérielle. Aucun changement de DLL, affichage, workflow ou version livrable ; aucun run lancé.

## Lot 10 — raccordement graphique et traductions (autorisation utilisateur du 12 décembre)

Base : 583ac391980c142cc73f43f07afc454fe138e421. L'utilisateur autorise explicitement l'ajout des boutons et les modifications visuelles nécessaires au 5AS, avec traductions correspondantes.

### Écriture et restauration

Les deux exécutables joints sont accessibles ; SHA-256 recalculés identiques au lot 01. Recherche statique effective : WriteEeprom (ASCII) aux offsets de fichier 0x471903 et 0x49FE23, ReadEeprom à 0x4717B3 et 0x49FCD3, Verifying (UTF-16LE) à 0x57CFE4 et 0x74E964. Aucun exécutable lancé. Ces occurrences n'établissent ni le corps de la routine, ni la préservation des champs non concernés, ni la récupération après coupure. La documentation publique Revill https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm confirme lecture, édition, écriture et vérification, et le risque de rendre le module inutilisable avec des données invalides. La séquence complète d'écriture et de restauration n'a pas été établie dans ce lot. Aucun nouveau transport d'écriture et aucun bouton d'écriture factice.

### Présentation autorisée

Ajout dans le panneau Lucas 5AS d'un bouton Configuration Lucas 5AS, qui ouvre une fenêtre séparée avec :
- Lire le boîtier (worker existant), ouvrir une image locale identifiée, ouvrir un JSON ;
- six réglages éditables localement, masqués jusqu'à une lecture réussie ; quatre choix oui/non et deux valeurs de motif LED ;
- sauvegarder une nouvelle copie JSON, sans écrasement, avec contrôle par relecture ; comparer le projet courant à un autre JSON ; vérifier un JSON contre la lecture du 5AS ;
- informations effectivement disponibles : identifiants, date de fabrication, nombre de télécommandes, trois temporisations, cohérence du superverrouillage, durée des motifs LED et nombre de paramètres modifiés ;
- message explicite indiquant que les modifications sont locales et que l'écriture sur le boîtier n'est pas disponible.

Le dialogue modal arrête la scrutation 5AS pendant son ouverture et la rétablit à la fermeture selon l'état existant. Les opérations du worker sont mises en file sans lecture concurrente ; la fermeture du dialogue est empêchée pendant une opération en cours. Les contrôles hors connexion restent accessibles. Aucun autre écran ou protocole modifié. Les identifiants et autres informations disponibles à partir d'une image ne sont pas inclus dans le JSON. Aucun nouvel accès aux données sensibles.

### Traductions et contrôle statique

40 clés nouvelles (297762100–297762139) dans chacun des huit catalogues other_ecus.json (FR/EN/DE/IT/ES/PT/NL/JA), soit 320 entrées. Après enregistrement, contrôle des JSON : toutes les clés utilisées sont présentes, les valeurs précédentes sont inchangées, les paramètres %1/%2/%3 sont conservés. Les catalogues existants sont inclus dans la génération des ressources CMake. Les dialogues standard de sélection de fichier restent gérés par Qt/Windows. Les traductions des nouveaux textes propres à la configuration sont présentes ; pas de contrôle visuel des langues sans compilation.

### Bilan

20/26 lignes code métier cochées, 20/26 raccordées à la nouvelle fenêtre au niveau des sources ; vérification physique après écriture partielle (comparaison directe raccordée, pas d'écriture). Les autres fonctions restent non implémentées. Aucune validation compilée ou matérielle. L'interface et ses états doivent être contrôlés sur Windows 1024×768 avant de conclure à leur conformité visuelle. Aucun changement de DLL, workflow, numéro de version ou publication. Aucun run ni compilation lancé.

## Lot 11 — étude du corps d'écriture et sauvegarde avant modification

Base : f2b6bb4cc981dd1a17ba516a07179900f9f5ac1c. Les deux fichiers joints ont été relus directement ; SHA-256 recalculés identiques au lot 01. Analyse statique uniquement : lecture des structures PE, métadonnées Delphi et table .pdata, désassemblage objdump des deux corps WriteEeprom.

| Observation | Lucas5asTools.64.exe | MemsMapper.EU2.64.exe |
|---|---|---|
| Métadonnée WriteEeprom (offset de fichier) | 0x471903 | 0x49FE23 |
| Taille du corps identifié par .pdata | 470 octets | 470 octets |
| Instructions désassemblées | 92 | 92 |
| Appels dans le corps | 9 | 9 |
| Paramètre de reprise identifié | AResumeAddress | AResumeAddress |

Les suites de mnémoniques des deux corps sont identiques. La routine parcourt le contenu de l'image octet par octet ; elle maintient une position de reprise, avance après les quatre appels de transport et met à jour la progression. Ce résultat va au-delà de la simple présence d'un nom de méthode. Il ne prouve ni la persistance de cette position après arrêt du programme, ni l'atomicité du stockage matériel, ni une restauration automatique, ni la préservation des champs non concernés. Aucun protocole d'écriture générique n'est ajouté au logiciel. Source externe relue : https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm (Read/Verify/Write/Hex), notamment vérification et risque de données invalides.

### Intégration effective

- Bouton « Sauvegarder le 5AS » : appel au worker saveLiveNamedConfiguration du lot 09, acquisition fraîche, sauvegarde nommée des six réglages dans un nouveau fichier et relecture de ce fichier. Ne sauvegarde pas les modifications encore présentes à l'écran comme si elles étaient l'état physique.
- Bouton « Annuler les modifications locales » : rétablit les valeurs initialement chargées, sans communication ni modification du boîtier. Activé uniquement si le projet est modifié.
- Un échec de lecture ne détruit plus le projet local précédent. Nouveau validateur settingsFromFields : six valeurs requises, types et limites contrôlés avec le schéma existant, métadonnées ignorées ; aucun remplacement partiel ou ajustement silencieux des valeurs hors limites.
- Tests synthétiques ajoutés pour les champs manquants, valeurs incorrectes, types et conservation du résultat précédent. Aucune compilation ou exécution de tests.
- 8 nouveaux textes par langue (clés 297762140–297762147), 64 traductions supplémentaires, total cumulé 48 textes dans huit langues soit 384 entrées. Aucun autre écran modifié.

Bilan : 20/26 lignes code métier et 20/26 raccordement écran ; vérification physique après écriture partielle. Les boutons de sauvegarde et d'annulation complètent les lignes déjà comptées. Écriture et restauration physiques non réalisées : aucune case code cochée pour ces deux fonctions. Aucune validation matérielle ou compilée. Aucun changement de DLL, workflow, numéro de version ou publication. Aucun run lancé.

## Lot 12 — contrôle après interruption, sans réécriture automatique

Base : 2058b5c7bd56ea39c7778e9154508e5fc48c6a23. Les deux exécutables joints ont été rouverts et leurs SHA-256 recalculés, identiques au lot 01. Analyse statique des métadonnées et du code appelant WriteEeprom.

Résultat nouveau vérifié : dans Lucas5asTools, la référence directe à WriteEeprom se trouve à l'adresse virtuelle 0x97D729, dans le corps 0x97D320–0x97D8A2 (adresses PE, pas des adresses de boîtier). Le champ transmis par référence pour la position de reprise est remis à zéro après le retour de la routine et dans un chemin de traitement d'exception (instructions aux adresses virtuelles 0x97D773 et 0x97D793). Ce constat établit que la position n'est pas nécessairement conservée. Il ne démontre ni une reprise après redémarrage, ni une restauration automatique. Dans MemsMapper, la métadonnée de la méthode a été retrouvée, mais aucun appel direct correspondant n'a été établi par cette recherche : pas de conclusion sur son code appelant. La documentation Revill https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm confirme la vérification par relecture et le risque des écritures invalides.

Intégration effective :
- inspectRecovery compare une acquisition fraîche aux deux références de six réglages : origine, cible, mélange, valeur inattendue, références identiques ou lecture indisponible. Une valeur modifiée parmi les paramètres supposés inchangés est également détectée. Aucune valeur partielle publiée sur échec de lecture. Comparer les six valeurs ne prouve ni l'identité du boîtier ni l'intégrité de toute sa mémoire.
- Le worker inspectLiveConfigurationRecovery valide les deux fichiers JSON avant toute transaction, puis réutilise la double lecture existante et le contrôle de retour au mode normal. Aucun nouvel accès mémoire, aucune commande d'écriture, aucune reprise automatique.
- Bouton « Contrôler après interruption » dans la fenêtre déjà autorisée : choix des deux fichiers, résultat explicite, détail origine/cible/valeur lue des six paramètres. L'opération reste en lecture seule. Pas de modification du projet chargé.
- Tests synthétiques ajoutés pour les six résultats, les valeurs inattendues sur paramètres supposés inchangés, les références identiques, le nombre de lectures et les échecs. Non compilés, non exécutés.
- 11 textes nouveaux dans les huit langues (297762148–297762158) : 88 entrées supplémentaires, total cumulé 59 textes par langue, 472 traductions.

Bilan : 21/27 lignes de code métier et 21/27 lignes raccordées à l'écran, dont une nouvelle fonction de diagnostic après interruption. L'écriture et la restauration physiques restent non intégrées ; la vérification après écriture reste partielle. Aucune validation compilée ou matérielle. L'utilisateur a confirmé qu'aucun run ne doit être lancé avant la fin des travaux. Aucune modification DLL, workflow, numéro de version ou publication.

## Lot 13 — écriture, vérification et restauration des six réglages nommés

Base : ede1f5872fe54134719d8c086525b9787d473972. Les quatre sources du lot 13 ont été enregistrées avant l'interruption de la réponse précédente, jusqu'au commit 96b0868f76c43542663313c19ac73e56c804512e. Relecture de ces sources et comparaison GitHub avec la base, sans compilation ni exécution. La documentation publique Revill (https://andrewrevill.co.uk/5ASCloningPart2.htm, sections relatives aux deux motifs LED, à la pile faible, aux clignotants et au contacteur de capot) a été rouverte et confirme la signification des six réglages. La documentation Portman et les preuves des lots 11–12 décrivent le mode de configuration ; ne pas assimiler ces preuves à une validation matérielle du transport nouvellement intégré.

### Code et écran

- Transaction nommée : double lecture préalable, comparaison avec la référence actuelle, conservation des bits non concernés dans les octets partagés, absence d'écriture si aucune différence, relecture après chaque opération et double contrôle final. Arrêt à la première erreur, sans réessai automatique.
- Worker et interface : deux commandes explicites d'écriture et de restauration des six valeurs, sélection de la référence actuelle et du fichier cible/sauvegarde, présentation des différences et confirmation. Résultats distincts : référence non conforme, inchangé, échec, vérifié, retour au diagnostic non confirmé.
- Restauration limitée aux six valeurs nommées ; aucune restauration intégrale de la mémoire, aucun accès générique exposé, aucune modification du code d'association ou des identifiants. Le retour au diagnostic exige une nouvelle réponse normale.
- Tests synthétiques ajoutés (non exécutés) : conservation des autres bits, transaction aller/retour, absence d'écriture si référence obsolète ou identique, échecs de lecture et d'écriture, écho sans modification effective.

### Traductions et vérifications du 12 décembre

15 nouvelles clés (297762159–297762173) dans chacun des huit catalogues FR/EN/DE/IT/ES/PT/NL/JA, soit 120 nouvelles entrées. Actualisation de la clé 297762102 dans les huit langues pour distinguer modification locale et écriture confirmée, et indiquer la nécessité de validation sur banc. Les 74 clés cumulées par langue sont présentes et non vides (592 entrées au total). Contrôle statique du raccordement des deux boutons au worker et des résultats ; comparaison GitHub du périmètre des sources. Les textes et les tests n'ont pas été contrôlés dans un exécutable.

### Bilan et limites

24/27 lignes disposent d'une implémentation source et d'un raccordement écran ; pour les trois lignes nouvellement cochées, la preuve et la validation physique restent incomplètes. La conservation des bits non concernés est une propriété du calcul logiciel, non une démonstration de la conservation de toute la mémoire physique. La persistance après coupure d'alimentation, les éventuelles copies redondantes, les délais de programmation et le comportement effectif des variantes restent à confirmer avant de considérer les opérations d'écriture comme validées. La reprise après interruption est une nouvelle lecture et un diagnostic, pas une réécriture automatique. Aucun envoi réel au boîtier, aucun run, aucune compilation.

Trois lignes encore sans code : verrouillage centralisé, configuration du klaxon, historique des alarmes. Poursuivre la recherche de preuves propres au 5AS pour ces fonctions sans extrapoler le 10AS. Aucune modification DLL, workflow, numéro de version ou publication.

## Lot 14 — séparation 5AS/10AS et tests des sorties de verrouillage

Base : 768487dfa761611bd785491c9869988d9735c1fe. Les deux binaires fournis ont été rouverts, SHA-256 recalculés identiques au lot 01. Analyse statique Python des sections PE, des pointeurs de chaînes Delphi et des métadonnées, puis désassemblage objdump. Aucun binaire lancé.

### Rectification de provenance (remplace les conclusions antérieures relatives au capot)

Dans Lucas5asTools, les instructions 0x87B933–0x87B94B et 0x87B9A8–0x87B9C0 établissent que le type de famille est lu au début de chaque enregistrement de 64 octets de la table à 0xAB58C8. Le type est donc situé AVANT le pointeur du libellé (8 octets avant), et non 56 octets après ce dernier (qui est le début du record suivant). La table des paramètres Live à 0xAB4478 est indexée avec un pas de 104 octets, démontré à 0x876377–0x876399. Les mêmes structures de données ont été relues dans MemsMapper.

Les deux tables EEPROM comprennent 24 descripteurs de type 0A et 55 de type 0B. Les tables Live comprennent 19 descripteurs 0A et 31 descripteurs 0B. Les descripteurs capot à 0x6B4C90 et 0xA1FA98 (offsets du pointeur dans les fichiers) appartiennent bien au 5AS. Correction du commentaire source et de la ligne du suivi, sans changement du décodage. Le verrouillage centralisé, le mode sonore et les cinq événements restent 0B dans les deux tables ; les descripteurs d'événements existent aussi dans la table EEPROM mais de type 0B, ce qui ne permet pas de transposer leur décodage.

### Nouvelles preuves distinctes : tests de sorties 5AS

Les méthodes ForceDoorLockMotors, ForceDoorUnlockMotors et ForceSuperlockMotors ont été localisées par leurs métadonnées Delphi et leurs corps désassemblés dans les deux exécutables. Entrées des méthodes PE (Lucas5asTools / MemsMapper) : verrouillage 0x878DA0 / 0x8A72C0 ; déverrouillage 0x879040 / 0x8A7560 ; superverrouillage 0x8792E0 / 0x8A7800. Les branches propres au type 0A établissent trois couples de commandes distincts ON/OFF. ForceHorn confirme le test déjà connu. Les deux binaires utilisent du code partagé ; cette concordance ne vaut pas deux validations indépendantes.

La fiche Faultmate SM034 (https://www.blackbox-solutions.com/site/product?sku=SM034, aide 1.22) confirme les tests des sorties de verrouillage et du klaxon pour le 5AS, ainsi que l'existence de l'historique et du mode sonore. Le bulletin Rover « Alarm - self test facility awareness » (https://workshop-manuals.com/rover/400-technical-bulletins/electrical_and_instruments/alarm_self_test_facility_awareness/alarm_self_test_facility_awareness/) confirme le diagnostic des entrées sur les véhicules 5AS équipés de centralisation. La documentation Revill https://andrewrevill.co.uk/5ASCloningPart2.htm confirme les limites du décodage de l'historique. Aucune commande de lecture de cet historique ni adresse 5AS du réglage sonore/centralisation n'a été démontrée.

### Intégration autorisée pour le banc

Ajout d'un bouton de tests des sorties de verrouillage dans le panneau 5AS, menu trois choix, confirmation explicite exigeant un banc isolé et des charges témoins adaptées, aucune utilisation avec les actionneurs mécaniques branchés. Le transport normal existant est réutilisé : un seul test à la fois, durée de 250 ms choisie comme impulsion d'observation des voyants (non une durée moteur constructeur), tentative d'arrêt même en cas d'erreur ou d'annulation. Le message existant ne prétend pas confirmer une action physique. Aucune écriture de configuration associée, aucune nouvelle commande d'association. Tests synthétiques des trois couples, des identifiants non identifiés et de la durée préparés, non exécutés. Six textes dans chacune des huit langues (48 nouvelles entrées, 640 cumulées). Le bouton reste désactivé hors connexion.

Bilan configuration inchangé : 24/27 lignes de code et écran, trois réglages/historiques restent sans implémentation. Les trois nouveaux tests de sorties sont un complément distinct pour le banc, pas un remplacement de la configuration du verrouillage. Aucun essai compilé ou matériel. Aucune modification DLL, workflow, numéro de version ou publication. Aucun run lancé.

## Lot 15 — correction des tests de verrouillage : marche et arrêt distincts

Autorisation explicite utilisateur : ne pas substituer une durée arbitraire aux valeurs d'origine ; utiliser Marche et Arrêt. Base f38b90602bdeeb45721d0654a6f14008f40b5661.

- Retrait de la durée logicielle de 250 ms ajoutée au lot 14. Les couples Marche/Arrêt identifiés au lot 14 restent inchangés. Aucune durée constructeur n'est affirmée : les preuves déjà consignées établissent les commandes distinctes, pas une temporisation constructeur.
- Le bouton Marche propose verrouillage, déverrouillage, superverrouillage. Un bouton Arrêt distinct arrête la sortie sélectionnée. Essais exclusivement sur le banc isolé à voyants et sans moteurs raccordés. Aucun arrêt automatique sur un délai inventé. Un arrêt est tenté sur échec de marche, annulation et avant fermeture du port ; un arrêt dont la transmission échoue laisse la possibilité de réessayer. L'émission d'un ordre ne confirme jamais l'état physique.
- Pas de chevauchement avec un autre test ou une transaction de configuration/lecture/apprentissage pendant le test actif. Le cycle conserve l'état potentiellement actif, pas une affirmation de l'état réel du relais. Les trois essais historiques klaxon/LED/feux et leur durée logicielle existante de 900 ms restent inchangés ; cette durée n'est pas revendiquée comme constructeur.
- Tests synthétiques du démarrage, arrêt, absence de deuxième marche, échecs de transmission, possibilité de réessai, isolation des trois essais historiques. Non compilés, non exécutés.
- Six nouveaux textes par langue (297762180–297762185), soit 48 entrées ; six textes du lot 14 actualisés par langue pour supprimer la référence à une impulsion automatique. Total 86 clés par langue, 688 entrées cumulées.

Bilan configuration inchangé : 24/27 lignes, trois fonctions de configuration encore non intégrées. Les trois sorties de verrouillage sont raccordées en marche/arrêt mais non testées sur le banc. Aucun run ni compilation ni modification DLL, workflow, version ou publication.

## Lot 16 — essais sur véhicule et limites des temporisations

Base : 78ebd0d8a4d99dda806822d6875b61a118734c37. Demande utilisateur : les essais doivent aussi pouvoir être validés sur la Mini, sans durée arbitraire ni restriction injustifiée au banc.

Sources publiques relues le 12 décembre 2026 :
- https://www.blackbox-solutions.com/site/product?sku=SM034, rubrique Outputs : tests ON/OFF séparés pour serrures, feux, LED et avertisseur. Aucun délai constructeur de forçage moteur indiqué.
- https://andrewrevill.co.uk/MEMS3LucasImmobiliserSupported.htm, rubrique Test Outputs : forçage ON/OFF. Aucune durée admissible de maintien du moteur de serrure établie.
- https://www.theminiforum.co.uk/forums/topic/351341-remote-central-locking-keyless-entry-kit-that-will-work-with-rover-fob/ : retour d'expérience sur un 5AS de rechange indiquant environ une seconde en fonctionnement normal, pas une spécification constructeur ni une preuve de limitation en mode test.
- https://doczz.net/doc/6117716/diagnosehandbuch---miniscene-unterfranken : tableau Mini 5AS et TestBook. Ne démontre pas la présence de moteurs de centralisation sur la Mini de l'utilisateur.

Décision : suppression de la mention exclusive « banc » dans les textes des commandes de verrouillage. Les mêmes commandes sont utilisées pour le diagnostic sur véhicule équipé ; aucune détection de banc ou liste de firmwares n'est introduite. Les trois couples Marche/Arrêt, la gestion d'erreur et l'interdiction de chevauchement restent inchangés. Pour un moteur réel, ne pas maintenir une sortie forcée ; vérifier au préalable sa durée admissible et le comportement de la sortie en mode diagnostic, à défaut effectuer le contrôle électrique avec charges témoins adaptées. Ne pas prétendre que le 5AS limite automatiquement la durée d'un forçage. Sur véhicule immobilisé, moteur arrêté, vérifier que les équipements sont présents, garder un accès mécanique, ne laisser personne enfermé, vérifier le retour à l'état normal. Une sortie absente ne constitue pas un échec de la communication.

Les 900 ms existantes des trois autres tests restent une durée d'interface historique et non une valeur constructeur. Ne pas les présenter comme validées. Aucun délai de substitution ajouté, aucune calibration du boîtier modifiée.

Contrôles prévus : banc — mesurer la durée et les niveaux des sorties en fonctionnement normal et en diagnostic, contrôler l'arrêt effectif ; véhicule — vérifier les sorties effectivement installées, les états réels et le retour à l'état normal. Tant que la durée admissible du moteur et le comportement de forçage ne sont pas établis, la validation sous charge moteur reste ouverte. Le logiciel ne fournit pas de preuve d'action physique à partir d'une transmission série.

Traductions : actualisation de six clés existantes par langue (174, 178, 179, 181, 182, 183 de la série 297762xxx) dans les huit langues. Aucune nouvelle clé, 688 entrées cumulées. Aucun changement de disposition, protocole, DLL, workflow, numéro de version ou publication. Aucun run ou compilation lancé. Bilan inchangé 24/27 lignes de configuration, trois fonctions de configuration encore ouvertes.

## Lot 17 — entrées de diagnostic : confirmation du repérage et raccordement écran

Base : 83900af753d4592f0ee2a606166018ca6f4ab76a. Les deux fichiers fournis ont été relus directement ; SHA-256 recalculés identiques au lot 01. Lecture statique de la table des paramètres de 50 entrées (pas de 104 octets, bases fichier 0x6B3278 et 0xA1E080) et désassemblage de ReadParameters dans les deux PE.

### Preuve nouvelle concernant les indices de trame

- Lucas5asTools : ReadParameters à 0x875F50. Les instructions 0x876110 et 0x876161 distinguent les requêtes des familles 0A et 0B. 0x8761ED–0x876246 copient le premier octet reçu dans un tableau d'un octet, lisent le reste de longueur moins un puis concatènent les tableaux. Le tampon décodé inclut donc l'octet de longueur à l'indice zéro. 0x876377–0x876395 indexent le descripteur sur 104 octets. 0x876494–0x8764AC lisent l'octet sélectionné, le décalent selon le bit du descripteur et le masquent par 1.
- MemsMapper : ReadParameters à 0x8A4470. Même construction du tampon aux instructions 0x8A4714–0x8A4766 ; même choix de colonne selon la longueur à 0x8A4786–0x8A47EC ; même indexation à 0x8A4897–0x8A48B5.
- Les onze descripteurs 0A, identifiants 08–12 hex, ont chacun deux colonnes de position identiques. Les positions utilisées dans notre décodeur (14 et 15) concordent donc avec les deux logiciels pour les deux variantes de longueur. Cette preuve statique ne démontre ni les niveaux réels sur la Mini, ni la polarité mécanique. Les valeurs sont présentées comme des bits logiques lus et non comme portes ouvertes/fermées.

### Recherche des trois fonctions restantes

Nouvelle vérification des symboles et des 50 entrées dans les deux binaires : les cinq descripteurs Alarm Event 1–5 sont 0B et non 0A ; aucune entrée Live 0A ne porte ces libellés. La documentation officielle du produit Faultmate SM034 (https://www.blackbox-solutions.com/site/product?sku=SM034, aide 1.22, rubriques Settings/Read Fault Codes/Inputs) confirme deux variantes 5AS et une disponibilité variable des fonctions, le choix du son continu/pulsé et les cinq événements. Elle ne donne pas les commandes ou l'encodage. Revill, https://andrewrevill.co.uk/5ASCloningPart2.htm, paragraphe précédant la liste des propriétés, confirme l'historique mais indique ne pas avoir décodé les octets correspondants. Il mentionne également une modification de sortie moteur dont les effets parasites sur la LED ne permettent pas de conclure à un réglage fiable de centralisation. Les seuls symboles des deux EXE concernant le mode sonore et l'historique portent e1/l1 (famille 10AS d'après les descripteurs). Le dépôt Portman ne contient pas de dump de firmware 5AS exploitable dans son dossier 5AS (inventaire de l'arbre HEAD). Aucune nouvelle commande ni adresse spécifique 5AS démontrée pour ces trois fonctions. Ne pas les déclarer terminées.

### Intégration effective

Les onze champs déjà calculés par decodeRevillInputLevels et transmis par packetValues étaient absents de show5AsFields. Ajout des lignes disponibles à la suite des dix lignes historiques de la table 5AS, sans supprimer ou renommer ces dernières. Niveau 0/1 explicite et aide commune sur la polarité non validée. Un champ absent ne crée pas une ligne ni une valeur par défaut. Les données sont effacées par les mécanismes existants sur lecture échouée et déconnexion. Les mises à jour utilisent la lecture normale existante, sans requête supplémentaire. Les tests synthétiques du lot 04/07 couvrent déjà les onze bits, leur indépendance et les trames partielles ; aucune modification des tests ni exécution dans ce lot.

14 textes nouveaux (297762186–297762199) par langue, 112 entrées nouvelles, total 100 clés par langue, 800 traductions cumulées. Contrôler la lisibilité réelle après compilation. Ce diagnostic d'entrées aide à rechercher les causes de fausses alarmes mais ne remplace pas l'historique stocké.

Bilan configuration inchangé : 24/27 lignes de code et écran. Trois fonctions restent à résoudre. Complément distinct : 11 entrées désormais raccordées à la table existante, 0 validation physique. Aucun changement de DLL, workflow, version, publication ou temporisation. Aucun run ni compilation.

## Lot 18 — audit avant compilation et limites des sources disponibles

Base : ade5435f1781533977cd3023ce5ab571af2d8bf0. Demande utilisateur : intégrer les fonctions puis lancer un run. Aucun run intermédiaire.

### Recherche ciblée : résultat et limite

Relecture effective des deux EXE joints, SHA-256 inchangés (valeurs du lot 01). Analyse des deux tables de descripteurs de configuration (79 entrées, pas de 64 octets, bases fichier 0x6B46C8 et 0xA1F4D0). Pour les deux exécutables, indices de descripteur identiques : Superlocking Enabled 21 (0A), Bonnet Switch Grounded When Bonnet 23 (0A), Central Door Locking when Alarm Armed 53 (0B), Alarm Sound 68 (0B), Alarm Event 1–5 74–78 (0B). Ces résultats confirment les précédents lots et ne fournissent pas de nouvel encodage 5AS.

Sources réellement consultées :
- https://www.blackbox-solutions.com/site/product?sku=SM034 : aide 1.22, deux variantes ; cinq événements et choix continu/pulsé attestés, mais aucune adresse ni commande publiée pour ces fonctions.
- https://andrewrevill.co.uk/5ASCloningPart2.htm : mémoire des cinq événements connue, octets non décodés ; effet de la modification de la sortie moteur non concluant.
- https://rovermems.com/5as/application.html et https://rovermems.com/5as/index.html : les réglages et la réponse normale publiés ne donnent pas les trois encodages recherchés.
- https://www.the-t-bar.com/forum/pscan-uk-diagnostic-tool-forum/98318-interrogating-lucas-5as : témoignage du développeur pscan en 2023, historique non proposé.
- https://workshop-manuals.com/rover/400-technical-bulletins/electrical_and_instruments/alarm_self_test_facility_awareness/alarm_self_test_facility_awareness/ : bulletin Rover 0015 du 20/09/1995, autodiagnostic des entrées pour véhicules 5AS équipés de centralisation, pas de commande de lecture de mémoire d'événements.

Les trois lignes configuration/historique restent ouvertes. Aucun bouton factice et aucune extrapolation des descripteurs 10AS. Une nouvelle source fournissant un échange diagnostic 5AS ou une comparaison contrôlée d'événements serait nécessaire pour poursuivre utilement.

### Corrections effectives dans le programme

- Après écriture/restauration vérifiée (ou paramètres déjà identiques et relus), le worker transmet les six valeurs vérifiées au dialogue, qui actualise les champs, le point de référence et le détail. Les valeurs d'une opération non vérifiée ne sont jamais présentées comme l'état réel. Le projet local précédent reste conservé en cas d'échec.
- Les quatre voies de sauvegarde (copie depuis la fenêtre, sauvegarde fraîche, copie issue d'une image, copie éditée) réutilisent désormais un seul helper : fichier temporaire voisin, écriture et relecture validée, renommage sans remplacement du fichier existant. Aucun fichier de destination supprimé sur échec. Pas de garantie de persistance matérielle après coupure revendiquée.
- Tests source ajoutés pour création, réouverture, refus de remplacement, destination invalide, nettoyage des fichiers temporaires et publication des valeurs uniquement en cas de comparaison vérifiée. Aucune exécution.
- Les messages existants sont réutilisés ; aucune nouvelle clé ni changement de présentation. Total 800 traductions dans huit langues.

Bilan : 24/27 lignes de configuration raccordées ; 6 sorties et 11 entrées intégrées au code, toujours non validées physiquement. Trois fonctions non résolues, donc ne pas qualifier le travail de complet. Aucun run ni compilation, aucun changement de DLL, workflow, numéro de version ou publication.


## Lot 19 — ordre de priorité utilisateur : 5AS multigénération, puis contrôle SRS-RC5, puis 10AS

Décision utilisateur du 12 décembre 2026 : achever le chantier 5AS sur toutes les générations MEMS réellement compatibles avant d'entamer le 10AS. Vérifier également l'intégralité du diagnostic SRS-RC5/EC5. Base 6b3dcbe89e441363d4dccd018d3ba2b3b6ab3401. Ce lot est documentaire ; aucune nouvelle commande ni modification du programme.

### Plan de travail prioritaire

| Tâche | État au lot 19 |
|---|---|
| P5AS-01 Configuration de centralisation | [ ] Commande et encodage 5AS à établir |
| P5AS-02 Configuration sonore | [ ] Commande et encodage 5AS à établir |
| P5AS-03 Historique d'alarmes | [ ] Lecture et décodage 5AS à établir |
| P5AS-04 Diagnostic direct indépendant de la génération moteur | [~] Code indépendant, câbles et variantes à valider physiquement |
| P5AS-05 Compatibilité MEMS 1.6 | [~] Priorité active : terminer les fonctions spécifiques et leurs contrôles avant P5AS-06 |
| P5AS-06 Compatibilité MEMS 1.9 | [~] Après clôture P5AS-05 ; audit lot 29 conservé |
| P5AS-07 Compatibilité MEMS 2J | [~] Après clôture P5AS-06 ; interface existante et corrections lot 30 à valider |
| P5AS-08 Compatibilité MEMS 3 | Différé dans un chantier séparé : rétablir d'abord la communication réelle MEMS3, puis reprendre les fonctions 5AS compatibles |
| P5AS-09 MEMS 1.3 | Hors périmètre — décision explicite utilisateur du 12/12/2026 : ne plus rechercher le 5AS pour le MEMS 1.3 |
| P5AS-10 Validation transversale et traductions | [ ] Contrôles par génération au fur et à mesure ; clôture du périmètre actif 1.6/1.9/2J, hors chantier MEMS3 différé |
| PRC5-01 Audit SRS-RC5/EC5 | [~] Premier inventaire ci-dessous |
| P10AS-01 Développement 10AS | [ ] Différé jusqu'à achèvement du chantier 5AS actif et contrôle RC5 |

Sources de compatibilité consultées : https://pscan.uk/features/mems16.html ; https://pscan.uk/features/mems19.html ; https://pscan.uk/features/mems2j.html ; https://pscan.uk/features/mems3.html ; https://pscan.uk/features/mgf.html ; https://pscan.uk/features/elises1.html ; https://pscan.uk/features/mini.html. Les montages dépendent des véhicules, marchés et variantes ; la génération moteur ne suffit pas à identifier le système d'alarme. Les pages 1.6/1.9/2J/3 annoncent la fonction d'apprentissage du code EMS du 5AS (ou autre système selon véhicule pour MEMS3). Aucun montage d'origine MEMS1.3 + 5AS démontré par ces sources.

Constat code : othercontrolunitstab.h, construction du worker 5AS vers lignes 190–192, connect5As vers 1644 ; lucas5asreader.h : transport indépendant de la famille MEMS. En revanche engineImmobiliserConnected vers 1033–1036 exige Mems2J pour l'interface d'association côté moteur. Ne pas supprimer cette condition sans disposer des procédures propres aux autres familles. Aucun changement de comportement des calculateurs.

### Premier contrôle RC5/EC5

Sources : rc5protocol.h, rc5protocol_test.cpp, othercontrolunitstab.h ; registre existant 17_COMPLEMENTS_RC5_CABLAGE_VEHICULES_ET_VERIFICATIONS_SESSION187_20261121.md ; https://www.blackbox-solutions.com/site/product?sku=SM040 ; https://pscan.uk/features/mini.html ; https://pscan.uk/features/mgf.html.

| Fonction RC5 | État |
|---|---|
| Connexion, ping, déconnexion | Code présent, essai réel non établi |
| Lecture des défauts | Code présent |
| Effacement explicite et relecture | Code présent, validation physique ouverte |
| Distinction présents/mémorisés | Code présent |
| 24 descriptions connues et variantes historiques | Code présent ; Faultmate annonce jusqu'à 28 types de défauts ; compléter seulement sur preuve |
| Identification interne ID 1–14, type système, code-barres | Documentée Faultmate, non raccordée dans le lecteur RC5 |
| Rythme du dialogue | Écart déjà signalé au registre 17 : délai de 200 ms après ping dans la référence RoverMEMS, absent à la connexion actuelle |
| Contrôle d'intégrité des réponses longues | Somme additive supposée par notre code ; preuve physique à obtenir |
| Variantes et câbles | Vérifier le boîtier réellement monté et la ligne de diagnostic ; RC5 n'est pas tous les SRS Rover/MG |

Ne pas intervenir sur les circuits pyrotechniques. Contrôler le diagnostic sans déclenchement ni simulation d'activation d'airbag. Distinguer compilation, test synthétique et essai réel. Aucun run, aucune modification DLL, affichage, commandes, version ou publication. Le tableau des 27 fonctions de configuration reste 24/27 ; ce plan étend le périmètre de validation sans compter les tâches nouvelles comme terminées.


## Lot 20 — P5AS-01 : preuve constructeur de configuration par véhicule et limites du réglage individuel

Base de travail : 83f801d44d5e78327d3618b05b63434297567000 (run 383 déjà lancé, non modifié). 12 décembre 2026.

- Nouvelle preuve primaire : bulletin Rover 0030, édition 1, référence R8101bu du 01/10/1997, pages 1–2, consultées visuellement dans https://www.uscars.biz/uscars/mini-documents/Rave_CD_Mini_Tech_Bulletins.pdf#page=39 (pages PDF 39–40). Rover indique que deux références non préprogrammées remplacent de nombreuses variantes préprogrammées, avec configuration par modèle et territoire via TestBook. Le bulletin distingue la génération à deux connecteurs (gris 26 voies et blanc 12 voies, parfois inutilisé), et précise l'introduction sur Mini dès MY95, VIN de départ 103113. Il ne publie ni commande de configuration individuelle du verrouillage, ni format des données.
- Manuel atelier Rover 200 1995–1999, opération 86.26.01 : https://workshop-manuals.com/rover/200/electrical/repairs/central_door_locking_cdl_ecu/ confirme le calculateur commun alarme et centralisation. Cela ne démontre pas un paramètre individuel équivalent au descripteur 10AS.
- Bulletin Rover 25/MG ZR reproduit à https://rimmerbros.com/c/MG-Rover-200-25-MG-ZR-Vehicle-Information : une incompatibilité de configuration ZCS peut affecter le superverrouillage. Preuve que le codage véhicule affecte cette fonction, pas preuve d'un réglage indépendant de centralisation.
- La documentation Faultmate SM034, version 1.22, distingue les essais de sorties et les 32 blocs de codage destinés aux variantes véhicule. Aucun champ nommé de centralisation dans sa liste des réglages généraux. Ne pas déduire une absence matérielle de la fonction d'un connecteur non utilisé ou d'une absence d'action mécanique. Ne pas transposer les descripteurs 0B/10AS.
- P5AS-01 reste ouvert : le paramètre individuel, son existence sur chaque variante et son encodage ne sont pas établis. Prochaine source utile : documentation technique spécifique du réglage ou résultat diagnostic de référence d'un atelier agréé pour le boîtier concerné. Les tests de sorties existants restent distincts.

### Vérification complémentaire de P5AS-02 et P5AS-03 (sans les déclarer achevés)

- P5AS-02 : manuel électrique Rover 200 1996–1999 https://workshop-manuals.com/rover/200-electrical-library/description_and_operation/anti_theft_and_engine_immobilisation_operation/the_perimetric_alarm/ indique une durée de sonnerie de 25–30 secondes en alarme normale. Ce n'est pas une durée de test de sortie, ni le codage continu/pulsé. Faultmate confirme le réglage sonore mais n'en publie pas l'encodage.
- P5AS-03 : nouvelle divergence à prendre en compte : le Diagnose-Handbuch, pages imprimées 19 et 25 (https://doczz.net/doc/6117716/diagnosehandbuch---miniscene-unterfranken), indique quatre derniers déclenchements lisibles par TestBook pour les Rover 200 et 400 5AS. Faultmate SM034 annonce cinq événements. La différence peut relever de la version de boîtier ou du logiciel de diagnostic ; aucune cause n'est prouvée. Le futur décodeur ne devra pas imposer cinq événements à toutes les variantes et devra distinguer événement absent, inconnu et non lu. Aucune trame spécifique établie.

Bilan : 24/27 lignes de configuration raccordées, 3/27 non intégrées. P5AS-01/02/03 restent ouvertes ; aucun changement de statut du plan 19. Pas de modification de code, d'affichage, de DLL, de workflow ou de version. Aucun nouveau run ni publication. Le prochain lot doit privilégier une source technique nouvelle plutôt que répéter la lecture des deux exécutables.


## Lot 21 — priorité TestBook : références constructeur et périmètre des quatre événements

12 décembre 2026. Base du suivi : 629639fde8466a3ccd4ceed5eb234ef21eb7dee1. Demande utilisateur : privilégier TestBook et la documentation Rover. Sources réellement consultées dans ce lot :

- Rover Deutschland, note technique 35/96, C. Ludwig, novembre 1996, reproduite dans https://allbrit.de/downloads/TestBook/TestBook_Systeminfo.pdf#page=4 : Mini MY97, à partir de BD134455, système 5AS de même conception que Rover 200. Le document recommande explicitement le CD Rover 200 DRC0007 (anglais) ou DRCG007 (allemand) pour la programmation des télécommandes. Cela identifie la famille de ressources à examiner, sans prouver que toutes les fonctions 200 sont présentes sur Mini. La même note identifie le diagnostic EC5 de Mini avec la documentation Rover 200 ; à conserver pour PRC5-01 sans changer la priorité. Le texte PDF a été récupéré, mais les captures visuelles demandées ont échoué côté serveur ; les constats sont limités au texte extrait. Aucun CD n'a été récupéré ni analysé.
- Manuel officiel Rover Deutschland GmbH, Diagnose-Handbuch, 3e édition février 1999, https://doczz.net/doc/6117716/diagnosehandbuch---miniscene-unterfranken : p.19 Rover 200 et p.25 Rover 400, lecture des quatre derniers déclenchements par TestBook. P.3 Mini, la rubrique spécifique d'historique n'est pas renseignée (elle ne figure pas dans le tableau Mini) : ne pas transformer la preuve 200/400 en validation Mini. Retenir quatre événements comme référence constructeur pour ces applications ; ne pas inventer un cinquième ni tronquer une réponse plus longue démontrée.
- https://www.mgfcar.de/library/Anti_theft_alarm_and_central_door_locking.htm : documentation électrique MGF, mêmes fonctions générales alarme/centralisation avec variantes de motorisation MEMS1.9 MPi, MEMS2J VVC, MEMS3 MPi. Complément documentaire utile aux étapes 06–08, sans validation du transport ni des commandes propres à ces générations.
- https://workshop-manuals.com/rover/400-technical-bulletins/brakes/abs_5_0_diagnostic_corrective_actions/abs_5_0_diagnostic_corrective_actions/ : référence DRC0007 recoupée dans un autre bulletin Rover. Ce bulletin concerne ABS et n'apporte aucune trame 5AS.
- https://www.diag-auto.com/fr/mg-rover-appareil-diagnostic/352-cd-dref008-mg-rover-12.html : piste d'une édition française plus récente de diagnostic couvrant notamment les Rover 200/400. Contenu non examiné et équivalence fonctionnelle à DRC0007 non établie.

P5AS-01 : aucune nouvelle preuve de champ individuel de centralisation ; P5AS-02 : aucun encodage sonore confirmé ; P5AS-03 : référence constructeur quatre événements établie pour 200/400, pas de trame ni de preuve spécifique Mini. Ne pas confondre l'historique avec les états instantanés. Les 3 fonctions restent ouvertes. Prochaine recherche : documentation constructeur détaillée des menus diagnostic et interprétation des événements, en priorité famille Rover 200/400. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication. Bilan inchangé 24/27 raccordées, sans validation physique.


## Lot 22 — contrôle visuel du PDF TestBook transmis par l'utilisateur

12 décembre 2026. Document TestBook_Systeminfo.pdf, cinq pages, SHA-256 75d9fcba9de48e5dfe0ebd2b1b66aac6d2b8c3f9789546d0312616965a791ddb. Texte et images des pages examinés, en complément de la capture utilisateur. Le document complet fourni ici n'est pas le manuel Rover intégral : il ne contient pas les pages imprimées 19 et 25.

- Page PDF 1 (page imprimée 1) : référence DREG008 pour le diagnostic Mini, Rover 100, anciennes et nouvelles Rover 200/400, 600/800, 25/45/75. Cette référence est une nouvelle piste documentaire, distincte des CD historiques de novembre 1996.
- Page PDF 2 (page imprimée 3) : tableau constructeur Mini, 3AS sur les premiers modèles MEMS1.3 (GB seulement), 5AS avec MEMS1.6 au millésime 1996 puis MEMS2J au millésime 1997. Introduction du 5AS indiquée à partir de BD103113. Aucun montage Mini MEMS1.3 + 5AS prouvé. P5AS-05 et P5AS-07 : compatibilité de montage confirmée documentaire, aucune validation du code ni du matériel déduite. La page indique également avertisseur sonore, protection volumétrique uniquement sur cabriolet (micro-ondes), sensibilité non réglable, et capacité maximale de quatre télécommandes. Elle ne décrit ni le réglage de centralisation, ni le codage sonore, ni l'historique des alarmes.
- Page PDF 3 (page imprimée 4) : tableau des raccordements TestBook Mini, distinct des références de CD. Les lettres de raccordement ne constituent pas les schémas détaillés ni des numéros de broches.
- Page PDF 4 : confirmation visuelle de la note Rover 35/96 (novembre 1996), Mini MY97 à partir de BD134455 : système 5AS et EC5 de même conception que Rover 200 ; calculateur MEMS2J décrit comme identique à celui de Rover 800 KV6. Cela ne démontre pas une identité de firmware ou de calibration. Le diagnostic guidé Mini n'est pas disponible avec les programmes de substitution cités. Le constat documentaire du lot 21 est désormais vérifié visuellement.

P5AS-01/02/03 : aucune commande ou encodage supplémentaire établi. Bilan inchangé 24/27 lignes de configuration raccordées, validation physique ouverte. Aucune modification du programme, de la DLL, de l'affichage, du workflow ou du numéro de version ; aucun nouveau run ni publication. Le fichier PDF lui-même n'a pas été ajouté au dépôt.


## Lot 23 — manuel constructeur intégral, février 1999

Source utilisateur TESTBOOK.pdf, Rover Deutschland GmbH, Diagnose-Handbuch, 3e édition février 1999, 119 pages PDF, SHA-256 a1f902af07597c8a02e456330eec4478973b9de852852f09a6fdc8c53fc0e0aa, calculé sur le fichier réellement ouvert. Les pages imprimées sont décalées de quatre pages PDF. Les tableaux pertinents ont été examinés visuellement et les schémas AA/P/Q rendus à résolution supérieure.

- Correction des références des lots 20–21 : les tableaux historiques sont aux pages imprimées 18 et 24 (PDF 22 et 28), non 19 et 25. La colonne des variantes tardives indique quatre déclenchements lisibles par TestBook : Rover 200 à partir du millésime 1998, Rover 400 à partir du millésime 1997,5. La colonne antérieure est vide. MGF p.58 (PDF 62) : historique attesté à partir du VIN 25462, nombre non indiqué. Mini p.3 : historique non renseigné. Une omission documentaire n'est pas une preuve d'absence. P5AS-03 : preuve constructeur affinée, aucune commande ni structure de réponse publiée.
- P5AS-01 : MGF p.57–58, 5AS avec superverrouillage d'origine confirmé. Ne pas confondre présence du superverrouillage et existence d'un réglage individuel de centralisation. P5AS-02 : avertisseur sonore attesté dans les tableaux Mini/200/400/MGF, pas de codage continu/pulsé publié.
- Piste complémentaire nouvelle : p.58, réglage de la sensibilité du capteur volumétrique MGF explicitement réalisable avec TestBook. Mini, Rover 100, 200 et 400 : non réglable selon leurs tableaux respectifs. Ne pas extrapoler les descripteurs 10AS ; commande et encodage MGF à établir. Piste distincte à instruire, pas de modification du dénominateur historique 27 sans mise à jour du plan.
- P5AS-05/06/07 : p.3 et 7 confirment les montages MEMS1.6 + 5AS ; p.5 Rover 100, p.17 Rover 200 et p.23 Rover 400 confirment MEMS1.9 + 5AS ; p.17 et 57 confirment MEMS2J VVC + 5AS, p.3 Mini MPI. Ces preuves de montage ne sont pas des validations du code. MEMS1.3 + 5AS et MEMS3 ne sont pas démontrés par ce manuel. La Rover 825 Si MEMS2J utilise un CCU26VT, pas un 5AS (p.46).
- P5AS-04 / futur PRC5-01 : schémas constructeur P p.110 (PDF 114), Q p.111 (PDF 115), AA p.100 (PDF 104). Références de câble terminal respectives DTC0060A jaune, DTC0061A bleu, DTC0064A gris avec adaptateur DTC0058A pour AA. Tous trois utilisent DTC0006A et DTC0007A en amont. Ces dessins documentent les assemblages et non les broches internes ni les caractéristiques électriques ; ne pas en déduire un câblage KKL.
- CD DREG003 (p.1), DRMG009 MGF ; le DREG008 du PDF de cinq pages est une autre référence, ne pas les confondre.
- Autotest des entrées 5AS documenté pour Rover 200/400 et MGF p.13,19,30,59 : le voyant d'alarme confirme la réception d'un signal correct de microcontact. Ce n'est pas une lecture de l'historique.

Bilan : 24/27 raccordées, les trois fonctions restent ouvertes ; aucune nouvelle validation compilée ou physique. Le manuel est un guide de diagnostic et de raccordement, pas une spécification de trames. PDF non ajouté au dépôt. Aucune modification du programme, de la DLL, de l'affichage, du workflow ou de version. Aucun nouveau run ni publication.


## Décision utilisateur — périmètre 5AS (12 décembre 2026)

Le MEMS 1.3 est retiré du chantier Lucas 5AS sur ordre explicite de l'utilisateur. Clôture de P5AS-09 comme hors périmètre, sans la compter comme une fonction implémentée. Poursuivre les étapes relatives aux MEMS 1.6, 1.9, 2J et 3 selon les montages réellement compatibles. Cette décision ne change ni la compatibilité générale MEMS 1.3 du programme ni le diagnostic autonome du 5AS. Aucun changement de code, DLL, affichage, workflow ou version ; aucun run ni publication.


## Lot 24 — bulletin constructeur M6928BU et identification du CD DRM0009

12 décembre 2026. Base du plan : c3a64dd695dbcd1d0868edc254c119a17316354f. P5AS-09 (MEMS1.3) reste hors périmètre sur ordre utilisateur.

Source primaire reproduite : https://workshop-manuals.com/mg/mgf-technical-bulletins/electrical_and_instruments/alarm_sensitivity_error_sensor_range/alarm_sensitivity_error_sensor_range/ — bulletin MGF 0007, M6928BU, 04/03/1998. Texte consulté.
- P5AS-03 : le constructeur confirme que les versions récentes du 5AS MGF disposent d'un journal de déclenchements, consultable avec le CD DRM0009. Un déclenchement produit par un essai d'atelier peut devenir la dernière entrée : distinguer événement d'essai et événement à l'origine de la plainte. Aucun format ni encodage de réponse publié. Ne pas imposer quatre entrées à la MGF sur la seule preuve 200/400.
- Piste réglage volumétrique MGF, issue du lot 23 : le bulletin identifie le menu Security Information / Volumetric Adjust sur DRM0009. Il précise que le réglage de sensibilité est programmé par le 5AS et qu'aucune valeur chiffrée universelle de sensibilité n'est spécifiée. Nouveau capteur YWC105910 à partir du VIN 030082, adaptation possible des véhicules antérieurs avec YMQ103410. Ne pas inventer d'échelle de réglage, de commande ni de conversion. Piste distincte à instruire, hors compteur historique 27.
- P5AS-01/02 : le bulletin ne donne aucun encodage individuel de centralisation ou de mode sonore. Le guide TestBook 1 (https://www.uscars.biz/uscars/mini-documents/Rave_CD_tb12212e.pdf, PDF p.56, imprimée section Diagnostics p.16, capture visuelle vérifiée) situe le diagnostic Security de la MGF sur le raccordement P. La mention Sensitivity au bas de cette page concerne le MG RV8 et ne doit pas être attribuée à la MGF. Le bulletin M6928BU est la preuve spécifique MGF.
- Ressources à localiser : DRM0009 pour MGF en priorité historique et volumétrie ; DRE0008 (anglais) et DREF008 (français) pour Mini/100/200/400. Références commerciales DRE0008 et DREF008 recoupées sur https://www.britsdoc.com/brits-diagnostic-adaptor-list/ et https://www.diag-auto.com/fr/mg-rover-appareil-diagnostic/352-cd-dref008-mg-rover-12.html ; aucun contenu CD téléchargé ni étudié. Ne pas confondre DRM0009 avec DRMG009 allemand.
- Écart documentaire à conserver : le bulletin M6928BU atteste le journal sans préciser son nombre ; les tableaux du manuel 1999 donnent quatre événements pour les versions tardives 200/400, et une disponibilité MGF à partir du VIN 25462. Les cinq événements de Faultmate ne sont pas une preuve de format commun.

Bilan : 24/27 lignes de configuration raccordées, P5AS-01/02/03 toujours ouvertes. Le CD exact pour la fonction historique MGF est désormais identifié par Rover. Aucun nouveau code ni essai matériel ou compilé. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 25 — arrêt de la piste CD ; recoupement constructeur Lotus et distinction des sorties sonores

12 décembre 2026. Décision utilisateur : abandonner la recherche répétitive de CD TestBook et ne pas engager de dépenses. Aucune recherche de CD dans ce lot. P5AS-09 (MEMS1.3) reste exclu.

### P5AS-02 — mode sonore : nouvelle preuve constructeur indépendante

- Lotus Service Notes, section MN.1, p.358, édition 1998/03, reproduites à https://manualzz.com/doc/6280119/lotus-2004-elise-service-notes : la description de l'alarme Lucas 5AS montée de série sur Elise atteste explicitement une sonnerie du klaxon par impulsions. Le texte précise également que le fonctionnement peut varier selon le territoire. Ne pas confondre cette section avec les systèmes Cobra optionnels et leurs codes de clignotement.
- Rover 200 Electrical Library 1996–1999, https://workshop-manuals.com/rover/200-electrical-library/description_and_operation/anti_theft_and_engine_immobilisation_operation/the_perimetric_alarm/ : certains marchés utilisent un avertisseur distinct du klaxon. La durée totale de 25–30 secondes déjà relevée ne permet pas de déduire le mode continu/pulsé.
- MGF Electrical Library 2001, https://workshop-manuals.com/mg/mgf-electrical-library-2001/description_and_operation/anti_theft_alarm_and_central_door_locking_cdl/anti_theft_alarm_system_2/ : l'ECU d'alarme commande les avertisseurs par l'intermédiaire du MFU. L'état de la sortie et le comportement de la charge ne doivent donc pas être confondus.
- Conclusion : le fonctionnement pulsé du 5AS est prouvé en dehors de Faultmate, mais ni la commande de réglage ni le champ propre au 5AS ne sont établis. Le mode continu ne peut pas être déduit de la seule mention de durée. P5AS-02 reste ouvert.

### P5AS-01/03 — inventaire des preuves utilisables

- Relecture du code lucas5asconfiguration.h : six réglages nommés, diagnostics informatifs de temporisation et de cohérence du superverrouillage ; pas de décodeur d'historique ni de champ individuel de mode sonore/centralisation. Aucun de ces réglages existants ne doit être renommé pour simuler l'achèvement.
- Vérification de l'arbre Git au commit 9199d9862436a96083920c29507668545e513915 : aucun fichier de capture 5AS identifié par un nom contenant 5AS/Lucas/Alarm, hors sources et registres de recherche. Cette recherche par nom ne prouve pas l'absence de captures sous un nom générique.
- Lotus Service Notes MN.2 p.363–365 : outil constructeur Lotus Check T000T1346, avec diagnostic des contacteurs et du système moteur MEMS1.9. La liste ne documente pas les trois fonctions recherchées. Les indications de diagnostic de l'alarme Cobra ne sont pas transposables au 5AS.
- Relecture de Faultmate SM034 v1.22 : la configuration sonore est nommée, la centralisation figure dans les sorties testables, mais aucun réglage individuel de centralisation n'est nommé. Le journal est annoncé sans format de réponse. Pas de preuve nouvelle pour P5AS-01 ou P5AS-03. Les 3 fonctions restent ouvertes.

### Suite utile sans achat

Ne plus répéter la recherche de références de CD, ni relire les mêmes descripteurs PE en l'absence de nouvelle donnée. Préparer la validation observable des sorties et entrées déjà intégrées sur un 5AS disponible : identifier le boîtier et son application, vérifier les états et le fonctionnement normal du klaxon avec une charge adaptée, distinguer la présence des équipements de l'état logique. Pour les trois fonctions ouvertes, une nouvelle preuve technique spécifique (documentation détaillée ou résultat d'un diagnostic de référence) est nécessaire avant intégration. Un essai de sortie ne constitue ni une lecture de réglage ni une lecture d'historique. Aucun essai demandé à l'utilisateur dans ce lot.

Bilan : 24/27 raccordées, sans nouvelle validation compilée ou matérielle. Aucun changement de code, DLL, affichage, workflow ou version. Aucun nouveau run ni publication.


## Lot 26 — limite confirmée de pscan et preuve constructeur MEMS3

12 décembre 2026. Aucune recherche de CD ni achat. SESSION 384 en cours indépendamment, aucune intervention sur ce run.

- P5AS-03 : réponse directe du compte développeur pscan.uk, discussion « Interrogating Lucas 5AS », message #200883, https://www.the-t-bar.com/forum/pscan-uk-diagnostic-tool-forum/98318-interrogating-lucas-5as . Le logiciel lit les entrées en temps réel mais ne propose pas l'historique des alarmes. Le message #200893 indique que pscan s'appuie sur le T4. Cela ne réfute pas les preuves Rover de 1998–1999 sur certains 5AS. Ne pas interpréter le témoignage distinct du forum ni l'absence de la fonction dans pscan comme preuve d'absence universelle dans le boîtier. La page officielle des fonctionnalités pscan a été inaccessible lors de l'ouverture. Aucune nouvelle commande ni format d'historique identifié.
- P5AS-08 : Rover Group After Sales, MGF Electrical Library up to 2001 Model Year, RCL0342ENG, copyright 1999, https://clubmgftf.com/wp-content/uploads/2020/05/MGF-Electrical-Libary.pdf . Pages imprimées 4.5 et 4.12 (PDF 28 et 35, captures visuelles vérifiées) : même architecture de diagnostic séparé du calculateur d'alarme et du calculateur moteur pour MPi MEMS1.9, VVC MEMS2J et MPi MEMS3. Croisement avec le manuel TestBook 1999 p.57–58 et catalogue de pièces MGF/MG TF, https://mgfcar.de/epc/1401.htm : la famille d'alarme 5AS est bien présente sur les MGF de la transition MEMS3. Le catalogue distingue les références d'alarme anciennes et tardives ; ne pas supposer que tous les boîtiers postérieurs utilisent le même protocole. Compatibilité de montage documentée, pas de validation de l'implémentation ni de généralisation à tous les véhicules.
- P5AS-04 : la documentation constructeur confirme que le diagnostic d'alarme est distinct du bus de diagnostic moteur ; la lecture autonome reste une fonction indépendante du choix de génération moteur. Les variantes d'équipement doivent rester distinctes des capacités réellement observées.
- P5AS-01/02/03 : aucune preuve nouvelle suffisante pour intégrer les trois fonctions. Ne pas reprendre la recherche CD ou les mêmes tables binaires. Prochain lot : audit ciblé du raccordement du diagnostic autonome et des résultats des contrôles déjà intégrés, sans toucher aux fonctions de sécurité ni au run en cours.

Bilan : 24/27 raccordées, preuve documentaire MEMS3 supplémentaire ; pas de validation physique. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 27 — audit du diagnostic autonome P5AS-04

12 décembre 2026. Base source contrôlée 0f0ae333b418040ad55dc2b74985b8250f017f78. AGENTS.md relu. Aucune intervention sur SESSION 384 ; l'utilisateur suit le run. Recherche CD abandonnée ; MEMS1.3 exclu du chantier 5AS.

### Raccordements contrôlés dans les sources
- othercontrolunitstab.h l.190–289, 330–365, 1195–1214, 1596–1776 : worker 5AS dédié, fil d'exécution distinct, signaux de connexion/lecture/sortie, boutons de connexion/déconnexion, lecture ponctuelle et continue, journal, configuration locale. Les conditions de disponibilité de ces boutons ne consultent ni la famille MEMS ni l'identifiant de firmware moteur. Les onze niveaux d'entrée disponibles sont affichés séparément des dix lignes historiques.
- lucas5asreader.h l.29–125, 527–572, 734–756, 823–846 : port série propre au worker, ouverture et initialisation normales spécifiques au 5AS suivies d'une réponse valide obligatoire, abandon des candidats en échec, fermeture et annulation. Aucun besoin d'une connexion au calculateur moteur pour ces opérations.
- othercontrolunitstab.h l.718–727, 343–350, 1692–1709 : lecture continue explicite à intervalle de 1 s, occupation m_5asBusy empêchant l'empilement des acquisitions ; suspension pendant les opérations de configuration et les essais de verrouillage. Le résultat d'une lecture rejetée efface les données précédentes.
- serialadapterdetector.h l.88–135 et othercontrolunitstab.h l.1645–1680 : énumération des ports détectés par le système, dédoublonnage, pas de filtrage par famille MEMS. L'ouverture de port échouée est rejetée. Vérification avec deux câbles distincts et refus propre d'un port déjà occupé à faire sur matériel.
- lucas5asprotocol_test.cpp : contrôles synthétiques des six sorties (l.49–100), trames tronquées/invalides et limites de longueur (l.182–245), onze entrées (vers l.411), configuration. uishellsmoketest.cpp l.1233–1266 et 2397–2407 : vérifications d'état initial hors connexion. Aucun nouveau résultat d'exécution revendiqué dans ce lot.

### Défauts et lacunes distincts à traiter
1. Perte réelle du port : lucas5asreader.h l.556–571 émet seulement statusRead(false) lorsque la session est absente/fermée ou que la lecture échoue ; othercontrolunitstab.h l.239–268 efface les mesures et arrête le suivi, mais ne remet pas m_5asConnected à false. Session::isOpen l.34 ne contrôle pas les erreurs matérielles contrairement à portUsable l.411–416. Une perte physique peut donc laisser les boutons de commande disponibles malgré l'absence de communication. Distinguer une trame isolée invalide d'une rupture matérielle avant de modifier le comportement. Cas à tester : réponse invalide puis valide ; retrait du câble ; reconnexion ; aucun état ancien affiché comme courant. Défaut identifié statiquement, non reproduit sur banc.
2. Les trois appels asynchrones connectCandidates, disconnectModule et readStatus (othercontrolunitstab.h l.1676–1699) ne contrôlent pas le booléen retourné par QMetaObject::invokeMethod. En cas d'échec de mise en file, m_5asBusy peut rester vrai. Les appels de test de sortie, eux, traitent déjà ce cas. Prévoir un retour d'erreur cohérent et rétablissement des boutons sans changement de disposition.
3. La lecture continue n'est pas arrêtée par un changement d'onglet dans le code de ce panneau ; à distinguer d'une surveillance explicitement activée et à valider selon la règle utilisateur sur les acquisitions par page. Pas de changement silencieux du comportement.
4. othercontrolunitstab.h l.1033–1044 : les fonctions liées à la connexion moteur, distinctes du diagnostic autonome, sont encore spécifiques au MEMS2J. Cela confirme que les étapes P5AS-05, 06 et 08 ne sont pas terminées. Aucun mécanisme 2J extrapolé aux autres générations.

P5AS-04 : indépendance et raccordements confirmés statiquement ; reste partiel tant que les défauts de gestion de communication et les essais matériels ne sont pas traités. P5AS-01/02/03 inchangés ; 24/27 lignes de configuration raccordées, sans nouvelle validation physique. Prochaine action proposée : corriger les deux défauts de gestion de connexion/mise en file hors du run 384, après ordre d'intégration ; poursuivre P5AS-05 puis 06/07/08 selon le plan, sans revenir aux CD. Aucun changement de code, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 28 — étape P5AS-05, audit du MEMS 1.6

12 décembre 2026. Base source inspectée : 3264c09ea5c5d146f12b47a125ab0c059e90e5ba. Poursuite du plan sur ordre utilisateur, uniquement documentaire pendant SESSION 384 ; aucune intervention sur ce run. Pas de CD, pas d'achat, pas de recherche MEMS1.3.

### Inventaire des fonctions et séparation des diagnostics
- Le manuel constructeur 1999, déjà contrôlé au lot 23, p.3, 7–8, confirme des montages Mini et Rover 200/400 avec MEMS1.6 et Lucas 5AS. Les différentes versions de véhicule ne doivent pas être assimilées à un seul système.
- othercontrolunitstab.h l.190–289, 1195–1214, 1645–1709 : le diagnostic autonome 5AS est disponible indépendamment du MEMS, comme établi au lot 27. Ne pas compter une seconde fois les mêmes fonctions pour 1.6.
- othercontrolunitstab.h l.1033–1044 et memsinterface.h l.100–101 : l'interface des fonctions liées à la liaison moteur/alarme est explicitement limitée au MEMS2J. memsinterface.cpp l.964–1048 et 1149–1170 confirme le routage et les résultats de cette seule famille. L'extension MEMS1.6 n'est pas faite.
- rosco.h l.99,138–145,176–182,206 et librosco-x64/rosco.h l.91,127–134,162–168,185 : contact, régime et tension d'alimentation disponibles comme données générales moteur. Aucun de ces champs ne démontre à lui seul l'autorisation de démarrage ou un défaut de liaison 5AS. mems16na_decoder.h l.127,151 contient un champ contact coupé dont la preuve de sémantique n'est pas universelle. Ne pas remplacer un état antidémarrage absent par un état calculé à partir du régime nul.
- Audit ciblé de memsinterface_dispatch.cpp, librosco-x64/protocol.c, scr/ecu/mems16ecu.cpp/h, mems16na_decoder.h et mems16na_presentation.h : aucune voie explicitement nommée de lecture d'état antidémarrage MEMS1.6 trouvée dans ces fichiers. Constat borné aux sources inspectées ; pas une preuve d'absence dans tous les firmwares, DLL ou commandes historiques.
- Source déjà inventoriée : research/mems/COLIN_BOURASSA_MEMS16_PROTOCOL_COMPARE_20261123.md, lignes 9–31 ; l'interface moteur 1.6 étudiée utilise une liaison TTL distincte de la prise alarme. Ne pas transposer les niveaux électriques ou le câble moteur au diagnostic autonome 5AS. Pas de réouverture de la recherche d'initialisation déjà traitée.
- Suivi_MEMS16_NA_V0.53_Audit_Final.md : le périmètre historique des 23 choix de décodage ne fournit pas de preuve d'état antidémarrage. Les données moteur restent exploitables pour un diagnostic général sans en déduire une autorisation de démarrage.

### Critères pour terminer P5AS-05
1. Établir la disponibilité et la provenance d'un état diagnostic côté moteur, indépendamment de la lecture des entrées 5AS.
2. Distinguer une communication indisponible, une donnée non prise en charge et un défaut réellement signalé ; conserver les mesures moteur générales sans extrapolation des données 2J.
3. Vérifier la connexion autonome sur les équipements réellement montés et les résultats diagnostiques après réparation ou remplacement suivant la documentation d'atelier.
4. Valider sur matériel la cohérence des deux diagnostics ; aucun résultat physique revendiqué.

Bilan : P5AS-05 reste ouvert, lacune de routage moteur identifiée. Aucun nouveau décodage suffisamment établi pour intégration. 24/27 lignes de configuration inchangées ; les deux anomalies de communication du lot 27 restent à corriger. Prochain lot : P5AS-06, audit MEMS1.9, avec comparaison des voies diagnostiques existantes. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 29 — étape P5AS-06, audit MEMS 1.9 et lecture de l'entrée 5AS

12 décembre 2026. Base source inspectée : 935984cd6e5b231ef7d9f19d4795028d77785bb5. Poursuite documentaire du plan, sans intervenir sur SESSION 384, sans achat ni recherche de CD. MEMS1.3 exclu du chantier 5AS.

### Nouvelle preuve de disponibilité diagnostique
- Fiche éditeur pscan MEMS1.9 : https://pscan.uk/features/mems19.html . L'index de recherche consulté le 12/12 reproduit explicitement « Read 5AS input status » dans les fonctions moteur. L'ouverture directe et les miroirs .co.uk/.eu ont échoué ; preuve limitée à l'extrait indexé, à confirmer sur page complète ou capture. Cette lecture n'est pas assimilable à l'état global d'autorisation de démarrage : la sémantique précise du résultat reste à vérifier. Aucun format ni commande déduit.
- Documentation d'atelier MGF, reproduction HTML effectivement ouverte https://www.mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_MPi_MEMS_1.9.htm , sections caractéristiques et ECM : confirme la fonction d'antidémarrage du MEMS1.9, la réception d'un signal du boîtier alarme et le recours à TestBook après remplacement du calculateur. Le texte distingue entrée antidémarrage, signal de démarreur, alimentation, masses et commande de pompe. Aucune spécification de trame de diagnostic pour la lecture de l'état.
- La documentation indique aussi une phase de gestion après coupure de contact ; la perte de communication une fois le calculateur hors tension ne peut pas être interprétée comme défaut 5AS. Ne pas généraliser les délais propres à la MGF à toutes les variantes.

### Couverture du code
- mems19protocol.h (91 lignes) : transport, réveil, normalisation des réponses ; pas de décodeur explicitement nommé pour l'état d'entrée 5AS.
- mems19_field_facts.h (53 lignes) : faits documentaires concernant certains champs constants, ventilateur et entrées P/N et climatisation ; aucun champ identifié 5AS. Un champ inconnu ou constant ne prouve pas l'absence de fonction.
- mems19testtab.h l.718,793 : le journal moteur contient régime, alimentation, mesures et six groupes DTC ; pas de colonne dédiée à l'état d'entrée 5AS.
- memsinterface_dispatch.cpp l.301–473 et suite : gestion spécifique de reconnexion et de réveil MEMS1.9 déjà existante. Ne pas modifier le transport validé pour le diagnostic autonome 5AS.
- memsextendeddtc.h, librosco-x64/ROSCO_COMMAND_CARTOGRAPHY.md et journal 13_JOURNAL_DEVELOPPEMENT_MEMS19_PUIS_2J_20261120.md : audit ciblé des libellés, aucune lecture d'entrée 5AS moteur explicitement identifiée dans ces fichiers. Constat limité aux sources consultées, pas à l'ensemble des ROM ou DLL.
- Le routage moteur reste limité à MEMS2J comme établi au lot 27. Ne pas étendre le chemin 2J par simple changement de la condition de famille.

### Critères diagnostiques
Distinguer réponse effectivement reçue, état de l'entrée 5AS, état d'autorisation moteur si disponible, et perte de communication. Préserver les mesures et DTC existants. Une confirmation de présence de la fonction chez pscan ne démontre ni sa commande ni son encodage. Aucun nouveau résultat d'essai matériel ou compilé.

Bilan : P5AS-06 ouvert, nouvelle piste documentée de lecture d'entrée moteur. P5AS-05 reste ouvert. 24/27 lignes de configuration inchangées, deux anomalies de gestion de communication du lot 27 en attente de correction. Prochaine étape P5AS-07 : audit MEMS2J des lectures d'état existantes et du traitement des réponses et erreurs. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 30 — étape P5AS-07, audit des diagnostics MEMS 2J

12 décembre 2026. Base source inspectée : d6c1ef87d350e2b2e0f4409ad5beabc70d5dcc7f. Poursuite documentaire du plan, sans modification de SESSION 384 ni nouvelle compilation. MEMS1.3 exclu ; aucune recherche de CD ni achat.

### Couverture effectivement contrôlée
- mems2jprotocol.h l.39–55, 475, 2898 ; mems2jrowhelp.h l.214–216 : trois observations distinctes, état de sécurité lu, niveau logique de l'entrée 5AS, état d'immobilisation reconnu par le calculateur moteur. Le niveau d'entrée seul ne vaut pas autorisation de démarrage. Les champs sont distingués dans le décodeur et les aides. Le test de non-régression couvre aussi l'indépendance des états (mems2jprotocol_test.cpp l.1745, 2364–2366).
- othercontrolunitstab.h l.1033–1044, 1058–1190 : bouton de diagnostic moteur en session normale, demande explicite, affichage distinct de l'état de sécurité, du contact, du niveau instantané et du résultat temporisé. Sept résultats terminaux reconnus ; attente, refus, interruption, délai dépassé et réponse inconnue traités à part. Textes littéraux présents dans les huit langues dans cette fonction, sans prétendre à un audit global des catalogues.
- memsinterface.cpp l.964–977, 1008–1053 : demande unique protégée par mutex et jeton, annulation contrôlée, résultat final et signal de journalisation ; mainwindow.cpp l.296 : raccordement du signal au récepteur de journal.
- mems2jprotocol.h l.1576–1669, 3635–3688 : la lecture d'état et le test temporisé sont distincts dans le rapport. Le test est une opération diagnostique explicitement demandée, non une simple lecture passive. Les demandes non résolues après perte de réponse imposent une récupération de session. Ne pas extrapoler à d'autres familles.
- mems2jprotocol_test.cpp l.164–244, 330–407 : tests synthétiques du décodage, des réponses invalides, des résultats terminaux, des interruptions et de la durée bornée. Aucun nouveau résultat d'exécution ou essai matériel revendiqué.

### Écart nouveau à corriger
Dans readImmobiliserStatus (mems2jprotocol.h l.3635–3688), un refus ou une réponse mal formée aux deux lectures préliminaires peut ne produire aucun champ décodé ; les retours des fonctions de décodage ne sont pas explicitement distingués dans le rapport. L'affichage peut alors donner une indication générique « non disponible / non reconnu » sans distinguer le refus du calculateur, le format inconnu et l'absence de réponse. Le test temporisé possède déjà cette distinction. Prévoir des états de réception séparés pour chaque lecture, en conservant la politique existante de gestion des requêtes, les données partielles valides et les protections du transport. Aucun nouveau format, commande ou changement de comportement matériel proposé dans ce lot.
La vérification de protection est une observation ponctuelle, pas une preuve de démarrage ni de persistance après coupure. La présence d'un raccordement logiciel ne vaut pas validation physique du remplacement de calculateur.

Bilan : P5AS-07 partiel, couverture des diagnostics existants confirmée statiquement ; un écart de précision des retours de lecture à traiter. Les étapes 05/06 et les deux anomalies du lot 27 restent ouvertes. 24/27 lignes historiques de configuration inchangées. Prochaine étape P5AS-08 : MEMS3, audit de la couverture diagnostique existante et distinction entre variantes de boîtiers d'alarme. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 31 — P5AS-08, couverture diagnostique MEMS 3

12 décembre 2026. Base source inspectée e650073c908632f9a3e830d2ecbc72842ca26cea. Poursuite documentaire du plan, sans nouveau run, achat ou recherche CD.

- mems3protocol.h l.24–88 : transport et décodage des mesures ; l.92–140 : description et lecture des DTC ; l.143–248 : session, acquisitions et effacement explicite. Aucun champ d'état antidémarrage explicitement nommé dans ce fichier. mems3protocol_test.cpp l.148,195 : contrôles synthétiques des DTC et des refus ; leur exécution n'a pas été vérifiée dans ce lot.
- memsinterface_dispatch.cpp l.827–844 : connexion MEMS3 distincte ; l.107–139 : effacement des défauts ; memsinterface.cpp l.521–617 : acquisitions et publication des résultats MEMS3. Les demandes spécifiques d'état de sécurité moteur du panneau restent limitées au MEMS2J (othercontrolunitstab.h l.1033–1044, lot 27). Ne pas élargir cette condition sans voie de diagnostic propre à la famille.
- Nouvelle preuve de disponibilité : fiche pscan https://pscan.uk/features/mems3.html, extrait indexé consulté le 12 décembre 2026, annonce la lecture de l'état antidémarrage. L'ouverture directe a échoué ; même résultat indexé sur https://www.pscan.co.uk/features/mems3.html. Andrew Revill https://andrewrevill.co.uk/MEMS3TestBookT4Support.htm, extrait indexé, confirme également la lecture directe de cet état. La documentation https://andrewrevill.co.uk/MEMS3FamiliesSupported.htm annonce une couverture de cette fonction. Preuves de disponibilité, pas de format de réponse établi. Pas d'analyse des opérations de programmation de sécurité dans ce lot.
- La fiche pscan signale aussi des occurrences de P1520 sur des moteurs fonctionnant normalement. Ne pas en déduire une panne 5AS ; signification spécifique et conditions à confirmer avant ajout d'un diagnostic. Les listes DTC génériques consultées ne suffisent pas à établir une correspondance fiable.
- Le registre 19_ETUDE_LUCAS_5AS_PEKTRON_10AS_COMPATIBILITE_ET_LECTURE_20261121.md l.92–110 distingue la transition vers Pektron SCU en 2003. Le MEMS3 n'identifie donc pas à lui seul la famille du boîtier d'alarme. Les autres systèmes d'antidémarrage restent distincts et ne sont pas ajoutés au chantier actuel. Ne pas transformer les dates ou VIN indicatifs en filtre de connexion moteur.
- P5AS-08 reste ouvert : lecture moteur attestée mais non raccordée, encodage non démontré, essais physiques non réalisés. Les trois fonctions de configuration historiques et les anomalies des lots 27/30 restent ouvertes.

### Étape suivante
P5AS-09 est exclue sur ordre utilisateur ; passer à P5AS-10 : matrice transversale des fonctions et essais existants, audit des traductions et inventaire des corrections nécessaires. Ne pas déclarer les étapes 05–08 terminées à partir de la seule compatibilité documentaire. SRS-RC5 puis 10AS restent en attente jusqu'à la clôture du chantier 5AS.

Bilan : 24/27 lignes historiques raccordées, sans nouvelle validation compilée ou physique. Aucun changement de programme, DLL, affichage, workflow ou version. Aucun nouveau run ni publication.


## Révision de l'ordre des travaux — décision utilisateur du 12 décembre 2026

L'utilisateur demande de terminer successivement MEMS 1.6, MEMS 1.9, MEMS 2J, puis de traiter le MEMS 3 dans un chantier séparé, car la communication réelle avec le MEMS3 n'est pas encore fonctionnelle. Cette décision remplace la prochaine étape proposée à la fin du lot 31 ; elle ne supprime aucune preuve ni fonction existante.

- Reprendre P5AS-05 immédiatement au prochain lot 32. Achever les fonctions spécifiques, les raccordements et les contrôles réalisables avant de passer au 1.9. Distinguer une validation logicielle d'un essai physique indisponible ; ne jamais déclarer une fonction achevée sans preuve suffisante.
- Ensuite P5AS-06 (MEMS1.9), puis P5AS-07 (MEMS2J), dans cet ordre. Les audits précédents sont conservés comme points de départ, et non comme preuves de clôture.
- Les lacunes communes P5AS-01/02/03 et les corrections P5AS-04 restent ouvertes ; traiter leur incidence sur les générations actives sans refaire la recherche CD ni les travaux déjà consignés. Maintenir les contrôles transversaux et huit langues.
- P5AS-08 est différé : chantier distinct de fiabilisation de la communication MEMS3, suivi des fonctions 5AS propres aux véhicules compatibles. Le code MEMS3 existant reste en place ; aucun retrait de prise en charge.
- P5AS-09 (MEMS1.3) reste exclu uniquement du chantier 5AS. RC5 et 10AS restent en attente de clôture du chantier 5AS actif, sans nouvel ordre de développement à ce stade.

Aucune modification de code, DLL, interface, workflow ou version. Aucun nouveau run ni intervention sur SESSION 384.


## Lot 32 — MEMS1.6 prioritaire : concordances fonctionnelles 1.6/1.9/2J

12 décembre 2026. Base source contrôlée ae6a7996f08671c5dfaa8a2b687b0310f80d5d79. Précision utilisateur : intégrer les concordances démontrées entre versions sans abandonner l'ordre de clôture 1.6, 1.9, 2J ; MEMS3 reste un chantier séparé.

### Preuves nouvelles
- Fiches éditeur pscan https://pscan.uk/features/mems16.html, https://pscan.uk/features/mems19.html et https://pscan.uk/features/mems2j.html : le contenu indexé détaillé des trois fiches, consulté le 12/12, donne exactement la même fonction de lecture de l'entrée 5AS. La fiche 1.6 cite des essais sur Mini SPI, Rover 220, 220 Turbo, 820 Turbo et Caterham 7. Les ouvertures directes des pages 1.6/1.9 ont échoué, mais les résultats de recherche reproduisent la liste complète des fonctions. La preuve concerne la disponibilité fonctionnelle, pas une commande ni un encodage commun.
- Andrew Revill, https://andrewrevill.co.uk/MEMS3FamiliesSupported.htm, page intégralement ouverte, sections 1.6, 1.9, 2J (lignes 99–161) : confirme pour chacune les fonctions de statut antidémarrage et de maintenance. Distingue ROSCO 1.6/1.9 et KWP2000 2J, ainsi que les interfaces physiques 1.6 à trois voies et 1.9/2J K-Line. Ne pas en déduire une identité des transactions spécifiques.
- Sources Portman archivées dans rovermems-reference/i386-20230128 : ecu-1x.go l.38 et ecu-19.go l.47,116 appellent effectivement la même boucle ecu1xLoop ; ecu-1x-shared.go l.201,215,241,372 contient les parseurs communs des deux blocs de mesures classiques. Il s'agit d'une concordance d'implémentation réelle pour le dialogue général. Aucun champ explicitement nommé état d'entrée 5AS trouvé dans ces trois fichiers. Le partage de boucle ne démontre donc pas une commande supplémentaire commune.
- Recoupement avec research/mems/COLIN_BOURASSA_PROTOCOLS_KLINE_VS_ROSCO_20261123.md l.40–41 : la DLL du projet partage le dialogue général tout en conservant le réveil spécifique 1.9. Ne pas modifier le transport ou les acquisitions existantes.

### Matrice des concordances à conserver
| Fonction | 1.6 | 1.9 | 2J |
|---|---|---|---|
| Diagnostic autonome du 5AS | Code commun existant | Code commun existant | Code commun existant |
| Lecture d'entrée 5AS côté moteur | Fonction attestée, voie à établir | Fonction attestée, voie à établir | Déjà intégrée |
| Statut antidémarrage moteur | Disponibilité attestée par Revill, sémantique à préciser | Idem | Déjà intégré |
| Lecture des mesures générales | Boucle ROSCO commune | Boucle ROSCO commune | Transport distinct |
| Gestion d'une absence de réponse ou donnée indisponible | Contrat de présentation commun à conserver | Idem | Code existant, précision des retours à corriger (lot 30) |

Décision : la future présentation et le contrat de résultat peuvent partager les notions documentées, mais aucune valeur de sécurité ne sera déduite d'un champ général ni d'une réponse manquante. Les deux transports ROSCO doivent conserver leur initialisation respective. Les concordances constatées sont ajoutées au registre ; aucune nouvelle commande de diagnostic n'est établie ni intégrée dans ce lot. Pas de nouveau compteur de fonctions en doublon.

P5AS-05 reste la priorité active. Prochain lot : rechercher uniquement la provenance de la lecture diagnostique de l'entrée 5AS sur MEMS1.6, avec recoupement 1.9 si une preuve nouvelle apparaît. Pas de retour aux CD, pas d'achat. 24/27 lignes historiques de configuration inchangées ; aucune modification de code, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 33 — MEMS1.6 prioritaire : recoupement indépendant Faultmate SM002

12 décembre 2026. Base source contrôlée 26afcffd66fc1b04a68fff322a25682b41a8592a. AGENTS.md relu et registre contrôlé : aucune mention antérieure de SM002 dans ce registre. Pas d'achat, pas de recherche CD, pas d'intervention sur MEMS3.

- Source nouvelle : Blackbox Solutions, fiche SM002, https://www.blackbox-solutions.com/site/product?sku=SM002, page intégralement consultée, section Diagnostic Capabilities (Other), l.198–204. Le même module commercial couvre MEMS1.6 et MEMS1.9 et annonce un diagnostic approfondi de la liaison antidémarrage. La maintenance après remplacement est aussi documentée. Ce recoupement avec pscan/Revill (lot 32) renforce la disponibilité fonctionnelle pour les deux générations, sans établir une transaction identique, la structure des réponses ou les états détaillés. Aucun secret, identifiant ni donnée d'authentification repris.
- La fiche distingue également l'état du contact, la tension et le régime moteur (l.182,191,195) du test de liaison spécifique (l.204). Ces mesures générales ne doivent pas être utilisées pour fabriquer un état antidémarrage. Cette distinction concorde avec le contrat existant 2J (lot 30).
- Contrôle complémentaire de la page technique Portman https://rovermems.com/diagnostics/technical/ : aucune occurrence explicite du terme immobiliser dans le texte courant indexé ; les mesures générales documentées ne suffisent pas à établir le décodage de la liaison recherchée. Ne pas prendre une commande de maintenance pour une lecture d'état.
- Documentation d'atelier Rover 600 https://workshop-manuals.com/rover/600-electrical-library/description_and_operation/modular_engine_management_system_mems_operation/modular_engine_management_system_mems_operation/ l.39–49 : distingue les fonctions moteur, l'antidémarrage et la prise de diagnostic TestBook. Ne prouve pas une variante MEMS1.6 précise ni une commande commune.

Décision : ajouter au périmètre P5AS-05 et P5AS-06 le diagnostic approfondi de la liaison, distinct de la simple lecture d'entrée ; conserver la concordance de disponibilité, pas une identité de protocole. Les trois fonctions ne doivent pas être déclarées raccordées sur la seule fiche commerciale. Aucune nouvelle trame ou interprétation intégrable démontrée. Priorité P5AS-05 maintenue ; prochaine recherche ciblée sur les preuves diagnostiques réellement disponibles dans les archives existantes, puis corrections communes de gestion de communication si autorisées. Ne pas rouvrir les recherches CD ou relire les mêmes fiches en boucle.

Bilan : 24/27 lignes historiques de configuration inchangées ; aucune nouvelle validation physique ou compilée. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun nouveau run ni publication.


## Lot 34 — MEMS1.6 prioritaire : DTC ordinaires et diagnostic dédié

12 décembre 2026. Base source contrôlée e0be186e49c9cdcc63fe4f84c5044ec85ba0bcc7. Priorité P5AS-05 inchangée. Aucun achat ni recherche CD.

- Contrôle de research/mems/ETAT_RECHERCHE.md, librosco-x64/ROSCO_COMMAND_CARTOGRAPHY.md et 16_ETUDE_PREPARATOIRE_RC5_5AS_ANTIDEMARRAGE_CLES_20261121.md : aucun décodage explicite de lecture d'entrée antidémarrage moteur 1.6 identifié dans ces documents. Les fonctions inconnues du catalogue ne sont pas assimilables à des diagnostics 5AS.
- Nouvelle source comparative : https://memsfcr.co.uk/memsfcr-diagnostics/ , page ouverte intégralement, tableau Log File Format l.54–114. Le logiciel documente les deux trames normales et distingue le contact des groupes de défauts. Plusieurs champs DTC restent non interprétés dans cette source. Aucun champ explicitement identifié comme état 5AS dans ce tableau ; la recherche textuelle du terme immobiliser est négative. Ne pas en déduire une absence de la fonction dans l'ECU.
- Guide Rover MEMS MPi/SPi archivé par James Portman, https://james-portman.github.io/rover-mems/ECU_Rover_MEMS.pdf , page PDF 13 / imprimée 14•13, section 32, capture visuelle contrôlée. Le tableau contient six DTC ordinaires et précise que des procédures diagnostiques dédiées contrôlent d'autres circuits. Aucun DTC antidémarrage identifié dans cette liste limitée. Ce guide multiversion n'est pas une spécification exhaustive du MEMS1.6. Il justifie de distinguer les DTC existants des résultats d'un test spécifique, sans prouver que l'état 5AS ne peut pas figurer dans une trame ordinaire.
- Manuel Mini 5e édition, section Engine Management System, page PDF 108, imprimée 2, révision 12/96, capture contrôlée : la description concerne le système MPI tardif (allumage direct et capteur AAC), donc ne fournit pas une nouvelle preuve de protocole MEMS1.6. Ne pas l'utiliser comme tel.
- Recherche des archives dans l'arbre de la branche active (non tronqué) : aucun fichier BIN/ASM/MM2 individuel identifié par son extension et un nom de famille moteur. Recherche complémentaire dans les fichiers accessibles : rapports MEMS v1.31/v1.32 retrouvés, mais les extraits retournés ne démontrent pas le décodage recherché. Le contenu intégral de ces rapports et des archives binaires n'a pas été analysé dans ce lot. Ce constat ne signifie pas que les archives n'existent pas ailleurs.
- Critère d'intégration commun 1.6/1.9 : identifier une lecture effectivement documentée et distinguer un état valide, une donnée non disponible et une défaillance de communication. Aucun nouveau DTC ni format de réponse établi. Pas d'affectation spéculative d'un bit inconnu.

Suite prioritaire : éviter de répéter les recherches de disponibilité déjà confirmées par pscan, Revill et Faultmate ; concentrer les prochains travaux sur les preuves techniques nouvelles ou les corrections communes de communication identifiées au lot 27. Ne pas déclarer P5AS-05 achevé. 24/27 lignes historiques inchangées. Aucun code, DLL, affichage, workflow, nouveau run ni publication modifié ou lancé.


## Décision utilisateur — fiabilité des sources (12 décembre 2026)

L'utilisateur indique que MemsFCR n'est pas fiable et demande de ne pas s'y fier. À compter de ce lot, exclure MemsFCR comme source de validation des commandes, décodages, états et fonctions, pour toutes les générations étudiées dans ce chantier. Le relevé historique du lot 34 est conservé pour traçabilité, mais ne constitue plus une preuve exploitable ; son absence de champ 5AS ne permet aucune conclusion sur les capacités du MEMS. Privilégier les documents constructeur Rover/TestBook, les preuves techniques reproductibles, les captures réelles et les sources indépendantes recoupées (notamment Revill, pscan et Faultmate). Une concordance commerciale ne remplace pas une preuve de protocole. Priorité MEMS1.6 inchangée, puis 1.9 et 2J ; MEMS3 séparé. Aucun changement de programme, DLL, affichage ou workflow ; aucun run lancé.


## Lot 35 — retour aux deux exécutables Revill, preuves statiques communes

12 décembre 2026. Deux exécutables retransmis par l'utilisateur et effectivement ouverts dans le conteneur, sans exécution.
- MemsMapper.EU2.64(1).exe : SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc.
- Lucas5asTools.64(1).exe : SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab.
- Les deux empreintes concordent avec le lot 01 ; PE32+ Windows x86-64, douze sections chacun.

Extraction ciblée des chaînes ASCII/UTF-16LE et des symboles nommés. Présence de GetImmobiliserStatus dans TMems, TMems19 et TStandardMems3 dans les deux fichiers. Les signatures nomment deux types de résultat, TImmobiliserStatus et TSecurityStatus. Les chaînes de diagnostic de lecture d'état, résultat de routine, état de sécurité et dépassement de délai concordent. Les symboles et chaînes sont des preuves de présence statique, non de disponibilité physique ni de réussite de la fonction.

Table de familles : les descripteurs MEMS1.9, MEMS1.6 NA et MEMS1.6 Turbo sont présents dans les deux binaires. Les pointeurs vers leurs libellés, traduits via les sections PE, désignent trois entrées consécutives de même structure (48 octets par entrée). Leurs attributs de famille concordent entre les deux fichiers. Aucun lien définitif entre ces descripteurs et le chemin d'appel de la méthode de lecture n'est encore établi. Aucune classe autonome TMems16 identifiée par les recherches de symboles ciblées ; les occurrences textuelles TMems16 examinées relèvent notamment du codage de longueur des noms des membres de TMems, et ne prouvent pas l'existence d'une classe de cette appellation.

Le libellé Check Immobiliser Status et son gestionnaire de menu sont présents dans MEMS Mapper ; ils n'ont pas été retrouvés dans Lucas5asTools par la même recherche exacte. Les composants partagés ne constituent donc ni deux implémentations indépendantes ni deux interfaces équivalentes. Les observations des lots précédents sur les trois fonctions 5AS non raccordées restent ouvertes.

Bilan : priorité MEMS1.6 maintenue ; preuve binaire nouvelle d'une méthode diagnostique commune et de deux types de résultats distincts. Le rattachement aux variantes et le comportement complet ne sont pas validés. Aucune nouvelle commande ni donnée d'authentification extraite ou publiée. Aucun changement de programme, DLL, affichage, workflow ou version ; aucun run lancé. Prochaine vérification : couverture des lectures diagnostiques par variante et traitement des états indisponibles, à partir de ces deux fichiers plutôt que de répéter les recherches documentaires. MemsFCR exclu ; MEMS3 différé.


## Lot 36 — concordance structurelle des deux exécutables Revill

12 décembre 2026. Reprise de P5AS-05 après lancement autorisé de SESSION 385 (run 48985500406, commit 2581109b97e4b1c937af616ee857daf267f8ea95). Aucun changement fonctionnel du chantier 5AS pendant ce run.

Contrôle local des deux fichiers retransmis : tailles environ 27 et 37 Mio, PE32+ x64 ; SHA-256 conformes au lot 35. Analyse statique uniquement, sans exécuter les programmes. Recherche des noms de symboles manglés, déduplication et comparaison d'ensembles : motif _ZN6Mems197TMems19 suivi des caractères ASCII alphanumériques ou soulignement (longueur 2–160). Résultat reproductible : 58 chaînes distinctes dans Lucas5asTools, 58 dans MEMS Mapper, intersection 58, différence nulle dans les deux sens. Le parsing des noms à longueur préfixée donne 53 noms de membres distincts dans cette classe pour chacun des fichiers. Les deux binaires comportent les mêmes signatures de connexion, acquisition de trames, lecture de paramètres et lecture d'état antidémarrage. Le constructeur de TMems19 accepte notamment TEcu::TFamily, TProtocol et TConnection ; cela confirme que ces dimensions sont séparées dans l'architecture logicielle, et non que les familles utilisent nécessairement le même transport. Les libellés 1.6 NA et 1.6 Turbo sont présents dans les deux fichiers en UTF-16LE. Aucun membre de classe autonome TMems16 retrouvé avec cette extraction de symboles.

Bilan : preuve nouvelle de concordance exacte des symboles de la classe TMems19, mais les signatures identiques ne prouvent pas l'identité des corps compilés ni le rattachement effectif de chaque variante à cette classe. Ne pas déduire une commande 5AS d'une signature ou d'un libellé. Le résultat ne valide pas de nouveau décodeur ni de fonction de maintenance. Priorité P5AS-05 maintenue ; poursuivre avec des éléments de diagnostic vérifiables et exploiter les concordances 1.9 sans changer l'ordre. MemsFCR exclu ; MEMS3 différé. Aucune modification du code 5AS, de la DLL ni nouveau lancement après SESSION 385. Les trois fonctions historiques restent ouvertes.


## Lot 37 — comparaison des corps compilés : connexion, acquisition, état diagnostic

12 décembre 2026. Reprise P5AS-05, sans intervention sur SESSION 385. Les deux fichiers fournis par l'utilisateur ont été relus directement dans /mnt/data ; SHA-256 identiques au lot 35. Analyse statique exclusivement.

Les exécutables contiennent une section de débogage de format FB09 et des entrées Windows x64 .pdata. Les enregistrements associés aux trois symboles TMems19 étudiés permettent de localiser leurs débuts dans .text ; ces débuts ont été confirmés indépendamment par les entrées .pdata. Les bornes de fin retenues proviennent de .pdata, non des tailles indicatives du débogueur. Désassemblage limité à ces bornes avec GNU objdump. Comparaison des listes d'instructions (position relative, mnémonique, opérandes) après normalisation des références absolues vers les plages de l'image PE, des déplacements RIP et des cibles externes de branchement ; cibles internes conservées comme offsets relatifs.

| Méthode | Octets dans chaque EXE | Instructions dans chaque EXE | Références normalisées dans chaque EXE | Différences résiduelles |
|---|---:|---:|---:|---:|
| Connect | 226 | 65 | 19 | 0 |
| ReadDataFrame | 1131 | 202 | 64 | 0 |
| GetImmobiliserStatus | 214 | 51 | 14 | 0 |

Les octets bruts des trois méthodes ne sont pas strictement identiques. Les séquences normalisées concordent intégralement, ce qui apporte une preuve plus forte que la seule concordance des signatures du lot 36. La normalisation masque toutefois l'identité des cibles externes : elle ne démontre ni l'identité de tous les sous-programmes appelés ni un comportement matériel identique. Les deux fichiers contiennent le nom d'unité Mems19.pas. Le rattachement effectif des familles MEMS1.6 NA/Turbo à cette classe reste à établir ; aucun format de commande ou résultat supplémentaire n'est déclaré validé.

Décision : utiliser MEMS Mapper comme référence principale de comparaison de ces trois méthodes, éviter de refaire le même désassemblage dans Lucas5asTools, conserver celui-ci pour la couverture spécifique du boîtier 5AS. Prochaine vérification : rattachement des variantes 1.6 à la classe de diagnostic, puis contrat de résultat et disponibilité des lectures. Aucun nouveau code ni commande de sécurité publiée. P5AS-05 reste actif ; P5AS-06 et P5AS-07 ensuite ; P5AS-08 séparé. Les trois fonctions historiques de configuration restent ouvertes. Aucun changement de programme, DLL, affichage ou workflow ; aucun nouveau run.


## Lot 38 — rattachement des variantes 1.6 et 1.9 à la même superfamille

12 décembre 2026. P5AS-05 prioritaire. Analyse statique des deux EXE retransmis, sans les exécuter. SHA-256 contrôlés : identiques au lot 35.

Preuve nouvelle, indépendante de la seule présence des noms de classes :
- Dans les deux fichiers, le symbole TEcu.GetSuperFamily est localisé par son enregistrement de débogage et corroboré par la table .pdata. La méthode occupe 54 octets dans chaque EXE. Désassemblage GNU objdump limité à cette méthode : elle indexe la table de familles par la famille courante, avec un pas de 48 octets, et retourne le champ de superfamille.
- Lecture des libellés Unicode via les pointeurs de la table PE effectivement référencée par cette méthode. Les trois entrées consécutives MEMS1.9 K/T-Series, MEMS1.6 Normally Aspirated et MEMS1.6 Turbocharged ont toutes la même valeur de superfamille (1), dans les deux EXE. La liste RTTI des noms de superfamilles contient msRoverKSeries, msRoverMems19 et msLandRoverTd5 dans cet ordre. Le regroupement sous msRoverMems19 est donc confirmé ; les trois identités de familles restent distinctes.
- Dans MEMS Mapper, les bornes .pdata et le désassemblage confirment un appel direct au constructeur de TMems19 depuis TDeviceForm.AboutECUButtonClick et TLiveDiagnosticsMems19Thread, ainsi que des appels à GetFamily dans ces deux méthodes. Cela corrobore l'utilisation de cette classe dans les chemins d'identification et de diagnostic courant. Le rattachement de chaque branche conditionnelle et la couverture de chaque fonction spécifique n'ont pas été établis par ce contrôle.
- Ne pas assimiler cette superfamille interne à une identité de protocole physique, de réponse ou de capacité de tous les calculateurs. Aucune restriction par firmware déduite ; MEMS1.3 reste exclu uniquement du chantier 5AS.

Décision : conserver le regroupement 1.6 NA/Turbo et 1.9 comme preuve de mutualisation architecturale. Préserver les connexions et décodeurs spécifiques existants. Le prochain lot doit viser une preuve de couverture utile au diagnostic et les corrections communes de communication déjà identifiées, sans répéter la comparaison des symboles ou rechercher une nouvelle confirmation commerciale. P5AS-05 reste ouvert : aucune nouvelle lecture spécifique validée ni raccordée. Pas de modification du programme, de la DLL, de l'affichage ou du workflow. Aucun nouveau run ni publication. MEMS3 reste un chantier séparé.


## Lot 39 — séparation des résultats diagnostiques et défaillances de communication

12 décembre 2026. P5AS-05 prioritaire. Les deux fichiers EXE retransmis ont été rouverts localement sans exécution ; SHA-256 conformes au lot 35. SESSION 385 (48985500406) vérifiée en cours, aucune modification de son contenu.

- Extraction UTF-16LE ciblée des deux fichiers : présence commune des chaînes « Get immobiliser status », « reading immobiliser status routine result », « reading security status », « Get immobiliser status routine timed out. » et « Invalid response %s. ». MEMS Mapper contient également « ECU connection lost. ». Ces chaînes attestent la présence de catégories de résultats et erreurs dans le binaire, sans établir leur rattachement à une variante 1.6 ou une transaction particulière. Ne pas confondre état logique, réponse invalide, expiration de délai et perte physique.
- Contrôle complémentaire des symboles TMems19 : Connect, GetIdentityStrings, ReadDataFrame, ReadDtcs, ReadParameters, SynchronizeRead présents dans les deux fichiers. Pas de nouvelle preuve d'encodage spécifique 5AS. Les concordances de classes déjà établies aux lots 35–38 ne sont pas recomptées.
- Affinement du défaut commun déjà repéré au lot 27 : lucas5asreader.h l.34, l.411–416, l.556–570. Session::portUsable() distingue déjà ResourceError et DeviceNotFoundError d'un port ouvert utilisable ; Session::isOpen() ne réutilise pas cette distinction. Le worker readStatus() renvoie uniquement un échec de lecture quand le port n'est plus utilisable et n'émet pas connectionChanged(false). othercontrolunitstab.h l.202–266 : la réception d'un échec efface correctement les anciennes mesures et suspend les lectures, mais conserve m_5asConnected ; la réception d'une déconnexion remet correctement l'état à zéro. Ce chemin confirme le risque statique de connexion affichée à tort, non une reproduction matérielle.
- Correction commune à préparer sur ce chemin précis : rendre isOpen() cohérent avec portUsable(), distinguer échec isolé et perte avérée du port, fermer la session et émettre la notification de déconnexion uniquement pour cette dernière ; conserver les traces et ne pas traiter une absence de réponse comme une valeur mesurée. Ne pas modifier le protocole, les temporisations ni les autres opérations. Le libellé 16902 actuel signale un échec de connexion initiale ; prévoir un libellé distinct de perte de connexion dans les huit langues si nécessaire. Pour les trois appels connectCandidates, disconnectModule et readStatus, traiter les échecs de mise en file sans laisser m_5asBusy bloqué ; ne pas annoncer un état déconnecté sans preuve. Les autres commandes restent hors de ce lot.
- Critères de régression à couvrir : (1) lecture correcte, connexion maintenue ; (2) réponse incorrecte ou délai expiré avec port utilisable, lecture en échec mais pas de faux état physique déconnecté ; (3) ResourceError/DeviceNotFoundError, session fermée et notification unique ; (4) échec de mise en file, commandes non bloquées et état cohérent ; (5) reconnexion après retrait du câble, nouvelle réponse cohérente nécessaire. Les tests existants lucas5asprotocol_test.cpp et lucas5asplipmonitor_test.cpp sont identifiés, mais aucune simulation de retrait du port n'a été exécutée dans ce lot.

Bilan : diagnostic autonome commun aux générations actives, correction de transport localisée ; aucune nouvelle fonction moteur 1.6 raccordée. Priorité P5AS-05 maintenue et pas de passage anticipé à P5AS-06. Les trois fonctions historiques de configuration restent ouvertes (24/27). Aucun changement du code, DLL, affichage ou workflow pendant SESSION 385 ; aucun nouveau run ni publication. Prochain lot : traiter les preuves spécifiques de lecture 1.6 et préparer les corrections de transport communes sans reprendre les confirmations documentaires déjà acquises.


## Lot 40 — barre de connexion existante : raccordement du 5AS

12 décembre 2026. Décision utilisateur : la barre de connexion principale est la référence ; ne pas créer un voyant ou un deuxième indicateur. P5AS-05 reste actif, correction commune aux MEMS1.6/1.9/2J. SESSION 385 (48985500406) vérifiée en cours.

### Preuve nouvelle dans les sources
- mainwindow.cpp l.3324–3357 : MainWindow::refreshConnectionHeader() calcule l'état de la barre uniquement à partir de m_closing, m_reconnectPolicy et m_mems->isConnected(). Les états du boîtier 5AS ne participent pas à ce calcul. Les appels existants à cette méthode sont notamment liés aux événements de connexion moteur. mainwindow.h l.258 : méthode privée.
- uishell.cpp l.907–968,1002,1305–1308 : la barre existante ConnectionProgressTrack possède déjà les trois états nécessaires et la fonction setUiConnectionProgress, sans interrogation série supplémentaire. Le composant anime orange/vert et s'arrête en état déconnecté. Aucune raison de le dupliquer.
- othercontrolunitstab.h l.195–238,1645–1701 : le 5AS dispose déjà de ses événements de recherche et de résultat de connexion, indépendants du moteur. L'état m_5asBusy inclut également les lectures et d'autres opérations ; ne jamais assimiler ce drapeau seul à une connexion en cours. Les états de port et la fermeture effective doivent être cohérents avec la correction du lot 39.
- Un appel direct du panneau à setUiConnectionProgress ne suffirait pas : le rafraîchissement moteur suivant pourrait écraser son état. Prévoir un propriétaire unique dans MainWindow pour combiner les états, en gardant la logique moteur (jauges, drapeaux et labels) indépendante de l'état du 5AS.
- Proposition à valider avant implémentation en cas de deux sessions simultanées : la barre indique la session pertinente pour la page active, avec priorité 5AS dans Autres calculateurs lorsque sa session est active ; ailleurs conserver l'état moteur si celui-ci est actif, et l'état 5AS s'il est la seule session active. Le choix exact en cas de concurrence 5AS/RC5 n'est pas décidé dans ce lot. Ne pas modifier le RC5 ni créer une nouvelle présentation.
- Constat annexe indépendant : ConnectionProgressTrack::paintEvent() comporte des libellés locaux pour fr/de/es/it/pt/nl et anglais par défaut, mais pas de japonais explicite. À corriger lors du contrôle de traduction de la barre existante, sans changement de disposition.

### Contrôles de fin
5AS seul : orange pendant la recherche, vert seulement après une réponse valide, état initial lors d'un échec de connexion, d'une annulation ou d'une perte avérée du port. Une lecture ordinaire ne transforme pas le vert en orange. Aucune mesure moteur déclarée disponible à cause d'une connexion 5AS. Si le moteur demeure connecté quand le 5AS se déconnecte, préserver sa session et son état dans le gestionnaire commun. Tester également retour de page, événements tardifs et absence d'écrasement par le rafraîchissement moteur.

Bilan : raccordement précisément localisé et règle utilisateur enregistrée. Aucun changement de programme, DLL, affichage ou workflow pendant SESSION 385. Aucun nouveau run ni publication. Le protocole de lecture spécifique moteur 1.6 n'est pas établi ; P5AS-05 reste ouvert, les trois fonctions historiques de configuration restent ouvertes (24/27). Reprendre les preuves techniques spécifiques après ce contrôle de raccordement, sans répéter les recherches documentaires.


## Décision utilisateur — barre de connexion 5AS indépendante (12 décembre 2026)

Solution proposée par l'utilisateur et approuvée : ajouter une barre de connexion propre au Lucas 5AS à l'intérieur de son bloc dans l'onglet Autres calculateurs. Cette décision remplace le projet de partage et d'arbitrage de la barre principale du lot 40. La barre principale conserve exclusivement la connexion moteur, même en cas de sessions simultanées. Réutiliser le composant visuel existant, ses couleurs, son animation et ses trois états, sans nouveau voyant ni modification des autres panneaux. Orange pendant la connexion, vert après réponse valide, gris et animation arrêtée après déconnexion avérée ou échec de connexion. Une lecture ordinaire ne change pas la couleur ; corriger les notifications de perte réelle du port (lot 39) et prévoir les huit langues, y compris le japonais. Contrôler l'indépendance des deux barres et l'absence de régression de la connexion moteur. Cette modification d'affichage précise est approuvée ; aucune extension au RC5 ou au 10AS n'est autorisée par cette décision. SESSION 385 encore en cours au moment de la décision : intégration après ce run, sans nouveau lancement sans accord. Priorité MEMS1.6 puis 1.9 puis 2J inchangée, MEMS3 séparé. Aucun code modifié dans ce relevé.


### Extension de la règle aux autres blocs — décision utilisateur du 12/12/2026

La barre indépendante devient une règle permanente de l'onglet Autres calculateurs, enregistrée dans AGENTS.md. Appliquer le même modèle à chaque bloc de diagnostic lors de son chantier, en distinguant les sessions réellement indépendantes des fonctions partageant une session. Cette décision étend la règle visuelle au RC5 et aux futurs blocs, sans anticiper leur développement. L'ordre MEMS1.6, 1.9, 2J, contrôle transversal 5AS, RC5 puis 10AS reste inchangé ; MEMS3 séparé. Aucun code, DLL ou workflow modifié et aucun nouveau run.


## Lot 41 — état indéterminé : distinction entre résultat et attente diagnostique

12 décembre 2026. Reprise P5AS-05. Les deux fichiers transmis ont été ouverts localement, sans exécution : MEMS Mapper 37 867 821 octets SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc ; Lucas5asTools 27 860 520 octets SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab. Extraction des chaînes UTF-16LE imprimables. 

Preuve nouvelle : MEMS Mapper contient deux occurrences d'une explication indiquant que le calculateur peut ne pas avoir encore déterminé son état antidémarrage et que le logiciel attend un résultat définitif ou l'expiration du délai. Cette explication n'a pas été retrouvée dans Lucas5asTools par la même extraction. Les deux EXE contiennent le message de dépassement de délai de la routine, déjà relevé. L'explication est une preuve de sémantique de présentation du logiciel de référence, non une preuve du rattachement à une famille précise, du format de commande ou de la valeur du résultat.

Recoupement avec othercontrolunitstab.h, showEngineImmobiliserResult (l.1080–1182 environ) : le code 2J distingue déjà un état de sécurité indéterminé, une donnée non disponible, un résultat final absent dans le délai et la présence d'un état d'attente. Il possède également les huit traductions de ces catégories. Le contrat de présentation peut être réutilisé pour 1.6/1.9 lorsque leur lecture propre sera établie, sans recopier les encodages ou délais 2J. Ne pas présenter un état transitoire comme un défaut, une mesure absente comme un zéro ou un délai expiré comme une déconnexion avérée. La barre de connexion 5AS reste indépendante de ces résultats, conformément à la décision utilisateur.

Bilan : une concordance sémantique nouvelle, aucune nouvelle commande spécifique 1.6 démontrée ni fonction intégrée. P5AS-05 reste actif ; P5AS-01/02/03 restent ouvertes (24/27). SESSION 385 vérifiée en cours (48985500406) au début du lot. Les corrections de communication et la barre 5AS approuvée restent à intégrer après ce run. Aucun changement de code, DLL, affichage ou workflow ; aucun nouveau run ni publication. Éviter de refaire les extractions de symboles et chaînes déjà consignées. 


## Lot 42 — connexions indépendantes : échecs d'ouverture et absence de réponse

12 décembre 2026. P5AS-05 prioritaire. SESSION 385 (48985500406) vérifiée en cours au début du lot. Règle des barres indépendantes inscrite dans AGENTS.md.

- Les deux EXE retransmis ont été rouverts sans exécution, tailles et SHA-256 identiques au lot 35. Recherche ciblée des chaînes UTF-16LE imprimables pour l'historique d'alarme, le mode sonore et la centralisation : aucune chaîne correspondant aux expressions exactes recherchées (alarm history, alarm trigger, last alarm, horn mode, pulsed horn, continuous horn, central locking) retrouvée par cette extraction. Ce résultat limité ne prouve pas l'absence des fonctions, ni leur encodage ; ne pas le recompter comme preuve de protocole.
- othercontrolunitstab.h, connect5As (l.1644–1677) : liste des ports présents sans distinction de port occupé. serialadapterdetector.h l.88–135 : énumération des ports détectés, non preuve de disponibilité exclusive. lucas5asreader.h, connectTo (l.58–113) : échecs de paramétrage, ouverture et réponse ramenés au même booléen false ; connectCandidates (l.527–549) : poursuite vers le prochain candidat sans transmettre le motif de refus. Le résultat final ne permet donc pas de distinguer une impossibilité d'ouverture (dont port occupé) d'une absence de réponse du calculateur. Le port est ouvert avant émission ; aucun conflit matériel effectivement reproduit dans ce lot.
- Préparation de la correction commune : conserver séparément les résultats d'ouverture et de dialogue pour les ports candidats, distinguer annulation, indisponibilité du port, réponse absente/invalide et connexion confirmée. Ne jamais fermer ni modifier une session moteur ou RC5 pour libérer un port. Ne pas traiter la présence d'un adaptateur comme une connexion ECU. Réutiliser la barre indépendante approuvée ; elle ne devient verte qu'après réponse cohérente. Un diagnostic de port occupé ne doit pas faire supposer que le calculateur est en panne.
- Cas de contrôle à ajouter avec les corrections du lot 39 : port déjà utilisé par MEMS, second port utilisable par 5AS, aucun port disponible, absence de réponse sur un port ouvert, annulation et perte physique. Vérifier que les états des deux barres et les acquisitions moteur restent indépendants. La cause exacte d'une impossibilité d'ouverture doit provenir du résultat de l'API série ; ne pas déduire systématiquement « port occupé » d'un refus d'accès.

Bilan : défaut de remontée des causes d'échec précisément identifié ; aucune nouvelle lecture spécifique au MEMS1.6 démontrée. Les trois fonctions historiques restent ouvertes (24/27). Aucun code, DLL, affichage ou workflow modifié ; aucun nouveau run ni publication. Les corrections communes et la barre 5AS approuvée restent à intégrer après SESSION 385. Ne pas répéter les recherches de chaînes négatives ni les vérifications de disponibilité commerciale.


## Lot 43 — routine de lecture D2 de TMems19 : contrat de résultat confirmé statiquement

12 décembre 2026. P5AS-05 prioritaire. Les deux exécutables originaux ont été effectivement rouverts localement ; sha256sum confirme les deux empreintes du lot 35. Aucune exécution des EXE. SESSION 385 (48985500406) vérifiée en cours au début du lot.

### Preuve nouvelle
- Lecture des en-têtes PE, des enregistrements de débogage et des entrées .pdata. GNU objdump limité à TMems19.GetImmobiliserStatus : MEMS Mapper VA 0x81cae0, Lucas5asTools VA 0x7eba70 ; 214 octets dans chaque cas. Les cibles des appels ont cette fois été résolues par les symboles et corroborées par .pdata, au-delà de la comparaison normalisée du lot 37.
- Dans les deux méthodes, même appel de préparation DiagnosticMode5, puis mesure d'un délai par Utilities.GetMilliseconds64. La constante de délai est 0x1388 = 5000 ms, vérifiée dans les deux corps compilés. Appel de TMems19.SendByte avec la commande de lecture D2, une longueur attendue de 3 dans les arguments et le libellé « get immobiliser status command » vérifié dans MEMS Mapper. Le contrôle de délai se fait avant chaque itération : ce n'est pas une garantie de durée totale stricte incluant la transaction série et l'entrée en mode.
- La méthode attend un résultat terminal ; le second octet du tampon est comparé à 2 et le troisième à la valeur d'attente 7. Le résultat terminal est recopié dans le premier paramètre de sortie. Le second paramètre de sortie est toujours mis à zéro ; les informations de type TSecurityStatus de MEMS Mapper nomment le premier état ssNoStatus, distinct de ssInsecure et ssSecure. Il est donc incorrect de présenter ce second résultat comme « non sécurisé ». L'énumération de résultat du signal contient huit catégories, dont attente, signal incohérent, niveau haut/bas, réception correcte/incorrecte et autres résultats diagnostiques. Cela corrobore la distinction de présentation déjà utilisée pour le 2J, sans prouver l'identité de son protocole.
- Recoupement sources programme : mems19protocol.h, mems16na_decoder.h, librosco-x64/rosco.h et memsinterface_dispatch.cpp ne comportent pas de lecture D2 nommée identifiée par recherche ciblée. ROSCO_COMMAND_CARTOGRAPHY.md l.26,131–132 traite des modes, avec une transition encore marquée conflictuelle. Ne pas modifier le transport ni supposer la séquence de changement de mode, la sortie du mode ou les conditions de disponibilité par variante sur cette seule preuve.
- La famille commune est établie au lot 38, mais le chemin d'appel de cette lecture pour chaque variante et le comportement sur ECU physique ne sont pas encore validés. D2 est identifié ici comme lecture de résultat, pas comme une commande d'écriture ou d'association. Aucune nouvelle commande de modification de sécurité, donnée d'authentification ou séquence de programmation extraite ou publiée.

### Suite
Vérifier le chemin d'appel et les conditions de lecture propres aux variantes 1.6 NA/Turbo puis 1.9, le retour au diagnostic courant et la gestion du résultat absent avant intégration. Réutiliser la distinction état du signal / état de sécurité indisponible et délai, sans imiter des valeurs non mesurées. Aucun nouvel essai ECU, aucune compilation, aucun changement de programme, DLL, affichage ni workflow. P5AS-05 reste actif ; P5AS-01/02/03 inchangées (24/27). MEMS3 séparé, MemsFCR exclu. Ne pas répéter la recherche de symboles déjà terminée.


## Lot 44 — chemin d'appel diagnostique 1.6/1.9 et intégration barre 5AS

12 décembre 2026. SESSION 385, run 48985500406, commit 2581109b97e4b1c937af616ee857daf267f8ea95 : terminé avec succès (raw-audit, windows, d1-post-build). Installation et démarrage Windows, désinstallation et trois artefacts confirmés (EXE x64/traductions, Setup, désinstallateur). Aucune publication autorisée. Les modifications ci-après sont postérieures à ce run et n'en sont pas validées.

### Recherche en lecture seule
Fichiers originaux rouverts localement : MEMS Mapper 37 867 821 octets SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc, Lucas5asTools 27 860 520 octets SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab. Aucun EXE exécuté. Désassemblage GNU objdump limité au gestionnaire de lecture TFlasherForm.ToolsCheckImmobiliserStatus1Click (MEMS Mapper, VA b700b0–b70723, bornes .pdata). Les noms de cibles sont corroborés par les enregistrements de débogage. Le gestionnaire appelle virtuellement GetSuperFamily, slot +0x378 résolu à TDeviceForm.GetSuperFamily (983600) dans les tables de méthodes examinées (offsets fichier 0x73d1a0 et 0x8b26e0). Lorsque la superfamille vaut 1, il construit TMems19 (8189a0) en lui transmettant la famille courante obtenue par TDeviceForm.GetFamily (983440), puis appelle TMems19.Connect (81aab0). Le résultat diagnostique est obtenu via la méthode virtuelle +0x30 ; la table TMems19 à l'offset fichier 0x415e40 contient à ce slot l'adresse 81cae0, GetImmobiliserStatus. Les deux sorties sont traitées séparément dans l'affichage. C'est une preuve de chemin d'appel réel de la lecture dans la branche de superfamille 1, en complément du classement 1.6 NA, Turbo et 1.9 constaté au lot 38. Le détail de la table UI dynamique de GetSuperFamily et les éventuelles conditions d'activation du menu par variante n'ont pas été résolus ; ne pas déclarer la disponibilité physique pour chaque firmware démontrée. Pas de nouvelle commande de programmation ou modification de sécurité. Le retour au diagnostic normal et la lecture distincte de l'état de protection restent à établir.

### Corrections autorisées après la fin de SESSION 385
- 6d48eb2e2cc5477f6a3e6700861a65bd7c0805e5 et 9b9ca790a7da00607fe0b223ac9cb455a13c79c6 : fabrique et mise à jour du composant visuel existant, utilisée pour la nouvelle barre 5AS ; ajout des deux libellés japonais au même composant. Barre moteur conserve son propriétaire et son identifiant.
- 18e07802678b6dc5801fbf50e022a5dba688ee70 : réutilisation de portUsable dans Session::isOpen et fermeture/notification du worker lors d'une perte confirmée du port pendant une lecture. Réponse invalide isolée avec port utilisable reste un échec de lecture.
- 5ce049659fddc753f908a5309875f5ebd1e379bc et 14a9219ded214a4ab9d859895dd47d0bf4592fe9 : barre indépendante lucas5asConnectionProgress dans le bloc 5AS, état de connexion en cours distinct du drapeau d'occupation de lecture, échecs de mise en file connect/read/disconnect traités, succès tardif ignoré si annulation demandée. Aucun changement de RC5, 10AS ou moteur.
- 4a90712bc1205dd30fafab50aca931434a6a6186 : test de non-régression des deux composants visuels indépendants, sans accès ECU, dans le smoke test commun. Relecture des cinq fichiers modifiés sur GitHub effectuée ; compilation, test visuel réel et essai matériel non exécutés pour ces changements. Distinction détaillée des motifs de refus d'ouverture de port (lot 42) reste à réaliser ; ne pas déclarer les corrections communes intégralement validées.

Bilan : barre 5AS intégrée dans le code, diagnostic de perte du port corrigé ; validation Windows et banc requises. P5AS-05 reste actif ; lecture moteur spécifique pas encore raccordée. Trois fonctions de configuration historiques restent ouvertes (24/27). Aucune modification DLL ni nouveau workflow/run ni publication. Prochain lot : poursuivre les conditions de disponibilité et le retour normal de la lecture 1.6, puis 1.9, avec les preuves nouvelles, sans reprendre les comparaisons déjà terminées.


## Lot 45 — fin de la lecture diagnostique et reprise des acquisitions

12 décembre 2026. P5AS-05 prioritaire. Les deux EXE ont été rouverts dans /mnt/data ; sha256sum confirme les empreintes des lots précédents. Aucun EXE exécuté.

### Preuve nouvelle : durée de vie de la session de référence
Dans MEMS Mapper, le gestionnaire TFlasherForm.ToolsCheckImmobiliserStatus1Click, déjà localisé au lot 44, appelle la lecture virtuelle à 0xb70397. Sur le chemin de retour normal, les instructions 0xb7039b–0xb703bb copient le pointeur d'objet diagnostic, annulent sa référence initiale et appellent 0x40fcc0 avant la construction du message de résultat. Désassemblage de 0x40fcc0 : contrôle de pointeur non nul et appel virtuel de destruction au décalage -0x20, compatible avec TObject.Free (symbole présent). La table virtuelle TMems19 à l'offset fichier 0x415e40 désigne 0x89b640 à ce décalage ; l'entrée .pdata couvre 0x89b640–0x89b74d. Le corps de destruction contient des branches de nettoyage de ressources selon le type de connexion. Il n'est donc pas justifié de décrire le gestionnaire comme une reprise immédiate du polling sur le même objet après le test. Le chemin normal libère l'objet utilisé pour cette opération. La fermeture effective de chaque type de transport et les chemins exceptionnels n'ont pas été exhaustivement démontrés ; aucune garantie de restauration du mode interne ECU déduite de la destruction de l'objet.

### Recoupement avec notre programme
- memsinterface_dispatch.cpp l.313–336 : closeRoscoSession possède une fermeture ordonnée particulière au MEMS1.9 uniquement lorsque le mode courant est normal, puis libère le port et mémorise la fermeture. l.338–357 : récupération de ligne MEMS1.9 et annulation. Ne pas extrapoler cette fermeture à la famille 1.6.
- memsinterface.h l.86,109,323 : le programme dispose déjà d'un état de mode diagnostic ; l'affichage instrumental normal dépend du mode normal et de la connexion. memsinterface.cpp l.106,554–566,628–629 : plusieurs acquisitions/commandes sont déjà conditionnées par l'état de mode. Cela fournit des points de raccordement existants, pas une preuve de reprise complète pour cette nouvelle lecture.
- ROSCO_COMMAND_CARTOGRAPHY.md section 6 : transitions recensées de sources externes ; conflit documenté sur une transition. Pas de preuve suffisante pour déclarer le retour normal spécifique à la routine confirmé sur MEMS1.6.

### Contrat de reprise à respecter
Une seule transaction moteur à la fois, suspension des acquisitions pendant l'opération, aucune commande normale envoyée dans un mode inconnu, puis reprise seulement après confirmation d'une session normale et réception d'une nouvelle mesure valide. Si la session ne peut être restaurée, signaler l'interruption avec la barre moteur existante ; ne jamais déconnecter le 5AS autonome pour cette raison. Couvrir résultat normal, délai expiré, annulation et perte du transport. Aucun changement de DLL ou d'affichage supplémentaire. La lecture de protection interne distincte n'est toujours pas établie.

Bilan : chemin normal de libération de l'objet diagnostic confirmé dans MEMS Mapper, mais pas de validation physique du retour au mode normal. Aucun code fonctionnel ajouté dans ce lot ; barre 5AS et corrections du lot 44 restent à compiler. P5AS-05 reste ouvert, 24/27 lignes historiques inchangées. Aucun nouveau run ni publication. Prochain lot : vérifier les chemins de reprise déjà disponibles dans le worker moteur, sans répéter la recherche de la routine identifiée.


## Lot 46 — réutilisation du gestionnaire de session moteur existant

12 décembre 2026. P5AS-05 prioritaire. Audit direct des sources du programme, sans nouvelle analyse des exécutables ni nouvelle recherche des symboles déjà traités.

- memsinterface_dispatch.cpp l.17–42 : famille et mode de diagnostic conservés dans les états atomiques existants, réinitialisés à Unknown lors d'une réinitialisation de contexte. l.927–957 : suivi du mode sur réception de la réponse de diagnostic et arrêt des acquisitions si le mode normal n'est plus confirmé. l.961–984 : prévention de la réentrée dans la connexion et prise en compte d'une annulation précédant la demande.
- memsinterface.cpp l.530–550 : les transactions discrètes 2J s'exécutent intégralement avant la reprise des acquisitions ; ce principe peut être réutilisé sans reprendre leurs commandes ou leurs délais. l.624–647 : l'identité optionnelle est différée pendant les autres opérations ; le mutex de données n'est pas conservé pendant les échanges série. l.1194–1213 : la fin d'un test d'instrument existant impose un arrêt des acquisitions si la restauration n'est pas confirmée. Il s'agit de précédents de gestion de session, pas de preuves d'une séquence de restauration 5AS.
- memsinterface.cpp l.825–869 : fermeture de l'admission des opérations, nettoyage de la session, invalidation des mesures et notification disconnected(). memsinterface_dispatch.cpp l.313–357 : fermeture ordonnée et délai de récupération particuliers au MEMS1.9 ; ne pas les extrapoler au 1.6.
- ecureconnectpolicy.h : automate de reconnexion borné à trois tentatives ; la fermeture doit être reconnue avant un nouvel essai. Une annulation volontaire n'entraîne pas de reconnexion. Le compteur est remis à zéro après réception de données. Le mécanisme de reconnexion manuelle après une transaction incertaine existe pour le 2J ; ne pas généraliser cette condition sans preuve de nécessité. mainwindow.cpp l.3360,3463,3571,3614–3620,3714 : raccordements existants à l'établissement, la fermeture, la perte et la reprise de réception.
- Conclusion d'intégration : réutiliser le propriétaire moteur et le cycle de vie existants ; ne pas créer un second worker moteur ni une reconnexion parallèle. La barre 5AS indépendante reste pilotée par son propre worker. Une lecture indisponible ne signifie ni perte physique de connexion ni état de protection interne désactivée. Ne reprendre les mesures qu'après restauration confirmée du contexte normal.

Limite : les mécanismes logiciels sont présents mais leur utilisation pour la lecture particulière 1.6/1.9 n'est pas encore implémentée ni validée. La restauration effective du mode de diagnostic après la lecture reste à confirmer. Prochain lot : examiner les preuves disponibles relatives à la lecture seule de l'état de protection interne, en distinguant cet état du résultat du signal, sans reproduire les recherches déjà closes. P5AS-05 reste ouvert ; P5AS-01/02/03 inchangées (24/27). Aucun code, DLL, affichage ou workflow modifié ; aucune compilation, aucun nouveau run ni publication.


## Lot 47 — état de protection interne : disponibilité et traitement du résultat

12 décembre 2026. P5AS-05 prioritaire. Les deux fichiers EXE fournis ont été effectivement rouverts dans /mnt/data et leurs SHA-256 vérifiés : 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc (MEMS Mapper) et cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab (Lucas5asTools). Analyse statique uniquement.

### Preuve nouvelle : traitement à l'écran du résultat de protection
Désassemblage GNU objdump limité à la présentation des résultats dans le gestionnaire déjà identifié au lot 44. Dans MEMS Mapper, le bloc 0xb7058a–0xb70673 examine le second résultat séparément du résultat du signal. Le cas ssNoStatus saute directement à la suite du traitement, sans ajouter de conclusion sur la protection. Les deux autres états reconnus aboutissent à des textes distincts, lus via les adresses virtuelles 0xb71580 et 0xb715d8, traduites en offsets PE 0x770980 et 0x7709d8. Le cas non reconnu ajoute une indication explicite que la valeur n'est pas reconnue. Les libellés, leurs longueurs et leur encodage UTF-16LE ont été vérifiés directement dans les octets du fichier. Ce constat confirme la sémantique du second résultat indisponible renvoyé par la routine TMems19 du lot 43, plutôt que d'inférer un état de protection.

### Recherche ciblée d'une lecture distincte
Extraction et déduplication des symboles ASCII manglés dans les deux EXE : le seul membre TMems19 nommé explicitement pour une lecture de protection/antidémarrage est GetImmobiliserStatus, déjà identifié. Les méthodes ordinaires de lecture de données, paramètres et identité sont également présentes, sans preuve par leur seul nom d'une lecture de protection. La chaîne « reading security status » existe dans les deux fichiers ; son existence ne démontre pas une lecture distincte disponible sur 1.6. Aucune nouvelle méthode spécifique identifiée par cette recherche limitée. Ne pas conclure à l'impossibilité technique d'une telle lecture ni dériver une valeur de configuration à partir d'un résultat de signal.

### Conséquence pour le programme
Conserver des états séparés pour résultat du signal, protection indisponible, état de protection effectivement renseigné et réponse non reconnue. Ne pas recopier le décodage 2J par analogie. La lecture distincte de protection 1.6 demeure ouverte ; prochain travail : rechercher une preuve dans les sources de diagnostic déjà disponibles, et sinon consigner le manque de preuve plutôt que de répéter les recherches de symboles. Le retour effectif au mode normal reste également à vérifier.

### Référence visuelle utilisateur
Capture de l'onglet Autres calculateurs, version 1.3.85, transmise par l'utilisateur après le lot 46 : trois blocs (Airbag/SRS-RC5, Antidémarrage, Programmation des clés), titres et boutons déjà alignés. Conserver cette disposition. La barre du bloc 5AS est intégrée au code depuis le lot 44, donc absente du binaire 385 photographié. Lors du chantier approprié, le bloc clés reflétera la même session 5AS, et le RC5 sa propre session. Aucun changement de disposition supplémentaire autorisé par cette capture. Capture non copiée dans GitHub.

Bilan : comportement de présentation confirmé ; aucune nouvelle commande de protection interne établie, aucune fonction supplémentaire raccordée. P5AS-05 reste actif ; P5AS-01/02/03 inchangées (24/27). Aucun code, DLL, affichage ou workflow modifié dans ce lot ; aucun nouveau run ni publication. Les corrections du lot 44 restent à valider.


## Lot 48 — recoupement technique du résultat de lecture, séparation des travaux

12 décembre 2026. P5AS-05 prioritaire. Consultation directe de https://rovermems.com/diagnostics/technical/ : section MEMS 1.3, 1.6, 1.9 Commands, ligne D2 (l.189 de la consultation), confirme la commande de lecture déjà identifiée au lot 43. Les trois exemples de réponse publiés ne sont pas attribués à des variantes ou à des firmwares précis. Le tableau est explicitement en cours de mise à jour. Leur structure n'est pas uniformément celle acceptée par le chemin compilé documenté au lot 43 ; ne pas assimiler un retour court ou inattendu à un état terminal valide, ni à une configuration de protection. Les tableaux de mesures ordinaires de cette page ne nomment pas de champ distinct de protection interne. Il s'agit d'une limite documentaire, non d'une preuve d'impossibilité.

Consultation de https://andrewrevill.co.uk/MEMS3FamiliesSupported.htm : l.8 l'auteur remercie Portman pour les recherches sur les anciens ECU. Ne pas compter les deux sources comme deux validations indépendantes. Les capacités annoncées pour 1.6 et 1.9 sont déjà recensées ; aucun nouveau point de compatibilité physique comptabilisé. La page https://andrewrevill.co.uk/MEMS3TestBookT4Support.htm, rubrique IMMOBILISER STATUS, décrit des résultats diagnostiques MEMS3 ; ne pas les extrapoler au 1.6.

Décision de méthode proposée : dissocier dans P5AS-05 la lecture du résultat du signal (preuve statique et recoupement documentaire acquis, intégration et validation encore à réaliser) de la lecture distincte de configuration interne (preuve non établie). Ne plus refaire les recherches de symboles ou les confirmations commerciales déjà enregistrées. Prioriser le contrat de lecture, les réponses non reconnues et la reprise de session normale ; ne pas annoncer une validation de banc. La seconde lecture ne doit pas bloquer les progrès de la première. Aucun format supplémentaire validé par ce lot. Les trois fonctions historiques de configuration restent ouvertes (24/27). Aucun code, DLL, affichage ou workflow modifié ; aucune compilation, aucun nouveau run ni publication. Les modifications postérieures à SESSION 385 du lot 44 restent à valider.


## Lot 49 — décodeur commun de lecture du signal et premier raccordement

12 décembre 2026. P5AS-05 prioritaire. Accord utilisateur pour avancer sur la lecture du signal indépendamment de la lecture de la protection interne (lot 48).

### Contrôle des preuves et de l'existant
- Les deux EXE ont été rouverts localement sans exécution ; SHA-256 conformes au lot 35. Désassemblage limité aux deux corps de lecture déjà identifiés au lot 43 : comparaison du format de résultat et du cas intermédiaire confirmée. Aucune nouvelle commande de modification ni séquence de changement de mode étudiée dans ce lot.
- Source externe relue : https://rovermems.com/diagnostics/technical/ l.189, exemples de réponses avec différents indicateurs non attribués aux variantes. Conserver les formes alternatives comme non reconnues pour le décodeur de référence, non comme défaut confirmé du calculateur.
- protocolcontext.h : la lecture générique D2 est déjà autorisée dans le contexte normal. memsinterface_dispatch.cpp l.240–269 : contrôle du contexte avant délégation au lecteur générique. memsinterface.cpp l.1811–1946 : lecteur et normalisation existants, sans attente complète du résultat diagnostique ni restauration de mode spécifique à cette nouvelle fonction. Ne pas modifier le transport ni ses temporisations par analogie.
- mems19testtab.h l.867–870 avant correction : toute réponse non vide était considérée comme bonne, même un retour partiel, inconnu ou intermédiaire. mainwindow.cpp l.4396–4399 : annotation générique de réception d'état de sécurité, qui reste à revoir pour ne pas confondre signal et protection. La distinction de type 1.6 au sein de Rosco13_16 reste à traiter sans bridage par firmware.

### Code ajouté et vérifié par relecture sur GitHub
- 65d97712fb8a74dfbc9ada1dea5370e4a68cf685 : décodeur pur dans mems19protocol.h, sans accès ECU. Il distingue absence de réponse, format incorrect, forme ou résultat non reconnu, attente et résultat terminal ; aucune valeur terminale n'est produite dans les quatre premiers cas. Il n'interprète pas la protection interne.
- 10a945227720ee873a30a973257840d2aec6a2d4 : cas synthétiques ajoutés au selftest existant mems19protocol_test.cpp, déjà référencé par CMakeLists.txt et le dernier workflow complet. Couvre les résultats terminaux, l'attente, les longueurs et échos incorrects, les formes alternatives, les valeurs inconnues et l'absence de réutilisation d'un ancien résultat.
- 7044f4204991e3e561fb7a043d0456fae83d97fe : réutilisation du décodeur dans le test MEMS1.9 existant. Une réponse non terminale conserve le statut de test partiel/avertissement, au lieu de déclarer un succès sur la seule présence d'octets. Traces, disposition et séquence de lecture existantes conservées ; aucune requête supplémentaire. Concordance ajoutée à la génération 1.9 comme demandé, sans changer l'ordre du chantier.

Bilan : composant de décodage ajouté et premier consommateur existant raccordé ; le diagnostic dédié MEMS1.6 dans Autres calculateurs n'est pas encore raccordé. La gestion de l'attente, la disponibilité effective selon la variante et le retour confirmé au mode normal restent à finaliser avant la lecture dédiée. Aucun changement de DLL, aucun nouveau dialogue ECU, aucune modification de disposition, aucun run ni compilation ni publication. Les tests ajoutés n'ont pas été exécutés. P5AS-05 reste actif ; P5AS-01/02/03 inchangées (24/27). Prochaine étape : raccorder le contrat de lecture au propriétaire de session moteur existant, sur preuve suffisante de reprise normale, sans rouvrir les recherches de symboles déjà terminées.


## Lot 50 — cohérence du résultat de lecture et du mode diagnostic existant

12 décembre 2026. P5AS-05 prioritaire. Autorisation utilisateur de continuer sans run. Contrôle direct des sources du programme, sans nouvelle extraction des exécutables.
- memsinterface.cpp, sendRoscoReadCommand : le lecteur existant fournit protocolResponse après réception et normalisation éventuelle de l'écho. Il n'implémente pas une transaction dédiée de lecture du signal avec attente et restauration. Aucun nouveau dialogue ajouté.
- mainwindow.cpp, onProtocolResponse : le journal annonçait un statut de sécurité pour toute réponse D2 non vide. Le libellé de la commande et la ligne de test guidé entretenaient également la confusion entre signal et protection interne.
- Commit 6dfee1ca2e16953f660cfbc26e00273f015f485b : correction des quatre libellés existants (7005,7077,19009,19033) dans les huit langues. Les 16 fichiers JSON ont été parsés et comparés à leur contenu d'origine avec les seules valeurs autorisées remplacées. Aucun nouvel identifiant ni changement de disposition.
- Autre défaut directement lié à la reprise : le journal principal lisait le premier octet de la réponse F0 comme valeur de mode, alors que le worker attend une réponse normalisée complète. Le test guidé recherchait les valeurs de mode dans n'importe quel octet et conservait un ancien mode si la réponse n'était pas reconnue. Cela pouvait produire des conclusions contradictoires entre le journal, le test et le worker.
- Commit 952e2aec56bea1256c4be35ef425961e40036226 : journal et test guidé utilisent maintenant MemsProtocolSafety::modeFromNormalizedReply, le même décodeur que le worker. Le mode inconnu remplace l'ancien mode dans le test. Aucune modification du décodeur de transport, du nombre de requêtes ni de la séquence de test. Les cas de réponse complète, tronquée, préfixe incorrect, octet supplémentaire et réponse vide sont déjà couverts dans protocolcontext_test.cpp ; tests non exécutés dans ce lot.
- Comparaison GitHub entre 20c4dfd054e9cd30a32234b0d15d4178e13c7aa6 et 952e2aec56bea1256c4be35ef425961e40036226 vérifiée : uniquement deux fichiers C++ et seize fichiers de traduction. Relecture des deux changements de code effectuée.

Bilan : les consommateurs existants du résultat et du mode sont cohérents avec les informations réellement reçues. La transaction dédiée MEMS1.6, son attente et son retour effectif au mode normal ne sont pas encore raccordés ; ne pas assimiler la correction d'affichage du mode à une preuve de restauration du mode sur l'ECU. P5AS-05 reste actif ; P5AS-01/02/03 inchangées (24/27). Aucun changement DLL, disposition ou workflow ; aucune compilation, aucun nouveau run ni publication. Prochain lot : examiner la reprise du diagnostic avec les chemins existants et les preuves de lecture disponibles, sans répéter la recherche de symboles.


## Lot 51 — confirmation du mode normal avant poursuite du test guidé

12 décembre 2026. P5AS-05 reste prioritaire ; exploitation d'une concordance 1.9 sans modifier l'ordre du chantier. Audit direct des sources, sans nouvelle analyse binaire.
- memsinterface_dispatch.cpp l.927–957 : le worker invalide le contexte normal lorsque la réponse de mode est non reconnue ou indique un autre mode ; une lecture du mode n'est pas une restauration de celui-ci.
- mems19testtab.h avant correction : les chemins de réponse F0 non normale et d'expiration du délai passaient tous deux à beginNormalReads(). Ce comportement contredisait le contrôle de contexte du worker.
- Correction d68df8827511341a75e8aad4021b4e62659eec6d : le test guidé ne poursuit la validation des mesures qu'après confirmation du mode normal et vérification de instrumentNormalMode() par le propriétaire moteur. Un délai expiré rend le mode affiché inconnu et termine le test avec le motif existant 19067 ; une réponse reçue mais non conforme termine également le test. Aucune nouvelle commande ni temporisation. Aucun changement de disposition, aucun nouveau libellé. Cette correction concerne le déroulement du test guidé, pas l'autorisation de connexion au calculateur ou une restriction par firmware.
- Relecture du fichier modifié et comparaison GitHub : un seul fichier de code, 19 lignes ajoutées et 3 retirées. Cas à valider lors de la prochaine compilation : réponse de mode normal et contexte moteur cohérent, réponse non normale, réponse invalide, expiration du délai et perte de connexion entre la réception et la poursuite du test. Tests non exécutés.

Bilan : le test guidé ne valide plus la reprise normale en l'absence de confirmation. Le retour effectif au mode normal après la routine de lecture dédiée MEMS1.6 reste non démontré ; cette correction ne le réalise pas. Le raccordement du bouton MEMS1.6, la lecture distincte de protection interne et la validation matérielle restent ouverts. Aucun changement DLL, workflow, nouveau run ni publication. Les 24/27 fonctions historiques restent au même état. Prochaine étape : obtenir une preuve technique nouvelle du cycle de lecture et de reprise propre au 1.6 ; ne pas multiplier les audits des chemins génériques déjà consignés.


## Lot 52 — preuve de reprise des acquisitions MEMS1.6 et limite du cycle dédié

12 décembre 2026. P5AS-05 reste actif. Recherche ciblée sur une trace réelle non citée dans le registre 5AS, sans nouvelle analyse des symboles ni des exécutables.
- Référence figée : tools/testdata/mems16na-session-206.txt au commit acced15ee71d93ac8f2b947b5b3849a3ff581522. Comptage intégral des lignes TX : quatre étapes d'initialisation, 31 demandes 80 et 31 demandes 7D, une lecture d'identité D1. Aucune demande D2 ou F0, aucune seconde initialisation. La première paire précède D1 et les 30 suivantes suivent D1 ; ce retour aux mesures après identification est effectivement enregistré, contrairement au retour après lecture spécifique du signal.
- tools/mems16na_live_trace_selftest.cpp : le contrôle existant exploite 30 paires réelles et vérifie aussi le rejet de mesures incomplètes ou périmées. Il fournit un contrôle de fraîcheur des mesures normales, mais ne couvre pas le cycle spécifique recherché. Aucun test exécuté dans ce lot.
- memsinterface.cpp l.334–357 et memsinterface_dispatch.cpp l.682–708 : la connexion ROSCO existante réinitialise le contexte de mesures, exécute l'initialisation et identifie le contexte normal sans nouvelle commande ajoutée. La trace 206 confirme la disponibilité des mesures après l'initialisation ordinaire sur le matériel de référence. Elle ne démontre pas qu'une réinitialisation ordinaire depuis un état diagnostique spécial réussit.
- Recoupement externe : https://colinbourassa.github.io/car_stuff/mems_interface/ décrit une reprise après fin de session sur un Mini SPi, déjà connue de la cartographie. Ce cas ne concerne pas la lecture dédiée. https://rovermems.com/diagnostics/technical/ attribue les valeurs de réponse de mode à des modes dont la description diffère du nom Normal employé dans protocolcontext.h. Ne pas généraliser ce décodeur à la reprise spécifique du 1.6 sans observation correspondante ; ne pas modifier la cartographie sur cette seule divergence documentaire.
- Critère de clôture : disposer d'une trace complète de la lecture dédiée, puis d'une confirmation de reprise du contexte normal et d'une mesure moteur fraîche et valide, sur la même session ou après une reconnexion ordonnée effectivement réussie. Conserver indépendants le résultat de lecture, la reprise moteur et l'état de la session auxiliaire. En cas d'échec, ne pas annoncer un résultat de reprise positif.

Bilan : preuve nouvelle de la reprise des acquisitions après identification sur le 1.6, mais aucune preuve de restauration après lecture du signal. Le bouton dédié reste non raccordé ; aucune modification de code, DLL, affichage, workflow, aucun run ni publication. Les 24/27 lignes historiques restent inchangées. Prochaine étape : rechercher une trace complète du cycle spécifique ou préparer son acquisition lors de l'essai autorisé ; ne pas répéter le dépouillement de la trace 206 ni les audits des chemins génériques.


## Lot 53 — provenance du mode normal et critères de vérification matérielle

12 décembre 2026. P5AS-05 reste actif. Lecture d'AGENTS.md et du registre ; recherche limitée à la provenance historique du décodeur de mode, sans répéter la recherche binaire ou la lecture de la trace 206.
- L'historique du fichier protocolcontext.h montre que le décodeur strict du mode a été introduit par 8e97c6d2931b2f422730b2664fea78e9d6263def le 29 novembre. Le diff du rapport docs/AUDIT_REGRESSIONS_TRANSPORT_ACTIONNEURS_20261129.md précise que le changement visait à ne plus reconnaître une valeur située arbitrairement dans une réponse. Il précise également qu'aucune validation matérielle n'avait été effectuée dans ce lot. Les tests ajoutés au même commit sont des cas synthétiques de format, pas des captures ECU.
- La documentation publique https://rovermems.com/diagnostics/technical/ (ligne 205 lors de la consultation) décrit un mode par défaut et des modes supplémentaires, mais ne les associe pas à la session MEMS1.6 particulière du projet. Elle ne contredit donc pas nécessairement le nom logiciel Normal : mode par défaut au démarrage et contexte normal d'acquisition sont deux notions différentes. La documentation de Colin Bourassa confirme les acquisitions usuelles après initialisation, sans fournir une vérification du cycle dédié.
- Le commit 5b48e0882c391535451982b4f8ffb8687ab59cdc documente une régression réelle du test guidé 1.9 provoquée par la fermeture d'une connexion ordinaire fonctionnelle avant un nouveau réveil ; le correctif préserve la connexion existante. Il précise que la reconnexion physique restait non validée. Ne pas extrapoler à la 1.6 une preuve de reprise obtenue sur une autre famille.
- Protocole de validation fonctionnelle à utiliser lors d'un essai autorisé avec un outil de diagnostic existant : véhicule immobilisé ou banc, moteur arrêté, établir une connexion ordinaire et enregistrer les mesures initiales ; réaliser uniquement la lecture d'état prévue par l'outil ; enregistrer son résultat et l'état de la liaison ; vérifier la réception de nouvelles mesures ordinaires valides après la lecture ; vérifier séparément l'état de la connexion auxiliaire si elle existe. Conserver le journal complet horodaté, la famille réellement connectée et les échecs éventuels. Aucune opération de programmation, de modification de protection ou d'actionneur nécessaire à ce contrôle. Un résultat de lecture, un acquittement ou l'affichage connecté seul ne constitue pas une preuve de reprise.
- Conclusion : la provenance de la divergence est clarifiée, mais aucune preuve de la valeur de mode après la lecture dédiée du MEMS1.6 n'a été retrouvée dans les sources examinées. Ne pas changer le décodeur commun sur la seule base de nomenclatures, ni présenter une mesure ancienne comme une reprise.

Bilan : protocole de validation fonctionnelle défini ; lecture dédiée et raccordement du bouton restent ouverts faute de preuve du cycle complet. Pas de nouvelle commande, de modification du code, de la DLL, de l'affichage ou de workflow ; aucun run, aucun essai physique, aucune publication. Les 24/27 lignes historiques restent inchangées. Ne pas prolonger les recherches répétitives de nomenclature ; la prochaine preuve utile est un journal réel du cycle de lecture et de reprise sur MEMS1.6.


## Lot 54 — MEMS Mapper EU3 : fermeture de la session de lecture

12 décembre 2026. P5AS-05 reste actif. Nouveau fichier fourni par l'utilisateur : MemsMapper.EU3.64.exe, PE32+ x86-64, SHA-256 c9e1ec436b41693432020397809cd4bcdf9218d97167cdc7ddaeba08cc67b2be. Analyse statique locale avec objdump et lecture des symboles et tables PE ; aucun exécutable lancé.
- Gestionnaire ToolsCheckImmobiliserStatus1Click, bornes .pdata 0xb88b20–0xb89193 : sur le chemin normal, après lecture virtuelle, libération de l'objet diagnostique par TObject.Free avant présentation du résultat. Concordance avec EU2, lot 45.
- La table virtuelle de l'objet mène au destructeur de la classe commune TEcu (0x8abe00–0x8abf0d, symbole de débogage corroboré par .pdata). Preuve nouvelle : le chemin de transport série appelle TCustomComPort.Close (0x7d2e60–0x7d2f0d). Cette méthode appelle les notifications de fermeture, AbortAllAsync, le nettoyage des ressources et la remise à zéro de l'indicateur d'ouverture. La fermeture est une opération de gestion du transport ; aucune restauration explicite du mode ECU n'est établie par ce chemin. Les callbacks et les autres transports n'ont pas fait l'objet d'une validation exhaustive.
- Conséquence : la référence EU3 ne démontre pas une reprise du polling sur le même objet ; elle confirme une fin de session et la fermeture du port sur le chemin série concerné. Dans notre programme, réutiliser le propriétaire moteur et le gestionnaire de reconnexion existants plutôt que créer un deuxième accès au même port. La reprise n'est validée qu'après nouvelle connexion effectivement réussie et mesure fraîche. La fermeture locale du port ne constitue pas à elle seule une preuve de retour interne au mode normal.
- Aucun dialogue de modification de protection, programmation ou association analysé dans ce lot. Aucune commande nouvelle intégrée. Limite : la réussite de la reconnexion physique après cette lecture sur MEMS1.6 n'est pas encore démontrée ; le raccordement du bouton reste à terminer.

Bilan : fermeture explicite du transport série confirmée par le nouvel EXE ; ne plus répéter la recherche du destructeur. Prochain lot : examiner le raccordement au cycle de fermeture/reconnexion moteur existant, distinguer résultat de lecture et résultat de reprise. Aucune modification du programme, DLL, affichage, workflow, aucun run ni publication. Les 24/27 lignes historiques restent inchangées.


## Lot 55 — raccordement au cycle existant de reconnexion moteur : couverture du contrat

12 décembre 2026. P5AS-05 reste actif. Lecture d'AGENTS.md, du lot 54 et des sources actuelles, sans nouvelle analyse d'EXE.
- ecureconnectpolicy.h : une fermeture notifiée par le worker alors que la session est Connected déclenche déjà Outcome::Retry, même sans signal de perte préalable. Aucun besoin d'un deuxième automate. Une annulation explicite du GUI utilise cancel() et empêche les reprises. La connexion seule ne remet pas le compteur à zéro ; receivedData() le fait après une lecture réussie.
- memsinterface.cpp l.825–869 : le worker invalide la connexion, termine les opérations, ferme le transport, invalide les échantillons puis émet disconnected(). mainwindow.cpp l.3463,3560–3562,3614–3630 : la notification de fermeture est traitée avant l'armement du timer existant de reconnexion. mainwindow.cpp l.3711–3723 : le signal de lecture réussie est distinct du signal de connexion.
- Limite de journalisation identifiée : mainwindow.cpp l.3440–3457 termine l'enregistrement CSV et le journal lors de la fermeture. ecucommunicationlog.cpp l.81–105 et 138–149 ne conserve normalement le dossier initial pour la reconnexion automatique que pour le 2J (ou un dossier déjà réutilisé). Une reprise 1.6 peut donc créer un nouveau dossier et interrompre un enregistrement actif. Ne pas modifier ce comportement commun sans autorisation et ne pas annoncer une continuité de la session enregistrée. Aucun changement de la barre ni de la session autonome 5AS.
- Commit bc1d7134eba13301294106d33ae3ba91c2d0283b : ajout de trois assertions ciblées (étapes 83–85) à ECUCommunicationLogSelfTest.cpp ; fermeture initiée par le worker sans signal de perte, absence de reprise avant notification de fermeture, maintien du budget après établissement, remise à zéro après réception, annulation pendant l'attente. La cible ecu_communication_log_selftest existe déjà dans CMakeLists.txt l.53–56. Fichier relu après écriture ; contrôles non exécutés. Aucun changement de code de production.
- Le cycle de reconnexion est donc disponible et le contrat de son utilisation est précisé. Le bouton spécifique et l'enchaînement réel de la lecture restent non raccordés. Aucun changement de protocole ou commande n'est introduit par ce lot. La reprise physique sur 1.6 reste à vérifier.

Bilan : mécanisme de reconnexion existant identifié et couverture de test ajoutée. Pas de nouveau gestionnaire. Prochaine étape : déterminer le traitement des enregistrements actifs et le raccordement de la lecture au propriétaire moteur sans modifier les sessions auxiliaires. Aucun changement DLL, affichage, workflow, aucun run ni publication. Les 24/27 lignes historiques restent inchangées.


## Lot 56 — continuité de la demande d'enregistrement MEMS1.6

12 décembre 2026. P5AS-05 prioritaire. Lecture d'AGENTS.md et des sources de journalisation, sans réexaminer les exécutables ni devancer le chantier RC5.
- Correction du bilan du lot 55 : logger.cpp l.356–377, endNaSession() appelle closeLog() puis rétablit m_recording=true, m_forceUnique=true et efface le répertoire courant. La fermeture du fichier n'est donc pas l'annulation de la demande utilisateur d'enregistrement. logger.h l.17 le précise explicitement.
- logger.cpp l.65–77 et 428–451 : lorsque de nouvelles mesures sont reçues, le logger synchronise le dossier actif, ouvre un nouveau segment si nécessaire et utilise l'horodatage de réception disponible. mainwindow.cpp l.333–341 transmet les nouvelles réceptions ordinaires au logger et traite un échec d'écriture. L'utilisateur n'a pas à actionner de nouveau le bouton Enregistrement après une reconnexion réussie. Aucun échantillon ne peut être produit pour une période sans communication.
- ECUCommunicationLogSelfTest.cpp étapes 80–82 : l'exigence existante impose explicitement un dossier distinct après reconnexion automatique legacy 1.6. Les étapes 70–78 contrôlent au contraire la conservation du dossier pour 2J et l'absence de réutilisation après échec de sauvegarde. Ce comportement est intentionnel et ne doit pas être modifié silencieusement pour le chantier en cours. Les contrôles ont été relus, pas exécutés.
- Décision de périmètre : préserver l'enregistrement automatique et la segmentation existante ; ne pas fusionner des dossiers ni changer le contrat de test historique sans accord spécifique. Le résultat de reprise physique et la conservation des données déjà reçues lors d'un cycle dédié restent à valider sur matériel. Le cas d'échec de sauvegarde demeure signalé par le code existant.
- Le point de conception relatif au maintien de la demande d'enregistrement est résolu par réutilisation du code existant ; aucune refonte du logger n'est nécessaire. Le raccordement du bouton MEMS1.6 reste ouvert ; traiter uniquement cette lecture dans le propriétaire moteur, puis vérifier le résultat et la reprise séparément. La session auxiliaire 5AS reste indépendante.

Bilan : correction d'une hypothèse du lot précédent, aucune modification du code de production, des tests, de la DLL, de l'affichage ou du workflow. Aucun run ni publication, aucune validation physique. Les 24/27 lignes historiques restent inchangées. Prochaine étape : finaliser le raccordement de la lecture dédiée dans le périmètre autorisé, sans réouvrir la gestion générale des enregistrements.


## Lot 57 — intégration du décodage de lecture legacy à la journalisation

12 décembre 2026. P5AS-05 prioritaire. Autorisation utilisateur d'intégrer les éléments exploitables. AGENTS.md et suivi relus. Pas de nouvelle analyse d'EXE.
- Le bouton de l'onglet Autres calculateurs (othercontrolunitstab.h l.1041–1081) appelle une transaction propre au MEMS2J ; ne pas élargir son prédicat de disponibilité sans une transaction legacy distincte. Le dialogue de résultat 2J attend des champs qui ne sont pas établis sur 1.6/1.9. Le lecteur générique ROSCO existant reste disponible dans son contexte actuel.
- 72e59028e89444f61f76385252af7a404fd73bad : mems19protocol.h ajoute signalObservationJournal() au décodeur pur déjà en place, pour distinguer réponse absente, mal formée, non reconnue, attente et résultat terminal. Aucun résultat de protection ni de reprise déduit.
- 0442dbcbd022a725a7efdae7e7b6aed9767fee1d : mainwindow.cpp raccorde ce décodage au journal de communication existant lors d'une réponse de lecture déjà reçue sur la session moteur legacy 1.3/1.6 ou 1.9 connectée. Aucun changement de commande, transport, affichage ni DLL. Les trames brutes existantes sont conservées. Pas de nouvelle lecture automatique.
- bc92745c078347030c931247f1d6f9814af173f9 : mems19protocol_test.cpp ajoute les contrôles de classification du journal, des sept résultats terminaux, de l'absence de résultat périmé et de l'indépendance du statut de protection et de reprise. Sources relues après écriture, tests non exécutés.
- Limite : ce raccordement concerne uniquement la lecture générique existante, pas le cycle dédié du bouton. La préparation, l'attente et la fermeture/reconnexion propres au test legacy restent à intégrer sur preuve suffisante. Ne pas annoncer la lecture de protection interne, une restauration de mode ou un essai matériel réussis.

Bilan : deux fichiers de production et un test modifiés ; aucune modification d'affichage, DLL, workflow, aucun run ni publication. Les 24/27 lignes historiques restent inchangées. Prochaine étape : intégration du propriétaire de transaction de lecture dédié, indépendamment de la session auxiliaire.


## Lot 58 — raccordement du bouton à la lecture legacy existante

12 décembre 2026. P5AS-05 reste actif. Autorisation d'intégration confirmée ; AGENTS.md et suivi relus. Aucun nouveau dépouillement des EXE.
- 2f6eed6dba386ad9031d989a319bd3ab77d90a3c : mems19protocol.h, cycle de lecture temporisé, réutilisant le décodeur existant. Fenêtre de 5000 ms contrôlée avant chaque échange ; le dernier échange peut se terminer au-delà de cette fenêtre. Répétition seulement sur réponse d'attente reconnue, résultat absent sur échec/annulation.
- ab2ac8ed09ad06c788c3aaf4e66eb1223501c20a et 080be94b09e420d88ab637f8324f87dd0dc256ef : memsinterface.h/.cpp, demande identifiée et annulable, exécutée uniquement par le worker moteur après une nouvelle acquisition indiquant moteur arrêté. Utilisation exclusive du lecteur générique existant dans le contexte normal, sans nouvelle commande de préparation ou de changement de mode. Après une tentative, arrêt des acquisitions, invalidation de l'échantillon et fermeture par le cycle existant ; reconnexion gérée par le propriétaire moteur, non par la session auxiliaire. L'absence de réponse ne vaut pas lecture de protection.
- 181a232bf670f75a38657b2656909b97d951528d : othercontrolunitstab.h, raccordement du bouton existant à la lecture legacy en plus du chemin 2J conservé. Jeton distinct, annulation à la destruction, contrôle de session avant demande. Les commandes de configuration/association restent inchangées. Texte de confirmation et indication de reprise non confirmée dans les huit langues, sans changement de disposition, de bouton ou de barre de connexion. Famille ROSCO 1.3/1.6 partagée, sans liste de firmwares.
- 9dc37a4ed9ef9f7bbbdf7be6fadeffd911bd2692 et 908e48295eeb2ceec2e9779cef491954d0dbd00b : tests synthétiques du cycle, attente puis résultat, délai, annulation avant et pendant l'échange, échec et réponse non interprétable. Tests ajoutés mais non exécutés. 4b7d23a902410f77017f687ec8d6d0c92cd9e283 : journalisation du résultat terminal et de l'état de reprise non évalué.
- Limite : la fonction intégrée utilise le mode diagnostic normal déjà établi ; la préparation spécifique de MEMS Mapper n'est pas reproduite, faute de preuve suffisante. Ce raccordement est une lecture diagnostique, pas une preuve du cycle de référence complet. Le retour effectif des mesures après reconnexion et les résultats sur matériel 1.6/1.9 restent à valider. La configuration interne de protection reste indisponible. Le regroupement des dossiers legacy et la demande d'enregistrement restent inchangés.

Bilan : bouton raccordé à une lecture legacy en mode normal ; intégration non compilée, non validée physiquement. Aucun changement de DLL, de disposition, de protocole 2J, de session 5AS autonome, de workflow ou de publication ; aucun run lancé. Les 24/27 lignes historiques restent inchangées. Prochaine étape : contrôler et journaliser distinctement la reprise effective des acquisitions et valider le cycle sur matériel lors d'un essai autorisé ; ne pas assimiler cette lecture au test spécifique complet de MEMS Mapper.


## Lot 59 — confirmation passive de la reprise des acquisitions

12 décembre 2026. P5AS-05 reste actif. AGENTS.md et suivi relus. Poursuite de l'intégration autorisée, sans nouvelle commande ni recherche d'EXE.
- da05dc999629fddcd6309224d65def64d8b104f1 : ecureconnectpolicy.h, témoin indépendant EcuAcquisitionResume. Une fermeture, une connexion établie ou une réception de l'ancienne session ne peuvent confirmer la reprise. Le gestionnaire de reconnexion et ses trois tentatives restent inchangés.
- 65fc54cfadf9097c5c7ef6ff86e2c6ade0248e23, c30111392a9e8856ce596e2825b578ebbbc961f5 : memsinterface.h/.cpp, copie du mode réellement observé par le worker dans les réceptions ordinaires complètes et partielles ; famille effective dans le rapport terminal. Aucun changement de dialogue ECU.
- 527ccb331edde86ff65603d2648db0061a874415, fe2f4638fdca342e410b2403f35a52f155e81466, 3e99526f363fdcca220500227a682348eea962c6 : mainwindow.h/.cpp, suivi du jeton de lecture jusqu'à fermeture reconnue, reconnexion et nouvelle réception normale horodatée. Comparaison famille et port, et D0 lorsqu'il est disponible des deux côtés. Une réception partielle cohérente est distinguée d'une réception complète ; D0 indisponible est explicitement consigné, sans en déduire une identité matérielle unique. Un changement de famille/port ou d'identifiant disponible ne valide pas la reprise. Annulation, fermeture de l'application et épuisement des reprises sont des issues distinctes. Les tentatives et le résultat sont corrélés par jeton et dossier d'origine dans les journaux existants. Un petit fichier Reprise_acquisitions_<jeton>.txt est créé dans le dossier d'origine pour conserver l'issue même sans journal actif (par exemple annulation entre deux tentatives), sans modifier les traces finalisées ni la politique de segmentation. Un échec de sauvegarde est signalé dans le journal actif si disponible et par qWarning.
- 22e6161b3be1cafda4e86e6c1f3666ebbf9382ec : ECUCommunicationLogSelfTest.cpp, huit assertions (86–93) du témoin passif, absence de faux succès avant reconnexion, contexte incomplet/différent, réception invalide, nouvelle tentative, annulation. Tests non exécutés ; pas de test d'écriture du fichier compagnon ni de scénario physique complet à ce stade.

Bilan : confirmation logicielle et journalisation de la reprise intégrées. Aucune modification de commande ECU, DLL, affichage, barres de connexion, session autonome 5AS ou politique de reconnexion ; aucun run, compilation ni publication. Le cycle réel reste à vérifier sur matériel et le code à compiler ; la préparation spécifique du logiciel de référence et la lecture de protection interne ne sont pas démontrées. Les 24/27 lignes historiques restent inchangées. Prochaine étape : revue finale des modifications des lots 57–59 et préparation des contrôles de validation, sans lancer de run sans accord.


## Lot 60 — revue statique finale des lots 57–59

12 décembre 2026. P5AS-05 prioritaire. AGENTS.md et suivi relus. Relecture ciblée du cycle, des signatures, des appels, des réceptions horodatées, des conditions d'annulation, de la reconnexion, du journal et des deux cibles de tests existantes dans CMakeLists.txt.
- 52e5f3a25cefbcb1cc5b1a57e94d9c2ca5f79067 et 77e6b366da3a8b1ce6fa39707ff1d17b1ca3c421 : correction d'un risque de traitement tardif du résultat legacy pendant la fermeture. Récepteur dédié et drainage avant effacement du port/identité, également après arrêt du worker lors de la fermeture du programme. Le récepteur historique 2J reste inchangé.
- b295bdec556e752c0649da33343c732632627190, 37c8d42aee4f4c0c7aa07a9a8983bb6259106bba et 0e03bdcb75df7e54e7ea368fab69f021fa91d88b : écriture du compte rendu de reprise isolée dans EcuCommunicationLog, avec résolution du dossier initial renommé, fichier temporaire dans ce dossier et publication après écriture complète, sans écrasement du résultat existant. Aucun changement de segmentation ni de trace brute.
- a34c2e25b9979bcd4ee6d3981146d38d4b5502bf : six contrôles 94–99 préparés dans ECUCommunicationLogSelfTest.cpp, dossier renommé, contenu, refus d'écrasement, contexte invalide et conservation du journal brut. Non exécutés. Les filtres existants des fichiers de communication ne sélectionnent pas le fichier compagnon.
- Vérification statique des raccordements des lots 57–59 : signatures concordantes, résultat séparé de la protection interne, reconnexion distincte de la réception effective, conservation du chemin 2J, aucune commande supplémentaire ni modification de DLL ou disposition. Les limites de la lecture dans le mode normal restent les mêmes que dans le lot 58 ; aucune équivalence matérielle avec la préparation spécifique du logiciel de référence n'est revendiquée.
- Validation restante : compilation autorisée des sources et exécution des cibles mems19_protocol_selftest et ecu_communication_log_selftest dans le prochain run complet ; essai matériel de lecture et reprise des mesures, contrôle des journaux, annulation et échec. Aucun test compilé ni run lancé dans ce lot. Lecture distincte de la protection interne toujours non résolue.

Bilan : revue statique et corrections ciblées enregistrées, 53 ajouts et 9 suppressions sur cinq fichiers code/tests. Les 24/27 lignes historiques restent inchangées. Aucun changement de DLL, affichage, commandes ECU, workflow ou publication. Prochaine étape : préparation de la version et du run après autorisation explicite, puis validation matérielle. Ne pas déclarer P5AS-05 terminé avant preuve.


## Lot 61 — préparation de la validation de SESSION 386

12 décembre 2026. RUN 386 autorisé et lancé sur le commit 0557800e496e72520b183df512fe3055c2701d3c : https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/48997898420 . Audit brut terminé avec succès ; compilation Windows en cours lors du contrôle. Ne pas modifier le contenu de cette version en cours de validation. Règle du Setup unique enregistrée séparément dans AGENTS.md (35fd00e260365833185834ef3ebd9d52da188969), applicable aux prochains runs complets autorisés, pas au RUN 386.

### Contrôles de réception de la version (diagnostic en lecture seule)

| Contrôle | Critère de validation |
|---|---|
| Compilation | Run terminé avec succès, cibles mems19_protocol_selftest et ecu_communication_log_selftest exécutées avec succès ; EXE x64 version 1.3.86 et huit langues dans le livrable |
| Acquisition ordinaire avant diagnostic | Mesures réellement reçues, moteur arrêté, contexte moteur normal |
| Diagnostic du signal | Résultat observé ou absence/erreur explicitement indiquée ; pas de déduction sur la configuration interne |
| Reprise | Après la fermeture et la reconnexion, nouvelles mesures ordinaires effectivement reçues ; distinguer réception complète et partielle |
| Journal | Conserver ensemble les journaux des sessions avant/après et le compte rendu Reprise_acquisitions ; vérifier le même jeton de lecture et les états de reprise réellement enregistrés |
| Indépendance des connexions | Si le 5AS est raccordé séparément, vérifier que la reconnexion moteur ne change pas sa barre de connexion |
| Annulation/échec | Aucun résultat positif périmé ; aucun succès de reprise annoncé si aucune nouvelle mesure n'est reçue |

La validation du banc MEMS1.9 est distincte de celle du MEMS1.6 ; ne pas valider une génération par l'autre. Aucun essai physique n'a été exécuté dans ce lot. P5AS-05 demeure ouvert, P5AS-06 et P5AS-07 non clôturés, MEMS3 différé, MEMS1.3 hors périmètre de recherche, P5AS-01/02/03 inchangés (24/27). Aucun nouveau run ni changement de code, DLL ou affichage. Les essais de lecture ne comportent aucune programmation de sécurité ni actionnement. Ne pas entamer RC5 ou 10AS avant clôture du chantier actif.


## Lot 62 — remontée des causes d'échec de connexion du 5AS autonome

12 décembre 2026. Reprise de la lacune du lot 42 explicitement laissée ouverte au lot 44 ; pas de nouvelle recherche binaire. L'utilisateur surveille le RUN 386, dont le commit cible reste inchangé.
- 32ab85dfaa4470a64287cba61d3c03597723e3ed : lucas5asreader.h, conserve le stade de l'échec et le code d'erreur QSerialPort avant fermeture. Distinction annulation, paramétrage série, ouverture, initialisation, réveil et réponse de diagnostic non confirmés. Signal du worker par port candidat refusé ; conservation de la trace disponible. Les dialogues, temporisations, conditions de réussite et autres appels au transport restent inchangés.
- 58aefd9fd7082979c35ee2af92b3fd28f9349044 : othercontrolunitstab.h, motif traduit dans les huit langues et ajouté au journal 5AS existant. Aucun nouveau composant, aucune modification de disposition. Le code d'erreur ne démontre pas à lui seul un port occupé, un câble défectueux ou une panne ECU.
- Relecture des deux fichiers et comparaison des commits réalisées. Pas de compilation ni de test matériel de cette correction. Cas de validation : port moteur occupé, autre port disponible, absence de réponse, annulation et refus d'ouverture ; vérifier que la session moteur et RC5 ne sont pas affectées. Ne pas déclarer P5AS-04/05 terminés. Les trois fonctions historiques restent ouvertes, 24/27 inchangés.

Bilan : correction commune de diagnostic de connexion intégrée après le commit du RUN 386. Aucun nouveau run, aucune modification DLL, de disposition, de commande ECU ou de publication. Les résultats matériels restent à établir ; aucun passage anticipé au RC5/10AS.


## Lot 63 — annulation de connexion et confirmation de fermeture 5AS

12 décembre 2026. RUN 386 terminé avec succès (commit 0557800e496e72520b183df512fe3055c2701d3c, artefact 16627565692 EXE x64 et huit langues). Ce résultat ne valide pas les modifications ultérieures des lots 62–63 ni le fonctionnement sur calculateur réel.
- Risque identifié : l'échec d'une recherche annulée pouvait libérer les boutons avant traitement de la demande de fermeture déjà en file, permettant une nouvelle connexion trop tôt. Des résultats tardifs pouvaient également réactiver les commandes pendant la fermeture.
- 4f1d765dc9f0673ecadfec3a275d9508a8cb944e et d10932f27f7eb79b4fe8342bf7037a32b8ce51e8 : distinction pure entre notification ordinaire et confirmation de fermeture explicite ; émission de cette dernière après fermeture effective du worker.
- aab523e5e8c29e5f9ef4e5597fcbdfacd29fdeef : attente de la confirmation explicite, rejet des notifications ordinaires tardives pendant l'annulation, refus des demandes répétées de déconnexion et de réactivation du suivi pendant cette attente. Le journal conserve les traces disponibles. Pas de modification de la disposition ou de la connexion moteur.
- cc48891095fd88e0562b234ac8028be240da9fe0 : quatre assertions synthétiques sur l'acceptation des notifications. Elles restent à compiler/exécuter ; la séquence réelle asynchrone reste à valider sur matériel.

Bilan : correction de cycle de connexion autonome, aucun changement de commande ECU, DLL, affichage ou workflow ; aucun nouveau run ni publication. 24/27 lignes historiques inchangées ; P5AS-04/05 non clôturés, pas de passage anticipé au RC5/10AS.


## Lot 64 — priorité utilisateur : activation et désactivation, distinction des fonctions

12 décembre 2026. SESSION 386 verte ; essai utilisateur hors connexion uniquement, barre indépendante 5AS présente, échec de recherche sans boîtier attendu. Les deux boutons d'activation/désactivation de la protection moteur ne disposent pas de raccordement. Priorité utilisateur explicite sur ces fonctions.

Sources constructeur recoupées :
- Rover Mini Electrical Library, MINI 97MY, description 4.2, https://rover.manymanuals.com/cars/mini/user-manual-9647/27 : l'armement et le désarmement ordinaires utilisent la télécommande reconnue ; ces états ne constituent pas une modification de la configuration interne MEMS.
- Rover Mini Workshop Manual, 5th edition, Engine Management System — MEMS, Repairs p.8, PDF p.128, https://img1.wsimg.com/blobby/go/ddaa615a-fc66-4b68-ab48-3a7d55571ef5/downloads/Rover%20Mini%20Workshop%20Manual.pdf?ver=1675168983856#page=128 : remplacement ECM, association au boîtier antivol avec TestBook avant démarrage. Contrôle de la page illustrée réalisé. Cette procédure ne prouve pas une commande autonome d'activation de la protection interne.
- Code othercontrolunitstab.h : les deux boutons restent des emplacements visibles non raccordés. Le test du signal et l'association existante sont des fonctions distinctes ; ne pas les présenter comme des commandes d'activation/désactivation interne.

Résultat : rétablissement de la protection par la procédure de réparation constructeur à distinguer d'un changement direct de configuration. Aucune commande autonome d'activation validée par ces sources ; pas d'implémentation de neutralisation de la protection antivol. Ne pas simuler de réussite ni substituer silencieusement une fonction de lecture ou d'association. Pas de modification fonctionnelle, DLL, affichage, workflow, nouveau run ni publication. Les deux fonctions demandées restent non terminées. 24/27 lignes historiques inchangées.


## Lot 65 — activation de la protection d'origine, distinction des générations

12 décembre 2026. L'utilisateur recentre explicitement le travail sur l'activation de la protection d'origine et l'association nécessaire au banc. Relecture d'AGENTS.md, du suivi et du raccordement des deux boutons dans othercontrolunitstab.h.

Constat documentaire nouveau : les descriptions techniques de MEMS Mapper 1.9 et EU2 ne présentent pas la même architecture de gestion de la protection dans les deux générations. Les opérations de modification décrites concernent des calculateurs modifiés pour la reprogrammation ; elles ne démontrent pas une commande autonome d'activation par le diagnostic ordinaire sur un calculateur intact. Ne pas transposer une fonction d'une génération à l'autre, ni assimiler une modification de calibration à une association constructeur. La documentation du 1.9 précise aussi que l'état diagnostique seul ne constitue pas toujours une preuve du comportement effectif lorsque le firmware a été modifié. Ne pas déduire la capacité réelle de protection d'un seul libellé de statut.

Conséquence pour le banc : distinguer le rétablissement du fonctionnement d'origine, l'association par la procédure de réparation prévue par le constructeur et la vérification effective de la protection. Les essais de lecture de SESSION 386 n'établissent ni une commande autonome d'activation ni une association 1.6/1.9 fonctionnelle. Ne pas prétendre avoir raccordé le bouton. L'association existante 2J reste à valider physiquement. Aucun nouveau code, aucune commande de neutralisation, aucune modification DLL, affichage, workflow, nouveau run ou publication. Les 24/27 lignes historiques restent inchangées.


## Lot 66 — distinction constructeur Lotus des opérations de remise en service

12 décembre 2026. Priorité utilisateur : rétablir la protection d'origine et permettre la remise en service d'un ensemble MEMS + 5AS sur banc.

- Lotus Service Notes EMN.2, p.6 et EMN.4, p.7 : https://studylib.net/doc/18562190/lotus-service-notes-section-emn . Documentation effectivement relue. Les procédures de maintenance diffèrent entre Elise standard et VVC. Pour la VVC MEMS2J, l'association et la validation de la calibration sont deux opérations distinctes. Sur l'Elise standard, le constructeur exige la procédure de maintenance sécurisée. Ne pas généraliser ces particularités Lotus à toutes les variantes Rover.
- Rover 100 Repair Manual Supplement 1996–1998, réparation 18.30.01 : https://workshop-manuals.com/rover/100-supplement/engine_management_system_mems/repairs/engine_control_module_ecm/ . Le constructeur exige la programmation du calculateur de remplacement avec TestBook. Description du fonctionnement : https://workshop-manuals.com/rover/100-supplement/engine_management_system_mems/description_and_operation/engine_management_system/ . La protection est une fonction d'origine du calculateur, distincte du diagnostic courant.
- Conséquence : la réception d'un signal et l'association ne suffisent pas à certifier le fonctionnement effectif de la protection. Les sources ne documentent pas une commande autonome universelle d'activation pour un calculateur intact. Aucun format de commande nouveau validé, aucun raccordement supplémentaire ni essai matériel. Ne pas répéter les recherches générales de disponibilité de l'association déjà consignées. Le bouton d'activation reste non raccordé ; le 2J déjà intégré reste à valider physiquement. Aucun changement de programme, DLL, affichage, workflow, nouveau run ni publication.


## Lot 67 — distinction entre remise en service et configuration moteur

12 décembre 2026. L'utilisateur confirme disposer d'un onduleur pour le banc. L'autonomie et la continuité du 12 V au basculement restent à vérifier hors programmation ; la présence de l'onduleur n'est pas une validation électrique.

- Documentation Andrew Revill MEMS Mapper 1.9, https://andrewrevill.co.uk/MEMSMapperMems19.htm : confirme explicitement que l'architecture de calibration du 1.9 diffère de celles du 2J et du 3 en matière d'antidémarrage. Ne pas supposer qu'un mécanisme de configuration 2J est transposable au 1.9. Cette précision ne constitue pas une preuve de commande d'activation autonome.
- Rover 400 Electrical Library 1998, https://workshop-manuals.com/rover/400-electrical-library/description_and_operation/modular_engine_management_system_mems_k_t_series/modular_engine_management_system_mems_k_t_series/ : l'immobilisation est une fonction du MEMS en liaison avec l'alarme. Ce document décrit le fonctionnement normal, pas une commande de modification de la protection.
- La documentation Rover de remplacement ECM et les notes Lotus déjà consignées aux lots 64–66 confirment l'association de maintenance, pas une activation indépendante. Ne plus compter les confirmations de disponibilité de l'association comme de nouvelles commandes.

Conclusion : activation indépendante non démontrée ; aucun raccordement nouveau. Pour un ensemble d'origine, distinguer la protection déjà présente, l'association de réparation et la vérification effective. Ne pas acheter un boîtier isolé en supposant que l'association par le programme est achevée. Un ensemble d'origine déjà appairé avec sa télécommande permettrait les premiers essais de diagnostic sans dépendre de cette fonction inachevée. Aucun changement de programme, DLL, affichage, workflow, nouveau run ni publication. 24/27 lignes historiques inchangées.


## Lot 68 — périmètre utilisateur et distinction du fonctionnement d'origine MGF

12 décembre 2026. Décision explicite de l'utilisateur : mettre de côté le MEMS3. Périmètre actif 1.6, 1.9 et 2J ; ne pas engager de nouvelle recherche ou modification MEMS3 avant nouvel ordre. Ne pas supprimer sa compatibilité existante.

- Documentation technique MGF MPi MEMS1.9, https://mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_MPi_MEMS_1.9.htm : texte relu, lignes 7–10 et 43–47. Protection électronique d'origine exigeant le signal reconnu du boîtier antivol ; association de remplacement par TestBook distincte du réglage moteur.
- Documentation MGF VVC MEMS2J, https://mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_VVC_MEMS_2J.htm : lignes 7–11 et 48–52. Même principe de protection d'origine ; remise en service d'un calculateur de remplacement distincte de la sélection du réglage moteur.
- Les documents ne décrivent pas une commande autonome d'activation de la protection interne. Ils corroborent les procédures déjà recensées, sans nouvelle preuve de protocole ; ne pas les compter comme une nouvelle fonction résolue.
- Recherche TestBook Systeminfo inaccessible à la consultation ; aucune conclusion tirée de ce document. Aucune nouvelle commande ni raccordement établi. P5AS-05 reste actif ; P5AS-06/07 à terminer, 08 suspendu, 09 exclu. Aucun changement de code, DLL, affichage, workflow, nouveau run ni publication. 24/27 lignes historiques inchangées.


## Lot 69 — contrôle du manuel ADS106 et critère de résultat

12 décembre 2026. Périmètre 1.6, 1.9, 2J uniquement. MEMS3 suspendu.
- Manuel ADS106 Rover, version 2.3 mai 2011, p.10–11, reproduction HTML effectivement consultée : https://manualzz.com/doc/22743368/rover-mg--75--mini--100--200--400--mg-f--45--mems-1.6--1.... (lignes 831–901). La fonction de remise en service moteur « RE-CODE ECU » est proposée pour les trois générations étudiées. Le résultat documenté distingue notamment un code déjà identique au code mémorisé. Ce résultat n'est pas une preuve d'activation de la protection interne ; il ne faut pas l'interpréter comme telle.
- Le document ne fournit pas de commande autonome d'activation ni de contrat de réponse pour celle-ci. Les preuves de disponibilité de l'association sont désormais suffisantes sur le plan documentaire ; inutile de multiplier les manuels qui les répètent. TestBook_Systeminfo.pdf sur allbrit.de demeure inaccessible à la consultation, aucun résultat déduit.
- Bilan : aucun raccordement nouveau. Le bouton d'activation reste non fonctionnel, la fonction d'association 2J existante reste à valider physiquement. Ne pas ajouter de commande par hypothèse ni confondre une association et une activation. Aucun code, DLL, affichage, workflow, nouveau run ni publication. 24/27 lignes historiques inchangées.


## Lot 70 — hypothèse corrigée : association et protection opérationnelle

12 décembre 2026. L'utilisateur recentre la question : vérifier si l'association constructeur suffit à rendre la protection d'origine opérationnelle, avant de rechercher une commande supplémentaire. Ne plus présupposer deux opérations indépendantes.
- Sources effectivement rouvertes : https://www.mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_MPi_MEMS_1.9.htm (lignes 8 et 47) ; https://www.mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_VVC_MEMS_2J.htm (lignes 9, 15 et 52) ; https://workshop-manuals.com/rover/100-supplement/engine_management_system_mems/repairs/engine_control_module_ecm/ (ligne 65) ; https://manualzz.com/doc/22743368/rover-mg--75--mini--100--200--400--mg-f--45--mems-1.6--1.... (lignes 831–901). Les procédures constructeur 1.9 et 2J prévoient l'association sans activation supplémentaire explicitement mentionnée ; ADS106 confirme la disponibilité d'une association pour 1.6, 1.9 et 2J. Cela soutient l'hypothèse pour une configuration d'origine, sans prouver une restauration universelle sur un ECU précédemment modifié.
- Critères de validation sur ensemble autorisé : après association constructeur, vérifier interdiction de démarrage en état armé, autorisation avec télécommande reconnue utilisée normalement, nouvelle interdiction au réarmement, conservation de l'association après coupure complète. Sur banc sans moteur, un indicateur fiable de l'autorisation moteur est requis ; la simple réception du signal ne suffit pas. Validation à effectuer séparément pour 1.6, 1.9 et 2J.
- Priorité : validation de la fonction d'association et de son résultat réel avant toute décision concernant un bouton d'activation distinct. MEMS3 suspendu. Aucun nouveau raccordement, essai matériel, modification DLL, affichage, workflow, run ou publication. 24/27 lignes historiques inchangées.


## Lot 71 — vérification de la réactivation après association d'origine

12 décembre 2026. Vérification des sources publiques demandée par l'utilisateur, périmètre 1.6, 1.9 et 2J.
- Andrew Revill, https://andrewrevill.co.uk/MEMSMapperMems19.htm : confirme pour le MEMS1.9 en mode apprentissage d'origine la mémorisation automatique d'un code valide et le rétablissement de la protection. Ne pas généraliser à un firmware modifié ou à un calculateur hors mode apprentissage.
- PSCAN, https://pscan.uk/features/mems16.html et https://pscan.uk/features/mems19.html : apprentissage du code EMS du 5AS explicitement proposé. Le comportement interne automatique du 1.6 après apprentissage n'est pas décrit.
- Rover MGF VVC MEMS2J, https://www.mgfcar.de/library/ENGINE_MANAGEMENT_SYSTEM_VVC_MEMS_2J.htm : protection moteur d'origine et programmation du code du boîtier antivol lors du remplacement ECM, sans activation supplémentaire mentionnée. Andrew Revill, https://andrewrevill.co.uk/MEMSMapperEU2.htm (ligne 78) : fonction d'apprentissage disponible, sans établir tous les états internes après association.
- Manuel ADS106 version 2.3 mai 2011, https://manualzz.com/doc/22743368/rover-mg--75--mini--100--200--400--mg-f--45--mems-1.6--1.... (lignes 831–901) : fonction d'association listée pour les trois générations. Ce manuel ne démontre pas à lui seul la protection effective.
- Conclusion : comportement de réactivation documenté pour le 1.9 dans le cas précis du mode apprentissage d'origine ; hypothèse cohérente pour le 1.6 et le 2J, validation matérielle toujours nécessaire. Priorité à l'association d'origine et à la vérification de la protection par la télécommande reconnue. Aucun nouveau raccordement ni essai matériel. MEMS3 suspendu ; aucune modification de code, DLL, affichage, workflow, nouveau run ni publication.


## Lot 72 — inventaire effectif des raccordements et limites de répétition sur banc

12 décembre 2026. Périmètre MEMS 1.6, 1.9 et 2J ; MEMS3 suspendu. Un seul 5AS d'occasion avec télécommande compatible non encore associée, à utiliser successivement avec les calculateurs du banc. L'objectif utilisateur est de pouvoir répéter les essais sans immobiliser le matériel.

- Sources du programme effectivement relues sur la branche de travail : othercontrolunitstab.h (blob bb8c401834a785b05bb0a3760f20be754f4bb258), lignes 376–379 (boutons d'apprentissage télécommande raccordés), 1081–1105 (association moteur disponible exclusivement pour 2J), 1242–1250 (résultat d'association observée ou non confirmée, information de récupération lorsque signalée). memsinterface.h (blob d48a2ada9c03eea6a08a7900f4a1fcae53c3b5df) et memsinterface.cpp (blob 949436e19b2acb3f71887204b30e625d168e040b) : présence du chemin d'association 2J. Ne pas redévelopper les boutons d'apprentissage télécommande existants. Aucune validation matérielle nouvelle.
- Écart précis pour le banc : le résultat présenté par l'interface 2J ne distingue pas explicitement une association nouvelle d'une association préexistante. Une confirmation de communication ou un code déjà reconnu ne prouve pas une nouvelle écriture. Ne pas présenter ces cas comme un essai d'association initiale réussi.
- Pages PSCAN effectivement retrouvées : https://pscan.uk/features/mems16.html, https://pscan.uk/features/mems19.html, https://pscan.uk/features/mems2j.html : fonction d'apprentissage EMS du 5AS annoncée pour chacune des trois familles. Recoupement de la disponibilité de la fonction, déjà consignée au lot 71 ; ne pas compter comme nouvelle commande.
- Le retour matériel à un état initial non associé et sa récupération après échec restent non validés. Les essais répétés de communication, de refus et de résultat déjà associé peuvent être réalisés sur des réponses synthétiques sans modifier le matériel ; ils ne remplacent pas une validation physique d'une association nouvelle.
- Aucun raccordement nouveau, aucune modification du programme, de la DLL, de la disposition, du workflow ni run. Aucun résultat matériel déclaré. 24/27 lignes historiques inchangées.


## Lot 73 — analyse statique du fichier MEMS Mapper fourni

12 décembre 2026. Priorité utilisateur : terminer le 1.9 d'abord, puis le 1.6, sans imposer une routine commune. MEMS3 suspendu.
- Fichier réellement disponible et lu dans le conteneur : MemsMapper.EU3.64.exe, PE32+ Windows x86-64, 38 013 263 octets, SHA-256 c9e1ec436b41693432020397809cd4bcdf9218d97167cdc7ddaeba08cc67b2be. Extraction locale des chaînes ASCII et UTF-16LE, aucune exécution.
- Symboles de méthodes identifiés : TMems19.LearnImmobiliserCode et TMems19.GetImmobiliserStatus. Le symbole de base TMems.LearnImmobiliserCode et celui de TMems.GetImmobiliserStatus sont également présents. Ceci établit l'existence des méthodes nommées, pas le détail du protocole ni le résultat sur un ECU réel.
- Descriptions internes du logiciel : codage antidémarrage annoncé pour 1.9, 1.6 NA et 1.6 Turbo. Les textes de résultat distinguent le code précédemment appris reconnu du nouveau code appris ; ils décrivent aussi l'absence de code valide, un code différent, les anomalies de liaison, un résultat en attente et les délais dépassés. Les textes sont des ressources globales : leur affectation exacte à chaque génération reste à vérifier.
- Le retour à l'état initial et la récupération après échec ne sont pas démontrés par cette extraction. Pas de preuve nouvelle de la commande d'association exploitable, pas de raccordement effectué. Aucune modification du programme, DLL, affichage, workflow, nouveau run ni publication. 24/27 lignes historiques inchangées.


## Lot 74 — distinction des résultats de lecture et d'apprentissage dans MEMS Mapper

Analyse statique du fichier MemsMapper.EU3.64.exe, SHA-256 c9e1ec436b41693432020397809cd4bcdf9218d97167cdc7ddaeba08cc67b2be, de nouveau lu localement. Pas d'exécution de l'EXE.

- Le symbole C++ décoré de TMems19.GetImmobiliserStatus (offset fichier 0x179f9ba, deuxième occurrence 0x221a9ea) contient deux paramètres de sortie par référence de types distincts : TImmobiliserStatus et TSecurityStatus.
- Les métadonnées des types sont présentes à deux endroits (offsets fichier 0x3e95fa et 0x23dd855). TSecurityStatus contient trois états déclarés : ssNoStatus, ssInsecure, ssSecure. Cette déclaration ne prouve pas que le MEMS1.9 renseigne effectivement les trois états. Ne pas confondre réception du signal et état interne.
- Deux ensembles distincts de textes UTF-16LE existent : le premier contient Learned EMS code received et New EMS code received (offsets 0x786800, 0x786930), le second Correct EMS code received et Incorrect EMS code received (0x788b20, 0x788c50). La distinction est explicitement présente dans le fichier, mais le rattachement de chaque résultat au protocole du 1.9 n'est pas encore établi.
- Conséquence pour les essais : une lecture de code déjà reconnu ne doit jamais être comptée comme preuve d'un nouvel apprentissage. L'indisponibilité de l'état de sécurité doit être distinguée d'un état connu. Aucune valeur brute de réponse déduite des noms de types.
- Aucun nouveau raccordement. Commande d'association 1.9, comportement sur matériel et retour à l'état initial non établis. Priorité 1.9 puis 1.6 ; 2J existant préservé ; MEMS3 suspendu. Aucune modification du programme, DLL, affichage, workflow, nouveau run ni publication.


## Lot 76 — preuve par code machine, MEMS Mapper MEMS1.9

Fichier MemsMapper.EU3.64.exe effectivement rouvert et analysé localement (38 013 263 octets, SHA-256 c9e1ec436b41693432020397809cd4bcdf9218d97167cdc7ddaeba08cc67b2be). Analyse statique uniquement ; aucune exécution ni communication ECU. Les enregistrements de débogage de type Borland et la table PE des fonctions x64 ont permis de rattacher les symboles aux corps de fonctions, au-delà des chaînes déjà recensées aux lots 73–74.

- La méthode d'apprentissage 1.9 possède un corps exécutable distinct de la lecture de l'état. Elle réalise une préparation commune, un échange avec l'ECU et une boucle temporisée. L'enveloppe de réponse et le traitement de l'état en attente sont maintenant observés dans le code machine ; la valeur terminale retournée provient du résultat ECU. Le délai comparé est 5000 unités du compteur temporel, cohérent avec les cinq secondes déjà utilisées par le lecteur. Le détail de l'échange d'écriture n'est pas consigné ici.
- Preuve spécifique de lecture seule : TMems19.GetImmobiliserStatus, RVA 0x42a280, fin exclusive 0x42a356 confirmée par la table .pdata. La méthode écrit la valeur issue du résultat ECU dans le premier paramètre de sortie et impose zéro au second. Les métadonnées TSecurityStatus (offset fichier 0x3e96c8) déclarent ssNoStatus comme premier état. Donc la lecture ne fournit pas l'état interne de sécurité : résultat indisponible, et non protection désactivée. Le lecteur existant mems19protocol.h conserve déjà cette distinction, la temporisation de 5000 ms, le traitement de l'attente et la vérification des résultats connus.
- La méthode d'apprentissage a maintenant été localisée et son échange reconnu. Sa précondition de sécurité et son comportement effectif si aucun signal valide n'est disponible restent à établir avant toute intégration d'une écriture : le code machine observé ne suffit pas à démontrer une association de remplacement autorisée ni la conservation de la protection après échec. Aucun essai physique effectué. Ne pas annoncer que la commande reste introuvable, ni que la fonction est raccordée.
- Aucun changement des sources de production, DLL, affichage, workflow, nouveau run ni publication. 1.9 prioritaire, puis 1.6 ; 2J existant préservé ; MEMS3 suspendu.


## Lot 77 — ambiguïté du résultat sans signal valide, MEMS1.9

Fichier MemsMapper.EU3.64.exe relu localement : 38 013 263 octets, SHA-256 c9e1ec436b41693432020397809cd4bcdf9218d97167cdc7ddaeba08cc67b2be. Extraction des ressources UTF-16LE, sans exécution.
- Les deux groupes de messages précédemment identifiés contiennent le même texte explicatif pour l'absence de code valide (offsets fichier 0x7866a6 et 0x7889c6). Il décrit soit l'absence de code valide reçu, soit un apprentissage sans code encore mémorisé. Il mentionne également la possibilité que le 5AS soit armé. Ce résultat ne distingue donc pas les deux situations.
- Le texte associé à un code différent (0x788c90) indique que le code reçu est valide mais différent de celui précédemment appris. Cela décrit une discordance d'association, pas une preuve de perte de l'association précédente.
- Les ressources ne démontrent ni la conservation de l'ancienne association après échec, ni le rétablissement de l'état initial, ni la récupération automatique. Une temporisation ou un résultat absent ne doit pas être interprété comme une annulation de l'écriture. La vérification pertinente reste le fonctionnement normal avec la télécommande reconnue et la conservation de l'association après coupure, sur l'ensemble autorisé.
- La commande repérée au lot 76 n'est pas raccordée. Aucun essai physique, modification des sources de production, DLL, affichage, workflow, run ou publication. MEMS1.9 prioritaire, puis 1.6 ; 2J préservé ; MEMS3 suspendu.
