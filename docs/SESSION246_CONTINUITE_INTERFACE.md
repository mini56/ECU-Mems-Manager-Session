# SESSION 246 — Continuité interface

## Fin de transaction d'actionneur et perte de connexion
Constat : les neuf slots de fin de test d'actionneur réactivaient leurs boutons sans tenir compte d'une déconnexion intervenue pendant le test. Le déplacement IAC pouvait laisser le curseur d'attente actif si sa requête était abandonnée lors de la fermeture de session ; une fin tardive restaurait ensuite le curseur et réactivait le bouton sans contrôle de l'état courant.

Correction : les fins de test respectent l'état de connexion et l'autorisation d'interface déjà existante ; suivi de la demande IAC en cours, libération unique du curseur lors de la fin ou de la désactivation des actionneurs ; pas de réactivation hors session. Les commandes et leurs conditions d'exécution côté ECU restent inchangées. Aucun test ni DLL modifiés. Contrôle statique uniquement. Run 245 encore actif, aucun run 246 lancé. Aucun Setup ni index.
