# Plan de recherche — tests et commandes de diagnostic MEMS 2J

06/12/2026 — ordre utilisateur : établir un tableau de recherche et enregistrer les résultats. Base de lecture 62652c0124210bc17f80d4440ce54df2877a2dbb ; archive primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3 (neuf ASM, sept XF3). Ce chantier documentaire est distinct de la fiabilisation SESSION 354–356 ([plan P01–P12](PLAN_TRAVAIL_FIABILISATION_354.md)), dont les états restent inchangés. Aucun raccordement, changement de DLL, affichage, commande réelle ou run autorisé ici.

## Tableau de suivi

| Fait | Étape | Recherche | Résultat initial / preuve existante | Critère de clôture |
|---|---|---|---|---|
| ☐ | T01 | Inventaire exhaustif des services 30/31/32 et des autres services pouvant lancer/lire un test | T01-A : neuf ASM, services 30–33 recensés ; voie de résultat 33 incluse ; pointeurs et formats restant à compléter | Relever tous les sélecteurs, variantes, pointeurs, formats, masques de session ; identifier les lacunes et doublons. |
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

Avancement : 0/12 étapes clôturées. T01 courante — T01-A enregistré. Les résultats des travaux antérieurs sont des points de départ, pas de nouvelles découvertes ni des preuves de validation matérielle.

## Registre permanent des résultats

| Étape | Date / lot | ROM / source et adresse ou ligne | Service / sélecteur / format | Fonction et conditions | Retour ECU / arrêt | État de preuve et limite | Référence |
|---|---|---|---|---|---|---|---|
| T01 | 06/12, T01-A | 9 ASM, tables générales et 30/31/32/33 | Inventaire des sélecteurs et variantes ; service 33 masque 04 | 33 : lecture de résultats de routines ; huit chemins distincts | Réponse 73 avec sélecteur et données, exemples C0/C1/C8 | Statique ; matrice complète et formats à terminer | T01-A ci-dessous |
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

## T01-A — Inventaire des services et des sélecteurs (06/12/2026)

Sources : neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. AGENTS.md, REGISTRE.md, plan T01–T12 et acquis 44/49/132–134 consultés. Extraction des directives dc.b/w/l en octets big-endian, y compris les lignes ASM portant une adresse répétée; arrêt au marqueur FF pour tables de sélecteurs et 7F pour table des services. Pour les deux répartiteurs directs : table d'indices 30 et pointeurs de saut 31/33. Aucun envoi ECU.

### Table générale des services (service/masque)

Commun aux neuf : 82/01, 3E/07, 21/07, 23/04, 30/04, 31/06, 32/04, 33/04, 10/07, 20/06, 27/07. KMJ7P003 et KMJ7V001 ajoutent 13/07 et 14/06. Ne pas confondre présence dans table et acceptation effective. Les autres services restent à qualifier; 7F/00 est une sentinelle.

| ROM | Générale | 30 discret / mot | 31 | 32 | 33 |
|---|---|---|---|---|---|
| ADJMP002 | 11195E | 111976 / 1119D6 | 1119FA | 1119E8 | 111A9C |
| ADJMP003 | 111A50 | 111A68 / 111AC8 | 111AEC | 111ADA | 111B8E |
| KMJ7P003 | 112DA2 | 112DBE / 112E24 | 112E48 | 112E36 | 112EEA |
| KMJ7V001 | 113734 | 113756 (indices) | 1134D4 (pointeurs) | 10DF58–10DF74 (code) | 10D186 (pointeurs) |
| KSJ3P008 | 112230 | 112248 (indices) | 11226C | 10C96E–10C98A (code) | 112308 |
| KSJ3P010 | 112122 | 11213A / 11219A | 1121BE | 1121AC | 112260 |
| KSJBI009 | 111D10 | 111D28 / 111D82 | 111DA6 | 111D94 | 111E48 |
| KSJBP005 | 111CC8 | 111CE0 / 111D3A | 111D5E | 111D4C | 111E00 |
| KSJBP007 | 111D26 | 111D3E / 111D98 | 111DBC | 111DAA | 111E5E |

### Service 30

16 sélecteurs communs A0,A1,A3,A4,A5,A6,A7,A8,A9,AA,B1,B2,B5,B6,B7,B9 ; variantes A2 (KMJ7V001, KSJ3P008, KSJ3P010), AF/B0 (KMJ7P003, KMJ7V001), BA (ADJMP002/003). Union 20. B1/B2 utilisent les indices 11/12 et une voie à paramètre supplémentaire; les autres sont discrets. Formats utiles et masques du rapport 49, conditions de réception et libération des lots 126–152 à conserver. Ne pas transformer cet inventaire en liste d'autorisation.

### Service 31

25 sélecteurs communs aux huit tables à entrées de six octets : C0 C1 C2 C3 C4 C5 C6 C7 C8 C9 CB CC CD CF D0 D1 D2 D3 D4 D5 D6 D7 D8 D9 DA. DB présent dans sept de ces huit tables (absent KSJ3P008). CB porte masque 06; les autres 04. KMJ7V001 dispose de 27 emplacements indexés C0 à DA, CA pointe vers un refus explicite (10EE86); CE et autres chemins à qualifier avant de les compter comme routines actives. Le masque général 06 ne garantit pas la permission individuelle. C1/C2, C9 et C5/C6 déjà documentés, ne pas les recompter. Les autres sélecteurs sont des pistes à attribuer, pas des tests prouvés.

### Service 32

C3/C4 dans les neuf répartiteurs (tables ou branches directes). Ne pas assimiler à arrêt général. Sens et limites déjà étudiés aux lots 44/49, à compléter à T11.

### Service 33 — voie de résultat

Huit sélecteurs communs dans les huit tables à entrées de six octets, tous masque 04. Pointeurs ROM :

| ROM | C0 | C1 | C8 | D2 | D4 | D5 | D7 | DA |
|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 111D3E | 112102 | 111DA6 | 111F62 | 111FD6 | 111C22 | 1123D4 | 1120A2 |
| ADJMP003 | 111E30 | 1121F4 | 111E98 | 112054 | 1120C8 | 111D14 | 1124C6 | 112194 |
| KMJ7P003 | 1132B8 | 11367C | 113320 | 1134DC | 113550 | 113070 | 11394E | 11361C |
| KSJ3P008 | 1124D2 | 1128A0 | 112544 | 112700 | 112774 | 11248E | 112B6C | 112840 |
| KSJ3P010 | 112502 | 1128C6 | 11256A | 112726 | 11279A | 1123E6 | 112B98 | 112866 |
| KSJBI009 | 1120EA | 1124AE | 112152 | 11230E | 112382 | 111FCE | 112780 | 11244E |
| KSJBP005 | 1120A2 | 112466 | 11210A | 1122C6 | 11233A | 111F86 | 112738 | 112406 |
| KSJBP007 | 112100 | 1124C4 | 112168 | 112324 | 112398 | 111FE4 | 112796 | 112464 |

KMJ7V001 : table de saut 10D186, mêmes huit chemins distincts C0=10D1F2, C1=10D23E, C8=10D290, D2=10D2DA, D4=10D33A, D5=10D3B8, D7=10D3F4, DA=10D432 ; autres indices C0–DA dirigés vers 10D492 (à qualifier). Le constructeur C1 10D23E–10D28E renvoie trois octets de données (RAM 05CE/041C/041D), plus service positif et sélecteur. Les routines C0 et C8 construisent aussi une réponse avec donnée RAM (0487/05E1) et vérifient un état interne. La lecture de résultat n'est donc pas le lancement de la routine. ADJMP002 10BC32–10BC96 établit sélection du service 33, contrôle de masque et appel du pointeur. Le service 33 est à inclure dans la recherche ; la voie C1 a déjà été étudiée au lot 135, ne pas la recompter.

### Limites et prochaine action

T01 reste ouverte : compléter la matrice des pointeurs 30/31 pour chaque ROM, qualifier les chemins de refus et variantes directes, vérifier les formats réels de réception 31/33 et les éventuels autres services de tests. Les sélecteurs recensés ne sont pas une preuve de fonctions nouvelles ni de succès matériel. Aucun changement de programme, DLL, affichage, test, workflow; aucun run ou essai physique. T02 non commencée dans ce lot.
