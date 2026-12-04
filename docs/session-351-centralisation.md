# SESSION 351 — modifications autorisées le 05/12/2026

Base: 86b4b83458917e9901a809c746541c7f5f732888, SESSION 350 verte. Aucun changement de source DLL, détection, commandes ou protocoles.

1. Avertissement hors connexion: clé 2982603 dans les six catalogues, affichage permanent sous le choix ECU par défaut, test des catalogues embarqués.
2. Racine unique Documents/ECU MEMS Manager/Session. Répertoire créé avant la tentative, identifié à la clôture selon les informations réellement reçues, suffixe unique. Les journaux, mesures, tests MEMS 1.9, captures de session, export de diagnostic et rapports d'injection utilisent ce répertoire; les anciennes données restent lisibles. Un échec de renommage conserve les données dans le dossier initial. Les captures réellement hors connexion restent indépendantes.

Contrôles prévus: tests communication, injection et catalogues embarqués, validation cumulative x64. La compilation et le test matériel ne sont pas déclarés réussis avant leurs résultats.
