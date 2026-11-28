# SESSION 242 — préparation de la restauration des deux jauges de correction
Comparaison 211 (94573cc0a8001f3644c7eca6e307fabd6e37d004) / 241 (bfc9b4cbc96c0ca332477e24a3c9ea1938702f44) : les deux jauges instantanées historiques étaient masquées pour les profils sans conversion qualifiée ; sur les profils qualifiés elles utilisaient encore l'octet DLL et non la même valeur reçue que Trames/Toutes données. Le diagnostic NA utilisait également l'octet DLL.
- Rétablissement des deux jauges pour les trames valides même si conversion non qualifiée : écart brut historique, sans pourcentage et sans seuil de diagnostic. Échelle brute -100 à 156 couvrant les 256 valeurs ; affichage numérique réel sans écrêtage par le widget source. Le tracé utilise la même valeur et réinitialise l'historique au changement d'unité.
- Sur les profils qualifiés, même octet reçu pour les jauges, Trames et diagnostic ; l'échelle en pourcentage existante reste inchangée. Les trames absentes et encodages alternatifs non qualifiés restent indisponibles. Remise à zéro du contexte de rendu à la déconnexion et à la lecture structurée.
- Tests autonomes ajoutés sur les états d'affichage et les 256 valeurs ; aucun changement de DLL, commande, protocole, ni publication MAJ.
- Les contrôles Qt et visuels des deux jauges restent nécessaires. Décision : ne pas restituer un pourcentage non démontré ; le libellé écart brut et l'échelle différente matérialisent cette limite. La restauration ne constitue pas une qualification des 215 MEMS 1.9 ni une recette globale.
- Run 241 en cours à la préparation. Ce commit [skip ci] ne lance pas de second run ; aucune validation 242 n'est acquise.

## Lancement de la validation
Run 241 (46184291422) : tests autonomes et Windows terminés avec succès, vérifiés avant le déclenchement. Run 242 : lancement cumulatif sur la branche existante. Pas de second run concurrent. Les preuves de terrain et la recette globale restent à compléter ; aucun Setup final déclaré conforme.
