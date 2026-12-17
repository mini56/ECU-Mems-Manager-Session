# Reprise TestBook — lot 153 (intégration)

Base : lot 152 c974205. Les deux tests legacy lambda (index 7, 10 DDBC5405) transmettent désormais une conclusion automatique au voyant existant. Les états binaires ordinaires proviennent du décodage déjà utilisé par diagnosticpanel.cpp (7D/09 et 7D/0A). Toute valeur de boucle non qualifiée est absente, pas une boucle fermée fictive.

Vert : observation de réception uniquement, >=3 états normaux et mesures de tension en boucle fermée, variation consécutive ; pour DDBC5405, fréquence et duty reçus sans valeur auxiliaire invalide. Rouge : >=3 statuts de défaut cohérents, sans statut contradictoire ou absent. Jaune : données incomplètes, interruption, session changée, tension constante, boucle ouverte ou inconnue, auxiliaires non exploitables. Aucun seuil d’amplitude, fréquence constructeur, ni conclusion de remplacement de sonde. La procédure SML complète n’est pas certifiée. Les textes explicites existent dans les huit langues.

Tests synthétiques ajoutés (positif, défaut, interruption, données anciennes, tension constante, auxiliaires et statut manquants). Aucune commande ECU nouvelle, aucune modification DLL, catalogue inchangé. Pas de compilation ni run sur ce lot.
