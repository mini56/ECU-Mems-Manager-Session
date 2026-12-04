# Lot 123 — raccordement de la réinitialisation C9 MEMS 2J

04/12/2026. Base 98460e3d19aa732095593789d64d12614c021a41. AGENTS.md et registre/index consultés. Lots 46, 49, 111, 120, 122 et correction 98460e3d19aa732095593789d64d12614c021a41 utilisés.

ADJMP002 10C31A–10C37C : service 31, sélection par octet 0548 et masque de session, appel indirect. KSJ3P008 10C8EE–10C950 : chemin homologue sur 056C. KMJ7V001 10DEE2–10DF42 : sélection par 0625, accès ECU conservé, C9 appelle 10E0D6–10E0E2 (deux BSET, RTS). Les routines C9 du lot 122 ne consomment pas de paramètre supplémentaire. Hypothèse de transport retenue : requête minimale 31 C9, trame 02 31 C9 FC ; réponse 71 C9, trame 02 71 C9 3C. Réception amont de cette longueur non démontrée matériellement. Pas de changement automatique de session ni contournement du refus ECU.

Raccordement au bouton existant de réinitialisation ECU pour famille 2J uniquement, sans changement de libellé ni disposition, distinct de 31 CB et des commandes historiques ROSCO. Exécution synchrone dans le worker, aucune émission au démarrage ni répétition automatique. Acquittement exact, refus et absence de réponse distingués, arrêt après émission ambiguë. Les valeurs précédentes ne deviennent pas des zéros mesurés. Invalidation de disponibilité, préservation du contexte RAM en attente avec projection invalidée, priorité 19/3A au cycle suivant. L'acquittement n'établit pas à lui seul la réalisation physique. Aucun fichier PC ni sauvegarde obligatoire impliqués.

Tests synthétiques ajoutés pour trame et distinction ACK/refus. Aucun test compilé ou exécuté. Aucun run, Setup, publication, DLL, changement des autres familles. Validation matérielle et éventuelle persistance restent ouvertes.

**Rectification lot 125 :** le format n'est plus hypothétique (preuve générale déjà disponible au rapport 50 et raccordement spécifique 31 au lot 124). Le succès immédiat sur ACK du code initial est corrigé : relecture effective avant confirmation. Voir [lot 125](LOT_125_CORRECTION_VALIDATION_C9.md).
