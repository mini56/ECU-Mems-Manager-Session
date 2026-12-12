# Suivi de la configuration Lucas 5AS — lots 01–03 — 12 décembre 2026

Base : branche fix/session380-traductions-integrales, commit 8e31d37c9c24d527f63f612a6c77030adf58af61.
Sources analysées localement, sans exécuter les binaires :
- Lucas5asTools.64.exe SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab
- MemsMapper.EU2.64.exe SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc

Les tables de descripteurs sont concordantes dans les deux fichiers (code partagé, pas deux validations indépendantes).
Le type interne 0A est celui du Lucas 5AS (lecture normale 83); le type 0B relève du 10AS (lecture normale 9B).
Sources complémentaires : registre 31_ARCHIVE_LUCAS5AS_EEPROM_ANDREW_REVILL_20261121.md, documentation Portman diagnostics and configuring.md.
Aucune donnée EEPROM réelle, code de sécurité ou donnée de télécommande enregistrée.

## Tableau de suivi cumulatif (25 lignes)

| Fonction | Preuve | Code métier | Raccordement écran | Tests compilés / banc |
|---|---|---|---|---|
| Clignotants au déclenchement de l'alarme | [x] | [x] | [ ] | [ ] |
| Voyant de pile faible | [x] | [x] | [ ] | [ ] |
| Double appui en cas de pile faible | [x] | [x] | [ ] | [ ] |
| Polarité du contacteur de capot (preuve Revill 5AS, descripteur binaire 10AS) | [x] | [x] | [ ] | [ ] |
| Lecture locale d'un fichier 5AS identifié | [x] | [x] | [ ] | [ ] |
| Comparaison des six réglages | [x] | [x] | [ ] | [ ] |
| Numéro de série interne (fichier) | [x] | [x] | [ ] | [ ] |
| Numéro de série externe 98MY+ (candidat) | [x] | [x] | [ ] | [ ] |
| Semaine de fabrication | [x] | [x] | [ ] | [ ] |
| Année de fabrication | [x] | [x] | [ ] | [ ] |
| Motif LED armé | [x] | [x] | [ ] | [ ] |
| Motif LED désarmé | [x] | [x] | [ ] | [ ] |
| Lecture directe de la configuration | [ ] | [ ] | [ ] | [ ] |
| Verrouillage centralisé | [ ] | [ ] | [ ] | [ ] |
| Configuration du klaxon | [ ] | [ ] | [ ] | [ ] |
| Configuration des temporisations | [ ] | [ ] | [ ] | [ ] |
| Historique des alarmes | [ ] | [ ] | [ ] | [ ] |
| Sauvegarde locale des six paramètres nommés (JSON) | [x] | [x] | [ ] | [ ] |
| Modification des paramètres | [ ] | [ ] | [ ] | [ ] |
| Écriture de la configuration sur boîtier | [ ] | [ ] | [ ] | [ ] |
| Vérification après écriture sur boîtier | [ ] | [ ] | [ ] | [ ] |
| Restauration sur boîtier | [ ] | [ ] | [ ] | [ ] |
| Nombre de télécommandes enregistrées (diagnostic, sans identifiants) | [x] | [x] | [ ] | [ ] |
| Interprétation temporelle des deux motifs LED | [x] | [x] | [ ] | [ ] |
| Réouverture et validation de la sauvegarde nommée (locale) | [x] | [x] | [ ] | [ ] |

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
