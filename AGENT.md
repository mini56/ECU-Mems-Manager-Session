# AGENT.md — Instructions impératives du chantier DLL

**Branche de travail :** `dll-manager`  
**Périmètre :** `librosco-x64/`  
**Date de création :** 2 décembre 2026

Ce fichier fixe les règles de travail du chantier DLL sur cette branche. Il doit être relu avant toute intervention. Les instructions explicites ultérieures du responsable du projet priment sur ce document ; aucune autorisation ne doit être extrapolée.


## ORDRE DE REPRISE — 6 décembre 2026 : débridage par firmware exclusivement

Le chantier actuel est limité à la suppression des bridages par nom, identité ou profil de firmware, conformément à la dernière instruction du responsable. Suivre [le plan numéroté](librosco-x64/PLAN_DEBRIDAGE_FIRMWARE.md) dans l'ordre et cocher une ligne uniquement lorsque sa preuve de clôture est enregistrée. Réutiliser les preuves déjà établies. Ne pas traiter les checksums, les anomalies sans rapport avec le firmware, les enrichissements, la détection COM ni les travaux du programme principal dans ce chantier. Les protections protocolaires, d'intégrité et de sécurité matérielle démontrées restent obligatoires. Aucun nouveau développement, aucune suppression de fonction, aucune compilation ni run sans autorisation et respect de la condition préalable existante. Ne pas élargir le chantier sans ordre explicite.

## PRIORITÉ ABSOLUE — INTERDICTION DE TOUT BRIDAGE INJUSTIFIÉ DANS LA DLL

**ORDRE IMPÉRATIF, PERMANENT ET PRIORITAIRE DU RESPONSABLE DU PROJET — 2 décembre 2026.** Supprimer tous les bridages injustifiés déjà introduits dans la DLL et interdire leur réintroduction, dans toutes les architectures (x86 et x64), toutes les fonctions, tous les chemins de traitement et toutes les familles et variantes essence compatibles, sans exception.

- Interdiction de refuser, masquer, tronquer, substituer, perdre ou rendre inaccessible une donnée réellement reçue et valide en raison d'une référence ECU, d'un firmware non catalogué, d'une famille, d'une version, d'une liste de profils, d'une longueur de trame arbitraire ou de toute autre condition non démontrée. Le catalogue est une bibliothèque de connaissances, jamais une liste d'autorisations de lecture.
- Séparer strictement réception et conservation des octets, disponibilité de chaque champ, qualification du décodage et autorisation d'une commande active. Une trame courte cohérente doit rester accessible avec sa longueur réelle et ses données disponibles, sans fabriquer de valeurs manquantes ni exiger un profil connu. L'absence de preuve de décodage n'est pas une preuve d'absence de fonction.
- Seules les protections nécessaires et démontrées sont admissibles : intégrité du transport, cohérence de la longueur annoncée avec les octets reçus, bornes mémoire, compatibilité protocolaire, sécurité matérielle, exclusivité des transactions et validité des commandes/adresses actives. Toute restriction conservée doit être justifiée par une preuve vérifiable et recensée. Une longueur minimale requise pour lire un champ ne doit pas servir à rejeter la réception de toute la trame.
- Contrôler exhaustivement les 224 exports actuellement déclarés, ainsi que leurs dépendances internes, les fonctions futures, les chemins d'erreur, les profils et les variantes. Rechercher et corriger à la source chaque bridage injustifié, sans supprimer une fonctionnalité, sans alias de contournement et sans limiter le travail à un ECU. Regrouper les corrections.
- La compatibilité avec la dernière version effective du programme est obligatoire, en plus de la compatibilité historique. Comparer les sources réelles de la dernière révision, les noms et ordinaux, signatures, structures, conventions d'appel, commandes, comportements, données partielles, journalisation et contrôles de compilation. Un ancien en-tête de référence, une table DEF conforme ou un run vert ne suffisent pas. Ajouter des tests de non-régression couvrant notamment les trames courtes valides, longues valides, firmwares inconnus, trames incohérentes, x86 et x64.
- Interdiction de certifier la suppression intégrale des bridages tant que le contrôle exhaustif et les validations requises ne sont pas démontrés. Ne pas modifier le programme principal, son affichage, les autres branches, ne pas intégrer, compiler, déclencher un run ou publier sans autorisation explicite.

### CONDITION IMPÉRATIVE PRÉALABLE À TOUTE COMPILATION

**ORDRE PRIORITAIRE DU RESPONSABLE DU PROJET — 2 décembre 2026 : tant que la démonstration exhaustive de l'absence de bridages injustifiés dans la DLL reste incomplète, toute compilation de la DLL est strictement interdite, en x86 comme en x64.**

- Avant toute compilation, terminer les corrections regroupées et démontrer sur les sources de la révision exacte concernée l'absence de bridages injustifiés dans tous les exports, toutes les dépendances internes, tous les chemins nominaux et d'erreur, et toutes les familles et variantes essence compatibles.
- Enregistrer les preuves vérifiables de cette démonstration et la justification technique de chaque protection conservée. Un inventaire des exports, une recherche partielle ou des tests simplement préparés ne constituent pas une démonstration exhaustive.
- Tant qu'une restriction injustifiée, un doute non résolu ou un contrôle statique incomplet subsiste, poursuivre les corrections dans les sources. Interdiction de compiler, même pour un essai, localement ou via CI, de déclencher un run de compilation ou de produire un binaire.
- La démonstration statique préalable ne remplace pas les validations fonctionnelles ultérieures. Une fois cette condition remplie, une autorisation explicite du responsable du projet reste obligatoire avant toute compilation. Aucune intégration ni publication sans accord distinct.

**Constat vérifié à traiter :** comparaison statique du programme build 322 (`d77096359d4681ebc1f1111414a79d3fcc7b5a2b`) et de la DLL (`a4bddf38b046254a1ed341e0fbf32a2c0b566cbf`). Dans `librosco-x64/protocol.c`, lignes 343–344 de cette révision, `mems_read_frames` impose respectivement 15 et 14 octets aux trames 0x80 et 0x7D, alors que le contrat de réception du programme accepte les trames cohérentes de longueur non nulle. Supprimer cette régression de réception et vérifier les autres chemins analogues, tout en préservant les bornes nécessaires à chaque décodage. Les 54 exports historiques et leurs ordinaux sont conservés dans le DEF de 224 exports ; cela ne prouve pas la compatibilité fonctionnelle. Le `rosco.h` racine de la branche DLL est obsolète par rapport au build 322 et le contrôle `tools/dll_audit_20261129/compare_rosco_complete.py` du programme exige exactement 54 exports. Ces écarts doivent être traités dans leurs périmètres autorisés avant intégration. Aucun test d'intégration ni validation matérielle n'a été exécuté lors de cette comparaison.

## 1. Objectif et critères de fin

- Développer une DLL fiable, réellement fonctionnelle, riche d'au moins 200 fonctions utiles et intégralement développées, et non simplement 200 noms exportés.
- Assurer la compatibilité à 100 % avec le logiciel historique : conserver les contrats, signatures, conventions d'appel, structures, noms et ordinaux nécessaires, ainsi que les comportements historiques. Une compatibilité de table DEF seule ne suffit pas.
- Couvrir toutes les générations et variantes essence compatibles, notamment MEMS 1.2/1.3, 1.6 NA et Turbo, 1.9, 2J et 3 EU3/EU4, ainsi que les calculateurs périphériques déjà pris en charge dans le périmètre historique. Exclure les diesel.
- Ne pas limiter artificiellement la DLL à un calculateur, une référence de firmware, un véhicule ou un banc particulier.
- Ne pas déclarer le chantier terminé avant la résolution des travaux incomplets, les contrôles de non-régression, la compilation et les validations fonctionnelles nécessaires. Dépasser 200 exports si des fonctions supplémentaires réellement utiles sont nécessaires.

## 2. Interdictions

**Séparation impérative des chantiers — 05/12/2026 :** sur `dll-manager`, poursuivre exclusivement la correction et la finalisation des fonctions propres à la DLL, la suppression des bridages injustifiés, les checksums historiques et leurs dépendances. Les travaux de recherche/intégration de nouvelles fonctions du programme principal constituent un chantier distinct. Consulter ses sources uniquement pour établir la compatibilité effective ou une régression existante de la DLL ; ne pas importer de nouveaux développements du programme au titre de cette correction. Ne pas supprimer rétroactivement des fonctions existantes sans preuve de défaut et sans respecter les autres règles.

- Ne pas modifier le logiciel principal, son interface, ses sources ni ses fonctionnalités dans ce chantier. L'intégration de la DLL au logiciel principal constitue une étape distincte soumise à autorisation.
- Ne pas modifier les autres branches, fusionner, publier une mise à jour, produire un Setup ou déclencher une compilation, un run CI ou un déploiement sans autorisation explicite.
- Ne pas créer de branches ou de correctifs parallèles pour contourner ce périmètre. Corriger directement les sources de la branche de travail.
- Ne pas supprimer une fonctionnalité pour masquer une régression. Ne pas remplacer un développement par un alias, un stub, un retour constant ou une simulation présentée comme une implémentation réelle.
- Ne pas changer une interface publique historique, une signature, une structure ABI, une convention d'appel ou un ordinal existant sans autorisation et justification documentée.
- Ne pas introduire de commande ECU, d'adresse, de sélection de banque, de conversion, de code défaut ou de checksum constructeur inventé.

## 3. Couverture multicalculateurs et sécurité technique

- Ne jamais conditionner la réception, la conservation des données brutes, la journalisation ou les observations génériques à la présence d'un firmware dans une liste.
- Utiliser les profils documentés pour enrichir le décodage, non pour masquer les données effectivement reçues. Préserver les données non décodées et distinguer l'absence de preuve de l'absence de fonction.
- Maintenir les protections techniques nécessaires : intégrité des trames, longueurs, capacités des buffers, compatibilité du protocole, adresses et commandes qualifiées, exclusivité des transactions, restauration de mode, annulation et arrêt des actionneurs.
- Une absence de bridage injustifié ne signifie pas l'autorisation d'envoyer des commandes incompatibles ou non qualifiées. Les commandes actives nécessitent une preuve de compatibilité appropriée ; les données documentaires seules ne constituent pas une permission.
- Vérifier les différences entre générations et variantes ; ne pas extrapoler une découverte réalisée sur un ECU à tous les autres.

## 4. Méthode de développement

1. Lire ce fichier, les rapports existants, les sources et les résultats antérieurs avant de reprendre un lot. Ne pas répéter des recherches déjà réalisées sans raison précise.
2. Identifier les développements réellement manquants, les contrats partiels et les régressions. Prioriser leur résolution plutôt que l'accumulation d'exports.
3. Développer les fonctions complètement dans leur périmètre démontré, en conservant la compatibilité historique et la séparation des protocoles.
4. Mettre à jour ensemble les déclarations, implémentations, DEF, contrôles ABI, listes d'exports, CMake et sources de tests concernés. Préserver les anciens ordinaux et les trous réservés.
5. Contrôler les cas nominaux, erreurs, trames tronquées, limites, variantes inconnues, annulations, restauration et non-régression. Ne pas confondre un test écrit avec un test exécuté.
6. Regrouper les corrections cohérentes. Enregistrer les résultats et preuves avant de répondre. Employer des commits explicites avec `[skip ci]` lorsque aucun run n'est autorisé ; vérifier les déclencheurs concernés, car ce marqueur ne constitue pas à lui seul une garantie universelle.
7. Ne demander un contrôle matériel à l'utilisateur qu'au stade convenu ; ne pas multiplier les validations intermédiaires.

## 5. Bibliothèque de firmwares

- Conserver le catalogue essence et sa traçabilité : référence, génération, format, taille, chemin et empreinte SHA-256.
- Exploiter les descriptions XF1/XF3, les images ROM/BIN et les fichiers HEX selon leur contenu réel, et non leur seule extension. Les fichiers ASM constituent des sources de recherche.
- Les fichiers originaux de l'archive restent externes à la DLL selon l'architecture actuelle. Leur incorporation intégrale éventuelle nécessite une décision explicite.
- Ne pas confondre identifiant de fichier, identité ECU, empreinte SHA-256 du fichier et checksum interne du constructeur.
- Ne pas présenter les adresses ou descriptions PETA comme des accès ECU validés en l'absence de preuve.

## 6. État de reprise au 2 décembre 2026

Révision de référence : `730a5c7e823b05cd3c8de56922d010887d8464b4` (lot 72).

- 200 exports actifs dans les sources, ordinaux 1 à 203 avec les trous 67, 70 et 71. Ce nombre n'est pas un nombre de fonctions entièrement validées.
- 151 exports dans le dernier binaire Windows historique identifié par les rapports. La compilation Windows de la révision actuelle et la validation complète ne sont pas établies.
- Catalogue de 1 326 fichiers essence ; 296 profils injection et 123 profils DTC NA selon les rapports. Il s'agit de fichiers et profils, non d'autant de calculateurs distincts ni validés matériellement.
- Six propositions partiellement traitées : T07 (capacités de session), T15 (temps de réponse), L06 (DTC variantes), J09 (DTC 2J), J11 (transactions 2J), S06 (états des télécommandes Lucas 5AS).
- Cinq propositions ROM non qualifiées : Q04 (sélection de banque), Q08 (lecture octet), Q09 (lecture bloc), Q10 (lecture intégrale), Q11 (checksum constructeur).
- Les nouveaux traitements hors ligne des lots 69 à 72 ne résolvent pas à eux seuls ces onze propositions.
- Ne pas modifier arbitrairement les fonctions partielles pour les déclarer terminées. Établir d'abord les preuves manquantes, puis implémenter et vérifier.
- Les tests des lots 69 à 72 sont écrits mais leur exécution complète n'est pas établie.

Rapports de reprise :
- [Bilan des 84 propositions](librosco-x64/BILAN_CHANTIER_84_FONCTIONS_20261130.md)
- [Lot 69 — catalogue](librosco-x64/LOT69_FIRMWARE_LIBRARY_20261201.md)
- [Lot 70 — lecture de fichiers](librosco-x64/LOT70_FIRMWARE_IO_20261201.md)
- [Lot 71 — tables PETA](librosco-x64/LOT71_PETA_TABLES_20261201.md)
- [Lot 72 — analyse hors ligne](librosco-x64/LOT72_FIRMWARE_ANALYSIS_20261201.md)

## 7. Preuves, comptes rendus et validation finale

Les erreurs et affirmations non justifiées de l'IA sont des problèmes constatés dans les travaux précédents. Une affirmation de réussite doit être démontrée dans le périmètre des sources, rapports, journaux ou tests effectivement examinés. Ne jamais prétendre avoir exécuté un contrôle, une compilation ou un essai non réalisé.

Avant chaque réponse technique, enregistrer les résultats obtenus, la révision concernée, les fichiers modifiés, les vérifications réellement effectuées et les limites restantes. Distinguer systématiquement :
- source implémentée ;
- contrôle statique effectué ;
- test effectivement exécuté et résultat ;
- binaire compilé et ABI vérifiée ;
- validation fonctionnelle sur logiciel et matériel.

Un run vert ne constitue pas à lui seul une validation fonctionnelle. Une fonction partielle ne compte pas comme intégralement développée. Un blocage doit être signalé avec sa cause précise, sans inventer de preuve ni présenter une recherche préparatoire comme un développement terminé.

La fin du chantier doit faire l'objet d'un bilan final vérifiable, comprenant la liste des fonctions et leur état réel, les résultats des contrôles, les preuves de compatibilité, les éventuelles limites et les références Git. Aucune publication ou intégration au logiciel principal sans accord final explicite.

## Façon de travailler
- Quand je donne un ordre, exécute-le directement, et completement sans me poser de questions inutiles.
- Si une information manque, fais l'hypothèse la plus raisonnable, dis laquelle, puis continue.
- Ne refais pas ce que j'ai déjà validé.

## Centralisation des recherches — ordre utilisateur du 14/12/2026
**Point de reprise unique : [RECHERCHES/REGISTRE.md](https://github.com/mini56/ECU-Mems-Manager-Session/blob/main/RECHERCHES/REGISTRE.md) sur main.** Avant chaque lot, vérifier les preuves centralisées, le registre et le code du dernier build autorisé. Toute nouvelle recherche, preuve et mise à jour de statut doit être enregistrée dans RECHERCHES sur main ; les anciens registres de branche sont des archives, non des suivis parallèles. Ne pas répéter une recherche déjà réalisée sans conflit, régression ou preuve nouvelle documentée. Cet ordre d'organisation ne modifie aucune règle de sécurité, périmètre de développement, autorisation de modification de la DLL ou de lancement de run.
