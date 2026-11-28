# SESSION 245 — Journaux structurés et relecture
Préparation sur 243e86edcd92168fe36d01f789d85d5c570720a7, pendant le run 244 (46195982614) : job tests terminé success, Windows en compilation. Aucun autre run lancé.
Constats vérifiés dans les sources :
- logger.cpp openSegment protégeait le format V2 contre un ajout de lignes ordinaires, mais ignorait le marqueur STRUCTURED_SCHEMA=1. Réutiliser le même nom pouvait donc mélanger deux formats. Même protection désormais pour les deux formats, sans supprimer la fonction d'ajout au journal ordinaire historique.
- Les enregistrements 2J/3 ne comportaient qu'une heure de ligne sans date. Ajout d'une date de début et d'une date ISO complète par ligne, conservation du marqueur et de toutes les colonnes ; le lecteur accepte également les anciennes heures.
- L'analyse en direct 244 utilise uniquement les nouveaux champs reçus, mais la relecture traitait encore les valeurs mises en cache comme de nouveaux points. Raccordement aux colonnes d'horodatage déjà enregistrées, conservation des valeurs et textes originaux dans le tableau, absence de nouvelle mesure représentée par NaN dans les courbes. Les fichiers ordinaires et V2 gardent leur traitement.
Contrôles statiques seulement, aucune DLL, aucun test ni commande modifiés. Pas de compilation 245 à cette étape.

## Transactions d'identification et de lecture de mode
Constat vérifié dans memsinterface.cpp : sendRoscoReadCommand exécutait processEvents pendant l'attente de D0, D2 et F0, ce qui autorisait une autre requête série à entrer dans la transaction et à consommer sa réponse. D1 était déjà protégé. Extension du même principe de transaction indivisible aux autres lectures existantes, sans changer les commandes ni leurs délais ; annulation directe conservée. Le code pouvait également restaurer une structure de temporisation initialisée à zéro après un échec de GetCommTimeouts. Lecture et installation des temporisations contrôlées ; arrêt de la session si la restauration échoue, au lieu de poursuivre avec une configuration inconnue. Contrôle statique ; aucun test nouveau, aucune DLL modifiée, aucun run supplémentaire déclenché.

## Défauts 2J/3 et alerte historique
Les deux pilotes conservaient la liste DTC antérieure même après un effacement acquitté ; le diagnostic affichait également zéro défaut avant réception de la première réponse. Invalidation de la seule donnée DTC après acquittement, compteur non évalué jusqu'à une nouvelle lecture, conservation des autres mesures. La branche structurée de MainWindow quittait onDataReady avant le mécanisme historique d'alerte sonore et visuelle sur nouveau défaut : rétablissement d'une comparaison par libellés réellement reçus, initialisation distincte à chaque connexion et absence de nouvelle alerte lorsque la réponse DTC n'est pas disponible. Aucune modification des commandes, aucune DLL, aucun test ajouté. Contrôle statique uniquement.

## Affichage des mesures disponibles 2J/3
Raccordement des valeurs déjà décodées aux jauges existantes : papillon en degrés (2J) ou mV (3), position de ralenti en pas (2J), écart signé de régime (2J). Aucune assimilation de degrés, mV ou pas à un pourcentage. Échelles de présentation uniquement, pas de nouveaux seuils de panne ; MEMS 3 écart brut non converti. Retour des libellés, unités et échelles ordinaires après déconnexion ou changement de famille. Historique de jauge réinitialisé aussi au changement de signification, même si l'unité reste identique. Contrôle statique uniquement, aucune DLL ni nouveau test.

## Préparation de la compilation groupée
Workflow 245 préparé sans lancement (244 encore actif), intitulé exact « Compilation, tests automatisés et Setup ». Remplacement limité aux identifiants de version, contrôle du maintien de la borne historique 2972435. Aucune validation fonctionnelle intégrale revendiquée.

## Consigne utilisateur : aucun Setup dans les runs
Workflow 245 modifié : compilation et tests automatiques, contrôle des bases, démarrage direct de la distribution de test sur le runner. Suppression de la fabrication, installation, archivage et publication du Setup. Contrôle du langage d'installation non exécuté ; aucun essai utilisateur demandé. Pas de lancement parallèle au 244. Aucun changement du code applicatif ni des tests autonomes dans ce commit.

## IA et données disponibles
Séparation explicite des demandes 2J/3 des réponses NA et Mode 4 ; le catalogue XML historique reste inchangé. Les demandes d'aide logicielle et d'opération atelier ne sont plus interceptées par la réponse structurée. Liste numérique 2J/3 complétée avec tous les champs décodés jusque-là absents, sans inventer d'unités. Mesures générales absentes signalées indisponibles au lieu de zéro par défaut ; accès à l'historique Mode 4 même en absence d'historique normal. Températures invalides exclues de l'observation IA selon le même contrôle que les jauges. Conservation de l'octet original des injecteurs 2J. Contrôles statiques, aucune DLL ni test nouveau. Le 244 relancé sans Setup reste indépendant du lot 245.

## Cohérence après effacement et lecture DTC partielle
Après acquittement 2J/3, le cache publié par le worker reflète immédiatement l'invalidation des seuls DTC ; Diagnostic, Toutes données et IA sont synchronisés dans le traitement de l'acquittement, sans émettre une fausse nouvelle mesure. Les réponses 2J ne couvrant pas les octets jusqu'à 28, et les réponses MEMS 3 à enregistrement de trois octets tronqué, conservent les bits/codes décodables et la trame brute ; absence de preuve complète indiquée par -- ou un nombre suivi de +. Aucun rejet global de variantes ni modification de commande. Restauration des temporisations série vérifiée aussi après échec d'écriture et sauvegarde 81 ; arrêt de la boucle si la configuration initiale ne peut être restaurée. Contrôle statique seulement, aucune DLL et aucun nouveau test.

## Run court demandé par l'utilisateur
Suppression du téléchargement et de l'assemblage de la distribution, de la reconstruction et du contrôle des six index, du démarrage de la distribution préparée et des contrôles de contenu de cette distribution. Aucun Setup. Conservation à l'identique des tests autonomes existants, des tests Qt de diagnostic et analyse, de la compilation complète avec IA activée, des tests de protocole/journalisation/routage exécutés après compilation, du test de catalogue et des contrôles source. Le démarrage réel et la distribution ne seront pas vérifiés par ce run court. Pas de modification du logiciel ni des tests dans ce commit. Pas de lancement parallèle au 244 déjà actif.

## Réduction supplémentaire des tests demandée
Run Windows unique : compilation complète IA activée, tests intégrés CMake, tests ciblés de journalisation et routage, contrôles source de régression. Suppression du job Linux indépendant, des deux builds Qt autonomes, des répétitions de tests de protocole exécutés par CMake et des cibles documentaires additionnelles. Les tests retirés restent dans le dépôt. Aucune modification du logiciel, aucune installation, aucun Setup, aucun index, aucun essai demandé à l'utilisateur. Couverture automatique réduite, pas de validation fonctionnelle revendiquée.

## Lancement du 245 court
Run 244 arrêté (état GitHub : cancelled). Le lot 245 cumulé est soumis à la compilation et aux seuls tests ciblés conservés. Aucun Setup ni index, aucune validation matérielle ou installation.

## Relance du 245 seul
Run 245 rouge : C2065 settingspage.cpp:201. Run 246 annulé. Le code exact du 245 (98db960b9bf9797d56c6aa84e5841c339c5fbd8b) est corrigé exclusivement pour la portée de overrideTitle, commit 22dff2973d09283110b22a819607a77383565abb. Le workflow 245 compile ce commit explicite. Les corrections du 246 restent sur la branche existante mais ne participent pas à ce run. Aucun Setup ni index, aucun autre run actif au lancement. Aucun nouveau test.

## Résultat définitif de la relance 245
Run 46199789141 : success, compilation Windows et contrôles ciblés réussis. Source exacte 22dff2973d09283110b22a819607a77383565abb. Aucun Setup ni index, aucune validation terrain ni installation. Les corrections 246 étaient exclues.
