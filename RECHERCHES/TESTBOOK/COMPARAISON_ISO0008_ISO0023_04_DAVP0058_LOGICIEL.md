# DAVP0058 — comparaison au logiciel (17/12/2026)
Suite du rapport 03, commit af4b8702883dde24d0eab8407c9f94f7c904aa0d. Code lu sur fix/session398-workshop-finish : mems2jprotocol.h lignes 4190–4370, testbook2jsensors.h lignes 469–520, memsinterface.cpp lignes 1273–1288.
| Élément | Implémentation existante | Écart / statut |
|---|---|---|
| Moyenne initiale | 10 acquisitions espacées d'au moins 200 ms, délai maximum 8 s | Les valeurs de carte OEM restent à vérifier |
| Limites initiales | 500–1000 rpm, dispersion maximale 50 rpm | Garde hôte, pas seuil OEM établi par rapport 03 |
| Sollicitation | +1 pas, intervalle minimal 150 ms, limite 13/25/50 pas | Valeurs présentes dans code et commentaire ; provenance carte à recouper |
| Hausse attendue | 200 rpm et déplacement observé | Déjà implémenté |
| Stabilisation | 2000 ms après libération vérifiée | Déjà implémenté ; valeur carte à recouper |
| Contrôle final | Une acquisition, 500–1000 rpm et écart à moyenne initiale <=50 rpm | DAVP0058 calcule une moyenne finale et la compare aux deux limites de carte ; différence réelle |
| Arrêt et libération | Annulation, libération vérifiée, état récupération si incertain | À préserver |
Le seuil ±50 rpm de CHECKSPDERROR (observation passive) ne prouve pas le seuil de réussite du cycle actif. Ne pas supprimer la garde hôte ni modifier le verdict avant de séparer la vérification de restauration de la comparaison constructeur. Les valeurs 10/200 ms et 13/25/50/150 ms/200 rpm/2 s sont constatées dans le logiciel, non nouvellement prouvées dans une carte. Rechercher la provenance des paramètres, puis ajouter une moyenne finale distincte sans inventer des seuils OEM ni dupliquer le test. Aucune modification production, DLL, UI, firmware ou lancement de run. Aucun essai physique.
