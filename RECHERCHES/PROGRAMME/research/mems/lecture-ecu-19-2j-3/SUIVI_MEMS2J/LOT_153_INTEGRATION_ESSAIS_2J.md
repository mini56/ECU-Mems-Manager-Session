# Lot 153 — Intégration des essais 2J

Base : lot 152, 85c4cf548ae2789625f38d07eb27b1c1d9505fc0.

- Les lots 145–146 raccordent déjà huit sorties discrètes et la purge dans Actionneurs. Pas de duplication.
- Dans l'onglet 2J existant : lecture expérimentale IAC/calibrations à régime nul, annulation, essais B7 compte-tours, BA jauge (deux modes) et A2 MIL. Retour normal demandé après temporisation côté PC, ou arrêt manuel. Aucun acquittement ne constitue une preuve physique.
- Lecture des six états indépendants IAC, positions, compteur et état de temporisation ; lecture du pointeur de calibration puis des mots de course, vitesse, forçage, temporisation et C2, avec contrôle de stabilité du pointeur. Adresses 24 bits conservées dans les données brutes et les refus.
- Même propriétaire du port série, même file de transactions ; aucun verrou général sur le régime moteur, aucune liste de firmwares autorisés pour les fonctions communes. Les cartes d'adresses documentées servent seulement aux lectures complémentaires.
- Tests sources ajoutés pour les 576 combinaisons des six états, limites et trames 24 bits, contexte RAM exclusif, commandes et acquittements instrumentaux, contrôles UI inactifs hors connexion. Traductions des nouveaux contrôles.
- Limites : déplacement actif B2 et arrêt individuel non raccordés (preuve de libération sur 7/9 architectures uniquement) ; impulsions C1/C2 non raccordées (sécurité, durée physique et fin non démontrées). Autres sorties auxiliaires non intégrées ; recherche de signature automatique non implémentée. Lots 130–131 : pas de nouveau DTC établi. Pas de comparaison exhaustive au SHA du run 352.
- Vérification statique des sources et enregistrement GitHub uniquement. Aucun run, aucune compilation, aucun essai physique. DLL et workflows non modifiés. Ne pas considérer le lot comme une validation de fonctionnement ou une intégration exhaustive.
