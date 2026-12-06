# Plan de recherche — tests et commandes de diagnostic MEMS 2J

06/12/2026 — ordre utilisateur : établir un tableau de recherche et enregistrer les résultats. Base de lecture 62652c0124210bc17f80d4440ce54df2877a2dbb ; archive primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3 (neuf ASM, sept XF3). Ce chantier documentaire est distinct de la fiabilisation SESSION 354–356 ([plan P01–P12](PLAN_TRAVAIL_FIABILISATION_354.md)), dont les états restent inchangés. Aucun raccordement, changement de DLL, affichage, commande réelle ou run autorisé ici.

## Tableau de suivi

| Fait | Étape | Recherche | Résultat initial / preuve existante | Critère de clôture |
|---|---|---|---|---|
| ☐ | T01 | Inventaire exhaustif des services 30/31/32 et des autres services pouvant lancer/lire un test | Rapport 44, lot 49 : trois répartiteurs établis ; tables variables, inventaire complet à établir | Relever tous les sélecteurs, variantes, pointeurs, formats, masques de session ; identifier les lacunes et doublons. |
| ☐ | T02 | Déclenchement direct du test de régulation du ralenti | Lots 101/102 : lecture ; neuf ASM : une voie d'appel directe de l'automate par ROM, aucune commande dédiée démontrée | Tracer tous les chemins diagnostiques candidats, y compris routines en blocs de données ; prouver la commande ou documenter précisément les limites de la recherche. |
| ☐ | T03 | Déclenchement indirect / répétition du test de ralenti | B5 : action sur autorisation de régulation (lot 133), pas un ordre de test prouvé ; C5/C6 : corrections avance/consigne régime, pas un lancement prouvé | Démontrer transitions, redéclenchement, conditions, temporisations, seuils actifs, arrêt et retour normal ; comparer les autres voies. |
| ☐ | T04 | Test interne moteur pas à pas et distinction du forçage B2 | Sept XF3 : id_stest_entry_posn/speed ; lots 147–154 : forçage et retour IAC | Distinguer autotest, position, forçage et résultat ; rechercher un déclenchement diagnostique et un arrêt sûr. |
| ☐ | T05 | Tests d'accélération, décélération et détection du débrayage | Sept XF3 : id_atest_ctrl_sv et id_dtest_ctrl_sv ; pas de commande active démontrée | Qualifier rôle, conditions, résultats et possibilité de sollicitation diagnostique, sans confondre stratégie normale et test atelier. |
| ☐ | T06 | Test de charge inconnue au ralenti / apprentissage position de base | Sept XF3 : id_dbpos_load_tst_sv | Prouver rôle et résultat, voies de lecture et éventuelle commande de test distincte de l'apprentissage. |
| ☐ | T07 | Autotest du calculateur | Symbole kp_self_test_in_progress retrouvé dans six XF3 sur sept ; existence/portée à vérifier sur ASM | Identifier le service éventuel, contrôles réalisés, résultats, conditions et limites. |
| ☐ | T08 | Test antidémarrage | Sept XF3 : ri_ctrl_diag_test_sv ; aucun déclenchement nouveau démontré | Qualifier exclusivement le diagnostic autorisé et ses retours ; aucune neutralisation ni contournement de sécurité. |
| ☐ | T09 | Autres commandes du service 30 | Lots 132/133, 142–146 : sorties, instruments, purge, IAC et B5/B6 déjà partiellement qualifiés | Réutiliser les preuves ; attribuer les sélecteurs restants et distinguer tests, sorties et réglages. |
| ☐ | T10 | Autres routines du service 31 | Lots 123–125, 134–140 : C9, C1/C2 déjà étudiés ; C5/C6 et autres sélecteurs à qualifier | Attribuer tous les sélecteurs non résolus ; distinguer essai, réglage, réinitialisation, lecture, effet matériel et refus. |
| ☐ | T11 | Arrêt, libération, service 32 et retour normal | Rapports 44/49 et lots 126–128, 141–152 : mécanismes déjà partiellement prouvés | Associer chaque test exploitable à un arrêt/libération sûr, vérifier session, timeout, ACK et retour d'état sans refaire les preuves existantes. |
| ☐ | T12 | Bilan et proposition d'intégration | Non commencé | Classer toutes les fonctions distinctes : déclenchement prouvé, lecture seulement, non applicable, piste non prouvée ; citer les preuves et les validations réelles restantes. Aucune intégration sans accord. |

Avancement initial : 0/12 étapes clôturées. T01 courante. Les résultats des travaux antérieurs sont des points de départ, pas de nouvelles découvertes ni des preuves de validation matérielle.

## Registre permanent des résultats

| Étape | Date / lot | ROM / source et adresse ou ligne | Service / sélecteur / format | Fonction et conditions | Retour ECU / arrêt | État de preuve et limite | Référence |
|---|---|---|---|---|---|---|---|
| T02 | 06/12, état initial | 9 ASM, adresses du lot 102 ; ADJMP002 10A394–10A41C, 10881E–1089DE | Non établi | Automate appelé par la stratégie de ralenti ; 12 écritures directes de phase par ROM (8 progression, 4 remise à zéro) | Signal et phase lisibles ; aucune commande directe prouvée | Analyse statique ; pas de validation physique ; les accès indirects ne sont pas exclus | [101](LOT_101_INTEGRATION_TEST_RALENTI.md), [102](LOT_102_INTEGRATION_PHASE_MESURES_RALENTI.md) |
| T03 | 06/12, état initial | 9 ASM, lot 133 ; ADJMP002 10A61A, 10A66C, 10A6DE | 30 B5 | Forçage de l'autorisation de régulation, pas de lancement dédié établi | Libération logique ; redéclenchement et arrêt du test non démontrés | Analyse statique ; pas de preuve matérielle | [133](LOT_133_ACTIONNEURS_B5_B6_JATCO_C2.md) |
| T04–T08 | 06/12, état initial | 7 XF3 de l'archive primaire | Non établi | Symboles des tests internes recensés dans le tableau | À rechercher | Symboles uniquement pour les nouvelles pistes ; distinguer présence d'un symbole et fonction prouvée | Archive primaire |
| T09–T11 | 06/12, état initial | Rapports et lots cités dans le tableau | 30/31/32 | Acquis antérieurs à conserver | Selon les lots | Pas de nouveau test matériel | [44](../44_MEMS2J_COMMANDES_ACTIVES_20261203.md), [49](../49_MEMS2J_SESSIONS_LONGUEURS_COMMANDES_20261203.md), [132](LOT_132_COMMANDES_ACTIONNEURS_SORTIES_INSTRUMENTS.md), [134](LOT_134_TESTS_INJECTEURS_BOBINES_C1_C2.md) |

## Méthode obligatoire

- Suivre T01 à T12 dans l'ordre. Une ligne cochée signifie que son critère documentaire est rempli et ses preuves enregistrées ; une limite démontrée doit rester explicitement signalée. Ne pas passer à la suite si le critère n'est pas satisfait sans décision utilisateur.
- Relire AGENTS.md, REGISTRE.md et les preuves antérieures ; ne pas recompter les acquis. Ajouter chaque nouveau résultat au registre ci-dessus, avec référence précise (ROM, adresse, lignes, commit, méthode), et afficher le tableau actualisé à chaque fin de discussion de ce chantier.
- Distinguer preuve symbolique, analyse statique du code, commande et réponse prouvées, validation sur ECU et validation physique. Un ACK n'est pas un succès matériel. Ne pas inventer de seuil, durée, adresse RAM, commande ou résultat.
- Ne pas utiliser les neuf firmwares comme liste d'autorisation. Respecter les contraintes de session, intégrité, sécurité matérielle et compatibilité. Les fonctions inconnues restent documentées comme telles.
- Recherche seule : aucune modification du programme, DLL, affichage, autres générations, tests, workflows, aucune émission ECU, compilation ou run. L'intégration et les essais matériels feront l'objet d'une décision séparée.
