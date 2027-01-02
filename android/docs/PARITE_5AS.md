# Parité Android — Lucas 5AS (2 janvier 2027)

## Compléments de ce lot
- Documents locaux limités aux six réglages nommés du programme PC : sélection de l'original et de la cible, comparaison, édition hors ligne, sauvegarde JSON relue.
- Vérification indépendante de la référence et contrôle en lecture seule après interruption : original, cible, valeurs mixtes, inattendues, références identiques, lecture indisponible.
- Avant modification autorisée des réglages, sauvegarde vérifiée de l'original et de la cible avec un identifiant commun. Si la préparation échoue, aucune écriture de configuration ne commence. Pas de restauration automatique.
- Sélection des journaux **locaux** 5AS et inclusion des deux documents dans l'archive de session.
- Aide contextuelle et libellés dans les huit jeux de ressources Android.

## Limites de validation
Ces changements ne modifient ni les commandes de communication ECU existantes ni la DLL Windows.
Le logiciel PC ne possède pas de commande validée d'activation/désactivation directe de l'antidémarrage, d'association active 1.x, ni de lecture d'historique interne 5AS. Ces fonctions ne sont donc pas annoncées comme opérationnelles. Le journal local n'est pas un historique interne du calculateur. L'import local d'une image 5AS identifiée par le réparateur est désormais porté pour les six réglages nommés seulement (voir ci-dessous).
Les échanges USB, les entrées/sorties, la lecture et les opérations de configuration et d'association déjà présentes nécessitent encore un essai sur matériel réel. La compilation Android complète dépend du prochain run demandé par l'utilisateur.

## Import d'une configuration locale — complément du 2 janvier 2027
- Les deux sélecteurs original et cible proposent le JSON strict existant, un fichier image 5AS identifié par le réparateur ou les documents d'une session locale.
- Taille requise : exactement 256 octets, avec rejet d'un fichier vide/effacé. Une taille correcte ne prouve pas l'origine, l'intégrité ni la compatibilité ; l'utilisateur doit confirmer qu'il s'agit bien d'un Lucas 5AS et non d'un autre ECU.
- Lecture bornée à 257 octets, extraction des seuls six réglages nommés selon `Lucas5AsConfiguration::decode5AsImage` sur PC. Le contenu brut, l'identité et les données de clé ne sont ni conservés ni exposés. Pas d'écriture d'image, pas de requête ECU par ce parcours.
- Aperçu des valeurs avant choix explicite comme original ou cible. Un import annulé ou invalide conserve le document précédemment choisi. Export JSON séparé de l'original et de la cible, avec relecture stricte et refus de la destination correspondant à une source sélectionnée, y compris après édition locale. La source ne doit jamais être sélectionnée pour un export ; utiliser un nouveau fichier.
- Tests unitaires de la sélection des champs, de la taille, du rejet des images effacées et de l'indépendance vis-à-vis des autres octets. L'identification automatique du boîtier à partir d'une image n'est pas prétendue.

## Paire de reprise locale
Le bouton de chargement d'une paire affiche uniquement les identifiants avant/cible ayant les deux fichiers dans la même session. Les deux JSON sont strictement relus avant aperçu et confirmation. Un fichier orphelin, corrompu ou d'un autre identifiant n'est pas utilisé pour charger une paire ; aucune restauration automatique. Les documents déjà sélectionnés restent inchangés si la paire ne peut être relue.

## Contrôle du signal moteur MEMS 1.6/1.9 — 2 janvier 2027

Archive fournie par le réparateur : MEMSTools(8).zip, module Windows EU3 32 bits. L'inspection statique limitée à la routine de lecture d'état et à son type de résultat confirme que le résultat terminal de la lecture diagnostique existante est retourné directement comme état, avec valeurs d'attente et d'absence de réponse traitées distinctement. Aucun exécutable ni code tiers n'est incorporé ou exécuté. Les libellés de diagnostic sont rédigés pour Manager, dans les huit langues.

Le contrôle dans l'onglet Lucas 5AS propose désormais une observation explicite après association réalisée avec un outil atelier. Il utilise exclusivement la lecture diagnostique déjà raccordée, avec ses délais, ses précautions et sa reconnexion manuelle. L'état rapporté distingue un signal invalide, les niveaux de ligne, un code reconnu ou différent et les réponses techniques/réservées. Une attente, une interruption, une réponse mal formée ou une valeur inconnue n'est jamais un résultat concluant. Un code reconnu ne prouve pas une association nouvellement réalisée, la protection effective ni l'autorisation physique de démarrer. Sur les ECU directs, confirmer que le véhicule possède effectivement un 5AS.

L'apprentissage actif 1.6/1.9 reste distinct et non raccordé : aucune commande de modification, d'effacement de sécurité ou de désactivation n'est ajoutée. Validation matérielle et compilation Android complète encore nécessaires.

### Suivi avant/après association externe
La référence de dossier ou ECU non secrète permet de séparer deux relevés réels, dans des sessions distinctes et pour la même famille déclarée. Un nouveau relevé avant remplace le précédent ; une tentative incomplète ne conserve pas une référence ancienne. Le contrôle final affiche les deux états reçus ou explique pourquoi la comparaison reste non établie. La correspondance du dossier est déclarative et ne prouve pas l'identité physique ni une association réussie. Le journal de session conserve le résultat. Aucune commande d'apprentissage ou de modification de protection n'est ajoutée.


### Export du journal de communication 5AS (Android)
- Bouton dédié, sélection d’une session `LUCAS_5AS` uniquement, après déconnexion. Export du fichier `communication.log` vers un document choisi par l’utilisateur, puis relecture et contrôle SHA-256 et taille. Le rapport d’historique local reste disponible séparément. Aucune commande supplémentaire au calculateur.
- Ne pas confondre ce journal avec l’historique interne des alarmes : les cinq descripteurs retrouvés dans les outils Lucas correspondent au 10AS (0B), pas au 5AS (0A). Le format et la lecture de l’historique interne 5AS restent à établir avant intégration.
