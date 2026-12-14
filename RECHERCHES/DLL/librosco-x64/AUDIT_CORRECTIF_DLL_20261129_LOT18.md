# Audit correctif lot 18
Base 70f761965f449a6c76ce258cd88e5cd0e9ba07f1. Manager courant : b6ce31bfc515d4b9b660b8e62048cc3a83cfdc8a.
Comparaison effectivement réalisée : 54 signatures et ordinaux concordants, six structures publiques identiques, 41 constantes de commandes communes sans différence.
- IAC : correction d'une divergence introduite par le lot 7. Le Manager limite la consigne à 180, mais ne rejette pas le mouvement de fermeture si la position de départ rapportée est supérieure à 180. Les deux corps mems_move_iac et mems_move_iac_kline19 sont restaurés à l'identique du Manager courant ; protections de stagnation, inversion et dépassement inchangées. Cas simulé 181 vers 180 sur ROSCO et K-Line avec/sans écho. Il ne s'agit pas de qualification de positions physiques au-delà de 180.
- Contrôle source : ajoute le contrôle des six structures et des 41 constantes, et remplace les assertions finales critiques d'ordinal et de signature par des erreurs non désactivables sous Python -O.
- Lecteur PE : ne perd plus les imports d'un descripteur précédent du même module ; une entrée non résolue ne peut plus être cachée par un deuxième descripteur.
Aucun nouveau réglage, export, restriction de firmware ou octet de commande. Aucun run, aucune compilation. Les tests ajoutés restent à exécuter. Manager et workflows inchangés.
