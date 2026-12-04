# SESSION 350 — Préférence d'affichage hors connexion

Base conservée : run 349, commit 6d2fedab70583b2021fd8a1cfb6691b5c853e918, trois jobs réussis. Aucun changement de DLL, worker, protocole, journal PC ou publication.

- Options : Préférence d'affichage / ECU par défaut, cinq valeurs, initial 1.9, persistance QSettings distincte du port et du protocole, Annuler ne change pas la préférence. Six langues.
- Réutilisation des pages natives. Le renderer 2J/3 est extrait de la réception existante; mode documentaire sans trame ni valeur fictive, sans appel au diagnostic vivant, IA, logger ou commandes. Les champs supplémentaires 2J proviennent du catalogue existant, non d'une simulation. Les groupes complémentaires utilisent leurs classifications existantes avec état non reçu.
- 1.3/1.6/1.9 utilisent la référence ordinaire 80/7D; l'analogue 1.3 et les champs complémentaires 1.9 sont présentés. Aucun firmware fictif ni liste d'autorisation.
- MEMS 3 : 12 champs existants, 21 codes connus du décodeur; masquage hors connexion des commandes/instruments sans prise en charge documentée. MEMS 2J : adaptations en lecture seule et réinitialisation existante visibles; commandes legacy non raccordées non proposées dans la présentation.
- La préférence est retirée avant la tentative de connexion. La détection et le fonctionnement réel sont inchangés. Le choix sauvegardé revient à l'état déconnecté.
- Contrôles ajoutés au smoke test réel : cinq choix, transitions, absence de connexion/commandes et de données fictives, compte des champs 2J/3. Traductions six langues vérifiées par le selftest des catalogues et l'audit source.

Limites avant validation : compilation et contrôle visuel non exécutés. Pas de validation matérielle. L'inventaire exhaustif des différences entre les trois générations ordinaires et les présentations des autres onglets (notamment Analyse, IA et Mode interactif) reste à contrôler. Pas de simulation. Aucun Setup ni publication.
