# AGENT.md — Instructions impératives du chantier DLL

**Branche de travail :** `dll-manager`  
**Périmètre :** `librosco-x64/`  
**Date de création :** 2 décembre 2026

Ce fichier fixe les règles de travail du chantier DLL sur cette branche. Il doit être relu avant toute intervention. Les instructions explicites ultérieures du responsable du projet priment sur ce document ; aucune autorisation ne doit être extrapolée.

## 1. Objectif et critères de fin

- Développer une DLL fiable, réellement fonctionnelle, riche d'au moins 200 fonctions utiles et intégralement développées, et non simplement 200 noms exportés.
- Assurer la compatibilité à 100 % avec le logiciel historique : conserver les contrats, signatures, conventions d'appel, structures, noms et ordinaux nécessaires, ainsi que les comportements historiques. Une compatibilité de table DEF seule ne suffit pas.
- Couvrir toutes les générations et variantes essence compatibles, notamment MEMS 1.2/1.3, 1.6 NA et Turbo, 1.9, 2J et 3 EU3/EU4, ainsi que les calculateurs périphériques déjà pris en charge dans le périmètre historique. Exclure les diesel.
- Ne pas limiter artificiellement la DLL à un calculateur, une référence de firmware, un véhicule ou un banc particulier.
- Ne pas déclarer le chantier terminé avant la résolution des travaux incomplets, les contrôles de non-régression, la compilation et les validations fonctionnelles nécessaires. Dépasser 200 exports si des fonctions supplémentaires réellement utiles sont nécessaires.

## 2. Interdictions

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
