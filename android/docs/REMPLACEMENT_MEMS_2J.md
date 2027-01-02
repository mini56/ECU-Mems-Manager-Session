# Remplacement normal d'un calculateur MEMS 2J — Android
2027-01-02

Le bouton de remplacement, dans Autres calculateurs / Lucas 5AS, utilise exclusivement les fonctions d'association normale et d'observation du signal déjà raccordées. Aucun nouveau protocole, changement de cartographie ou neutralisation de protection.

1. Identifier la référence du calculateur de remplacement et la référence/document de compatibilité. Le réparateur confirme l'autorisation, la compatibilité effective (moteur et équipement) et les conditions du véhicule avec 5AS et télécommande déjà associés. Le ROM lu est affiché comme indice seulement.
2. Effectuer une seule demande d'association normale via le transport existant. Une réponse positive ne valide pas la persistance. Le journal de session conserve la référence déclarée et le résultat électronique.
3. Déconnecter, effectuer le cycle de contact prescrit et reconnecter physiquement le même ECU et le même 5AS. Une nouvelle session est obligatoire pour la vérification. Un ROM initialement corroboré doit rester concordant ; une identité inconnue ne bloque ni la communication ordinaire ni la procédure si le réparateur confirme le même module.
4. Le contrôle indépendant du signal utilise la fonction de diagnostic existante après le désarmement normal avec la télécommande déjà associée. Aucun nouvel apprentissage. Une lecture incertaine ou discordante ne confirme pas le parcours.
5. Le réparateur doit déclarer séparément que le démarrage normal et la protection fonctionnent physiquement. La confirmation finale est une déclaration, pas une mesure automatique. Le suivi visible vit dans l'activité Android ; le journal garde les échanges électroniques, pas la déclaration physique finale. Si l'activité est recréée, relire les journaux et vérifier avant toute nouvelle demande.

MEMS 1.6/1.9 : observation du signal existante ; association active non documentée dans ce port. Aucune commande inventée. Les tests sur véhicule et la compilation Android complète demeurent à effectuer.
