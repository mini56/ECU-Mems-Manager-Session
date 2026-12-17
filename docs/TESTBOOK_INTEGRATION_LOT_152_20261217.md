# Reprise TestBook après SESSION 398 — lot 152 (intégration)

Base validée : acb1c1b, SESSION 398. Catalogue inchangé : 27 legacy, 35 2J, 6 MEMS 3. Priorité legacy 1.6/1.9 et 2J.

DDBC5101 : raccordement du verdict des contrôles de pression reçus. Référence ralenti DDBC confirmée, au moins trois valeurs au ralenti, trois transitoires, régime observé >3500, retour papillon fermé, données fraîches sans statut défaut absent ou mémorisé. Seuils transitoires DDBC déjà documentés : strictement >70 (atmosphérique) ou >90 (turbo), et <25 kPa. Si les deux franchissements et la plage ralenti sont observés, conformité limitée à ces contrôles ; plage ralenti hors référence : anomalie ; pic non observé, référence homologue brute ou mesure manquante : non concluant. Pas de nouvelle commande ECU, pas de certification de la procédure originale complète.

Résultats : dédoublonnage des blocs de mesure répétés par le message de fin, conservation des détails distincts et journaux. Tests source ajoutés, pas de compilation ni run à ce stade.

Restent : ROBUST/POWERDOWN/TEST1 et ordonnanceur DDBR8002, critères encore incomplets des tests d'observation et validation matérielle. Ne pas assimiler les références SML non décodées à des commandes.
