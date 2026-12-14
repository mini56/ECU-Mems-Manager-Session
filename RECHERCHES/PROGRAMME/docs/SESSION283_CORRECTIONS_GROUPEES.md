# Session 283 — corrections groupées
Base b5f038f6dc6123838aa4de55b4c33fcc870c546f. Run 282 (46277936639) terminé succès : audit et Windows verts.
1. Cohérence instruments GUI/worker : une paire partielle était parfois acceptée par l'interface mais toujours interrompue par le worker. Prérequis commun, famille correspondante, champs de sécurité requis, sans assouplir les protections ni ajouter de profil. Les 56 profils existants sont testés également sur une paire courte rejetée.
2. Fin de demande IAC et restitution du curseur avant la boîte d'erreur.
3. Trois résultats partiels déjà décodés mais non interprétés (80/12 pas, 80/17 ms, 7D/06 mV) affichés avec les unités existantes.
4. Les deux nouveaux voyants Réglages distinguent état non mesuré et état négatif ; test Qt hors connexion ajouté.
Corrections intégrées aux modules propriétaires, sans remplacement de la DLL historique ni nouvelle commande. Pas de suppression de test. Le compte-tours 1.6 demeure non qualifié dans les rapports examinés. Aucun journal matériel récent permettant de conclure sur toutes les erreurs des actionneurs. Aucun essai physique ni Setup publié. Validation cumulative unique 283.
