# Vérification multicalculateurs et des 153 fonctions — 29 novembre 2026

DLL inspectée : b16a834b3505ba1c159b57a26dbadca24ffabe92. Manager comparé : 2500791042912fcd500f1c118a3499ec0300356a.

## Contrôles réellement effectués
- 153 noms d'export uniques, 153 déclarations publiques, aucun nom manquant ou supplémentaire ; 15 sources du target CMake. Comparaison textuelle des 153 prototypes déclarés et des définitions (y compris macros de wrappers) : 153 concordants.
- Manager : 54 signatures, 54 ordinaux, six structures, 41 constantes communes, aucune différence.
- Inspection des 15 sources de production à la recherche de filtres d'identité/firmware, comparaisons d'identifiants, conditions d'accès et restrictions par famille. ROSCO et MEMS 1.9 : D0 transmis au caller sans comparaison avec une identité prédéfinie. 2J et 3 : validation des réponses de protocole, pas de D0 imposé. Connexion automatique : quatre transports essayés dans un ordre dépendant du type d'adaptateur, sans filtrage de firmware. Dispatch legacy : 1.2, 1.3, 1.6, 1.9 ; 2J et 3 ont leurs API séparées.
- Une fonction explicitement spécialisée reconnaît le firmware AANMP002. Elle est isolée dans transient_injection.c, sans I/O et sans appel depuis les autres modules de production. Les cinq autres fonctions de ce module traitent des formats et données expérimentaux ; ne pas considérer leurs interprétations comme universelles. Cette spécialisation n'autorise ni ne refuse les connexions générales. Conservation de l'export existant.

## Régressions ajoutées
Trois identités D0 synthétiques distinctes, sur chacune des quatre familles legacy, MEMS 1.9 avec et sans écho, et dans le dispatch automatique ROSCO/1.9. Les tests exigent la restitution exacte des quatre octets et la lecture générique après identification. Aucune modification du code de production. Ces tests sont écrits mais non exécutés.

## Limites
Contrôle statique, pas de compilation, pas de validation matérielle, pas de preuve de couverture de chaque variante de firmware. Les fonctions de diagnostic spécifiques restent spécifiques à leur protocole ou aux données prouvées. Aucun run Actions lancé, aucune modification de Manager, aucune limitation supplémentaire.
