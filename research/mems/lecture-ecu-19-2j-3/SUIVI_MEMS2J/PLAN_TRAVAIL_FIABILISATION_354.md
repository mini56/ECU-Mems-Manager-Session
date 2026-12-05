# Plan de travail — fiabilisation MEMS 2J après SESSION 354

Ordre utilisateur du 05/12/2026 : créer et enregistrer un plan de travail ordonné, le suivre dans cet ordre, cocher chaque ligne seulement lorsque le travail correspondant est terminé et afficher le plan à chaque fin de discussion.
Référence de départ : ecd6f76e3b4cc4b0d0cbb5fdadcc6c2726543b15. Objectif : retrouver la fiabilité du MEMS 1.6 constatée sur voiture, sans nouvelle fonctionnalité. Ce plan unique pilote la campagne; le suivi permanent conserve les preuves détaillées.

## Tableau de suivi obligatoire

| Fait | Étape | Travail | État initial | Critère de fin de la ligne |
|---|---|---|---|---|
| ☑ | P01 | Réception et cadence (R01, R03) | Terminé sur sources — lot 174; essai P12 | Vérifier les correctifs et leurs dépendances sans refaire les recherches; pas de trame invalide acceptée, pas de requête inutile, tests sources ciblés prêts. |
| ☑ | P02 | Récupération des lectures RAM bloquées (R02, R14) | Terminé sur sources — lots 175–176; essai P12 | Récupération sûre démontrée après une perte de réponse; contexte 23/63 non ambigu, pas de reset arbitraire; contrôle des lectures déjà exploitées. |
| ☐ | P03 | Journalisation passive et tampon 128 Mio (R11, lot 173) | Intégré; à vérifier | Acquisition indépendante du CSV, audit de concurrence, ordre des octets, sauvegarde finale, erreurs disque et saturation traitées; tests sources prêts. |
| ☐ | P04 | Mesures physiques et cadrans (R03, R04) | Partiellement corrigé (163, 165, 169–170, 172) | Sources, unités, disponibilité, zéro réel et valeurs historiques cohérents; conversions et valeurs de secours vérifiées sur preuves disponibles; pas de mesure inventée. |
| ☐ | P05 | Stabilité de Toutes les données et Toutes les mesures (R05, R06) | Ordre des lignes corrigé; géométrie à terminer (171–172) | Positions, hauteurs, colonnes et défilement stabilisés; pas de reconstruction inutile, de texte tronqué par la correction ou de perte; restauration en sortie du 2J. |
| ☐ | P06 | Courbes directes et en relecture (R07) | Partiellement corrigé (161) | Provenance, horodatage et continuité entre réceptions valides vérifiés; coupures réelles conservées; aucun point inventé, tests de relecture prêts. |
| ☐ | P07 | Fichiers et volume des sessions (R10, R11) | Partiellement corrigé (173) | Dossier unique par session, noms et dates cohérents, reconnexions sans perte; répétitions et coût de sérialisation optimisés si nécessaire sans perte de preuves ni incompatibilité. |
| ☐ | P08 | DTC et page Erreurs (R08, R09) | À faire dans cette campagne | Présent/historique/indisponible correctement distingués, masques conservés, regroupement par composant sans perte de défauts, dans le périmètre d'affichage explicitement autorisé. |
| ☐ | P09 | Traductions des fonctions existantes (R12) | À faire | Libellés existants, notamment Analyse, cohérents dans les six langues réellement distribuées; aucun enrichissement. |
| ☐ | P10 | Compte-tours et actionneurs existants (R13, R14) | À faire; compte-tours immobile au dernier essai | Cause recherchée et correctif démontré; distinguer ACK, état de commande et effet matériel; sécurité de terminaison et retour normal préservés, aucune nouvelle commande expérimentale. |
| ☐ | P11 | Audit final et non-régression des cinq générations (R15) | À faire | Diff global depuis SESSION 354, dépendances, tests sources, identités inconnues, préservation des autres familles, DLL et affichage non autorisé. |
| ☐ | P12 | Run et essais sur véhicules (R15) | En attente | Run uniquement sur ordre explicite; livraison EXE si demandée; validation réelle des étapes précédentes par essai 2J; contrôle 1.6 obligatoire avec et sans CSV, sauvegarde et relecture; retour à l'ancien mode 1.6 seulement si régression prouvée, sans annuler les corrections 2J. |

**Étape courante : P03.** P01 clôturée sur sources au lot 174; P02 clôturée sur sources aux lots 175–176 (reprise bornée par nouvelle session, génération de demande, contrôles d'admission et de budget). Les essais compilés et matériels ne sont pas déclarés effectués. Les critères P01 à P11 concernent le travail sur les sources et les preuves; la compilation et la validation matérielle restent exclusivement P12, sur ordre utilisateur. La géométrie de P05 a été examinée en lecture seule : recalcul des hauteurs à chaque réception repéré dans rawpage.cpp, aucune correction correspondante enregistrée. R16, nouvelles fonctions et tests actifs expérimentaux, suspendu hors plan.

## Règles d'exécution

- Suivre strictement P01 à P12. Ne pas ouvrir la ligne suivante tant que la ligne courante n'est pas terminée; si un obstacle empêche réellement sa clôture, le documenter, laisser la case vide et ne pas passer à la suite sans décision de l'utilisateur. Ne pas recommencer les travaux déjà prouvés.
- Remplacer ☐ par ☑ exclusivement lorsque le critère de fin de la ligne est satisfait, avec référence des preuves dans le suivi permanent; ne jamais cocher un travail partiel. Ne pas confondre correction source, test compilé et validation matérielle. Une régression prouvée impose de rouvrir la ligne concernée, avec justification.
- Lire AGENTS.md, ce plan, SUIVI_CORRECTIONS_SESSION_354.md, REGISTRE.md et INDEX_PREUVES.md avant chaque intervention. Actualiser le tableau, l'étape courante et les preuves dans le même lot que les corrections. Pas de nouveau plan ni de renumérotation sans accord.
- **À chaque fin de discussion de travail, afficher intégralement le tableau P01–P12 dans le même ordre, avec les cases et états actualisés, l'étape courante, le travail effectué et son lien GitHub.** Même si aucun changement de code n'est réalisé, le tableau reste affiché. Pas de pourcentage fictif.
- Conserver les protections techniques, les mesures réelles, les fonctions et la compatibilité des firmwares inconnus. Aucun enrichissement, aucune modification DLL ni modification d'affichage non autorisée. Pas de run sans ordre explicite. Maintenir le 1.6 en l'état jusqu'à son essai du lot 173, conformément à la décision déjà enregistrée.
