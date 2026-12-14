# Plan de recherche — tests et commandes de diagnostic MEMS 2J

06/12/2026 — ordre utilisateur : établir un tableau de recherche et enregistrer les résultats. Base de lecture 62652c0124210bc17f80d4440ce54df2877a2dbb ; archive primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3 (neuf ASM, sept XF3). Ce chantier documentaire est distinct de la fiabilisation SESSION 354–356 ([plan P01–P12](PLAN_TRAVAIL_FIABILISATION_354.md)), dont les états restent inchangés. Aucun raccordement, changement de DLL, affichage, commande réelle ou run autorisé ici.

## Tableau de suivi

| Fait | Étape | Recherche | Résultat initial / preuve existante | Critère de clôture |
|---|---|---|---|---|
| ☑ | T01 | Inventaire exhaustif des services 30/31/32 et des autres services pouvant lancer/lire un test | T01-G : inventaire documentaire clôturé ; 234/234 entrées 31 classées par format utile, 36 appels complémentaires résolus ; tri général et piste C8 contrôle ROM ; limites des longueurs strictes et fonctions à qualifier conservées | Relever tous les sélecteurs, variantes, pointeurs, formats, masques de session ; identifier les lacunes et doublons. |
| ☑ | T02 | Déclenchement direct du test de régulation du ralenti | T02-B : clôture documentaire négative bornée ; neuf BIN, 432 sites directs contrôlés dont 270 nouveaux sites des trois états parents/alternatif ; pas de commande dédiée démontrée ; effets indirects à T03 | Tracer tous les chemins diagnostiques candidats, y compris routines en blocs de données ; prouver la commande ou documenter précisément les limites de la recherche. |
| ☐ | T03 | Déclenchement indirect / répétition du test de ralenti | T03-D : 13 MM2 accessibles sur main, 10 images distinctes, 24 blocs lus, 7/9 ROM couvertes ; valeurs de référence relevées (500 ms par phase et forçage, mode principal sélectionné, seuils 40–350 ou 55–150/200 tr/min) ; T03-E : fenêtre de 30 octets calculée et transport SESSION 356 audité ; T03-F : cinq fenêtres de surveillance et limite de cadence établies ; validation matérielle reportée (T03 reste ouverte) | Démontrer transitions, redéclenchement, conditions, temporisations, seuils actifs, arrêt et retour normal ; comparer les autres voies. |
| ☑ | T04 | Test interne moteur pas à pas et distinction du forçage B2 | T04-A : automate à cinq états, indicateurs distincts réussite/abandon, deux seuils et asymétrie des calculs établis 9/9 ; T04-B : 24 blocs MM2, deux indicateurs déjà dans la fenêtre 21 octets, état à +13 de la fenêtre lambda ; T04-C : chaîne naturelle et deux consommateurs des résultats 9/9 ; T04-D : 295 entrées/805 segments 21 contrôlés, lecture complémentaire et recherche de transfert négative bornée ; clôture documentaire, lancement et arrêt indépendants non démontrés | Distinguer autotest, position, forçage et résultat ; rechercher un déclenchement diagnostique et un arrêt sûr. |
| ☑ | T05 | Tests d'accélération, décélération et détection du débrayage | T05-A : deux automates et cinq signaux 9/9 ; quatre paramètres extraits de 24 blocs MM2 ; T05-B : compteurs synchronisés aux PMH 9/9 ; 295 descripteurs/805 segments ; 45 bits dans fenêtre existante, extensions communes T04/T05 proposées ; T05-C : 48 tables extraites, consommateurs 9/9, aucun transfert direct supplémentaire ; T05-D : trois gardes homologues, resets collectifs, 27 fenêtres complémentaires ; clôture documentaire, lancement/arrêt indépendants non démontrés | Qualifier rôle, conditions, résultats et possibilité de sollicitation diagnostique, sans confondre stratégie normale et test atelier. |
| ☑ | T06 | Test de charge inconnue au ralenti / apprentissage position de base | T06-A : test tension batterie et signaux transitoires 9/9, lien apprentissage IAC ; trois bits dans fenêtre existante ; T06-B : six états apprentissage, gardes 9/9 et 264 mots MM2, état apprentissage dans fenêtre lambda ; T06-C : commandes des temporisateurs ADJMP002 et couverture autorisation +12 sur neuf cartes ; T06-D : groupes de décompte 9/9, 805 segments 21 sans intersection et transport 23 audité ; T06-E : 9/9 chaînes et 171 accès états, aucun transfert supplémentaire, clôture documentaire bornée | Prouver rôle et résultat, voies de lecture et éventuelle commande de test distincte de l'apprentissage. |
| ☑ | T07 | Autotest du calculateur | T01-G : C8 contrôle de somme ROM sur neuf BIN, lecture 33 C8 ; symbole kp_self_test_in_progress dans six XF3 ; portée, fraîcheur et autres autotests à qualifier ; T07-A : masque 04 contrôle analogique 9/9, distinct de ROM 01, garde lecture et portée précisées ; T07-B : chemin analogique état 0 puis 1 confirmé 9/9, indépendance de C8 ; T07-C : effacement collectif au démarrage 9/9, copie C9 disjointe des trois octets 9/9 ; T07-D : contrôles registres CPU, RAM, marqueur ROM et deux mots RAM 9/9 ; indicateur de ce dernier dans fenêtre existante ; T07-E : 295 entrées/805 segments 21 sans intersection avec le bit RAM, sélection de deux chemins diagnostiques confirmée 9/9, aucune modification directe supplémentaire du bit repérée ; T07-F : deux répartiteurs 9/9, cinq cibles communes, bit couvert par initialisation et hors copie C9 9/9 ; T07-G : refus 7F 33 10 confirmé 9/9, garde à +10 de fenêtre existante, clôture documentaire avec limites de fraîcheur | Identifier le service éventuel, contrôles réalisés, résultats, conditions et limites. |
| ☑ | T08 | Test antidémarrage | Sept XF3 : ri_ctrl_diag_test_sv ; lot 103 déjà acquis ; T08-A : lecture d'entrée confirmée par PSCAN et SM072, deux champs passifs toujours distincts dans le code SESSION 356 ; résultat d'un test indépendant non démontré ; T08-B : trois états du test explicitement décrits 7/7 XF3, variable de statut distincte plage 0–7 sans énumération, voie de lecture non établie ; T08-C : deux indicateurs décrits 7/7, signal décrit 6/7, audit 81 libellés DTC sans attribution explicite antidémarrage ; T08-D : 196 comparaisons, aucune intersection des deux variables avec les 14 fenêtres RAM déclarées sur 7 XF3 ; T08-E : 230 descripteurs, 626 segments dont 479 RAM directs, aucune intersection des deux variables sur 7 BIN ; T08-F : distinction constructeur diagnostic moteur/antivol, aucune preuve nouvelle de retour indépendant ; clôture documentaire bornée, résultat final et essais réels non établis | Qualifier exclusivement le diagnostic autorisé et ses retours ; aucune neutralisation ni contournement de sécurité. |
| ☑ | T09 | Autres commandes du service 30 | Lots 132/133, 142–146 : sorties, instruments, purge, IAC et B5/B6 déjà partiellement qualifiés ; T09-A : B9 demande et état logiciel 9/9, 18/18 cibles dans deux fenêtres existantes, sélection par calibration distincte du forçage ; T09-B : A0/AA 18 chemins, 27/27 cibles RAM couvertes, sortie logique A0 supplémentaire, polarité AA inversée ; T09-C : AF/B0 constructeurs et attente de réponse Jatco 2/2, attribution physique non établie ; T09-D : 153 entrées, 20/20 classées, audit du répartiteur actuel et clôture documentaire bornée ; T09-E : B7 repris sur ordre, 48 mots MM2 identiques, branche 5/5 et appel ISR 9/9, R13 physique non résolu | Réutiliser les preuves ; attribuer les sélecteurs restants et distinguer tests, sorties et réglages. |
| ☐ | T10 | Autres routines du service 31 | Lots 123–125, 134–140 : C9, C1/C2 déjà étudiés ; C5/C6 qualifiés à T03-B ; T10-A : D3 réapprentissage configuration ventilateurs, 9/9, retour logiciel à qualifier ; autres sélecteurs à qualifier | Attribuer tous les sélecteurs non résolus ; distinguer essai, réglage, réinitialisation, lecture, effet matériel et refus. |
| ☐ | T11 | Arrêt, libération, service 32 et retour normal | Rapports 44/49 et lots 126–128, 141–152 : mécanismes déjà partiellement prouvés | Associer chaque test exploitable à un arrêt/libération sûr, vérifier session, timeout, ACK et retour d'état sans refaire les preuves existantes. |
| ☐ | T12 | Bilan et proposition d'intégration | Non commencé | Classer toutes les fonctions distinctes : déclenchement prouvé, lecture seulement, non applicable, piste non prouvée ; citer les preuves et les validations réelles restantes. Aucune intégration sans accord. |

Avancement : 8/12 étapes clôturées. T01 clôturée sur inventaire documentaire (T01-A à T01-G), T02 clôturée sur constat négatif borné (T02-A/B) ; T03 reportée non cochée — T03-A/B/C/D/E/F enregistrés ; T04 clôturée sur constat documentaire borné (T04-A/B/C/D) ; T05 clôturée sur constat documentaire borné (T05-A/B/C/D) ; T06 clôturée sur constat documentaire borné (T06-A/B/C/D/E) ; T07 clôturée sur preuves documentaires bornées (T07-A/B/C/D/E/F/G) ; T08 clôturée sur constat documentaire borné (T08-A/B/C/D/E/F), retour indépendant non démontré ; T09 clôturée documentairement (T09-A/B/C/D), T10 courante ; accès aux MM2 débloqué par le dépôt utilisateur, valeurs de référence extraites, clôture complète en attente des valeurs en service et de la répétition réelle ou d'une décision de report. Les résultats des travaux antérieurs sont des points de départ, pas de nouvelles découvertes ni des preuves de validation matérielle.

## Registre permanent des résultats

| Étape | Date / lot | ROM / source et adresse ou ligne | Service / sélecteur / format | Fonction et conditions | Retour ECU / arrêt | État de preuve et limite | Référence |
|---|---|---|---|---|---|---|---|
| T01 | 06/12, T01-A | 9 ASM, tables générales et 30/31/32/33 | Inventaire des sélecteurs et variantes ; service 33 masque 04 | 33 : lecture de résultats de routines ; huit chemins distincts | Réponse 73 avec sélecteur et données, exemples C0/C1/C8 | Statique ; matrice complète et formats à terminer | T01-A ci-dessous |
| T01 | 07/12, T01-B | 9 ASM, matrice des pointeurs ; KMJ7V001 10D1F2–10D496 | 30/31/32/33 ; CA/CE refus | 33 C1 transporte le mot de charge bobine ; D7 statut sans mesure | 73 : 0/1/2/3/8 octets de données selon ID, voir détail | Statique ; réception et formats des huit autres ROM à contrôler | T01-B ci-dessous |
| T01 | 07/12, T01-C | 8 BIN supplémentaires, adresses T01-A ; 64 constructeurs, 8 cibles D7 | 33 C0/C1/C8/D2/D4/D5/D7/DA | Structures de réponse homologues à KMJ7V001 ; D2 et DA lisent la même source | 73 : 1/3/1/2/8/1/0/2 octets de données ; D7 sans sélecteur | Statique 9/9 avec T01-B ; réception et autres services à qualifier | T01-C ci-dessous |
| T01 | 07/12, T01-D | 9 BIN, adresses ci-dessous | 31/33, sélection et contrôle de session | 18 répartiteurs sans comparaison locale de longueur exacte ; 8 à tables et 1 direct par service | Contrôle de longueur amont non établi ; formats par routine à qualifier | Statique, aucun nouveau test physique | T01-D ci-dessous |
| T01 | 07/12, T01-E | 9 BIN (branches 13/14), 2 BIN et 2 XF3 (chaîne Jatco) ; acquis 50/124/136 | 13/14, réception amont 31/33 | 13/14 : relais de diagnostic Jatco, 2/9 déclarés ; récepteur vérifie enveloppe, pas longueur spécifique établie | 13 : construction depuis tampon Jatco ; 14 : sens exact à qualifier | Statique ; pas de nouveau test moteur ; acquis RX non recomptés | T01-E ci-dessous |
| T01 | 07/12, T01-F | 9 BIN, 234 entrées 31, pointeurs T01-B et preuves ci-dessous | Paramètres 31, accès absolus longs, indexés, D5 indirect | 124 entrées avec accès repéré, 108 sans accès repéré, 2 refus ; CC deux branches | Longueurs utiles 3/4/5/7/11/17, pas preuve de validation stricte | Statique, balayage local non exhaustif transitivement ; aucun nouveau test physique | T01-F ci-dessous |
| T01 | 07/12, T01-G | 9 BIN, 108 corps complets et 36 appels ; acquis et tri SID | 31 sans paramètre supplémentaire, C8 contrôle ROM | 81 corps sans appel, 27 avec quatre appels par ROM ; comparaison AA55 et résultat RAM C8 | 12 sélecteurs × 9 : contenu utile 2 ; 33 C8 voie de résultat ; limites de fraîcheur et longueurs strictes | Statique ; inventaire documentaire clôturé, aucun test physique | T01-G ci-dessous |
| T02 | 06/12, état initial | 9 ASM, adresses du lot 102 ; ADJMP002 10A394–10A41C, 10881E–1089DE | Non établi | Automate appelé par la stratégie de ralenti ; 12 écritures directes de phase par ROM (8 progression, 4 remise à zéro) | Signal et phase lisibles ; aucune commande directe prouvée | Analyse statique ; pas de validation physique ; les accès indirects ne sont pas exclus | [101](LOT_101_INTEGRATION_TEST_RALENTI.md), [102](LOT_102_INTEGRATION_PHASE_MESURES_RALENTI.md) |
| T02 | 07/12, T02-A | 9 BIN, 7 XF3, ASM ADJMP002 ; chaîne d'appels et mode de calibration ci-dessous | Test interne de régulation, pas de SID dédié prouvé | Deux modes sélectionnés par id_spd_fluct_if_0, appel normal conditionnel ; remontée des références uniques sur plusieurs niveaux | Phase 0–5 pour branche non nulle, autre voie de contrôle pour zéro ; signal de réussite commun | Statique ; appels calculés et effets des commandes sur les conditions encore à vérifier | T02-A ci-dessous |
| T02 | 07/12, T02-B | 9 BIN, 7 XF3, lot 122 ; 432 sites d'écriture ciblés, dont 270 sites des états supplémentaires | Aucun SID de lancement direct démontré | 48 sites/ROM, tous dans la chaîne interne ; C9 copie une plage disjointe ; bits diagnostiques voisins distingués | Signal et états internes ; lecture seule acquise, B5 indirect à T03 | Constat négatif borné aux formes et chemins examinés ; clôture documentaire, pas preuve absolue d'absence | T02-B ci-dessous |
| T03 | 06/12, état initial | 9 ASM, lot 133 ; ADJMP002 10A61A, 10A66C, 10A6DE | 30 B5 | Forçage de l'autorisation de régulation, pas de lancement dédié établi | Libération logique ; redéclenchement et arrêt du test non démontrés | Analyse statique ; pas de preuve matérielle | [133](LOT_133_ACTIONNEURS_B5_B6_JATCO_C2.md) |
| T03 | 07/12, T03-A | 9 BIN, ASM ADJMP002/KMJ7V001/KSJ3P008, XF3 ADJMP002, acquis 47/49/52/85/133 | B5 : forçage, abandon, refus et phase | OFF accepté force abandon et inhibe demande/conditions ; phase principale remise à zéro si état 4 ; garde refuse toute valeur lorsque abandon actif, 9/9 | Libération individuelle susceptible d'être refusée ; ON peut éviter le test ; retour normal par mécanismes globaux à confirmer | Statique ; pas de séquence active recommandée ; T03 ouverte | T03-A ci-dessous |
| T03 | 07/12, T03-B | 9 BIN, ASM/XF3 ADJMP002, acquis 47/52/122/127/133 | Libération globale B5, C5/C6, temporisations des deux modes | Masque B5 effacé 9/9, deux corrections bornées et sauvegarde demandée ; calibrations relevées, valeurs actives absentes | Retour de gestion naturelle conditionnel, pas garantie de succès du test ; ACK distinct | Statique ; pas de délai arbitraire, pas de séquence active validée | T03-B ci-dessous |
| T03 | 07/12, T03-C | 9 BIN, 7 XF3, ASM ADJMP002/KMJ7V001 ; acquis 87/101/102/137/140/150 | Compteurs et fraîcheur, calibrations actives | Groupe 10 ms nominal et groupe tours distincts, mêmes instructions génériques 9/9 ; résultat alternatif amplitude/période avec signal de nouvelle mesure | Signal alternatif non effacé à chaque calcul, ne pas interpréter ancien succès ; lecture 23/63 possible sur carte établie | Cinq MM2 localisés mais accès aux octets refusé ; valeurs actives et validation physique manquantes | T03-C ci-dessous |
| T03 | 07/12, T03-D | 13 MM2 / 10 blobs, main 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71 ; comparaison 7 BIN archive | Valeurs réelles de fichiers, mode, délais et seuils | 24 blocs ; mode 255 partout, forçage 500 ms nominal, phases 500/500 ms sélectionnables, seuils distincts KV6 ; NOSELECT distinct | 0 tentative sans offset sur Mini/VVC, 2/3 KV6 si garde immédiate inactive | Lecture hors ECU ; 2 ROM sans MM2, un préfixe modifié, calibration en service et répétition non validées | T03-D ci-dessous |
| T03 | 07/12, T03-E | mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 ; offsets T02-A/T03-B | Lecture 23/63 existante | Fenêtre de 30 octets / 15 mots calculée sur neuf cartes ; expérience existante moteur arrêté seulement | Pointeur avant/après, corrélation et fraîcheur ; masque B5 distinct de B2 | Statique, pas de lecture ECU ni répétition validée | T03-E ci-dessous |
| T03 | 07/12, T03-F | Adresses T02-B/T03-A/C/140 ; mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 | 23/63, cinq fenêtres de surveillance | 45/45 fenêtres dans les bornes ; 68–71 octets utiles ; minimum série 113,46–116,35 ms | Cycles et fraîcheur à observer ; pas de garantie de capture | Calcul documentaire, validation matérielle restante | T03-F ci-dessous |
| T04 | 07/12, T04-A | Neuf BIN, sept XF3 archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 | Moniteur interne id_mon_step_resp_sv | Cinq états, deux indicateurs, deux seuils, asymétrie des opérandes du calcul sur neuf BIN | Déclenchement/arrêt diagnostic non établis | Statique ; voie de lecture et valeurs actives à qualifier | T04-A ci-dessous |
| T04 | 07/12, T04-B | Dix blobs MM2 main 69d6bffd ; 24 blocs ; mems2jprotocol.h b730dcc4 | 23/63 existant | 12 blocs 250/1, 2 blocs 255/1, 10 NOSELECT 10/10 ; 18/18 bits dans fenêtre existante, état à +13 de lambda | Aucun déclenchement ni arrêt prouvé | Valeurs de fichiers, pas de lecture réelle ; intégration non effectuée | T04-B ci-dessous |
| T04 | 07/12, T04-C | Neuf BIN, ASM/XF3 ADJMP002 ef3a6a52844 | Appels et états internes | Appel naturel 9/9, deux resets collectifs par ROM, abandon/réussite consommés par régulation | Aucun lancement ou arrêt indépendant démontré | Statique ; voie 21 et références indirectes à qualifier | T04-C ci-dessous |
| T04 | 07/12, T04-D | Neuf BIN archive ef3a6a52844 ; ASM ADJMP003 ; mems2jprotocol.h b730dcc4 | 21/61 et 23/63 | 295 entrées / 805 segments sans export direct des cibles ; trois fenêtres existantes, +23 octets théoriques ; aucun transfert externe supplémentaire | Lancement/arrêt individuel non prouvés | Recherche documentaire clôturée, validation réelle non faite | T04-D ci-dessous |
| T05 | 07/12, T05-A | Neuf BIN, sept XF3, ASM ADJMP002 ef3a6a52844 ; dix MM2 main 69d6bffd | Moniteurs internes decel/accel | Deux automates, cinq signaux, quatre mots de calibration dans 24 blocs ; KV6 délais distincts | Détection estimée de débrayage, aucun lancement indépendant établi | Statique, tables et compteurs à qualifier | T05-A ci-dessous |
| T05 | 07/12, T05-B | Neuf BIN, ASM/XF3 ADJMP002 ; rapport 36 ; mems2jprotocol.h b730dcc4 | Compteurs angulaires et lectures | Compteurs TDCS 9/9 ; 295 descripteurs/805 segments sans export direct ; 45 cibles déjà dans fenêtre 21 octets ; extensions communes proposées | Pas de durée fixe, pas de test commandé démontré | Statique ; tables, consommateurs et commandes à qualifier | T05-B ci-dessous |
| T05 | 07/12, T05-C | Neuf BIN, ASM/XF3 ADJMP002 ef3a6a52844 ; dix MM2 main 69d6bffd | Tables et consommateurs | 48 tables, seuil dynamique, correction table nulle sur blocs nommés ; demande de régulation et feed-off, coupure carburant ; aucun transfert externe supplémentaire | Aucun lancement indépendant démontré | Statique ; lectures complémentaires et dépendances indirectes à finaliser | T05-C ci-dessous |
| T05 | 07/12, T05-D | Neuf BIN ef3a6a52844 ; mems2jprotocol.h b730dcc4 | Gardes et lectures 23/63 | Trois gardes par ROM, deux resets collectifs ; 27/27 fenêtres valides, lectures à la demande | Lancement et arrêt indépendants non démontrés | Clôture documentaire, validation matérielle absente | T05-D ci-dessous |
| T06 | 07/12, T06-A | Neuf BIN, sept XF3, ASM ADJMP002 ef3a6a52844 ; mems2jprotocol.h b730dcc4 | Test de charge inconnue / apprentissage | Comparaison tension batterie/référence, quatre états, impulsions réussite/échec, trois bits dans fenêtre existante ; lien apprentissage | Aucun lancement indépendant démontré | Statique ; calibrations, voies complémentaires et variantes à qualifier | T06-A ci-dessous |
| T06 | 07/12, T06-B | Neuf BIN, ASM/XF3 ADJMP002 ef3a6a52844 ; dix MM2 main 69d6bffd | Apprentissage et calibrations | Six états, gardes homologues, 264 mots sur 24 blocs, état à +8 lambda | Valeurs actives et commande indépendante non démontrées | Statique ; compteurs et lectures complémentaires à qualifier | T06-B ci-dessous |
| T06 | 07/12, T06-C | ASM/XF3 ADJMP002 ; mems2jprotocol.h b730dcc4 ; cartes T06-B | Temporisateurs et couverture | Commandes arrêt/décompte et retours ; autorisation +12 dans 9/9 fenêtres existantes | Cadence et lancement non démontrés | Statique, aucune lecture réelle | T06-C ci-dessous |
| T06 | 07/12, T06-D | Neuf ASM/BIN ef3a6a52844 ; mems2jprotocol.h b730dcc4 | Décompte et voies 21/23 | 18 correspondances, diviseurs 10/1024 ; 295 entrées/805 segments sans intersection ; lecture 23 à la demande | Cadence physique et lancement indépendant non démontrés | Statique, aucune lecture réelle | T06-D ci-dessous |
| T06 | 07/12, T06-E | Neuf ASM/BIN ef3a6a52844 | Transferts et accès états | 9 chaînes naturelles, 171 accès absolus directs internes, aucun transfert supplémentaire dans formes balayées | Lancement/arrêt indépendants non démontrés | Clôture documentaire, validation réelle absente | T06-E ci-dessous |
| T07 | 07/12, T07-A | Neuf BIN/ASM et sept XF3 ef3a6a52844 | Résultat C8 | Bit 2 contrôle analogique 9/9 distinct du bit 0 ROM ; 27 producteurs directs, garde de lecture | 33 C8 ; fraîcheur non démontrée | Statique, aucune lecture réelle | T07-A ci-dessous |
| T07 | 07/12, T07-B | Neuf ASM ef3a6a52844 | Fraîcheur analogique | Dispatch état 0 et passage à 1 après retour 9/9 | Aucun nouveau déclenchement | Statique ; reset collectif et durée de conservation non établis | T07-B ci-dessous |
| T07 | 07/12, T07-C | Neuf ASM ef3a6a52844 ; lot 122 | Réinitialisation résultat C8 | Trois octets couverts par initialisation zéro 9/9 ; copie C9 disjointe 9/9 | Pas de nouvel effacement diagnostique démontré | Statique, conditions physiques de redémarrage non vérifiées | T07-C ci-dessous |
| T07 | 07/12, T07-D | Neuf ASM ef3a6a52844 ; mems2jprotocol.h SESSION 356 | Autotests d'initialisation | Registres CPU, RAM, marqueur ROM, contrôle deux mots RAM ; indicateur positif couvert par fenêtre existante 9/9 | Aucun nouveau déclenchement actif ; lecture complémentaire 23 possible | Statique, pas de diagnostic matériel | T07-D ci-dessous |
| T07 | 07/12, T07-E | Neuf ASM/BIN ef3a6a52844 | Indicateur RAM T07-D | 0 intersection sur 295 entrées/805 segments 21 ; sélection de deux chemins diagnostiques 9/9 ; 9 poses directes, aucun effacement individuel direct repéré | 23 existant, aucun nouveau déclenchement | Statique ; persistance indirecte et matériel non établis | T07-E ci-dessous |
| T07 | 07/12, T07-F | Neuf ASM ef3a6a52844 ; plages T07-C | Portée du chemin alternatif RAM | Deux répartiteurs 9/9, cinq cibles partagées 45/45, résultat effacé à l'initialisation complète et hors copie C9 9/9 | Aucun service K-Line nouveau démontré | Statique, pas de validation physique ni de preuve de persistance absolue | T07-F ci-dessous |
| T07 | 07/12, T07-G | Neuf BIN ef3a6a52844 ; mems2jprotocol.h SESSION 356 | 33 C8 et garde de lecture | Refus générique 7F 33 10 9/9 ; garde à +10 fenêtre 23 existante 9/9 | Résultat 73 C8 xx si autorisé ; aucun effacement ou fraîcheur garantie | Clôture documentaire, validation réelle non faite | T07-G ci-dessous |
| T08 | 07/12, T08-A | PSCAN, Blackbox SM072 ; lot 103 ; mems2jprotocol.h SESSION 356 | Diagnostic passif | Lecture de l'entrée confirmée par deux documentations d'outils ; distinction entrée/état ECU conservée dans le code | Aucun nouveau service ni résultat indépendant établi | Contrôle documentaire et source ; aucun essai réel | T08-A ci-dessous |
| T08 | 07/12, T08-B | Sept XF3 ef3a6a52844 ; manuel atelier Mini, section MEMS p. 2/6 ; mems2jprotocol.h SESSION 356 | État et résultat distincts | Trois états de test explicités 7/7 ; statut séparé plage déclarée 0–7, sans énumération ; aucun champ nouveau identifié dans le décodeur | Aucun nouveau retour K-Line démontré | Métadonnées statiques, pas de validation matérielle | T08-B ci-dessous |
| T08 | 07/12, T08-C | Sept XF3 ef3a6a52844 ; mems2jprotocol.h b730dcc4 | Indicateurs et DTC | Deux descriptions binaires 7/7, signal de test décrit 6/7 ; 81 libellés DTC contrôlés, aucun explicite de sécurité | Aucun nouveau retour indépendant démontré | Statique, valeurs finales et essais réels non établis | T08-C ci-dessous |
| T08 | 07/12, T08-D | Sept XF3 ef3a6a52844 ; mems2jprotocol.h b730dcc4 | Couverture RAM existante | 196 comparaisons, aucune intersection complète ou partielle des deux variables dans les 14 fenêtres par variante | Aucun retour indépendant démontré | Statique, 7/9 variantes, transport standard et copies indirectes non exclus | T08-D ci-dessous |
| T08 | 07/12, T08-E | Sept BIN/XF3 ef3a6a52844 ; rapport 36 | Retour standard | 230 descripteurs, 626 segments dont 479 RAM directs, 958 comparaisons sans intersection | Aucun transfert direct des deux variables | Statique, retour indirect et 2 ROM sans XF3 non établis | T08-E ci-dessous |
| T08 | 07/12, T08-F | TestBook 2 Diagnostics p. 7 ; documentation Rover MEMS et MEMS Mapper EU2 | Périmètre diagnostique | Diagnostic moteur et antivol distincts ; aucune preuve nouvelle de retour indépendant ; clôture bornée | Aucun nouveau retour exploitable | Résultat final, deux ROM et matériel non établis | T08-F ci-dessous |
| T09 | 07/12, T09-A | Neuf ASM, sept XF3 ef3a6a52844 ; mems2jprotocol.h b730dcc4 | B9 consommation | Demande et état logiciel 9/9, 18/18 cibles déjà couvertes ; priorité forçage/calibration/demande | Aucun nouveau transfert nécessaire pour les deux bits si les fenêtres sont lues | Statique, calibration active et sortie physique non validées | T09-A ci-dessous |
| T09 | 07/12, T09-B | Neuf ASM, sept XF3 ef3a6a52844 ; mems2jprotocol.h b730dcc4 | A0/AA | 18 chemins, 27/27 cibles RAM couvertes ; A0 sortie logicielle candidate, AA registre inversé | Demandes 61/15 déjà intégrées ; A0 aucune requête supplémentaire | Statique, retour électrique AA et calibrations actives non établis | T09-B ci-dessous |
| T09 | 07/12, T09-C | BIN P003, ASM/XF3 P003/V001 ef3a6a52844 | AF/B0 Jatco | Deux sélections confirmées 2/2, constructeurs et délai de réponse 2/2 | Réponse de boîte distincte de l'ACK moteur ; aucune attribution physique | Statique, pas de test moteur ni de validation matérielle | T09-C ci-dessous |
| T04–T08 | 06/12, état initial | 7 XF3 de l'archive primaire | Non établi | Symboles des tests internes recensés dans le tableau | À rechercher | Symboles uniquement pour les nouvelles pistes ; distinguer présence d'un symbole et fonction prouvée | Archive primaire |
| T09 | 07/12, T09-D | Matrice T01-B, mems2jprotocol.h, memsinterface.cpp, mems2jtesttab.h | 20 sélecteurs / 153 entrées | 12 voies actives, 5 observations passives, B2 lecture, 2 Jatco | ACK distinct du retour physique ; réserves T03/T11/T12 | Audit documentaire, clôture bornée ; aucune validation matérielle | T09-D ci-dessous |
| T09 | 07/12, T09-E | Neuf ASM, dix MM2 distincts/24 blocs | B7 | 48 mots 9/9, quotient 4, 5+5 appels, ISR 9/9 | FF/F0/00 et ACK acquis ; cadence physique non mesurée | R13 non corrigé, pas de réarmement ni de nouvelle durée | T09-E ci-dessous |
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

## T01-B — Matrice des pointeurs 30/31/32 et qualification initiale 33 (07/12/2026)

Sources : neuf ASM de l'archive primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3 ; lot T01-A, AGENTS.md, REGISTRE.md et lot 135 relus. Reconstruction big-endian des tables dc.b/w/l ; contrôle de cardinalité des huit tables 31 et des 27 entrées indexées KMJ7V001. Les valeurs sont des adresses ROM, non des commandes RAM. Les acquis ne sont pas recomptés.

### Matrice des huit répartiteurs à tables 31

Notation service 30 = sélecteur/index:pointeur ; services 31/32 = sélecteur/masque:pointeur. KSJ3P008 utilise des indices pour 30 et des branches directes pour 32 ; les pointeurs ne sont donc pas inventés.

**ADJMP002**

- 30 (17) : `B7/17:11245A A0/00:11245A A1/01:11245A A3/03:11245A A4/04:11245A A5/05:11245A A6/06:11245A A9/09:11245A AA/0A:11245A B9/19:11245A A7/07:11245A A8/08:11245A B6/16:111C5E B5/15:111CD8 BA/1A:11245A B1/11:1124F0 B2/12:112520`
- 31 (26) : `D5/04:111AD2 C0/04:111D36 C8/04:111D8C C9/04:111DF4 CC/04:111E02 CD/04:111EA2 D0/04:111EFE D1/04:111F18 D2/04:111F20 D4/04:111FC2 D9/04:112054 DA/04:112088 C1/04:10AF32 C2/04:112154 C4/04:112192 C3/04:11219A C5/04:1121A2 C6/04:1121D8 C7/04:11220E CB/06:112290 CF/04:1122FA D3/04:112348 D6/04:112350 D7/04:112370 D8/04:112416 DB/04:1124A6`
- 32 : `C3/04:11244A C4/04:112452`

**ADJMP003**

- 30 (17) : `B7/17:11254C A0/00:11254C A1/01:11254C A3/03:11254C A4/04:11254C A5/05:11254C A6/06:11254C A9/09:11254C AA/0A:11254C B9/19:11254C A7/07:11254C A8/08:11254C B6/16:111D50 B5/15:111DCA BA/1A:11254C B1/11:1125E2 B2/12:112612`
- 31 (26) : `D5/04:111BC4 C0/04:111E28 C8/04:111E7E C9/04:111EE6 CC/04:111EF4 CD/04:111F94 D0/04:111FF0 D1/04:11200A D2/04:112012 D4/04:1120B4 D9/04:112146 DA/04:11217A C1/04:10AF3C C2/04:112246 C4/04:112284 C3/04:11228C C5/04:112294 C6/04:1122CA C7/04:112300 CB/06:112382 CF/04:1123EC D3/04:11243A D6/04:112442 D7/04:112462 D8/04:112508 DB/04:112598`
- 32 : `C3/04:11253C C4/04:112544`

**KMJ7P003**

- 30 (18) : `B7/17:1139D4 A0/00:1139D4 A1/01:1139D4 A3/03:1139D4 A4/04:1139D4 A5/05:1139D4 A6/06:1139D4 A9/09:1139D4 AA/0A:1139D4 B9/19:1139D4 A7/07:1139D4 A8/08:1139D4 B6/16:1130AC B5/15:113126 AF/0F:113184 B0/10:11321A B1/11:113A6A B2/12:113A9A`
- 31 (26) : `D5/04:112F20 C0/04:1132B0 C8/04:113306 C9/04:11336E CC/04:11337C CD/04:11341C D0/04:113478 D1/04:113492 D2/04:11349A D4/04:11353C D9/04:1135CE DA/04:113602 C1/04:10C2AA C2/04:1136CE C4/04:11370C C3/04:113714 C5/04:11371C C6/04:113752 C7/04:113788 CB/06:11380A CF/04:113874 D3/04:1138C2 D6/04:1138CA D7/04:1138EA D8/04:113990 DB/04:113A20`
- 32 : `C3/04:1139C4 C4/04:1139CC`

**KSJ3P008**

- 30 (17) : `B7/17 A0/00 A1/01 A2/02 A3/03 A4/04 A5/05 A6/06 A9/09 AA/0A B9/19 A7/07 A8/08 B6/16 B5/15 B1/11 B2/12`
- 31 (25) : `D5/04:11233E C0/04:1124CA C3/04:112520 C8/04:11252A C9/04:112592 CC/04:1125A0 CD/04:112640 D0/04:11269C D1/04:1126B6 D2/04:1126BE D4/04:112760 D9/04:1127F2 DA/04:112826 C1/04:10B4A6 C2/04:1128F2 C4/04:112930 C5/04:11293A C6/04:112970 C7/04:1129A6 CB/06:112A28 CF/04:112A92 D3/04:112AE0 D6/04:112AE8 D7/04:112B08 D8/04:112BAE`
- 32 : C3/C4, branches 10C96E–10C98A

**KSJ3P010**

- 30 (17) : `B7/17:112C1E A2/02:112C1E A0/00:112C1E A1/01:112C1E A3/03:112C1E A4/04:112C1E A5/05:112C1E A6/06:112C1E A9/09:112C1E AA/0A:112C1E B9/19:112C1E A7/07:112C1E A8/08:112C1E B6/16:112422 B5/15:11249C B1/11:112CB4 B2/12:112CE4`
- 31 (26) : `D5/04:112296 C0/04:1124FA C8/04:112550 C9/04:1125B8 CC/04:1125C6 CD/04:112666 D0/04:1126C2 D1/04:1126DC D2/04:1126E4 D4/04:112786 D9/04:112818 DA/04:11284C C1/04:10B4E8 C2/04:112918 C4/04:112956 C3/04:11295E C5/04:112966 C6/04:11299C C7/04:1129D2 CB/06:112A54 CF/04:112ABE D3/04:112B0C D6/04:112B14 D7/04:112B34 D8/04:112BDA DB/04:112C6A`
- 32 : `C3/04:112C0E C4/04:112C16`

**KSJBI009**

- 30 (16) : `B7/17:112806 A0/00:112806 A1/01:112806 A3/03:112806 A4/04:112806 A5/05:112806 A6/06:112806 A9/09:112806 AA/0A:112806 B9/19:112806 A7/07:112806 A8/08:112806 B6/16:11200A B5/15:112084 B1/11:11289C B2/12:1128CC`
- 31 (26) : `D5/04:111E7E C0/04:1120E2 C8/04:112138 C9/04:1121A0 CC/04:1121AE CD/04:11224E D0/04:1122AA D1/04:1122C4 D2/04:1122CC D4/04:11236E D9/04:112400 DA/04:112434 C1/04:10B0EC C2/04:112500 C4/04:11253E C3/04:112546 C5/04:11254E C6/04:112584 C7/04:1125BA CB/06:11263C CF/04:1126A6 D3/04:1126F4 D6/04:1126FC D7/04:11271C D8/04:1127C2 DB/04:112852`
- 32 : `C3/04:1127F6 C4/04:1127FE`

**KSJBP005**

- 30 (16) : `B7/17:1127BE A0/00:1127BE A1/01:1127BE A3/03:1127BE A4/04:1127BE A5/05:1127BE A6/06:1127BE A9/09:1127BE AA/0A:1127BE B9/19:1127BE A7/07:1127BE A8/08:1127BE B6/16:111FC2 B5/15:11203C B1/11:112854 B2/12:112884`
- 31 (26) : `D5/04:111E36 C0/04:11209A C8/04:1120F0 C9/04:112158 CC/04:112166 CD/04:112206 D0/04:112262 D1/04:11227C D2/04:112284 D4/04:112326 D9/04:1123B8 DA/04:1123EC C1/04:10B0C6 C2/04:1124B8 C4/04:1124F6 C3/04:1124FE C5/04:112506 C6/04:11253C C7/04:112572 CB/06:1125F4 CF/04:11265E D3/04:1126AC D6/04:1126B4 D7/04:1126D4 D8/04:11277A DB/04:11280A`
- 32 : `C3/04:1127AE C4/04:1127B6`

**KSJBP007**

- 30 (16) : `B7/17:11281C A0/00:11281C A1/01:11281C A3/03:11281C A4/04:11281C A5/05:11281C A6/06:11281C A9/09:11281C AA/0A:11281C B9/19:11281C A7/07:11281C A8/08:11281C B6/16:112020 B5/15:11209A B1/11:1128B2 B2/12:1128E2`
- 31 (26) : `D5/04:111E94 C0/04:1120F8 C8/04:11214E C9/04:1121B6 CC/04:1121C4 CD/04:112264 D0/04:1122C0 D1/04:1122DA D2/04:1122E2 D4/04:112384 D9/04:112416 DA/04:11244A C1/04:10B0EC C2/04:112516 C4/04:112554 C3/04:11255C C5/04:112564 C6/04:11259A C7/04:1125D0 CB/06:112652 CF/04:1126BC D3/04:11270A D6/04:112712 D7/04:112732 D8/04:1127D8 DB/04:112868`
- 32 : `C3/04:11280C C4/04:112814`

### KMJ7V001 : répartiteur direct

30 : 19 entrées d'indices à 113756 : A0/00 A1/01 A2/02 A3/03 A4/04 A5/05 A6/06 A7/07 A8/08 A9/09 AA/0A AF/0F B0/10 B1/11 B2/12 B5/15 B6/16 B7/17 B9/19. Traitements spécifiques B5=10F204, B6=10F218, AF=10F05E/10F0CA/10F136, B0=10F094/10F100/10F160, B1=10F012, B2=10F018/10F030 ; logique générique des masques à 10DDE2–10DE62. 32 C3/C4 : 10DF58–10DF74.

31 : table 1134D4, masque général 06 ; contrôle supplémentaire à 10DF0C–10DF30, CB excepté. Notation masque effectif de la sélection, pas une table de masques stockée :

`C0/04:10E0AA C1/04:10ED48 C2/04:10ED50 C3/04:10E0B2 C4/04:10ED8E C5/04:10ED98 C6/04:10EDCE C7/04:10EE04 C8/04:10E0BC C9/04:10E0D6 CA/04:10EE86 CB/06:10EE90 CC/04:10E0E4 CD/04:10E184 CE/04:10EEFA CF/04:10EF04 D0/04:10E1E0 D1/04:10E1FA D2/04:10E202 D3/04:10EF52 D4/04:10E244 D5/04:10E258 D6/04:10EF5A D7/04:10EF7A D8/04:10EFDE D9/04:10E260 DA/04:10E294`

CA et CE sont des refus explicites : 10EE86–10EE8E et 10EEFA–10EF02 posent exactement le même bit d'erreur RAM 0659.4 puis retournent. La présence d'un pointeur ne prouve donc pas une fonction active. Restent 25 chemins autres que ces deux refus ; leur sens, restrictions internes et formats doivent être qualifiés. DB n'a pas d'entrée dans cette table. Aucun nouveau test déclaré opérationnel.

### Service 33 : formats de réponse sur KMJ7V001

| ID | Constructeur ROM | Données après service positif 73 et sélecteur | Condition vérifiée dans ce constructeur |
|---|---|---|---|
| C0 | 10D1F2–10D23C | 1 octet RAM 0487 | 064F.5 à zéro |
| C1 | 10D23E–10D28E | 3 octets RAM 05CE, 041C, 041D | Pas de garde locale visible |
| C8 | 10D290–10D2D8 | 1 octet RAM 05E1 | 0653.4 à zéro |
| D2 | 10D2DA–10D338 | 1 mot RAM 0568, big-endian | 0657.6 à zéro |
| D4 | 10D33A–10D3B6 | 4 mots RAM 0568–056F, big-endian | 0657.6 à zéro |
| D5 | 10D3B8–10D3F2 | 1 octet RAM 01E6 | Pas de garde locale visible |
| D7 | 10D3F4–10D430 et 10D542–10D568 | Aucun : service positif seul, sans sélecteur | Cinq tests de bits 029D/029F/02A5/02A0 ; sens à qualifier |
| DA | 10D432–10D490 | 1 mot RAM 0568, big-endian | 0657.6 à zéro |

D7 est une réponse de statut/acquittement et non une mesure. Les autres 19 indices de C0 à DA mènent à 10D492 qui appelle le constructeur négatif 10D56A (service 7F écrit à 10D598). Correction de la formulation T01-A : le retour 73 ne contient pas toujours le sélecteur. Les huit chemins sont des possibilités de lecture/contrôle de résultat, pas huit nouveaux tests physiques.

C1 : le mot 041C est la destination réelle du résultat de charge bobine démontrée au lot 135 (écriture 10C62E). Le constructeur 33 C1 copie directement ses deux octets. C'est une voie de lecture supplémentaire par rapport à 23/63, sans devoir adresser la RAM depuis le PC. Le lot 135 prouvait 23/63, et non ce constructeur 33 ; rectification de la mention antérieure T01-A. La nature du premier octet 05CE et les conditions de fraîcheur ne sont pas établies par cette seule copie. Ne pas déduire une mesure fraîche de la réponse seule.

### Limites T01

Matrice 30/31/32 et pointeurs 33 désormais consignés pour les neuf ASM. Restent : validation de la structure de réponse 33 sur les huit autres ROM (blocs de données), qualification des longueurs de demande 31/33 au récepteur et tri des services hors 30–33. Les fonctions détaillées seront attribuées dans les étapes dédiées, pas par simple comptage des pointeurs. T01 non clôturée ; T02 non commencée. Aucun code, DLL, affichage, test, workflow modifié ; aucune commande, compilation, run ou validation matérielle.


## T01-C — Validation croisée des constructeurs de résultat 33 (07/12/2026)

Sources : fichiers BIN des huit autres ROM dans `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`, commit primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3. AGENTS.md et début du REGISTRE.md relus, rapport 49 et T01-A/B consultés. Méthode indépendante des adresses répétées dans les directives ASM : lecture directe du binaire, base 100000 hex, extraction à chacun des 64 pointeurs T01-A jusqu'au RTS aligné. Vérification des écritures de longueur, des copies et de l'addition 40 hex au SID ; comparaison avec KMJ7V001 de T01-B. Pour D7, calcul signé de la destination BSR.L depuis PC+2 et lecture du constructeur appelé. Aucune commande réelle.

| ROM | C0 source | C1 sources (octet, mot BE) | C8 source | D2/DA mot BE et début D4 | D5 source | D7 adresse BSR.L → constructeur |
|---|---|---|---|---|---|---|
| ADJMP002 | 03D9 | 04FF, 037C | 050A | 04AA | 01A5 | 112406 → 10BD48 |
| ADJMP003 | 03E3 | 0509, 0386 | 0514 | 04B4 | 01A5 | 1124F8 → 10BE50 |
| KMJ7P003 | 0481 | 05C8, 0424 | 05D4 | 0562 | 01E4 | 113980 → 10D0C0 |
| KSJ3P008 | 03F1 | 0522, 0398 | 052D | 04CA | 01B1 | 112B9E → 10C2C0 |
| KSJ3P010 | 03EF | 0520, 0394 | 052B | 04C8 | 01B1 | 112BCA → 10C2FE |
| KSJBI009 | 0435 | 0563, 03DA | 056E | 050E | 01FD | 1127B2 → 10BF02 |
| KSJBP005 | 03E1 | 050F, 0386 | 051A | 04BA | 01AB | 11276A → 10BEDC |
| KSJBP007 | 03E1 | 050F, 0386 | 051A | 04BA | 01AB | 1127C8 → 10BF02 |
| KMJ7V001 (T01-B, rappel) | 0487 | 05CE, 041C | 05E1 | 0568 | 01E6 | 10D542–10D568 |

Les adresses RAM sont des preuves locales, jamais des paramètres génériques ni une liste d'autorisation par firmware.

| Sélecteur | Longueur du contenu positif (SID compris) | Données après SID et sélecteur | Preuve |
|---|---:|---|---|
| C0 | 3 | 1 octet | 8/8 : copie 13F8 depuis RAM source |
| C1 | 5 | 3 octets | 8/8 : trois copies 13F8 ; les deux derniers octets adjacents forment le mot de résultat bobine documenté au lot 135 |
| C8 | 3 | 1 octet | 8/8 : copie 13F8 |
| D2 | 4 | 1 mot BE | 8/8 : 3238 puis extraction des deux octets |
| D4 | 10 | 4 mots BE | 8/8 : boucle D2 index 0 à 3, 3230 23A0 ; mêmes 8 octets contigus |
| D5 | 3 | 1 octet | 8/8 : copie 13F8 |
| D7 | 1 | Aucun, pas de sélecteur | 8/8 : constructeur commun écrit longueur 1, SID + 40 et taille interne 3 ; garde à cinq tests de bits avant BSR |
| DA | 4 | 1 mot BE | 8/8 : corps binaire identique octet pour octet à D2 dans chaque ROM examinée |

Le résultat combiné est 9/9 pour chaque structure en incluant KMJ7V001 déjà étudié, soit huit formats de sélection, pas huit nouveaux tests physiques. D2 et DA lisent le même mot ; D4 inclut ce mot et trois suivants. Leur distinction fonctionnelle doit être prouvée côté service 31, sans compter les octets deux fois. D7 ne fournit ni mesure ni sélecteur, uniquement un retour positif conditionnel ; un retour positif seul ne prouve pas l'achèvement physique ni la fraîcheur. Le premier octet C1 reste à qualifier.

Gardes locales constatées dans les huit BIN (bit devant être à zéro pour construire la réponse de données) :

| ROM | C0 | C8 | D2/D4/DA |
|---|---|---|---|
| ADJMP002 | 0572.5 | 0576.4 | 057A.5 |
| ADJMP003 | 057C.5 | 0580.4 | 0584.5 |
| KMJ7P003 | 0647.5 | 064B.4 | 064F.5 |
| KSJ3P008 | 0596.6 | 059A.5 | 059E.7 |
| KSJ3P010 | 0594.6 | 0598.5 | 059C.7 |
| KSJBI009 | 05D6.6 | 05DA.5 | 05DE.7 |
| KSJBP005 / 007 | 0582.6 | 0586.5 | 058A.7 |

C1 et D5 : pas de garde locale dans le constructeur extrait ; les contrôles du répartiteur et de la session restent applicables. Exemples reproductibles ADJMP002 : 111D3E commence par 0839000500000572 663C ; 112102 par 13FC000500000546 ; 111FD6 par 083900050000057A 666A ; D7 112406 appelle 10BD48 dont le début est 13FC000100000546. Aucun octet de transport ni sens des états non démontré n'est ajouté par extrapolation.

Limite : les longueurs de demande 31/33 et leur validation amont, ainsi que le tri des autres services, restent à établir. Rapport 49 ne suffit pas : il porte principalement sur les longueurs du service 30. T01 reste ouverte ; T02–T12 non commencées dans ce chantier. Aucun changement de programme, DLL, affichage, test ou workflow, aucune compilation, commande ECU ni run déclenché. Validation matérielle non réalisée.


## T01-D — Contrôle local de réception des services 31 et 33 (07/12/2026)

Sources : neuf fichiers BIN de l'archive primaire ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. AGENTS.md, début du REGISTRE.md, rapports 44/49, lot 134 et T01-A à C consultés. Lecture des BIN en base64, décodage et extraction big-endian alignée à deux octets, base ROM 100000 hex. Comparaison des branches SID 31 (0C00 0031) et 33 (0C30 0033 01A0), jusqu'à sélection de routine.

| ROM | Comparaison SID 31 | Comparaison SID 33 | Début du tampon | Octet de sélecteur |
|---|---|---|---|---|
| ADJMP002 | 10C31A | 10BC32 | 0546 | 0548 |
| ADJMP003 | 10C422 | 10BD3A | 0550 | 0552 |
| KMJ7P003 | 10D692 | 10CFAA | 061B | 061D |
| KMJ7V001 | 10DEE2 | 10D14E | 0623 | 0625 |
| KSJ3P008 | 10C8EE | 10C1AA | 056A | 056C |
| KSJ3P010 | 10C8D0 | 10C1E8 | 0568 | 056A |
| KSJBI009 | 10C4D4 | 10BDEC | 05AA | 05AC |
| KSJBP005 | 10C4AE | 10BDC6 | 0556 | 0558 |
| KSJBP007 | 10C4D4 | 10BDEC | 0556 | 0558 |

31 : huit répartiteurs à tables commencent, après le test du SID, par 4241 1639 0000 xxxx (lecture du sélecteur), puis recherchent l'entrée, testent le masque de session et appellent le pointeur. ADJMP002 10C31A–10C386 : aucune comparaison de la longueur du contenu dans ce répartiteur local. Les huit signatures concordent. KMJ7V001 10DEE2 : 4247 1E39 0000 0625 0447 00C0 0C47 001A ; contrôle d'index, puis contrôle de session et table directe (T01-B). Ce n'est pas un test de longueur.

33 : huit répartiteurs à tables commencent par 4241 1639 0000 xxxx et suivent une recherche de sélecteur, un test de masque de session et un appel de pointeur ; ADJMP002 10BC32–10BC96. KMJ7V001 10D14E–10D184 utilise un index borné (0447 00C0 0C47 001A) et la table à 10D186. Aucun des neuf répartiteurs de ce service n'impose localement une longueur exacte. Ceci ne prouve pas l'acceptation d'une trame tronquée ou trop longue, ni l'absence de contrôle ailleurs.

Contre-exemple utile : les neuf BIN présentent une comparaison explicite de longueur dans la branche 21 de lecture de données, signature 1039 0000 xxxx 0200 003F 0C00 0002, aux adresses 10BAA8 / 10BBB0 / 10CE20 / 10CFC4 / 10C020 / 10C05E / 10BC62 / 10BC3C / 10BC62 (ordre du tableau). ADJMP002 : comparaison SID 21 à 10BA94, puis lecture du premier octet, masque 3F et comparaison à 2. La longueur de cette branche 21 ne doit pas être transposée à 31/33.

Bilan : 18 répartiteurs locaux contrôlés, aucune nouvelle fonction déclarée. Le format utile SID + sélecteur est le minimum structurel pour la sélection 31/33 ; certaines routines 31 utilisent des paramètres supplémentaires (C1/C2 déjà étudiées au lot 134), donc ce minimum n'est pas une longueur universelle de demande. La validation amont, les formats par routine et la qualification des autres services restent à terminer. T01 non clôturée ; T02 non commencée. Aucune commande réelle, modification de production, DLL, affichage, test, workflow, compilation ou run. Validation matérielle non réalisée.


## T01-E — Consolidation de la réception et tri des services 13/14 (07/12/2026)

AGENTS.md, REGISTRE.md, T01-A à D, rapports 50, lots 124, 136, 151 et 127 relus. La réception amont est un acquis, non une nouvelle découverte : le rapport [50](../50_MEMS2J_RECEPTION_LIBERATION_IAC_20261203.md) donne les neuf adresses d'extraction L, stockage cible L+2, comparaison du compteur et checksum. Le récepteur valide l'enveloppe courte déclarée, pas à lui seul la longueur sémantique du service. Le [lot 124](LOT_124_PREUVE_RECEPTION_C9.md) applique cette preuve à C9 (contenu 2, total 4). Le [lot 136](LOT_136_FIN_TEST_C1_C2_OPTIONS_ACQUITTEMENT.md) établit le contenu utile C1/C2 de 3 octets (total 5 en format court). Ces preuves complètent T01-D sans démontrer le rejet systématique des demandes de longueur différente. Les autres sélecteurs seront qualifiés par leurs accès aux paramètres et leurs gardes, sans envoyer de trame malformée. Aucun nouveau contrôle de longueur ajouté au programme.

### Services supplémentaires 13 et 14 : distinguer code présent et service déclaré

Sources primaires : neuf BIN, commit ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Recherche alignée des signatures 0C00 0013 et 0C00 0014, suivies des appels relatifs ; vérification des deux variantes dont la table générale déclare 13/07 et 14/06 (T01-A). Adresses ROM, non paramètres de commande RAM.

| ROM | Comparaison SID 13 | Comparaison SID 14 | Présence dans table générale (T01-A) |
|---|---|---|---|
| ADJMP002 | 10C428 | 10C436 | Non |
| ADJMP003 | 10C530 | 10C53E | Non |
| KMJ7P003 | 10D7A0 | 10D7AE | Oui |
| KMJ7V001 | 10DFB4 | 10DFC2 | Oui |
| KSJ3P008 | 10C9CA | 10C9D8 | Non |
| KSJ3P010 | 10C9DE | 10C9EC | Non |
| KSJBI009 | 10C5E2 | 10C5F0 | Non |
| KSJBP005 | 10C5BC | 10C5CA | Non |
| KSJBP007 | 10C5E2 | 10C5F0 | Non |

### Attribution fonctionnelle des deux variantes déclarantes

| Étape | KMJ7P003 | KMJ7V001 |
|---|---|---|
| Appel 13 -> gestionnaire | 10D7A6 -> 10E72E | 10DFBA -> 10F1AE |
| Appel 14 -> gestionnaire | 10D7B4 -> 10E70A | 10DFC8 -> 10F18A |
| Octet dg_diag_request (XF3) | 05CE | 05D4 |
| Lecture de dg_diag_request | 1045D8 | 1046E4 |
| Comparaison 13 -> constructeur | 104698 -> 1048EE | 1047A4 -> 1049FA |
| Comparaison 14 -> constructeur | 1046DC -> 1048D2 | 1047E8 -> 1049DE |
| Constructeur de réponse 13 | 10CEC0 | 10D064 |
| Base du tampon jl_rxd_buf (XF3) | 0210 | 0212 |
| Octet de ce tampon lu pour construire la réponse 13 | 0213 (index 3) | 0215 (index 3) |

Les appels BSR.L sont résolus depuis PC+2 avec déplacement signé. Exemple KMJ7P003 : 10D7A6 = 61FF 00000F86, cible 10E72E. Les gestionnaires 13/14 testent et consomment un même bit RAM (02A5.1 / 02A8.1), puis écrivent respectivement 13/14 dans dg_diag_request, sinon posent un bit d'erreur. Le consommateur charge cet octet et compare 13/14, appelle un constructeur et écrit la valeur 2 dans jl_diag_req_sv (01FA/01FC), explicitement défini dans les deux XF3 comme attente de réponse. Les constructeurs commencent par 11FC 0013 022E / 11FC 0014 022E pour KMJ7P003 et 11FC 0013 0230 / 11FC 0014 0230 pour KMJ7V001. Ils écrivent ensuite 1 dans le champ adjacent de commande (01F9/01FB) puis retournent. La réponse 13 lit le tampon jl_rxd_buf et construit des groupes de deux octets avec longueur et somme (10CEF0–10CF58 / 10D094–10D0FC). Les XF3 définissent aussi les états jl_requested_data_fail, jl_requested_data_ready et jl_obdii_fault en lien explicite avec Jatco. Ces recoupements démontrent un relais de diagnostic Jatco, pas une routine de test moteur. L'attribution précise de 13 à une liste de DTC et de 14 à un effacement ne sera pas déclarée confirmée sans qualification de la transaction Jatco, de son résultat et des conditions d'acceptation. Ne pas envoyer ces commandes pour tester leur effet. Le code présent mais non déclaré dans sept tables ne démontre pas une voie de diagnostic accessible ; aucune restriction par firmware à introduire côté logiciel.

### Bilan

Deux services classés hors des tests moteur démontrés, pas deux nouvelles fonctions moteur ni une preuve de disponibilité physique. La réception générale est consolidée à partir des acquis ; les longueurs par routine, le tri des autres services et les contrôles complémentaires restent ouverts. T01 non clôturée ; T02 non commencée. Aucune modification du programme, DLL, affichage, test ou workflow, aucune commande ECU, compilation ou run. Validation matérielle non réalisée.


## T01-F — Inventaire des paramètres utiles du service 31 (07/12/2026)

AGENTS.md, REGISTRE.md, T01-A à E, lots 70 et 120 consultés. Sources primaires : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Les longueurs des C1/C2 et CB sont des acquis des lots 134/136 et 70 ; ne pas les compter comme découvertes nouvelles.

Méthode : extraction des 234 entrées depuis les matrices T01-B (7 × 26 + 25 + 27). Lecture directe des BIN décodés depuis base64, base ROM 100000 hex. Balayage aligné des opérandes absolus longs correspondant aux indices 3 à 12 des tampons (bases T01-D), puis recherche d'opérandes indexés à base courte pour indices 0 à 20, depuis le pointeur de routine jusqu'au premier RTS aligné, prochain pointeur ou limite de 650 octets. Vérification des deux appels C1 et D5 de KMJ7V001, des accès indexés C7 et CC et des lectures séquentielles CB/D5. Ce n'est pas un désassemblage transitif exhaustif : les branches au-delà du premier RTS, les autres sous-routines, les accès indirects et d'autres modes d'adressage peuvent contenir des paramètres supplémentaires. L'absence de motif n'est donc pas une preuve de format minimal ni de rejet des autres longueurs.

### Résultats

| Sélecteur(s) | Couverture des accès identifiés | Plus grand indice du tampon constaté | Contenu utile correspondant (SID inclus, hors longueur/checksum) |
|---|---:|---:|---|
| C1/C2 | 9/9 chacun | 3 | 3 (acquis 134/136) |
| C5/C6 | 9/9 chacun | 4 | 4 |
| C7 | 9/9 | 3 (indexé) | 3 |
| CB | 9/9 | 17 (15 masques séquentiels, lot 70) | 17 (acquis 70) |
| CC | 9/9 | 5 ou 11, selon branche | 5 ou 11 |
| CD | 9/9 | 7 | 7 |
| D2 | 9/9 | 5 | 5 |
| D5 | 9/9 | 3 | 3 (lecture répétée du même octet) |
| D7 | 9/9 | 4 | 4 |
| D8 | 9/9 | 3 | 3 |
| D9 | 9/9 | 4 | 4 |
| DB | 7/7 entrées déclarées | 4 | 4 |
| C0/C3/C4/C8/C9/CF/D0/D1/D3/D4/D6/DA | 9/9 chacun | Aucun accès supplémentaire repéré dans corps local | Non conclu par ce balayage (C9 déjà prouvé : 2 au lot 124) |
| CA/CE | 2 entrées KMJ7V001 | Refus explicite (T01-B) | Sans objet |

Bilan de couverture : 13 sélecteurs communs avec accès supplémentaire repéré × 9 ROM + 7 entrées DB = 124 ; 12 sélecteurs communs sans motif supplémentaire repéré × 9 = 108 ; 2 refus explicites = 234. Aucune conclusion de sécurité ou de disponibilité matérielle ne découle de ce comptage. Le nombre d'entrées ne représente pas le nombre de nouveaux tests. Les indices 0/1/2 désignent longueur/SID/sélecteur. Les indices utiles les plus élevés définissent la longueur minimale nécessaire pour les accès repérés, pas une validation stricte de cette longueur. Pour CD et D2, l'indice 3 n'est pas interprété à partir de ces seules lectures.

### Adresses probantes : accès aux paramètres (exemples reproductibles)

| ROM | C5 | C6 | C7 (opérande indexé) | CC (premier opérande indexé de boucle) | CD (dernier octet) | D2 (dernier octet) | D9 (dernier octet) |
|---|---|---|---|---|---|---|---|
| ADJMP002 | 1121A2 | 1121D8 | 112216 | 111E34 | 111ECA | 111F34 | 11206E |
| ADJMP003 | 112294 | 1122CA | 112308 | 111F26 | 111FBC | 112026 | 112160 |
| KMJ7P003 | 11371C | 113752 | 113790 | 1133AE | 113444 | 1134AE | 1135E8 |
| KMJ7V001 | 10ED98 | 10EDCE | 10EE0C | 10E116 | 10E1AC | 10E216 | 10E27A |
| KSJ3P008 | 11293A | 112970 | 1129AE | 1125D2 | 112668 | 1126D2 | 11280C |
| KSJ3P010 | 112966 | 11299C | 1129DA | 1125F8 | 11268E | 1126F8 | 112832 |
| KSJBI009 | 11254E | 112584 | 1125C2 | 1121E0 | 112276 | 1122E0 | 11241A |
| KSJBP005 | 112506 | 11253C | 11257A | 112198 | 11222E | 112298 | 1123D2 |
| KSJBP007 | 112564 | 11259A | 1125D8 | 1121F6 | 11228C | 1122F6 | 112430 |

Les colonnes C7/CC donnent l'adresse du mot d'extension indexé (11A0/41A0), non le début de l'instruction. Exemples ADJMP002 : C7 à 11220E commence par 323C 0003 0C30 00FF 11A0 0546 ; l'index vaut 3. La deuxième comparaison porte aussi sur cet index. KSJBP007 : début réel 1125D0 (1125CE est le RTS précédent). CC : le pointeur 111E02 lit l'indice 3, puis la branche à quatre mots commence par 343C0000 6004 06420001 0C420003 6E24 3802 E34C 06440004 103041A00546 E148 06440001 123041A00546. Signature homologue constatée dans les neuf BIN. L'index de mot 0..3 est doublé, augmenté de 4, puis le second octet est lu à l'indice suivant, soit indices 4..11. L'autre branche lit l'indice 3 puis 4/5. L'effet exact de CC n'est pas attribué ici. C7 était déjà associé à la correction de richesse au lot 120.

| ROM | D5 (début accès) | D7 (premier accès) | D8 (premier accès) | DB (premier accès) |
|---|---|---|---|---|
| ADJMP002 | 111AD4 | 112370 | 112416 | 1124A6 |
| ADJMP003 | 111BC6 | 112462 | 112508 | 112598 |
| KMJ7P003 | 112F22 | 1138EA | 113990 | 113A20 |
| KMJ7V001 | 101EF8 | 10EF7A | 10EFDE | absent |
| KSJ3P008 | 112340 | 112B08 | 112BAE | absent |
| KSJ3P010 | 112298 | 112B34 | 112BDA | 112C6A |
| KSJBI009 | 111E80 | 11271C | 1127C2 | 112852 |
| KSJBP005 | 111E38 | 1126D4 | 11277A | 11280A |
| KSJBP007 | 111E96 | 112732 | 1127D8 | 112868 |

D5 KMJ7V001 : entrée 10E258 = 61FF FFFF3C9C 4E75 ; déplacement signé depuis PC+2 conduit à 101EF6, dont 4280 207C 00000626 1210 lit l'indice 3. Le corps homologue aux huit autres utilise cet octet plusieurs fois et une table ROM ; ne pas le confondre avec une lecture de données supplémentaire du message. D7 ADJMP002 : 112370 123900000549 E149 C2390000054A ; D8 : 112416 123900000549. CB : les 15 octets et les cinq masques sont établis dans le lot 70, pas de nouveau décompte.

### Limites et suite

La qualification de longueur par accès local est bien avancée ; il reste à établir les appels indirects pertinents pour les 108 entrées sans motif, à trier les autres services non 30–33 et à vérifier les éventuels doublons et dépendances. Les fonctions détaillées (notamment CC) relèvent des étapes dédiées T02–T11. T01 non clôturée. Aucun code, DLL, affichage, test ou workflow modifié. Aucun run, compilation, émission de commande ECU ni validation matérielle. Les adresses de preuve ne constituent pas une liste d'autorisation par firmware.


## T01-G — Clôture de l'inventaire documentaire, chemins courts et piste de contrôle ROM (07/12/2026)

AGENTS.md, REGISTRE.md, T01-A à F, acquis des rapports 44–52, lots 70, 124, 127, 134–136 et 149 consultés. Sources primaires : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 ; XF3 ADJMP002, KMJ7P003, KMJ7V001 consultés pour distinguer les états Jatco et diagnostic. Aucun résultat ancien recompté comme nouvelle fonction.

### 1. Les 108 entrées sans accès apparent à un paramètre

Extraction depuis les pointeurs T01-B, lecture des corps jusqu'au RTS, comparaison des instructions et des branches locales. Neuf sélecteurs (C0/C3/C4/C9/D0/D1/D3/D4/DA) sur neuf ROM, soit 81 corps, comportent seulement des opérations de drapeaux et/ou comparaisons et écritures RAM locales, sans appel ni accès aux paramètres du tampon. C9 est un acquis du lot 124. C8, CF, D6 (27 corps) comportent respectivement un, deux, un appels relatifs BSR.L par ROM, soit 36 sites d'appel. Résolution des déplacements signés depuis PC+2, lecture intégrale des quatre fonctions cibles jusqu'au RTS ; leurs longueurs respectives sont 64, 20, 124, 52 octets sur les neuf ROM. Aucun autre appel ni lecture de paramètre du message dans ces fonctions cibles. Les branches locales contrôlées restent dans les corps inspectés. Ainsi, ces douze sélecteurs du service 31 ont un contenu utile de deux octets (SID et sélecteur). Ce constat ne démontre ni l'acceptation de toutes les demandes courtes dans toutes les sessions ni le rejet des demandes plus longues. Les automates ultérieurs peuvent utiliser d'autres états/calibrations et restent à qualifier dans les étapes dédiées.

| ROM | C8 : appel -> cible 64 octets | CF : appel 1 -> cible 20 octets | CF : appel 2 -> cible 124 octets | D6 : appel -> cible 52 octets |
|---|---|---|---|---|
| ADJMP002 | 111D94 -> 103656 | 112304 -> 105380 | 112326 -> 105304 | 112360 -> 103E26 |
| ADJMP003 | 111E86 -> 103656 | 1123F6 -> 105380 | 112418 -> 105304 | 112452 -> 103E26 |
| KMJ7P003 | 11330E -> 10498C | 11387E -> 106892 | 1138A0 -> 106816 | 1138DA -> 105148 |
| KMJ7V001 | 10E0C4 -> 104A98 | 10EF0E -> 106986 | 10EF30 -> 10690A | 10EF6A -> 10524E |
| KSJ3P008 | 112532 -> 10369C | 112A9C -> 105592 | 112ABE -> 105516 | 112AF8 -> 103E52 |
| KSJ3P010 | 112558 -> 103658 | 112AC8 -> 105566 | 112AEA -> 1054EA | 112B24 -> 103E14 |
| KSJBI009 | 112140 -> 103658 | 1126B0 -> 105566 | 1126D2 -> 1054EA | 11270C -> 103E14 |
| KSJBP005 | 1120F8 -> 103646 | 112668 -> 105542 | 11268A -> 1054C6 | 1126C4 -> 103DFC |
| KSJBP007 | 112156 -> 103658 | 1126C6 -> 105566 | 1126E8 -> 1054EA | 112722 -> 103E14 |

CF : les deux fonctions manipulent des registres matériels et des paramètres transmis par registres CPU (pas des paramètres du message). L'effet matériel et les protections restent à établir à T10. D6 : la fonction cible écrit zéro dans sept octets RAM et efface un drapeau ; les XF3 ADJMP002/KMJ7P003/KMJ7V001 identifient notamment des états de réception/transmission Jatco et de régulateur, mais l'effet complet et les conséquences de la réinitialisation sont à qualifier à T10. Ne pas transformer ces commandes en tests actifs sans preuve.

### 2. Nouvelle attribution statique : contrôle de somme ROM C8

Le gestionnaire 31 C8 vérifie d'abord le régime nul (exemple ADJMP002 111D8C : 0C78 0000 00B4, puis appel 111D94 ; la branche alternative pose une erreur). Les neuf cibles de 64 octets ont exactement les mêmes 58 premiers octets et le même RTS ; seule l'adresse absolue longue de destination du BSET varie (les quatre octets d'adresse débutent à +58). Signature : 207C 00100000 4240 223C 0001FFFF E289 ... D058 51C9 FFFC ... 0C40 AA55 6708 08F9 0000 [adresse] 4E75. La routine parcourt des mots mémoire depuis la base ROM 100000, calcule une somme sur 16 bits, compare à AA55, et pose le bit 0 d'un octet RAM sur le chemin où la comparaison échoue. Elle écrit aussi les valeurs de service du watchdog dans le chemin de calcul ; ce n'est pas une programmation de la ROM. Aucun résultat de somme de l'image complète n'est affirmé : les archives BIN n'ont pas nécessairement la taille de l'espace mémoire effectivement parcouru. Le test exige les conditions ECU, dont le contrôle de régime nul. Aucun essai physique.

| ROM | Résultat RAM bit 0 | Constructeur 33 C8 (T01-A/C) |
|---|---|---|
| ADJMP002 | 050A | 111DA6 |
| ADJMP003 | 0514 | 111E98 |
| KMJ7P003 | 05D4 | 113320 |
| KMJ7V001 | 05E1 | 10D290 |
| KSJ3P008 | 052D | 112544 |
| KSJ3P010 | 052B | 11256A |
| KSJBI009 | 056E | 112152 |
| KSJBP005 | 051A | 11210A |
| KSJBP007 | 051A | 112168 |

Correspondance directe 9/9 avec l'octet lu par le service 33 C8 du lot T01-C. Le chemin de succès ne remet pas explicitement cet octet à zéro dans cette fonction : fraîcheur, initialisation, sémantique des autres bits et garde de lecture doivent être traitées à T07. Ne pas annoncer que zéro prouve un test exécuté avec succès, ni que l'acquittement suffit. Cette nouvelle attribution est un contrôle d'intégrité mémoire, non la preuve d'un autotest global de toutes les fonctions ECU.

### 3. Classement final des services déclarés

Référence table générale T01-A : onze services communs, plus 13/14 sur les deux variantes Jatco. Le classement s'appuie sur les acquisitions déjà mises en œuvre et les preuves de firmware antérieures ; aucune nouvelle commande à émettre.

| Service | Masque table | Classe de fonction | Preuve / limites |
|---|---|---|---|
| 82 | 01 | Arrêt communication | Comparaison 82 sur neuf BIN, classe 5 sur chemin autorisé ; ADJMP002 10C898–10C8B6, 10CD26 : branche classe 5 vers état 14, XF3 kp_active_sesn_sv (attente de transmission réponse arrêt communications). Pas test moteur. |
| 3E | 07 | Maintien de communication | Code existant mems2jprotocol.h ligne 2385, 3E/7E ; pas de test actif démontré. |
| 21 | 07 | Lecture d'identifiants / mesures et états | T01-D, rapport 36 et décodeur existant ; lecture de résultats possibles, pas ordre de lancement. |
| 23 | 04 | Lecture mémoire | Lots de lecture RAM, ex. 135 ; code existant lignes 643 et 2487 ; branche 23 confirmée dans neuf BIN. Pas une écriture RAM. |
| 30 | 04 | Forçage / réglage de sorties | T01-A/B ; rapports 44/49/50, lots 132–154 ; formats utiles discrets 3, à mot 5, libération et variantes documentées. |
| 31 | 06 | Lancement de routine, réglages et réinitialisations | T01-A à G ; sous-masques 04/06 ; 234 entrées comprenant deux refus. |
| 32 | 04 | Arrêt de routines C3/C4 | T01-A/B, rapport 44 ; contenu utile SID + sélecteur ; pas arrêt général. T11. |
| 33 | 04 | Lecture de résultat / statut | T01-B/C/D ; huit sélecteurs et formats de réponse, contenu utile SID + sélecteur ; garde et fraîcheur à qualifier. |
| 10 | 07 | Gestion de session | Lot 49/127 ; code existant ligne 2361. |
| 20 | 06 | Sortie de session étendue, libération globale indirecte | Lot 127, distinct d'un arrêt individuel. |
| 27 | 07 | Contrôle d'accès diagnostic | Code existant 2367–2377 ; pas test moteur, pas de contournement. |
| 13/14 | 07/06 | Relais diagnostic Jatco | T01-E ; fonction détaillée à qualifier séparément, aucune disponibilité physique déclarée. |

Le tableau recouvre l'union des 13 SID déclarés (sentinelle 7F exclue). Les preuves 82/23 du présent balayage : ADJMP002 10C898/10BB2C, ADJMP003 10C9A0/10BC34, KMJ7P003 10DC10/10CEA4, KMJ7V001 10E60A/10D048, KSJ3P008 10CE34/10C0A4, KSJ3P010 10CE4E/10C0E2, KSJBI009 10CA52/10BCE6, KSJBP005 10CA2C/10BCC0, KSJBP007 10CA52/10BCE6. Ce recensement ne prétend pas exclure des services non déclarés dans d'autres variantes inconnues, ni démontrer tous les chemins indirects de diagnostic. Aucun bridage par firmware.

### 4. Clôture T01 et transmission des limites

Les critères documentaires d'inventaire sont remplis sur le corpus : sélecteurs et variantes, pointeurs, masques, formats utiles de demande, formats de résultat 33, refus et doublons identifiés (D2/DA résultat commun, D4 incluant ce mot). Les 234 entrées 31 sont classées : 124 avec paramètres repérés, 108 sans paramètre supplémentaire dans les corps et appels directs examinés, deux refus. Les longueurs strictes acceptées/rejetées, les contraintes transitives des automates, la fonction détaillée des sélecteurs non attribués, les effets physiques et arrêts sûrs ne sont pas déclarés démontrés. Ils restent aux étapes T02–T11. T01 cochée pour cet inventaire, pas pour l'intégration ni la validation physique. T02 devient courante ; la piste C8 est conservée à T07, sans changer l'ordre demandé. Aucun changement de programme, DLL, affichage, test ou workflow ; aucune commande ECU, compilation ou run. Validation matérielle non réalisée.


## T02-A — Remontée du chemin de déclenchement direct du test de ralenti (07/12/2026)

AGENTS.md, REGISTRE.md, plan T01-A à G, lots 101, 102 et 133 relus. Sources primaires : neuf BIN, neuf références de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/` ; sept XF3 et ASM ADJMP002 effectivement consultés dans ce lot. Les écritures directes des phases et les lectures du lot 102 sont acquises et ne sont pas recomptées comme nouvelles fonctions.

### 1. Nouvelle preuve : deux modes de contrôle sélectionnés par calibration

| ROM | Entrée de la fonction de contrôle | Mot relatif à A5 | Appel du répartiteur phase 0–5 | Unique appel direct de la fonction |
|---|---|---|---|---|
| ADJMP002 | 10881E | 018C | 10882C | 10A416 |
| ADJMP003 | 10881E | 018C | 10882C | 10A416 |
| KMJ7P003 | 109B96 | 01A8 | 109BA4 | 10B78E |
| KMJ7V001 | 109D78 | 01B0 | 109D86 | 10B970 |
| KSJ3P008 | 108DA0 | 01A6 | 108DAE | 10A98A |
| KSJ3P010 | 108DD4 | 01A2 | 108DE2 | 10A9CC |
| KSJBI009 | 1089D8 | 018E | 1089E6 | 10A5D0 |
| KSJBP005 | 1089B2 | 018E | 1089C0 | 10A5AA |
| KSJBP007 | 1089D8 | 018E | 1089E6 | 10A5D0 |

Les neuf corps de 34 octets ont la même séquence 302D [déplacement] 0C40 0000 670E 6100 02A0 6100 0012 6100 01DC 6008 6100 02FC 6100 02C0 4E75. Les sept XF3 nomment le mot de calibration id_spd_fluct_if_0 (section TUNE CONSTANT INDEX, SW). Les deux KSJ3 sont homologues ; aucune calibration active MM2 ni valeur réelle lue. Ne pas déduire une valeur active de la plage de définition 0–255.

ADJMP002 : si le mot est non nul, 108828 appelle 108ACA (sélection de la condition d'offset), 10882C appelle 108840 (dispatch phase 0–5), 108830 appelle 108A0E (traitement du résultat). Si le mot vaut zéro, 108836 appelle 108B34 (autre automate à trois états), puis 10883A appelle 108AFC (comparaison des deux mesures RAM 02C6 et 02C8 aux quatre mots de calibration 0184/0186/0188/018A, pose du même signal de réussite 057B.7 si conditions remplies). Il ne s'agit pas de deux commandes PC démontrées : deux chemins internes distincts existent. En particulier, une phase id_ctrl_test_sv à zéro ne démontre pas à elle seule une absence de contrôle du ralenti. La seconde voie et les valeurs actives seront qualifiées séparément avant toute interprétation de résultat.

### 2. Remontée de la chaîne d'appel sur neuf BIN

Recherche sur l'ensemble des BIN, alignement à deux octets, résolution BSR/BRA court, mot et long depuis PC+2 pour les quatre premiers niveaux ; recherche également des mots longs égaux aux adresses cibles. Pour les deux niveaux supérieurs, recherche BSR/BRA mot/long et JSR/JMP absolu long, et pointeurs absolus 32 bits. Aucun autre site de référence explicite trouvé pour les entrées listées ci-dessous. Les adresses de branche intermédiaire et la table de dispatch interne ne sont pas des entrées diagnostiques.

| ROM | Appel du dispatch de contrôle (entrée) | Appel de l'enveloppe (entrée) | Dispatch supérieur | Appel du dispatch supérieur | Appel de la routine englobante |
|---|---|---|---|---|---|
| ADJMP002/003 | 10A2AE (10A2B4) | 10A974 (10A29C) | 10A740 | 109CB2 | 10D79C / 10D8A4 |
| KMJ7P003 | 10B626 (10B62C) | 10BCEC (10B614) | 10BAB8 | 10B02A | 10EB14 |
| KMJ7V001 | 10B808 (10B80E) | 10BECE (10B7F6) | 10BC9A | 10B20C | 10F5D0 |
| KSJ3P008 | 10A822 (10A828) | 10AEE8 (10A810) | 10ACB4 | 10A234 | 10DEA4 |
| KSJ3P010 | 10A864 (10A86A) | 10AF2A (10A852) | 10ACF6 | 10A268 | 10DD4C |
| KSJBI009 | 10A468 (10A46E) | 10AB2E (10A456) | 10A8FA | 109E6C | 10D950 |
| KSJBP005 | 10A442 (10A448) | 10AB08 (10A430) | 10A8D4 | 109E46 | 10D92A |
| KSJBP007 | 10A468 (10A46E) | 10AB2E (10A456) | 10A8FA | 109E6C | 10D950 |

Exemple intégral ADJMP002 : 10D77E (suite d'appels de tâches, appelée à 103DEA) -> 10D79C/109C88 -> 109CB2/10A740 (dispatch six états) -> 10A974/10A29C -> 10A2AE/10A2B4 (dispatch cinq états) -> 10A416/10881E -> 10882C/108840 (dispatch six phases, branche de calibration non nulle). Les signatures des enveloppes sont homologues sur les neuf BIN. Cette remontée complète le constat d'un seul appel direct déjà inscrit à l'ouverture du chantier ; le progrès est la localisation de ses parents et du choix de mode, non un nouveau comptage des phases.

L'enveloppe 10A29C appelle 10A420 (conditions du lot 101) avant le dispatch. ADJMP002 10A394–10A3A8 : le bit conditions 0570.0 doit être posé pour passer de l'état 3 à 4 et appeler le contrôle ; le chemin 10A3B8–10A416 réinitialise la phase si demande de régulation, signal de réussite ou perte des conditions, selon branche. Les séquences homologues sont présentes sur les neuf BIN (garde dans la fenêtre appel-82 hex jusqu'à appel+8). Il s'agit d'une transition interne, pas d'une commande dédiée.

### 3. Limites et prochaine recherche T02-B

La chaîne connue appartient à la stratégie de régulation. Aucun appel explicite depuis les gestionnaires 30/31/32/33 vers ces entrées n'a été retrouvé par les recherches de références indiquées. Cela ne constitue pas une preuve d'absence de commande : sauts calculés, adresses construites autrement, accès indirects aux états et drapeaux et réinitialisations générales doivent être examinés. Ne pas traiter B5, C5/C6 ou C9 comme une commande de test direct sans preuve. T02-B : comparer les corps diagnostiques et sous-routines candidates aux destinations de phase, états parents, signal de conditions et sélection de mode ; qualifier les écritures indirectes pertinentes, puis seulement clôturer T02 avec les limites. B5 et le redéclenchement indirect restent à T03. Aucune commande réelle, modification de programme, DLL, affichage, test ou workflow, compilation ou run. Validation matérielle non réalisée.


## T02-B — Audit des écritures des états du ralenti et clôture documentaire (07/12/2026)

AGENTS.md, REGISTRE.md, T01-A à G, T02-A, acquis 101/102/122/133 consultés. Sources primaires : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 ; sept XF3 du même répertoire. Objectif : distinguer une demande directe du test d'une action sur la régulation ou d'un reset général. Pas d'envoi ECU.

### 1. Trois états supplémentaires dans la chaîne du lot T02-A

Les sept XF3 définissent id_spd_fluct_sv (0 inactif, 1 recherche du maximum, 2 recherche du minimum), id_idle_run_sv (0 inactif, 1 régulation avec rampe de consigne, 2 consigne finale, 3 attente du prochain ralenti possible, 4 attente du résultat du test) et id_crank_run_sv (0 inactif, 1 moteur non démarré, 2 attente ralenti accéléré, 3 maintien ralenti accéléré, 4 conditions de régulation fermée, 5 contact coupé). Les deux KSJ3 sans XF3 sont attribuées par séquences homologues, pas par symbole indépendant. Le mode alternatif de T02-A utilise id_spd_fluct_sv, distinct de la phase id_ctrl_test_sv.

| ROM | Phase principale | Fluctuations | Etat ralenti | Etat démarrage/ralenti accéléré | Conditions (bit) | Réussite (bit) |
|---|---|---|---|---|---|---|
| ADJMP002 | 04ED | 04EE | 04FB | 04FC | 0570.0 | 057B.7 |
| ADJMP003 | 04F7 | 04F8 | 0505 | 0506 | 057A.0 | 0585.7 |
| KMJ7P003 | 05B6 | 05B7 | 05C4 | 05C5 | 0644.7 | 0650.7 |
| KMJ7V001 | 05BC | 05BD | 05CA | 05CB | 064C.7 | 0659.0 |
| KSJ3P008 | 0510 | 0511 | 051E | 051F | 0594.1 | 05A0.1 |
| KSJ3P010 | 050E | 050F | 051C | 051D | 0592.1 | 059E.1 |
| KSJBI009 | 0551 | 0552 | 055F | 0560 | 05D4.1 | 05E0.1 |
| KSJBP005 | 04FD | 04FE | 050B | 050C | 0580.1 | 058C.1 |
| KSJBP007 | 04FD | 04FE | 050B | 050C | 0580.1 | 058C.1 |

### 2. Balayage des écritures directes, y compris les zones en données

Décodage des neuf BIN base64, base ROM 100000, recherche alignée à deux octets sur la totalité des images. Pour conditions/réussite, motifs BSET/BCLR immédiats absolus courts et longs (08F8/08B8/08F9/08B9) et vérification des autres formes immédiates 0878/0879 recherchées. Sélection sur adresse ET indice de bit exact. Pour les quatre états, MOVE.B immédiat et CLR.B absolus courts/longs (11FC/13FC/4238/4239). Chaque ROM présente exactement 2/4/12/7/10/13 correspondances respectivement, soit 48 par ROM, 432 en tout. Les 18 sites par ROM conditions/réussite/phase étaient acquis 101/102 ; 30 sites supplémentaires par ROM (270) relèvent des trois autres états. Ne pas recompter les 162 correspondances acquises comme nouvelles découvertes.

| ROM | Fluctuations : premier / dernier site (7) | Etat ralenti : premier / dernier (10) | Etat démarrage : premier / dernier (13) |
|---|---|---|---|
| ADJMP002/003 | 108B70 / 10A940 | 10A2F0 / 10A922 | 10A784 / 10A98E |
| KMJ7P003 | 109EE8 / 10BCB8 | 10B668 / 10BC9A | 10BAFC / 10BD06 |
| KMJ7V001 | 10A0CA / 10BE9A | 10B84A / 10BE7C | 10BCDE / 10BEE8 |
| KSJ3P008 | 1090F2 / 10AEB4 | 10A864 / 10AE96 | 10ACF8 / 10AF02 |
| KSJ3P010 | 109126 / 10AEF6 | 10A8A6 / 10AED8 | 10AD3A / 10AF44 |
| KSJBI009 | 108D2A / 10AAFA | 10A4AA / 10AADC | 10A93E / 10AB48 |
| KSJBP005 | 108D04 / 10AAD4 | 10A484 / 10AAB6 | 10A918 / 10AB22 |
| KSJBP007 | 108D2A / 10AAFA | 10A4AA / 10AADC | 10A93E / 10AB48 |

Exemple reproductible ADJMP002 :
- fluctuations 108B70=1, 108B92=1, 108BDA=2, 108BFC=2, 108C26=1, 10A8EE=0, 10A940=0 ;
- état ralenti 10A2F0=1, 10A318=3, 10A334=2, 10A360=3, 10A38C=1, 10A3A2=4, 10A3E6=1, 10A40A=3, 10A8D0=0, 10A922=0 ;
- état démarrage 10A784=1, 10A7A0=5, 10A7C8=2, 10A7FA=3, 10A820=4, 10A846=5, 10A864=1, 10A88C=5, 10A89E=4, 10A8BA=1, 10A90E=1, 10A96C=5, 10A98E=1.

Les six ensembles de sites appartiennent à la chaîne de contrôle interne identifiée à T02-A ou aux routines de calcul de ses conditions/résultats. Aucun site de ces formes directes ne correspond à une entrée de lancement diagnostique dans les tables T01-B. Recherche complémentaire des MOVE.B/W/L vers destination absolue courte/longue dont l'intervalle de destination recouvre les quatre octets d'état (décodage de la taille et des modes source usuels, extension indexée simple), hors MOVE.B immédiats déjà comptés : aucun nouveau candidat dans les neuf BIN. Cette recherche de motifs ne constitue pas un désassemblage complet de tous les modes 68k, ni une preuve d'absence d'une écriture calculée, d'une écriture par autre instruction ou d'une initialisation RAM générale.

### 3. Confrontation aux gestionnaires diagnostiques et à la réinitialisation

Balayage complémentaire depuis les pointeurs des routines 31 de T01-B, et entrées 32 à tables incluses lorsqu'extraites dans la matrice, jusqu'au premier RTS ou pointeur suivant/650 octets ; D5 direct KMJ7V001 résolu vers 101EF6. Recherche des opérandes contenant les adresses de phase, états et deux octets de drapeaux. Aucun opérande brut correspondant aux quatre états repéré dans les corps ainsi examinés. Les correspondances de drapeaux ne portent pas sur les bits du test. Exemples ADJMP002 : C3 écrit 0570.5 (11219A), CC/ CD/D2/D4/D9/DA modifient 0570.7, D6/D7 modifient 057B.6, mais conditions=0570.0 et réussite=057B.7. Les XF3 distinguent notamment les bits d'accès EEPROM et de désactivation carburant du bit de conditions. KMJ7V001 : 0659.4 utilisé pour refus (exemple C2 10ED60), réussite=0659.0. Les écritures exactes de bits du paragraphe 2 excluent ces confusions sur les neuf ROM. Le balayage borné des corps ne couvre pas toutes les branches ni tous les appels transitifs, et ne doit pas servir de preuve absolue d'inexistence d'un service.

C9 : réutilisation de la preuve du lot 122 (copie de page, 44/46 octets selon ROM). Comparaison des intervalles de copie aux six adresses ci-dessus : 0 intersection sur neuf ROM. Exemple ADJMP002, copie 0588–05B3 : hors 04ED/04EE/04FB/04FC/0570/057B. Les deux signaux C9 ne sont pas un ordre direct de changement de phase. La réinitialisation peut modifier la consigne de régime, l'avance, la position apprise et d'autres variables ; son effet indirect sur le test reste possible mais non démontré. Ne pas utiliser C9 comme substitut au test de ralenti.

### 4. Clôture bornée de T02 et passage à T03

T02 est clôturée au sens de son critère documentaire : aucune commande dédiée démontrée dans le corpus ; limites précises enregistrées (références d'appel direct T02-A, deux voies de contrôle, six cibles d'écriture, recoupement des gestionnaires candidats et de C9). La clôture est une conclusion négative bornée, pas la preuve mathématique qu'aucune commande de ce type ne peut exister. Les accès indirects non résolus, éventuels déclenchements par modification des conditions, réarmement et effets de B5, C5/C6 et C9 sont le périmètre de T03 ; ne pas répéter le balayage direct sans nouvelle preuve. Les valeurs de calibration actives et les observations sur véhicule restent à acquérir. Aucune commande nouvelle à intégrer ni à envoyer. Aucun changement de programme, DLL, affichage, test ou workflow, compilation, run ou validation matérielle. Aucun bridage par firmware.


## T03-A — B5 : interruption, possibilité de réarmement et garde bloquant la libération individuelle (07/12/2026)

AGENTS.md, REGISTRE.md, plan T01/T02 et acquis rapports 47/49/52, lots 85/133 consultés. Sources primaires : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`, ASM ADJMP002/KMJ7V001/KSJ3P008, XF3 ADJMP002 et preuves des sept XF3 de T02. Aucun envoi ECU. B5 est une commande de forçage d'autorisation de régulation, pas une commande dédiée de lancement.

### 1. Nouvelle preuve déterminante : garde d'abandon avant toutes les modifications du forçage B5

| ROM | Entrée B5 / garde | Abandon RAM.bit | Erreur RAM.bit | Organisation |
|---|---|---|---|---|
| ADJMP002 | 111CD8 | 057E.5 | 057C.3 | Routine à table |
| ADJMP003 | 111DCA | 0588.5 | 0586.3 | Routine à table |
| KMJ7P003 | 113126 | 0653.5 | 0651.3 | Routine à table |
| KMJ7V001 | 10F204 | 065B.6 | 0659.4 | Garde appelée avant traitement commun |
| KSJ3P008 | 10DAD8 | 05A2.7 | 05A0.5 | Garde appelée avant traitement commun |
| KSJ3P010 | 11249C | 05A0.7 | 059E.5 | Routine à table |
| KSJBI009 | 112084 | 05E2.7 | 05E0.5 | Routine à table |
| KSJBP005 | 11203C | 058E.7 | 058C.5 | Routine à table |
| KSJBP007 | 11209A | 058E.7 | 058C.5 | Routine à table |

Pointeurs B5/15 extraits de T01-B (sept tables) et appels directs des deux répartiteurs. Les sept BIN à table commencent par BTST absolu court de l'abandon, BEQ +0A, BSET absolu long du bit d'erreur, BRA +4A vers RTS ; ce contrôle précède la comparaison de la valeur. ADJMP002 : 111CD8–111CE8 = 0838 0005 057E 670A 08F9 0003 0000057C 604A ; branche erreur cible 111D34 RTS. Puis 111CEA compare FF, 111D06 compare F0, 111D22–111D32 traite la libération. Les modifications portent sur valeur et masque du forçage, respectivement longs 0234/0230, selon l'indice de B5 (bit 5 dans les octets 0235/0231). Sur les deux ROM directes, le contrôle B5 n'est pas conditionné à FF (contrairement à celui B6) : KMJ7V001 10DD9A–10DDA0 appelle 10F204, puis 10DDA6 teste le bit d'erreur 0659.4 et branche vers sortie avant mise à jour des masques ; KSJ3P008 10C7A6–10C7AC appelle 10DAD8 puis 10C7B2 teste 05A0.5 et sort avant 10C7C0. Les branches communes de valeurs sont celles déjà établies aux rapports 47/49.

**Conséquence : lorsque l'abandon est actif, B5 est refusé pour ON, OFF et libération 00 sur les neuf firmwares.** Il ne faut donc pas supposer qu'une libération individuelle B5 réussira après un OFF ayant lui-même provoqué l'abandon. L'effet de ce refus sur la temporisation de forçage et la confirmation de libération doit être qualifié ; ne pas répéter des commandes ni prolonger le forçage automatiquement. La libération globale par échéance/session est une voie distincte déjà documentée (rapports 47–52, lot 127) mais son effet final sur l'état du ralenti reste à qualifier à T03-B, avec les protections ECU intactes.

### 2. Chaîne aval B5 et états du test

Comparaison des neuf BIN depuis les trois BTST B5 connus du lot 133 et la routine de conditions (T02-A). Les mêmes embranchements relatifs sont présents dans les neuf fenêtres, avec adresses RAM, bits des indicateurs et offsets de calibration adaptés. Les producteurs antérieurs ne sont pas recomptés.

| ROM | Masque.valeur B5 (octets, bit 5) | B5 -> abandon | Demande : premier / troisième test B5 | Conditions : entrée | Etat 4 : perte de conditions -> phase 0 |
|---|---|---|---|---|---|
| ADJMP002/003 | 0231/0235 | 10A61A | 10A66C / 10A6DE | 10A420 | 10A3FA |
| KMJ7P003 | 02B1/02B5 | 10B992 | 10B9E4 / 10BA56 | 10B798 | 10B772 |
| KMJ7V001 | 02AD/02B1 | 10BB74 | 10BBC6 / 10BC38 | 10B97A | 10B954 |
| KSJ3P008 | 0241/0245 | 10AB8E | 10ABE0 / 10AC52 | 10A994 | 10A96E |
| KSJ3P010 | 0249/024D | 10ABD0 | 10AC22 / 10AC94 | 10A9D6 | 10A9B0 |
| KSJBI009 | 0291/0295 | 10A7D4 | 10A826 / 10A898 | 10A5DA | 10A5B4 |
| KSJBP005 | 023D/0241 | 10A7AE | 10A800 / 10A872 | 10A5B4 | 10A58E |
| KSJBP007 | 023D/0241 | 10A7D4 | 10A826 / 10A898 | 10A5DA | 10A5B4 |

ADJMP002, exemple complet (autres ROM homologues) :
- 10A61A–10A62C : si masque actif et valeur OFF, branche vers 10A664, BSET abandon ; si masque inactif ou ON, les conditions naturelles et compteur restent applicables.
- 10A420–10A466 : efface d'abord id_ctest_conditions ; le repose seulement si ign_idle_ramp_end actif, abandon inactif, position de pas à pas précédente égale à la position actuelle, et conditions de boîte compatibles. XF3 : 032E id_old_step_posn, 0306 id_actual_step_posn, 0578.0 ign_idle_ramp_end. 10A718 copie la position actuelle vers la précédente dans le chemin d'attente. Il ne faut pas substituer une valeur arbitraire à la mesure.
- 10A66C–10A680 : masque actif et valeur OFF -> 10A710 BCLR id_control_req_status ; abandon actif conduit également à cette branche (10A684–10A68A).
- 10A6DE–10A6F0 : si masque et valeur ON et que les branches précédentes sont satisfaites, 10A708 BSET id_control_req_status. ON n'annule ni les gardes amont ni le chemin d'abandon. La demande peut également être posée pour d'autres conditions naturelles ; ce bit n'est pas un ordre de test dédié.
- Dispatch état de ralenti : 10A2FE/10A34E si état 1/2 et abandon actif -> état 3, effacement du drapeau de régulation ; 10A3B8–10A410 si état 4, demande/conditions/réussite déterminent la sortie. En particulier, OFF effectivement pris en compte, demande et conditions effacées, sans signal de réussite concurrent, conduit à 10A3FA : phase id_ctrl_test_sv=0, effacement indicateur de test, état parent=3. La sous-routine 10A720 efface uniquement le mot 0340 (pas id_spd_fluct_sv). Si le signal de réussite est déjà présent, le chemin 10A3CC peut ramener en régulation (état 1) avant nouvelle évaluation. L'OFF ne garantit donc pas un nouvel essai terminé.
- En état 3, 10A37A teste d'abord la demande de régulation ; si posée, 10A382–10A392 -> état 1, sans lancement du test. Sinon, 10A394–10A3A8 teste id_ctest_conditions ; si vrai, état 4 puis appel de 10881E. Ainsi un ON forcé peut au contraire éviter le test. Après retrait effectif du masque OFF et disparition de l'abandon, une nouvelle entrée dans le test est possible uniquement si la demande directe reste basse et les conditions du test sont réunies.
- Mode de fluctuations : ni 10A3FA ni 10A3CC ni 10A720 n'effacent id_spd_fluct_sv (04EE). Ses deux réinitialisations directes à 10A8EE/10A940 sont liées aux états supérieurs (T02-B), non à cette transition B5. Ne pas considérer le mode alternatif comme réarmé par un OFF accepté.

### 3. Temporisations et seuils encore ouverts

Le délai d'abandon après ouverture du papillon (id_ctrl_thrt_delay, ADJMP002 a5+0204, unité tdcs) est indépendant de la durée du forçage (rapports 47/52). Les temporisations des phases du test (id_ctest_base_time et id_ctest_dif_time, unité 10 ms selon XF3) sont également indépendantes. Les valeurs actives ne sont pas présentes dans les images de code de l'archive selon les preuves précédentes d'adressage de calibration ; les définitions XF3 ne sont pas des valeurs mesurées. Aucun délai fixe de relance ou seuil de décision inventé. La voie de retour normal doit être confirmée à T03-B : effet de l'expiration/libération globale sur masque B5, abandon et état parent, puis distinction des corrections C5/C6 et C9. Pas de séquence OFF/ON proposée comme test prêt à intégrer : refus de libération individuelle identifié 9/9, durée réelle inconnue, second mode non réarmé par ce chemin. T03 reste ouverte. Aucune modification du programme, DLL, affichage, test ou workflow, compilation, run ou commande réelle. Validation matérielle non réalisée.


## T03-B — Libération B5, comparaison C5/C6 et paramètres du test (07/12/2026)

AGENTS.md, REGISTRE.md, T03-A, acquis 47/49/51/52/85/122/127/133 consultés. Sources : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, ASM/XF3 ADJMP002. Les voies de cancellation et la base nominale de temps des rapports antérieurs sont réutilisées, pas recomptées.

### 1. Le nettoyage global libère effectivement B5 au niveau du masque (9/9)

Le bit 5 de l'octet base masque+1 (indice 15 hex) appartient au long effacé lors de la libération globale, sur les neuf ROM. Les deux causes (échéance, cancellation de session) convergent vers ce même effacement. Comparaison des BIN depuis les adresses du lot 127, résolution des BSR longs et vérification de CLR.L absolu court 42B8.

| ROM | Test compteur <=0 | Appel sur expiration / cancellation, ou effacement direct commun | Adresse du CLR.L / long RAM effacé | Offset A5 du délai |
|---|---|---|---|---|
| ADJMP002 | 10C4E4 | 10C4EC / 10C512 | 112498 / 0230 | 022E |
| ADJMP003 | 10C5EC | 10C5F4 / 10C61A | 11258A / 0230 | 0234 |
| KMJ7P003 | 10D85C | 10D864 / 10D88A | 113A12 / 02B0 | 0256 |
| KMJ7V001 | 10E05E | commun direct | 10E07E / 02AC | 025C |
| KSJ3P008 | 10CA74 | commun direct | 10CA94 / 0240 | 0246 |
| KSJ3P010 | 10CA9A | 10CAA2 / 10CAC8 | 112C5C / 0248 | 0244 |
| KSJBI009 | 10C69E | 10C6A6 / 10C6CC | 112844 / 0290 | 0230 |
| KSJBP005 | 10C678 | 10C680 / 10C6A6 | 1127FC / 023C | 0230 |
| KSJBP007 | 10C69E | 10C6A6 / 10C6CC | 11285A / 023C | 0230 |

Exemple ADJMP002 : 112498 = 42B8 0230 6100 AEC6 6100 AED0 4E75. Le long de valeur n'a pas besoin d'être effacé pour retirer le forçage, puisque les trois consommateurs B5 testent d'abord le masque. Après effacement du masque, les branches naturelles de 10A5E8 et 10A66C reprennent leur rôle ; l'abandon ne s'efface que lorsque les conditions naturelles et le compteur le permettent. L'entrée en état 4 dépend ensuite de la demande de régulation basse, des conditions réunies, de l'état de la stratégie supérieure, et du mode choisi (T02-A/B, T03-A). Ce n'est pas une garantie de répétition réussie ni de retour instantané au régime cible.

Attention : l'automate traite le réarmement avant expiration/cancellation (exemple 10C4C2–10C4E2 puis 10C4E4–10C518). Le service 30 peut poser ce signal avant le refus propre à B5 (ADJMP002 10C2BC avant JSR 10C2D8 ; deux variantes directes, acquis 52). Par conséquent une répétition de commandes B5 refusées peut prolonger le forçage global. Ne pas automatiser ces répétitions. La sortie de session affecte l'ensemble des forçages ; elle ne remplace pas un arrêt individuel et son ACK ne prouve pas l'effacement effectif. Aucun ordre réel proposé sur cette seule preuve.

### 2. C5 et C6 : comparaison complète des producteurs et consommateurs directs

Les deux corps de 54 octets par ROM ont une séquence homologue : assemblage de deux octets de demande en mot, comparaison aux deux limites signées de calibration, écriture RAM sur chemin autorisé, positionnement d'une demande de mise à jour des données non volatiles (bit 1 du même octet que le second signal C9 du lot 122) ; sinon positionnement du bit d'erreur. Le contrôle 9/9 confirme une addition en aval à chaque destination. Les plages effectives restent propres à la calibration, ne pas utiliser les maxima XF3 comme seuils actifs.

| ROM | C5 écriture / RAM / addition | C6 écriture / RAM / addition | Bornes C5 (A5+) | Bornes C6 (A5+) |
|---|---|---|---|---|
| ADJMP002 | 1121C0 / 05A6 / 10ADA8 | 1121F6 / 059E / 109880 | 023A/023C | 023E/0240 |
| ADJMP003 | 1122B2 / 05AE / 10ADAE | 1122E8 / 05A6 / 109880 | 0240/0242 | 0244/0246 |
| KMJ7P003 | 11373A / 067A / 10C120 | 113770 / 0672 / 10ABF8 | 0262/0264 | 0266/0268 |
| KMJ7V001 | 10EDB6 / 0682 / 10C302 | 10EDEC / 067A / 10ADDA | 026A/026C | 026E/0270 |
| KSJ3P008 | 112958 / 05CA / 10B31C | 11298E / 05C2 / 109E02 | 0252/0254 | 0256/0258 |
| KSJ3P010 | 112984 / 05C6 / 10B35E | 1129BA / 05BE / 109E36 | 0250/0252 | 0254/0256 |
| KSJBI009 | 11256C / 060A / 10AF62 | 1125A2 / 0602 / 109A3A | 023C/023E | 0240/0242 |
| KSJBP005 | 112524 / 05B6 / 10AF3C | 11255A / 05AE / 109A14 | 023C/023E | 0240/0242 |
| KSJBP007 | 112582 / 05B6 / 10AF62 | 1125B8 / 05AE / 109A3A | 023C/023E | 0240/0242 |

ADJMP002, C5 1121A2–1121D6, C6 1121D8–11220C : 322D [borne haute] 342D [borne basse] B240 6C12 B440 6F0E 31C0 [destination] 08F9 0001 0000021D 6008 08F9 0003 0000057C 4E75. Comparaisons CMP.W D0,D1 puis CMP.W D0,D2 : rejet si D0 dépasse strictement la première borne ou est strictement sous la seconde. XF3 dg_ign_ofst (0,1°) et dg_eng_spd_sp_ofst (1 tr/min). C5 : 10AD84–10ADC0 ajoute la correction à la valeur de base d'allumage sous condition de pression, avec autre branche qui rétablit la base. C6 : 10987C–109880 ajoute la correction au régime de base avant les contributions de charge. Les signatures d'addition D278/D078 à ces RAM sont retrouvées 9/9. Aucun des deux corps ne lance ni ne réinitialise directement un automate de test. Un effet indirect sur le régime reste possible ; ce ne sont pas des commandes de perturbation temporaire garanties. Les corrections demandent une mise à jour de la page non volatile (persistance matérielle non testée), ce qui les distingue d'un forçage B5 temporisé. Le test interne utilise ses propres offsets de calibration et son mot temporaire 0340 sur ADJMP002 (108AA2–108AC8), distinct de 05A6. C9 réinitialise également les corrections apprises, mais pas directement les états du test (T02-B, lot 122) ; ne pas en faire un substitut au test de ralenti.

### 3. Paramètres des deux modes : adresses actives non assimilables aux valeurs

Balayage des neuf BIN, depuis l'entrée du test T02-A jusqu'à +044A : 23 occurrences homologues de chargement/addition/soustraction des offsets A5 retenus. Les deux KSJ3 sont identifiées par homologie. Tableau des mots relatifs à A5, en hexadécimal. Les deux premières durées sont des unités nominales de 10 ms (sept XF3), le compteur de tentatives est un nombre, les limites d'écart sont en tr/min. Aucune valeur active déduite des noms ou des plages.

| ROM | Durée base / différence | Compteur activation offset | Limites écart min/max | Mode fluctuations : seuil de variation | Quatre seuils du résultat alternatif |
|---|---|---|---|---|---|
| ADJMP002/003 | 0176/0178 | 0174 | 0180/0182 | 0170 | 0184/0186/0188/018A |
| KMJ7P003 | 0192/0194 | 0190 | 019C/019E | 018C | 01A0/01A2/01A4/01A6 |
| KMJ7V001 | 019A/019C | 0198 | 01A4/01A6 | 0194 | 01A8/01AA/01AC/01AE |
| KSJ3P008 | 0190/0192 | 018E | 019A/019C | 018A | 019E/01A0/01A2/01A4 |
| KSJ3P010 | 018C/018E | 018A | 0196/0198 | 0186 | 019A/019C/019E/01A0 |
| KSJBI009 | 0178/017A | 0176 | 0182/0184 | 0172 | 0186/0188/018A/018C |
| KSJBP005/007 | 0178/017A | 0176 | 0182/0184 | 0172 | 0186/0188/018A/018C |

Exemple ADJMP002 : phase principale charge durée base à 10887E/1088B0/108938/108998 et durée différence à 1088D6/108960 ; 10889A lit le compteur de tentatives avant passage au chemin avec offset. La comparaison min/max de 108A1C–108A38 est inclusive (acquis 101). Mode alternatif 108B7A–108C66 : recherche des extrema du régime, seuil de franchissement depuis A5+0170, enregistrement de l'écart de régime et de deux durées en tours (compteur croissant 0186, octet d'état 020F=3 selon XF3). 108AFC–108B32 valide si le signal de nouvelle mesure 056C.0 est actif et les deux mesures RAM 02C6/02C8 sont chacune entre leurs deux limites inclusives. Pas de preuve qu'une nouvelle entrée dans ce mode remet à zéro ses extrema si son état n'est pas inactif (T03-A). Les modes ne doivent pas être confondus : temps en ms dans le principal, tours moteur dans l'alternatif.

Le listing récursif complet de l'archive primaire (1707 chemins, truncated=false) ne contient aucun .mm2 ; le dossier Rover MEMS 2J contient les neuf BIN, neuf ASM, sept XF3 et index.html. Les bases A5 et emplacements de forçage hors images sont déjà documentés aux rapports 47/52 pour huit variantes ; KSJ3P010 offset délai 0244 repéré ici, adresse effective encore à vérifier. Pas de valeur de calibration active accessible dans le corpus consulté. Le délai et les limites physiques ne sont donc pas chiffrés. T03 reste ouverte : confirmer les sources possibles de calibration, vérifier les temporisateurs et la fraîcheur du résultat alternatif, puis établir les limites finales d'une éventuelle répétition et d'une validation sur véhicule. Aucune modification du programme, DLL, affichage, tests ou workflow. Aucune commande réelle, compilation, run ou validation matérielle.


## T03-C — Compteurs des deux modes, fraîcheur des résultats et accès aux calibrations (07/12/2026)

AGENTS.md, REGISTRE.md, T02-A/B, T03-A/B, rapports 47/52 et lots 87/101/102/137/140/150 consultés. Sources primaires : neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, sept XF3, ASM ADJMP002 et KMJ7V001. Les lots antérieurs sur les temporisations du forçage et sur la lecture de la calibration active sont réutilisés ; ne pas les recompter. Rectification d'antériorité : KSJ3P010 offset 0244 et adresse indicative 116E44 déjà établis au lot 140, non nouveaux à T03-B.

### 1. Deux compteurs, deux bases d'événements

Les neuf BIN ont été examinés aux entrées T02-A, à +60 et +344 hex : chargement du compteur principal avec MOVE.W depuis A5, CLR.B de l'octet de commande, écriture du mot, MOVE.B #1 ; dans la voie alternative, CLR.B de la commande, CLR.W du compteur, MOVE.B #3. Les sept XF3 nomment id_ctrl_test_timer (10 ms par unité) et id_spd_fluct_ctr (tours). Les deux KSJ3 sont des homologues binaires, non des symboles indépendants.

| ROM | Principal : compteur / commande | Alternatif : compteur / commande | Appel groupe nominal 10 ms | Appels groupe tours | Routine commune |
|---|---|---|---|---|---|
| ADJMP002/003 | 013C / 01EA | 0186 / 020F | 1059FE | 1059B0 / 1059C8 | 105A7C |
| KMJ7P003 | 016C / 0260 | 01C6 / 028D | 10692A | 1068DC / 1068F4 | 1069A8 |
| KMJ7V001 | 016C / 0262 | 01C8 / 0290 | 106A1E | 1069D0 / 1069E8 | 106A9C |
| KSJ3P008 | 013E / 01F9 | 018E / 0221 | 105C10 | 105BC2 / 105BDA | 105C8E |
| KSJ3P010 | 013E / 01F9 | 018E / 0221 | 105BE4 | 105B96 / 105BAE | 105C62 |
| KSJBI009 | 0190 / 0245 | 01DA / 026A | 105BE4 | 105B96 / 105BAE | 105C62 |
| KSJBP005 | 013E / 01F3 | 0188 / 0218 | 105BC0 | 105B72 / 105B8A | 105C3E |
| KSJBP007 | 013E / 01F3 | 0188 / 0218 | 105BE4 | 105B96 / 105BAE | 105C62 |

Les adresses des groupes indiquent leur premier chargement, pas l'instruction BSR. Motif 307C [A0 initial] 327C [A1 base] 303C [nombre] 6100 [déplacement]. Recherche alignée sur l'intégralité des neuf BIN, exigence de correspondance simultanée du compteur et de la commande : index=(compteur-base A1)/2 entier, 0<=index<nombre, commande=A0 initial-nombre+index. Un groupe principal et deux appels du même groupe alternatif sur chaque image.

| ROM | Principal A0 / A1 / nombre (décimal) / index | Alternatif A0 / A1 / nombre (décimal) / index |
|---|---|---|
| ADJMP002/003 | 01F8 / 0128 / 24 / 10 | 021D / 0176 / 22 / 8 |
| KMJ7P003 | 026F / 0150 / 29 / 14 | 029A / 01AE / 25 / 12 |
| KMJ7V001 | 0271 / 0150 / 29 / 14 | 029D / 01B0 / 25 / 12 |
| KSJ3P008/010 | 0208 / 012A / 25 / 10 | 0231 / 017E / 24 / 8 |
| KSJBI009 | 0254 / 017C / 25 / 10 | 027A / 01CA / 24 / 8 |
| KSJBP005/007 | 0202 / 012A / 25 / 10 | 0228 / 0178 / 24 / 8 |

Les neuf fonctions génériques de 52 octets sont identiques : 7200 0320 56C8 FFFC 5340 6D26 0810 0001 6712 5271 0200 6808 33BC 7FFF 0200 4210 6000 000E 5371 0200 6A06 4271 0200 4210 60D0 4E75. Bit 0 autorise la mise à jour ; bit 1 choisit le sens. Commande 1 : décrément avec saturation zéro et désarmement si négatif ; commande 3 : incrément avec saturation 32767 et désarmement sur débordement signé. Le groupe principal est cadencé par un diviseur rechargé à 10 dans les neuf BIN (ADJMP002 1059F2–105A0A, appelé depuis 103FEE ; KMJ7V001 106A12–106A2A, appelé depuis 105416). C'est le même groupe temporel que le compteur global du forçage (lot 140), mais un autre compteur. Le groupe alternatif est appelé pour les deux valeurs 0 et 24 hex du compteur angulaire (ADJMP002 RAM 008A, 105994–1059D4 ; KMJ7V001 RAM 00A4, 1069B4–1069F4 ; homologues neuf BIN). L'unité nominale tours des XF3 est corroborée par ces événements, non par une conversion de ms. Fréquence physique et délai effectif ne sont pas mesurés.

### 2. Fraîcheur du résultat alternatif et distinction de l'amplitude

Rectification de la formulation T03-B : le résultat alternatif comporte une amplitude en tr/min et une période en tours, pas deux durées. Le compteur intermédiaire et la différence des comptes sont distincts des deux résultats comparés. Les sept XF3 nomment les quatre limites id_spd_min_amplitude / id_spd_max_amplitude / id_spd_min_period / id_spd_max_period. Pour les deux KSJ3, attribution par mêmes opérations et offsets homologues.

| ROM | Amplitude RAM / période RAM | Nouvelle mesure RAM.bit | BCLR nouvelle mesure | BSET nouvelle mesure | BSET réussite alternative |
|---|---|---|---|---|---|
| ADJMP002 | 02C6 / 02C8 | 056C.0 | 108B34 | 108BD4 | 108B2C |
| ADJMP003 | 02C6 / 02C8 | 0576.0 | 108B34 | 108BD4 | 108B2C |
| KMJ7P003 | 036E / 0370 | 0641.0 | 109EAC | 109F4C | 109EA4 |
| KMJ7V001 | 0372 / 0374 | 0649.0 | 10A08E | 10A12E | 10A086 |
| KSJ3P008 | 02DE / 02E0 | 0590.1 | 1090B6 | 109156 | 1090AE |
| KSJ3P010 | 02DE / 02E0 | 058E.1 | 1090EA | 10918A | 1090E2 |
| KSJBI009 | 0324 / 0326 | 05D0.1 | 108CEE | 108D8E | 108CE6 |
| KSJBP005 | 02D0 / 02D2 | 057C.1 | 108CC8 | 108D68 | 108CC0 |
| KSJBP007 | 02D0 / 02D2 | 057C.1 | 108CEE | 108D8E | 108CE6 |

Preuves nouvelles : BCLR nouvelle mesure à entrée contrôle+0316, BSET à +03B6, BSET réussite à +030E ; vérification des octets exacts et de la routine de production +042A à +044A sur neuf BIN. Exemple ADJMP002 : 108B34 = 08B8 0000 056C ; 108BD4 = 08F8 0000 056C. La routine 108C48 écrit la période 02C8 depuis 02CA (valeur mémorisée du compteur), calcule le compte intermédiaire 0184 depuis 0186-02CA et l'amplitude 02C6 depuis 02CC-02CE. 108BD4 pose le signal seulement après ce calcul ; 108AFC ne valide la plage que si ce signal est actif, et les limites sont inclusives. Le signal est effacé au prochain passage du répartiteur alternatif. Le chemin de validation alternatif ne remet pas explicitement à zéro le signal commun de réussite si la nouvelle mesure n'est pas présente ou est hors plage. L'unique BCLR direct du bit de réussite du lot T02-B est celui du mode principal. Ne pas traiter un signal de réussite à 1 comme la preuve d'une nouvelle mesure ni un zéro comme un échec.

Le mode principal, lui, efface le signal au début de son répartiteur et initialise les deux écarts à zéro et la référence interne à +/-12000 lors de l'état 0 (acquis 102). Une transition vers phase 1 puis activité du compteur, suivie d'un résultat du cycle observé, constitue une preuve bien plus solide qu'une valeur de phase 5 isolée. La phase 5 signifie en contrôle ; le parent peut déjà avoir quitté l'état d'attente et remis la phase à zéro au moment d'une lecture. Un indicateur d'écart dans les limites peut être recalculé alors que les données viennent d'être initialisées. Le logiciel ne doit donc pas transformer ces seuls indicateurs en verdict de réussite/échec. Les lectures PC sont distinctes et périodiques ; aucune observation atomique du signal et des mesures ni capture garantie de l'impulsion de nouvelle mesure n'est démontrée. La lecture passive déjà intégrée aux lots 101/102 conserve sa signification.

### 3. Calibrations : source retrouvée, accès effectif non obtenu

Correction du périmètre de la recherche : les trois MM2 Mini MPI du lot 87 (MKC104290, MKC104291, MKC104292, 131744 octets) sont retrouvés par inventaire de la bibliothèque de fichiers, ainsi que deux autres fichiers intitulés Rover Mini MKC-EU2 MPI.mm2 et Rover K-Series MKC-EU2 VVC.mm2 (131744 octets). Une recherche textuelle par nom n'avait donné aucun résultat ; l'inventaire filtré par extension a retrouvé les cinq entrées. L'accès brut aux cinq fichiers a été refusé (pas de chemin de matérialisation autorisé dans le Projet) et aucun fichier n'est monté dans le conteneur. Aucun octet de ces cinq fichiers n'a donc été lu lors de T03-C. Pas de nouvelle vérification SHA ni d'identification des deux fichiers génériques. Les preuves de hachage du lot 87 restent historiques, non refaites ici. La source publique déjà localisée au lot 150 n'est pas recherchée une nouvelle fois : accès binaire précédemment non obtenu. Aucune valeur de calibration inventée ni publication des binaires.

Alternative documentée : réutiliser le pointeur RAM actif et les bornes du service de lecture 23/63 prouvés au lot 137 (0028 pour ADJMP002/003, KSJ3P008/010 et KSJBP005/007 ; 0030 pour KMJ7P003/V001 ; 007C pour KSJBI009). La zone de calibration 100000–11FFFF permet statiquement la lecture des mots A5+offset du tableau T03-B ainsi que du sélecteur de mode T02-A et du délai de forçage déjà qualifié au lot 140, sous réserve de base réellement lue, contrôle des deux extrémités, session autorisée, réponse fraîche et stabilité du pointeur. Les compteurs et états RAM ci-dessus sont sous les plafonds 23 de chacune des neuf cartes au lot 140 (071A/0722/07F0/07F8/073E/073A/0958/072A/072A). Pas d'extrapolation d'adresses à une carte inconnue, pas de limitation de connexion. Cette voie est une possibilité de lecture seule, pas une lecture effectivement réalisée. Les valeurs d'un MM2 d'origine ne garantiraient pas non plus la calibration en service.

### 4. Bilan T03

Travail statique du corpus : B5 OFF peut interrompre le test principal et permettre son réarmement conditionnel ; une libération individuelle peut être refusée par la garde d'abandon sur neuf ROM ; le nettoyage global efface le masque, sans garantie de retour immédiat au régime cible ; ON peut privilégier le retour direct à la régulation. Les commandes C5/C6 modifient des corrections et demandent leur mémorisation, C9 réinitialise une page ; aucune n'est un ordre de lancement dédié. Les bases de comptage, modes, limites, observables et mécanismes de fraîcheur sont documentés. Les conditions de validation réelle exigent les valeurs de calibration active, la lecture fraîche de l'état de régulation et du masque de forçage, la distinction du mode en cours et l'observation d'un cycle complet, avec retour normal confirmé. Ne pas proposer une séquence active B5 prête à l'emploi sur cette seule preuve. T03 demeure non cochée : son critère exige les seuils actifs et la répétition, qui ne sont pas validés. Ne pas répéter l'étude statique en l'absence de donnée nouvelle. Un report explicite de la validation restante permettrait de poursuivre T04 sans déclarer T03 terminée. Aucun changement de programme, DLL, affichage, test ou workflow ; aucun envoi ECU, run, compilation ou validation matérielle.


## T03-D — MM2 fournis sur GitHub : extraction des calibrations du ralenti (07/12/2026)

Nouvelle source apportée par l'utilisateur : [Rover MEMS 2J sur main](https://github.com/mini56/ECU-Mems-Manager-Session/tree/69d6bffd7cd044a165ce87f1bdcac4d800cd8b71/Rover%20MEMS%202J). AGENTS.md, REGISTRE.md et plan relus sur la branche de travail. Réutilisation des offsets T03-B et des bases de sélection du lot 137. Le blocage d'accès aux octets signalé à T03-C est désormais levé pour les MM2 déposés sur GitHub. Les fichiers sources restent sur main, sans copie ni fusion sur la branche de travail. Aucun accès aux EEPROM ou bootloaders nécessaire pour cette recherche.

### 1. Inventaire et identité des images

13 noms MM2, 10 blobs distincts (déduplication par SHA Git) ; lecture effective en base64, décodage intégral, contrôle des longueurs et SHA renvoyés par GitHub au commit source fixé. Comparaison octet par octet du préfixe de chaque blob avec la longueur complète du BIN homologue de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

| Image / référence | ROM | SHA Git du MM2 | Octets | Différences préfixe BIN |
|---|---|---|---:|---:|
| Lotus MKC104001 Kumschick modifiée | KSJ3P010 | 28d359fc3f8d407fe81252332b7a407ac71ce183 | 131756 | 2 (première à 0412 hex) |
| Lotus / MG F MKC104001 d'origine (2 noms) | KSJ3P010 | 9c81f1104f9b67c61e7408a29014ce4cb5a085f9 | 131744 | 0 |
| MG F MKC103720 | KSJ3P008 | 80aff3f7dd7e951c31fe465622535e3ec64cc428 | 131744 | 0 |
| MG F MKC103860 | KSJBP005 | 832ec2d0aebe2e24ce06fbae989e075fc9ebe800 | 131744 | 0 |
| MG F MKC104000 | KSJ3P010 | 4c31825a79bdeed57d7e589156a5528f0be1010d | 131756 | 0 |
| Rover 200 Coupé MKC103981 | KSJBP007 | 58f5c340dea1335db5aae943d77f0a5336ce45de | 131756 | 0 |
| Rover 200 Vi MKC103981 | KSJBP007 | 3b3adf5f037d578c0a076bfb2df597a8c21480ab | 131744 | 0 |
| Rover 825 MKC103990/991 (2 noms) | KMJ7P003 | 7c2d6625a1ba47830387b65b932f7343bd26d6bd | 131744 | 0 |
| Mini MKC104290/291 (2 noms) | ADJMP002 | 6d40d80c3ce4ac99f34bd25db45178e1f8153bb4 | 131744 | 0 |
| Mini MKC104292 | ADJMP003 | 97354e851a777c751aa39c4eb28abe93caa48f27 | 131744 | 0 |

Neuf images distinctes ont un préfixe strictement identique au BIN de référence. La version Kumschick présente deux octets différents ; les valeurs ciblées sont identiques à KSJ3P010 d'origine, mais cette image n'est pas comptée comme preuve d'identité du code entier. Sept ROM couvertes sur neuf ; aucun MM2 KMJ7V001 ou KSJBI009 dans le dossier. Les deux restent dans le périmètre protocolaire, aucune restriction de connexion.

### 2. Blocs de calibration et valeurs extraites

Recherche des en-têtes de blocs après le préfixe code, longueur mot big endian, identifiant ASCII sur huit octets, bornes internes à 0x20000. Recoupement avec les bases par défaut NOSELECT et bases de sélection du lot 137 ; pour ADJMP002, KMJ7P003 et KSJ3P010, sélection relue dans les ASM aux plages 1017D8–101834, 101ED0–101F2C, 1017DA–101836. Les blocs nommés sont successifs selon la longueur déclarée ; NOSELECT est la base par défaut, pas une preuve de configuration effectivement sélectionnée.

24 blocs lus sur les dix images : 14 blocs nommés (10 identifiants distincts) et 10 blocs NOSELECT. Offsets de fichier hexadécimaux (adresse ROM=100000+offset) ; lecture signée big endian des mots de T03-B, hors programme et hors ECU. Groupement des blocs dont les paramètres ciblés concordent :

| ROM | Bloc(s) nommé(s) / offset fichier | Longueur déclarée hex | NOSELECT offset |
|---|---|---|---|
| ADJMP002 | adhme002 / 14600 | 1DE0 | 16400 |
| ADJMP003 | adhme005 / 14700 | 1E7E | 16600 |
| KMJ7P003 | knh7e012 / 15C00 ; kph7e012 / 17A78 | 1E78 | 19900 |
| KSJ3P008 | ksh3e005 / 14D00 | 1DA8 | 16B00 |
| KSJ3P010 (3 blobs) | ksh3e007 / 14E00 | 1DA6 | 16C00 |
| KSJBP005 | ksh8e005 / 14A00 ; kshbe005 / 16792 | 1D92 | 18600 |
| KSJBP007 (2 blobs) | ksh8e008 / 14A00 ; kshbe008 / 16792 | 1D92 | 18600 |

| Calibration | Durée base / différence brute | Tentatives avant offset | Ecart min/max tr/min | Amplitude min/max tr/min | Période min/max tours | Sélecteur de mode | Délai forçage brut |
|---|---|---:|---|---|---|---:|---:|
| Mini MPI adhme002/005 | 50/50 | 0 | 40/350 | 0/0 | 0/0 | 255 | 50 |
| VVC ksh3e005/007, ksh8e005/008, kshbe005/008 | 50/50 | 0 | 40/350 | 0/0 | 0/0 | 255 | 50 |
| KV6 knh7e012 | 50/50 | 2 | 55/150 | 20/240 | 20/50 | 255 | 50 |
| KV6 kph7e012 | 50/50 | 3 | 55/200 | 20/240 | 20/50 | 255 | 50 |
| NOSELECT (10 blocs) | 125/700 | 3 | 40/350 | 0/0 | 0/0 | 255 | 50 |

Les 24 blocs ont aussi le seuil de variation alternatif brut 15 tr/min. Le facteur nominal 10 ms pour les deux durées et le délai de forçage est celui des XF3 et groupes de compteurs qualifiés T03-C/lot 140 (KSJ3 homologie). Donc les blocs nommés donnent 500 ms pour chaque phase temporisée, NOSELECT 1250/7000 ms, et le délai de forçage nominal 500 ms sur tous les blocs. Ce n'est pas une durée totale de test, ni une garantie de durée physique de forçage/retour normal ; une boucle d'essais ou un réarmement peut prolonger le temps. Ne pas mettre 500 ms en constante universelle dans le logiciel.

Mots supplémentaires contigus des calibrations (offset relatif à durée base : -4 température, +4/+6/+8 corrections d'avance sans charge / boîte automatique / climatisation ; facteur température 0,1 K avec -273,2 °C, corrections 0,1° selon cinq XF3 relus, KSJ3 homologues) :

| Bloc | Température brute / °C | Corrections d'avance brutes / ° |
|---|---|---|
| Mini MPI nommé | 3532 / 80 | 30/0/0 = 3/0/0 |
| VVC nommé | 3532 / 80 | 25/40/40 = 2,5/4/4 |
| KV6 knh7e012 | 3532 / 80 | 20/20/20 = 2/2/2 |
| KV6 kph7e012 | 3532 / 80 | 10/20/30 = 1/2/3 |
| NOSELECT | 3300 / 56,8 | 20/30/30 = 2/3/3 |

La température est la condition de choix d'offset immédiat, non un seuil universel d'autorisation du test. Exemple ADJMP002 108ACA–108AFA : bit offset immédiat posé si température moteur <= seuil ou autres conditions de charge/boîte ; 10889A–1088C8 : passage vers phase 3 si bit immédiat actif ou compteur de tentatives >= calibration. Compteur initialisé à 0 en phase 0. Avec une calibration d'activation à 0 (Mini/VVC nommés), la phase 1 passe à la phase 3 dès la prochaine exécution de cette branche ; les phases sans correction ne doivent pas être exigées comme preuve de déroulement. KV6 peut effectuer 2 ou 3 tentatives sans offset lorsque la garde d'offset immédiat est inactive ; nombre maximal total de cycles non garanti. Le mot de sélection 255 est non nul dans 24/24 blocs : chemin principal sélectionné pour ces valeurs ; le second mode reste présent dans le code 9/9, mais aucun bloc de ce dépôt ne le sélectionne. Ne pas retirer ce mode ni extrapoler ces valeurs à d'autres calibrations.

### 3. Bilan et limites

Source documentaire désormais exploitable pour les recherches suivantes. La lecture active du pointeur/calibration et du compteur réel sur le calculateur connecté reste nécessaire pour confirmer la configuration en service, en particulier la sélection entre blocs et les modifications ultérieures. Aucun envoi ECU. Pas de validation matérielle de la répétition ni d'arrêt individuel B5. T03 reste non cochée selon son critère complet. Le nouveau travail est l'extraction de valeurs de fichiers réellement lus, et non une répétition des preuves statiques déjà inscrites. Aucun changement de programme, DLL, affichage, test ou workflow, aucun run. Aucune modification du dossier source ni lecture des données d'antidémarrage.


## T03-E — Exploitation du transport existant SESSION 356 et fenêtre de calibration du ralenti (07/12/2026)

Base 879d8f7078b0abc17b2a4fb04c3966cf7220b644, branche fix-documentary-additive-session-161-20261118. AGENTS.md et REGISTRE.md consultés ; plan et sections T02-A/B, T03-B/C/D, rapports 137/140 consultés. Référence programme : workflow SESSION 356, version 1.3.56, blob 089e23285ef5dbd51f24906949f907783ac0848d. Audit statique de mems2jprotocol.h (blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3).

### 1. Mécanismes existants, à ne pas redévelopper

- Lignes 304–306, 384–402 et 507–520 : phase, conditions, réussite, écart dans les limites et trois mots signés du test automatique déjà présents. Ces observations ne constituent pas une commande de lancement ni une preuve de répétition.
- Lignes 627–665 : construction 23 sur adresse 24 bits, plage ROM 100000–11FFFF, 1 à 34 octets, réponse 63 de longueur exacte, décodage big endian signé ou non selon le champ. Lignes 1627–1634 : contexte exclusif de lecture.
- Lignes 2583–2597 : readStoppedIacObservation exige moteur arrêté avant les lectures spécialisées. Lignes 2634–2656 : corrélation, fraîcheur de séquence par champ et vérification de disponibilité. Lignes 2674–2693 : lecture du pointeur, cinq mots de calibration IAC/temporisation/C2, relecture du pointeur et invalidation si changement. Aucun mot spécifique du test de ralenti dans ces cinq lectures. Cette expérience moteur arrêté ne permet pas de confirmer un cycle moteur tournant ; ne pas supprimer sa protection pour contourner cette limite.
- Lignes 228–239 : la lecture du masque et de la valeur de forçage existe. B5 correspond au bit 21 du long big endian du masque (octet base+1 bit 5, T03-A/B), distinct du bit 18 B2. Le retour électrique ou mécanique n'est pas prouvé par ce masque.

### 2. Nouvelle optimisation documentaire : une fenêtre de 30 octets par carte

Recoupement des offsets T02-A et T03-B : le seuil de variation alternatif et le sélecteur de mode encadrent les autres paramètres du ralenti. Calcul vérifié : fin inclusive = offset du sélecteur +1, longueur = 30 octets pour les neuf cartes, compatible avec la limite de 34 octets du constructeur de requête existant.

| ROM | Pointeur RAM | Premier offset A5 | Offset du sélecteur | Dernier octet relatif | Octets |
|---|---|---|---|---|---:|
| ADJMP002/003 | 0028 | 0170 | 018C | 018D | 30 |
| KMJ7P003 | 0030 | 018C | 01A8 | 01A9 | 30 |
| KMJ7V001 | 0030 | 0194 | 01B0 | 01B1 | 30 |
| KSJ3P008 | 0028 | 018A | 01A6 | 01A7 | 30 |
| KSJ3P010 | 0028 | 0186 | 01A2 | 01A3 | 30 |
| KSJBI009 | 007C | 0172 | 018E | 018F | 30 |
| KSJBP005/007 | 0028 | 0172 | 018E | 018F | 30 |

Cette fenêtre contient 15 mots contigus : variation alternative, température de choix d'offset, tentatives, durée base, durée différence, trois corrections d'avance, écart min/max, amplitude min/max, période min/max et sélecteur. La temporisation générale du forçage reste un mot distinct, déjà lu par l'expérience existante. En lecture seule, pointeur avant/après et fenêtre centrale corrélée donnent trois transactions pour ces 15 mots, sous réserve d'adresses établies et de bornes contrôlées. La stabilité des deux lectures du pointeur n'est pas une garantie d'instantanéité physique. La fenêtre est une proposition documentaire calculée, non une nouvelle fonction implémentée ni une lecture exécutée sur ECU. Les adresses prouvées ne sont pas une liste d'autorisation de connexion.

### 3. Limites et reprise

T03 reste ouverte : aucune calibration active ni répétition matérielle validée. La confirmation nécessite des observations fraîches moteur tournant, sans réutiliser l'expérience moteur arrêté comme test actif. Ne pas répéter l'analyse T03-D. Aucun changement de programme, DLL, affichage, tests ou workflow, aucune commande ECU, aucun run.


## T03-F — Observation du cycle réel : regroupement des états et limite de cadence (07/12/2026)

Base ba920fe7138b61668046a9e2fba04a7855d4b7e1 ; SESSION 356 inchangée. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 et bf6b7a63afd3928d771277d1df85e029c464c5ca), plan T02-B/T03-A à E et acquis 101/102/140. Pas de nouveau balayage BIN ni extraction MM2. Travail nouveau : calcul des fenêtres de surveillance pendant un cycle et de leur coût série minimal. Sources : tableaux des adresses déjà établies, mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 228–239, 304–306, 387–402, 507–520, 636–665, 713–725, 2283–2288.

### 1. Cinq fenêtres ciblées pour le mode principal

Regrouper les deux compteurs temporels (test et forçage), les trois mots signés principaux et les deux mesures alternatives, les quatre octets d'état (phase, fluctuations, ralenti parent, démarrage), les drapeaux (nouvelle mesure, conditions, réussite, abandon, erreur, écart dans les limites), et le masque/valeur de forçage. Les octets intercalaires ne reçoivent aucune interprétation supplémentaire. Intervalles inclusifs en hexadécimal, longueur décimale entre parenthèses. Contrôle calculé : 45/45 fenêtres de 1 à 34 octets, sous les plafonds RAM du lot 140. Pas de lecture effective.

| ROM | Compteurs | Mesures | Etats | Drapeaux | Forçage | Total données | Minimum série ms |
|---|---|---|---|---|---|---:|---:|
| ADJMP002 | 013C–0149 (14) | 02C0–02C9 (10) | 04ED–04FC (16) | 056C–057F (20) | 0230–0237 (8) | 68 | 113.5 |
| ADJMP003 | 013C–0149 (14) | 02C0–02C9 (10) | 04F7–0506 (16) | 0576–0589 (20) | 0230–0237 (8) | 68 | 113.5 |
| KMJ7P003 | 016C–017B (16) | 0368–0371 (10) | 05B6–05C5 (16) | 0641–0654 (20) | 02B0–02B7 (8) | 70 | 115.4 |
| KMJ7V001 | 016C–017B (16) | 036C–0375 (10) | 05BC–05CB (16) | 0649–065D (21) | 02AC–02B3 (8) | 71 | 116.3 |
| KSJ3P008 | 013E–014B (14) | 02D8–02E1 (10) | 0510–051F (16) | 0590–05A4 (21) | 0240–0247 (8) | 69 | 114.4 |
| KSJ3P010 | 013E–014B (14) | 02D8–02E1 (10) | 050E–051D (16) | 058E–05A2 (21) | 0248–024F (8) | 69 | 114.4 |
| KSJBI009 | 0190–019D (14) | 031E–0327 (10) | 0551–0560 (16) | 05D0–05E4 (21) | 0290–0297 (8) | 69 | 114.4 |
| KSJBP005 | 013E–014B (14) | 02CA–02D3 (10) | 04FD–050C (16) | 057C–0590 (21) | 023C–0243 (8) | 69 | 114.4 |
| KSJBP007 | 013E–014B (14) | 02CA–02D3 (10) | 04FD–050C (16) | 057C–0590 (21) | 023C–0243 (8) | 69 | 114.4 |

Cette proposition n'est pas une acquisition simultanée et ne garantit pas la capture de toutes les transitions. Les compteurs de tours du mode alternatif, les octets de commande des compteurs et l'état de l'automate de forçage ne sont pas inclus ; les ajouter seulement quand nécessaires, avec les adresses déjà prouvées T03-C/140. Le régime réel et la boucle fermée restent à corréler aux lectures communes (61/14 et régime existant), sans transformer les fenêtres en interrogation permanente de toutes les données. Ne pas modifier le polling normal.

### 2. Limite démontrée du débit

La SESSION 356 configure 10400 bauds, 8N1 (10 bits par octet). Chaque lecture 23 a cinq octets de contenu + longueur + checksum = 7 octets transmis ; réponse 63 = N+3 octets. Pour cinq lectures : 68–71 octets utiles + 50 octets de protocole = 118–121 octets, soit 113,46–116,35 ms de sérialisation idéale, sans délai ECU/PC, écho, attente, lecture ordinaire ni reprise d'erreur. Ce n'est pas une fréquence mesurée. La collecte réelle sera plus lente. Le cycle de 10 ms du compteur interne ne peut donc pas être suivi intégralement par cette rotation série ; une impulsion de fraîcheur du mode alternatif peut être manquée et des phases courtes aussi. Un résultat non vu ne doit pas être interprété comme un échec. Les durées de 500 ms des MM2 nommés ne constituent pas une garantie de visibilité ou une durée de test totale. Préférer des observations horodatées et ciblées ; ne pas augmenter arbitrairement la cadence ni répéter B5.

### 3. Critère de validation et blocage

Pour confirmer une répétition réelle, il faut au moins deux cycles distincts observés (entrée parent en état 4, phase/compteur ou nouvelle mesure du mode sélectionné, sortie), avec valeurs actives T03-E, lectures fraîches et retour à gestion naturelle contrôlé (masque B5 libéré, abandon et état de régulation interprétés, régime réel). Une sortie sans succès observé n'est pas un verdict d'échec. Ne pas imposer toutes les phases lorsque le MM2 prévoit zéro tentative sans offset. La recherche de captures SESSION 356 et de champs idle_test dans les fichiers accessibles n'a pas fourni de journal exploitable de ce cycle ; elle ne prouve pas qu'aucun journal n'existe. T03 ne peut pas être cochée sur ces calculs. La preuve restante est matérielle ; ne pas répéter le travail statique sans nouvelle donnée. Ne pas passer à T04 sans décision de report. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T04-A — Surveillance de la réponse du moteur pas à pas, automate et résultats distincts (07/12/2026)

Base bd676808446371c5f4c5ba157a1388748e045523. Suite au « CONTINUE » après constat du blocage matériel T03-F, poursuite documentaire interprétée comme report de la validation matérielle T03, sans cocher T03 ni déclarer sa réussite. AGENTS.md et REGISTRE.md consultés ; acquis 147–154 conservés (B2, recalage, position et libération), pas de répétition des recherches de forçage. SESSION 356 inchangée. Sources effectivement lues : neuf BIN, sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

### 1. Identification structurelle indépendante de B2

Sept XF3 donnent id_stest_entry_posn, id_stest_entry_speed, id_stest_steps, id_stest_rpm_step, id_stest_abort et id_stest_passed. Les définitions sont des unités/ranges, non des valeurs actives. L'XF3 ADJMP002 précise id_mon_step_resp_sv (0 inactif, 1 sans contrôle de réponse, 2 recherche hausse régime, 3 recherche baisse régime, 4 ralenti stabilisé). Ce moniteur est distinct du test de régulation T02/T03 et du déplacement forcé B2 ; aucune commande de déclenchement prouvée ici.

Recherche alignée sur les neuf BIN entiers : BCLR absolu court de deux bits successifs, MOVE.B #1 vers un état, BRA +30 hex, RTS, puis BSET du premier bit à +104 hex et du second à +168 hex, mêmes adresses et bits dans les deux producteurs. Un seul motif complet par image. Les 40 octets précédents contiennent un répartiteur borné à cinq états (CMPi.B #5,D1 et table de cinq adresses). Les deux KSJ3 sans XF3 sont attribuées par homologie de code, pas par définition symbolique indépendante. Les sept cartes avec XF3 concordent exactement pour les bits.

| ROM | Phase 0 ROM | Etat RAM | Réussite RAM.bit | Abandon RAM.bit | Position/régime d'entrée RAM | Deux résultats intermédiaires RAM | Seuil déplacement/pente A5+ | BSET réussite/abandon ROM |
|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 109024 | 04F1 | 0578.7 | 0578.2 | 02D2/02D4 | 02D6/02D8 | 0196/0198 | 109128/10918C |
| ADJMP003 | 109024 | 04FB | 0582.7 | 0582.2 | 02D2/02D4 | 02D6/02D8 | 0196/0198 | 109128/10918C |
| KMJ7P003 | 10A39C | 05BA | 064D.7 | 064D.2 | 037A/037C | 037E/0380 | 01B2/01B4 | 10A4A0/10A504 |
| KMJ7V001 | 10A57E | 05C0 | 0656.0 | 0655.3 | 037E/0380 | 0382/0384 | 01BA/01BC | 10A682/10A6E6 |
| KSJ3P008 | 1095A6 | 0514 | 059D.1 | 059C.4 | 02EA/02EC | 02EE/02F0 | 01B0/01B2 | 1096AA/10970E |
| KSJ3P010 | 1095DA | 0512 | 059B.1 | 059A.4 | 02EA/02EC | 02EE/02F0 | 01AC/01AE | 1096DE/109742 |
| KSJBI009 | 1091DE | 0555 | 05DD.1 | 05DC.4 | 0330/0332 | 0334/0336 | 0198/019A | 1092E2/109346 |
| KSJBP005 | 1091B8 | 0501 | 0589.1 | 0588.4 | 02DC/02DE | 02E0/02E2 | 0198/019A | 1092BC/109320 |
| KSJBP007 | 1091DE | 0501 | 0589.1 | 0588.4 | 02DC/02DE | 02E0/02E2 | 0198/019A | 1092E2/109346 |

### 2. Conditions et distinction de l'écart de régime

ADJMP002 108FFA–109192 : état 0 efface les deux indicateurs et passe à 1 ; état 1 branche vers 2 ou 3 selon les indicateurs de régulation ; état 2 peut revenir à 1 ou passer à 3 ; état 3 peut revenir à 1 ou aller à 4 ; état 4 revient à 1 lorsque la garde de régulation change. Le moniteur mémorise le régime 00B4 et la position 0306 dans 02D4/02D2 à 109130. 1090F2 et 10913E effacent respectivement réussite/abandon avant recalcul. La réussite est positionnée à 109128, l'abandon à 10918C. Les deux sorties de test ne constituent donc ni un DTC mémorisé ni une preuve de mouvement mesuré par un capteur indépendant.

Point important à vérifier avant toute interprétation : dans les neuf calculs de réussite, la première différence de position est calculée, comparée au seuil de déplacement, puis le mot du régime courant est soustrait par le mot de **position d'entrée**, et non par le mot du régime d'entrée (ADJMP002 109110–109118 : 3038 00B4 9078 02D2 31C0 02D8). Le calcul multiplie ensuite la différence de position par le mot A5+0198 (MULS.W), compare le mot bas au résultat intermédiaire et pose réussite si ce dernier dépasse le produit (comparaison signée). La voie d'abandon 109162–10918C utilise au contraire le régime d'entrée 02D4 moins le régime courant 00B4, avec seuil et comparaison distincts. La même distinction d'opérandes est visible sur 9/9 BIN ; ne pas corriger mentalement le code ni présenter 02D8 comme une différence de régime fiable dans tous les états. La définition XF3 confirme 02D2 position et 02D4 régime ; la conséquence fonctionnelle réelle et la raison de cette asymétrie restent à vérifier. Aucune anomalie physique déclarée. Les unités XF3 du déplacement de calibration (facteur 1) et de la position interne (0,5) ne doivent pas être assimilées sans preuve.

### 3. Suite ciblée

Les adresses des indicateurs, état et mots d'entrée sont établies statiquement ; vérifier la voie 21/61 ou 23/63 et la présence éventuelle dans la SESSION 356, les producteurs des conditions, les chemins d'appel et l'existence d'une sollicitation diagnostique indépendante. Les deux seuils de calibration sont désormais localisés, valeurs MM2 à extraire dans le lot suivant sans refaire T03-D. Ne pas traiter B2 comme déclencheur du moniteur ni promettre un arrêt individuel. T04 ouverte. T03 reste reportée et non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T04-B — Valeurs MM2 du moniteur IAC et réutilisation des lectures existantes (07/12/2026)

Base 6922099b924995a3f3330bcc5c5a5710555fc270. AGENTS.md et REGISTRE.md consultés (blobs inchangés c6b9c71075ef938562e89a6aec0f1278adf59c15 et bf6b7a63afd3928d771277d1df85e029c464c5ca), T04-A, lots 101/102 et 147–154 conservés. Sources : dix blobs MM2 distincts sur main au commit 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71, offsets et bases déjà établis à T03-D et T04-A ; SESSION 356, mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3. Nouveau travail limité aux deux mots du moniteur de réponse et à leurs voies de lecture ; pas de reprise des calibrations de régulation T03 ni des forçages B2.

### 1. Deux seuils spécifiques dans les 24 blocs

Lecture effective des dix MM2 en base64, contrôle SHA Git déclaré et longueur par rapport à l'inventaire T03-D. Décodage signé big endian des quatre octets aux bases connues + offset T04-A ; identifiants des blocs vérifiés dans leurs en-têtes. Sept ROM couvertes, deux sans image MM2 (KMJ7V001 et KSJBI009). Regroupement des résultats identiques ; chaque SHA et base reste traçable dans T03-D.

| ROM | Offset A5+ (déplacement / facteur) | Blocs nommés (nombre avec doublons de blocs entre images distinctes) | Quatre octets nommés | Brut déplacement / facteur | NOSELECT |
|---|---|---|---|---|---|
| ADJMP002 | 0196/0198 | adhme002 (1) | 00 FA 00 01 | 250 / 1 | 10 / 10 |
| ADJMP003 | 0196/0198 | adhme005 (1) | 00 FA 00 01 | 250 / 1 | 10 / 10 |
| KMJ7P003 | 01B2/01B4 | knh7e012, kph7e012 (2) | 00 FF 00 01 | 255 / 1 | 10 / 10 |
| KSJ3P008 | 01B0/01B2 | ksh3e005 (1) | 00 FA 00 01 | 250 / 1 | 10 / 10 |
| KSJ3P010 | 01AC/01AE | ksh3e007 (3) | 00 FA 00 01 | 250 / 1 | 10 / 10 |
| KSJBP005 | 0198/019A | ksh8e005, kshbe005 (2) | 00 FA 00 01 | 250 / 1 | 10 / 10 |
| KSJBP007 | 0198/019A | ksh8e008, kshbe008 (4) | 00 FA 00 01 | 250 / 1 | 10 / 10 |

Bilan : 12 blocs nommés à 250/1, deux à 255/1 ; dix NOSELECT à 10/10 (00 0A 00 0A). Le calcul de T04-A exige une différence interne de position strictement supérieure au seuil pour entrer dans la comparaison de régime. Le code multiplie cette différence brute par le second mot. Ne pas traiter 250 comme une course mécanique ni une valeur universelle : le XF3 de position donne 0,5 pas/unité, mais les définitions de calibration de ce moniteur donnent un facteur 1 et l'opérande asymétrique du calcul de réussite reste non expliqué. Les données brutes sont conservées sans transformation arbitraire. Ces valeurs ne sont pas un ordre de déplacement ni des seuils de panne PC. La sélection NOSELECT n'est pas présumée active. Les deux mots contigus pourraient être lus par une seule fenêtre 23/63 de quatre octets avec contrôle du pointeur avant/après (acquis 137/T03-E), sous réserve de plage et contexte valides ; aucune lecture réelle.

### 2. Deux indicateurs déjà contenus dans la fenêtre courante

Comparaison des adresses de T04-A aux fenêtres de mems2jprotocol.h 308–326, 344–402. Les 18/18 cibles (réussite et abandon sur neuf cartes) sont incluses dans les 21 octets déjà demandés lorsque la fenêtre est interrogée. Le code ne déclare pas de champs dédiés à ces deux bits dans le catalogue examiné ; le décodage de ces octets ne nécessiterait pas d'interrogation supplémentaire, sans présumer une réponse effectivement reçue ou une acquisition permanente. Les masques exacts restent ceux de T04-A. Ne pas les confondre avec idle_control_abort_flag, idle_test_pass_signal ou fuel_cranking_inhibited.

| ROM | Fenêtre existante 21 octets | Offsets décimaux réussite/abandon | Base fenêtre lambda existante | Etat moniteur | Longueur minimale pour inclure état |
|---|---|---|---|---|---:|
| ADJMP002 | 056C–0580 | 12/12 | 04E4 | 04F1 | 14 |
| ADJMP003 | 0576–058A | 12/12 | 04EE | 04FB | 14 |
| KMJ7P003 | 0641–0655 | 12/12 | 05AD | 05BA | 14 |
| KMJ7V001 | 0649–065D | 13/12 | 05B3 | 05C0 | 14 |
| KSJ3P008 | 0590–05A4 | 13/12 | 0507 | 0514 | 14 |
| KSJ3P010 | 058E–05A2 | 13/12 | 0505 | 0512 | 14 |
| KSJBI009 | 05D0–05E4 | 13/12 | 0548 | 0555 | 14 |
| KSJBP005 | 057C–0590 | 13/12 | 04F4 | 0501 | 14 |
| KSJBP007 | 057C–0590 | 13/12 | 04F4 | 0501 | 14 |

L'état du moniteur est systématiquement à +13 de la base lambda (lignes 285–306), quatre octets après la phase de régulation à +9. La fenêtre actuelle de 11 octets ne l'inclut pas ; une extension à 14 octets suffirait sur les neuf cartes. Ce n'est qu'une proposition documentaire, à contrôler contre les contraintes de rotation, corrélation, portée par page et longueurs des autres fenêtres avant une intégration autorisée. Les mots de position/régime d'entrée et résultats intermédiaires ne sont pas ajoutés ici. Ne pas augmenter le polling normal sans besoin démontré.

### 3. Limites et prochaine recherche

Deux paramètres extraits, deux indicateurs exploitables dans une fenêtre déjà existante, une piste de lecture de l'état sans nouvelle demande. Aucun DTC, déclenchement actif ou arrêt individuel démontré. Recherche directe 21/61 encore à qualifier (rapport 36 retrouvé : 36_MEMS2J_LECTURES_LAYOUTS_20261203.md, bases des 295 descripteurs ; pas de nouveau balayage effectué ici). Suite : vérifier les appels du moniteur, la relation exacte avec B2 et les producteurs des conditions, puis contrôler les voies 21 et les mesures restantes. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run. T03 demeure reportée non cochée ; T04 ouverte.


## T04-C — Chaîne d'appel du moniteur IAC et influence sur la régulation (07/12/2026)

Base 95b11ae11e1e471c0be5cb7320818afc27857b6b. AGENTS.md et REGISTRE.md consultés (blobs inchangés c6b9c71075ef938562e89a6aec0f1278adf59c15 et bf6b7a63afd3928d771277d1df85e029c464c5ca), T04-A/B et acquis 147–154 conservés. Sources effectivement lues : neuf BIN, ASM et XF3 ADJMP002 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Aucun nouveau calcul de calibration MM2.

### 1. Appels directs et remises à zéro

Recherche alignée des BSR courts (61xx), mots (6100), longs CPU32 (61FF) et JSR absolus longs (4EB9) dans chaque BIN ; résolution des cibles relatives à l'adresse de l'instruction +2. Un seul appel direct de ces formes vers l'entrée du moniteur et un seul vers son enveloppe sur chaque BIN. L'enveloppe contient trois BSR.w puis RTS (6100 000C 6100 012E 6100 0388 4E75), le troisième BSR appelant le moniteur. Appel de l'enveloppe par BSR.l au début de la routine de régulation parent. Balayage des MOVE.B immédiats absolus courts/longs et CLR.B absolus courts/longs vers l'octet d'état : dix écritures par image, huit transitions dans le moniteur et deux mises à zéro extérieures. Ces recherches par motifs ne couvrent pas les appels calculés ni toutes les formes possibles d'écriture. Correspondances ASM vérifiées pour ADJMP002.

| ROM | Entrée moniteur | Enveloppe | Appel parent | Remises à zéro externes | Test abandon dans régulation | Test réussite dans demande | Gardes moniteur (boucle fermée/papillon ; ralenti final) |
|---|---|---|---|---|---|---|---|
| ADJMP002/003 | 108FFA | 108C68 | 10A29C | 10A8E8/10A93A | 10A610 | 10A6AC | 056B.0/6 ; 056E.7 (002) / 0575.0/6 ; 0578.7 (003) |
| KMJ7P003 | 10A372 | 109FE0 | 10B614 | 10BC60/10BCB2 | 10B988 | 10BA24 | 0640.0/6 ; 0643.6 |
| KMJ7V001 | 10A554 | 10A1C2 | 10B7F6 | 10BE42/10BE94 | 10BB6A | 10BC06 | 0648.0/6 ; 064B.6 |
| KSJ3P008 | 10957C | 1091EA | 10A810 | 10AE5C/10AEAE | 10AB84 | 10AC20 | 058F.0/7 ; 0593.0 |
| KSJ3P010 | 1095B0 | 10921E | 10A852 | 10AE9E/10AEF0 | 10ABC6 | 10AC62 | 058D.0/7 ; 0591.0 |
| KSJBI009 | 1091B4 | 108E22 | 10A456 | 10AAA2/10AAF4 | 10A7CA | 10A866 | 05CF.0/7 ; 05D3.0 |
| KSJBP005 | 10918E | 108DFC | 10A430 | 10AA7C/10AACE | 10A7A4 | 10A840 | 057B.0/7 ; 057F.0 |
| KSJBP007 | 1091B4 | 108E22 | 10A456 | 10AAA2/10AAF4 | 10A7CA | 10A866 | 057B.0/7 ; 057F.0 |

Exemple ADJMP002 : 10A29C appelle l'enveloppe 108C68, qui appelle 108FFA à 108C70. Puis 10A2A2 appelle 10A5E8 (abandon de régulation), 10A2A6 appelle 10A420 (conditions test de régulation), 10A2AA appelle 10A66C (demande de régulation), 10A2AE appelle 10A2B4. Les deux écritures externes de l'état 04F1 à zéro (10A8E8 et 10A93A) appartiennent à deux chemins d'initialisation de plusieurs états de ralenti et de test : garde moteur démarré 056F.0 à 10A8C6 et contact 0224.2 à 10A918, huit MOVE.B #0 contigus dont le moniteur. Ce ne sont pas des commandes de test ni des mécanismes d'arrêt individuel.

### 2. Conditions réelles et effet du résultat

XF3 ADJMP002 et ASM 10903A–1090EE : bit 056B.0 = id_control_status (boucle fermée), 056B.6 = ms_throttle_status (papillon ouvert), 056E.7 = id_got_final_idle (ralenti final). Etat 1 choisit la recherche de baisse de régime (3) si boucle fermée, sinon recherche de hausse (2) lorsque papillon fermé ; les deux mémorisent la position et le régime d'entrée. Etat 2 abandonne la recherche de hausse lorsque le papillon s'ouvre ou passe à 3 si la boucle se ferme. Etat 3 sort vers 1 si boucle ouverte ou vers 4 si ralenti final atteint ; sinon calcule le critère d'abandon. Etat 4 revient à 1 si boucle ouverte. Les trois gardes aux offsets +16/+2E/+98 hex depuis le corps d'état 0 sont homologues 9/9, bits et adresses dans le tableau. La signification symbolique est directement vérifiée ici sur ADJMP002, autres variantes par homologie.

Conséquence nouvelle : le résultat du moniteur intervient réellement dans les décisions de régulation. Sur ADJMP002, 10A610 teste id_stest_abort, branche si posé vers 10A664 (pose du bit d'abandon de régulation 057E.5), avant le contrôle du masque B5 à 10A61A. La même instruction BTST absolue longue et BNE.s +4A est localisée sur les neuf cartes. La demande naturelle de régulation (10A66C) teste ensuite id_stest_passed à 10A6AC, BNE.s +52 vers 10A708 qui pose la demande 0575.3 ; les neuf BIN présentent le test et la branche homologues. Le bit d'abandon de régulation testé à 10A684 peut au préalable imposer la sortie sans demande (10A710). La réussite du moniteur n'annule donc pas les gardes prioritaires. Ces deux retours sont utiles pour comprendre un abandon ou une reprise de régulation, mais ne sont pas des DTC indépendants ni une confirmation mécanique de déplacement.

### 3. Déclenchement et limites

Le moniteur est appelé par la chaîne naturelle de régulation ; B2 est un forçage de position, B5 agit sur la demande et l'abandon de régulation. Leur influence indirecte est possible, mais aucune commande dédiée de lancement du moniteur ou arrêt indépendant n'est démontrée par les appels directs et écritures examinés. Ne pas proposer B2 ou B5 comme bouton de test automatique et ne pas supprimer les protections. Les deux chemins de remise à zéro identifiés sont collectifs, pas une justification de changement de session arbitraire. Reste à vérifier les descripteurs de lecture 21, les références diagnostiques indirectes et les éventuelles copies. T04 ouverte, T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T04-D — Voies de lecture du moniteur IAC et bilan documentaire (07/12/2026)

Base a7f8ed13c0e178958a0a5bdabe85684f0faaa9ef. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T04-A/B/C, rapport 36 et lots 148/149/152 consultés. Nouveau contrôle limité aux descripteurs du moniteur, transferts directs vers ses routines et regroupement des lectures ; aucune nouvelle extraction MM2 ni répétition des preuves B2.

### 1. Service 21 : résultat négatif borné

Neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Format confirmé dans ADJMP003.asm 10BBD2–10BBF8 et 10BF1E–10BF96 : en-tête ID, masque, nombre de segments BE16, puis segments adresse BE16, espace, longueur. Incrément 4+4*n ; terminateur FFFF vérifié pour chaque table. Espace 0 RAM directe, 40 hex ROM, autres valeurs base A5 selon cette routine. Test d'intersection de chaque intervalle source avec l'état, les deux octets d'indicateurs et les huit octets de position/régime d'entrée et résultats du moniteur en RAM ; pour l'espace A5, test des quatre octets des deux calibrations. Aucun chevauchement sur 295 entrées / 805 segments. Pas d'exclusion des copies indirectes ou des chemins spéciaux hors tables.

| ROM | Base 21 | Entrées | Segments | Terminateur FFFF | Fenêtre RAM combinée proposée |
|---|---|---:|---:|---|---|
| ADJMP002 | 11177E | 32 | 87 | 11195A | 02C0–02D9 |
| ADJMP003 | 111870 | 32 | 87 | 111A4C | 02C0–02D9 |
| KMJ7P003 | 112B9E | 34 | 91 | 112D92 | 0368–0381 |
| KMJ7V001 | 113540 | 33 | 88 | 113724 | 036C–0385 |
| KSJ3P008 | 11204C | 32 | 88 | 11222C | 02D8–02F1 |
| KSJ3P010 | 111F2E | 33 | 91 | 11211E | 02D8–02F1 |
| KSJBI009 | 111B1C | 33 | 91 | 111D0C | 031E–0337 |
| KSJBP005 | 111AD4 | 33 | 91 | 111CC4 | 02CA–02E3 |
| KSJBP007 | 111B32 | 33 | 91 | 111D22 | 02CA–02E3 |

### 2. Lecture complémentaire : réutiliser trois fenêtres existantes

SESSION 356, mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 : indicateurs dans la fenêtre 21 octets (T04-B, inchangée) ; état moniteur dans la fenêtre lambda étendue de 11 à 14 ; les quatre mots du moniteur débutent systématiquement à +18 décimal de la fenêtre des trois mots du test de régulation (lignes 510–520). Extension de cette dernière de 6 à 26 octets, intervalles inclusifs dans le tableau. Les deux tailles proposées sont distinctes de toutes les autres tailles du plan (1,2,4,8,10,12,13,16 ou 32,21,24,28,30 ; calcul du carburant lignes 43–57 et 245). Sous la limite 34, toutes les extrémités sous les plafonds du lot 140. Bilan théorique : aucune nouvelle requête dans une rotation complète existante ; +23 octets reçus (3+20), minimum série supplémentaire 22,12 ms à 10400 8N1 hors latence. Ne pas transformer cela en mesure de cadence. Les fenêtres sont proposées, pas modifiées. La sélection par page et la fraîcheur restent obligatoires ; ramFieldNeededByScope lignes 1324–1340 ne garantit pas la lecture de ces fenêtres sur toutes les pages. Ne pas ajouter de polling global ni interpréter les octets intermédiaires inconnus. Le mot de résultat asymétrique T04-A reste brut.

### 3. Recherche complémentaire de déclenchement

Balayage aligné des neuf BIN, en excluant les sources internes au moniteur et à son enveloppe, vers toute adresse de ces deux corps (entrée phase 0-2A hex jusqu'à phase 0+16F, enveloppe de 14 octets). Formes contrôlées BRA/BSR courts, mots, longs CPU32, JMP/JSR absolus longs. Seul transfert externe retrouvé par image : BSR.L du parent de régulation déjà identifié T04-C. Aucun transfert supplémentaire vers un milieu de routine. Ce complément étend la recherche précédente limitée aux appels vers les entrées ; il ne constitue pas un désassemblage exhaustif des transferts calculés ou conditionnels. Les voies diagnostiques B2/B5 restent distinctes, et aucune preuve de déclenchement dédié ou d'arrêt indépendant du moniteur n'est obtenue. Les acquis 148/149 établissent la sélection de position forcée et la saturation aval, non un test automatique commandé par B2. Le service 32 et la libération globale ne doivent pas être présentés comme arrêt individuel démontré.

### 4. Clôture documentaire T04

Critère du plan rempli au sens de la recherche : distinction du moniteur, de la position interne, du forçage et des signaux de résultat ; recherche de déclenchement et d'arrêt avec constat négatif borné ; voies de lecture et deux seuils de calibration documentés. T04 cochée uniquement comme étape de recherche documentaire terminée, sans qualifier un test actif disponible, un arrêt sûr indépendant, une mesure physique ou une calibration en service. Les inconnues restent ouvertes pour les essais et le bilan T11/T12. T03 reste reportée non cochée. Prochaine étape documentaire T05. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T05-A — Deux moniteurs de débrayage par variation du régime et calibrations MM2 (07/12/2026)

Base 68f05ee1dc26c9d9513e0e01936028bfb0be023c. AGENTS.md relu intégralement, REGISTRE.md et plan consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca). L'état de coupure de carburant en décélération du lot 90 est acquis et n'est pas recompté. Travail nouveau : les deux moniteurs de débrayage, distincts du moniteur IAC T04 et du test de régulation T02/T03. Neuf BIN et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, ASM ADJMP002 et dix blobs MM2 distincts (main 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71) effectivement lus. SESSION 356 inchangée.

### 1. Deux automates présents sur neuf firmwares

Les deux premiers appels de l'enveloppe naturelle T04-C pointent vers des répartiteurs de 5 et 6 états (enveloppe+0E et +134 hex). Vérification des opcodes CLR.W D1, MOVE.B état, CMPi.W #5/#6, tables de cibles BE32 et producteurs de résultats à offsets homologues sur les neuf BIN. Sept XF3 nomment id_dtest_ctrl_sv et id_atest_ctrl_sv ; les deux KSJ3 sans XF3 sont attribuées par homologie de code. Les XF3 définissent les états decel 0 inactif, 1 pas de test, 2 surveillance taux, 3 temporisation décélération rapide, 4 débrayage détecté ; accel 0 inactif, 1 verrouillé, 2 attente conditions, 3 temporisation, 4 antiflare (limitation de montée de régime), 5 débrayage détecté. Ce sont des inférences logicielles, non un contacteur d'embrayage ni des DTC.

| ROM | Entrées ROM decel/accel | Etats RAM decel/accel | Bits decel actif/résultat | Bits accel actif/feed-off/résultat | Compteurs decel/accel RAM | Commandes compteurs RAM | Seuil decel calculé / vitesse / position feed-off RAM | Base A5 des 4 mots |
|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 108C76/108D9C | 04EF/04F0 | 056E.6/057A.0 | 0572.1/057E.4/0580.0 | 0168/016A | 0200/0201 | 02D0/02DA/02DC | 018E |
| ADJMP003 | 108C76/108D9C | 04F9/04FA | 0578.6/0584.0 | 057C.1/0588.4/058A.0 | 0168/016A | 0200/0201 | 02D0/02DA/02DC | 018E |
| KMJ7P003 | 109FEE/10A114 | 05B8/05B9 | 0643.5/064F.1 | 0647.1/0653.4/0655.0 | 01A0/01A2 | 027A/027B | 0378/0382/0384 | 01AA |
| KMJ7V001 | 10A1D0/10A2F6 | 05BE/05BF | 064B.5/0657.2 | 064F.1/065B.5/065D.1 | 01A2/01A4 | 027D/027E | 037C/0386/0388 | 01B2 |
| KSJ3P008 | 1091F8/10931E | 0512/0513 | 0592.7/059E.2 | 0596.2/05A2.6/05A4.2 | 0172/0174 | 0213/0214 | 02E8/02F2/02F4 | 01A8 |
| KSJ3P010 | 10922C/109352 | 0510/0511 | 0590.7/059C.2 | 0594.2/05A0.6/05A2.2 | 0172/0174 | 0213/0214 | 02E8/02F2/02F4 | 01A4 |
| KSJBI009 | 108E30/108F56 | 0553/0554 | 05D2.7/05DE.2 | 05D6.2/05E2.6/05E4.2 | 01BE/01C0 | 025C/025D | 032E/0338/033A | 0190 |
| KSJBP005 | 108E0A/108F30 | 04FF/0500 | 057E.7/058A.2 | 0582.2/058E.6/0590.2 | 016C/016E | 020A/020B | 02DA/02E4/02E6 | 0190 |
| KSJBP007 | 108E30/108F56 | 04FF/0500 | 057E.7/058A.2 | 0582.2/058E.6/0590.2 | 016C/016E | 020A/020B | 02DA/02E4/02E6 | 0190 |

Adresses des états, cinq indicateurs et principaux opérandes confirmées dans les neuf fenêtres binaires. Les commandes compteur decel sont adjacentes aux commandes accel selon les sept XF3 ; pour les KSJ3, commande decel déduite par homologie et à vérifier avant exploitation. Les limites des états ne servent pas à autoriser ou refuser une connexion.

### 2. Conditions et résultats, exemple ASM ADJMP002

Décélération (108C76–108D9A) : initialisation efface actif/résultat, état 1 attend ms_idle_afr_ignition (056C.7, ne pas confondre avec papillon fermé). Etat 2 calcule le seuil dépendant du régime via 108D88 : table id_dtest_enbd, régime 00B4, résultat 02D0 ; l'état 2 démarre le compteur 0168 depuis A5+0190 lorsque le taux de régime 00B6 est inférieur ou égal au seuil signé. Etat 3 retourne à 2 si la décélération ne satisfait plus le seuil, ou à 1 si la garde tombe ; si compteur <=0 et conditions conservées, 108D4E pose id_dtest_passed et passe à 4. Etat 4 maintient le résultat jusqu'à perte de la garde. Aucun ordre externe de décélération.

Accélération (108D9C–108FF8) : état 1 attend boucle de ralenti ouverte (056B.0 à zéro) et fin de ralenti accéléré id_fidl_complete (057F.3), charge le délai A5+0194 ; état 2 attend ms_idle_afr_ignition, expiration du délai et taux de régime >= seuil signé A5+018E. Etat 3 maintient ces conditions pendant le compteur chargé depuis A5+0192, sinon retourne à 2 ou 1. A expiration, 108EDE pose le feed-off et 108FD2 calcule la position IAC cible = position interne 0306 moins résultat de la table id_atest_ff indexée par le taux de régime, et charge une vitesse depuis A5+0018 ; cette consigne n'est pas un déplacement mécanique indépendant vérifié. Etat 4 ne pose le résultat à 108F68 que lorsque le taux de régime est >0, la position interne égale la cible et les gardes amont applicables ; il efface feed-off et passe à 5. Sorties sur perte des conditions, notamment effacement actif/feed-off et cible à zéro (108F0C et 108F3A). Etat 5 efface le résultat sur perte de conditions. Le code comporte des appels suivis de poursuite du chemin ; ne pas simplifier ces branches en garantie de sécurité ou de succès. Le signe et les seuils sont confirmés sur l'ASM ADJMP002 et motifs de comparaison homologues vérifiés sur les neuf BIN ; les gardes complètes des variantes restent à qualifier. Le résultat signifie une détection estimée de débrayage, pas un test de patinage ni une mesure d'usure.

### 3. Quatre nouveaux mots extraits des 24 blocs MM2

Extraction BE16 signée à base calibration + offset du tableau (huit octets contigus), avec contrôle des dix SHA déclarés, tailles et identifiants de blocs T03-D. Ordre : id_atest_enbi (tr/min/s), id_dtest_tdcs, id_atest_tdcs, id_atest_hold_off (tdcs, conversion temporelle spécifique encore à confirmer).

| Calibrations | Nombre de blocs | Seuil accel | Compteur decel | Compteur accel | Délai inhibition |
|---|---:|---:|---:|---:|---:|
| Mini MPI adhme002/005 et VVC ksh3e005/007, ksh8e005/008, kshbe005/008 | 12 | 200 | 12 | 7 | 50 |
| KV6 knh7e012 (base 15C00) | 1 | 5000 | 300 | 9 | 75 |
| KV6 kph7e012 (base 17A78) | 1 | 5000 | 6 | 9 | 75 |
| NOSELECT, toutes images distinctes | 10 | 100 | 300 | 300 | 300 |

Valeurs de fichiers, non valeurs actives. Les deux calibrations KV6 du même MM2 diffèrent fortement sur le compteur decel (300 contre 6, facteur 50) : ne pas appliquer un délai universel. Le seuil decel n'est pas un mot constant, il dépend d'une table selon le régime. Les valeurs de table, la cadence réelle des compteurs, les consommateurs du résultat et les voies 21/23 restent à rechercher. KMJ7V001 et KSJBI009 sans MM2. Aucun déclenchement diagnostique indépendant ni arrêt sûr prouvé. Ne pas solliciter le moteur ou l'embrayage sur cette seule preuve. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run. T05 reste ouverte.


## T05-B — Compteurs synchronisés au moteur et voies de lecture des moniteurs (07/12/2026)

Base ded92794f4bfab183772092e804f2b5d07624d18. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T05-A, T03-C, T04-D et rapport 36 consultés. Neuf BIN, ASM et XF3 ADJMP002 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus ; sources SESSION 356 mems2jprotocol.h b730dcc4bda22d59bda0d73517c1fab3e3221ad3. Aucun nouveau calcul MM2.

### 1. Base des compteurs : événements angulaires, pas temps fixe

Recherche du motif d'appel de groupe déjà caractérisé T03-C, cette fois avec correspondance simultanée des deux compteurs et commandes T05-A : index=(adresse compteur-base A1)/2 ; commande=A0 initial-nombre+index. Un seul groupe correspondant aux deux compteurs sur chaque BIN, indices 0 et 1. Cela confirme aussi les commandes decel des deux KSJ3 par le groupement. Même fonction générique de 52 octets sur 9/9 : 7200 0320 56C8 FFFC 5340 6D26 0810 0001 6712 5271 0200 6808 33BC 7FFF 0200 4210 6000 000E 5371 0200 6A06 4271 0200 4210 60D0 4E75. Commande 1 décrémente, saturation à zéro et désarmement si négatif ; voir T03-C, sans compter une nouvelle découverte de cette fonction générique.

| ROM | Chargement groupe | Routine commune | Appel externe du parent du groupe | Garde angulaire RAM | Nombre compteurs groupe |
|---|---|---|---|---|---:|
| ADJMP002 | 1059E0 | 105A7C | 101122 | 0078 | 7 |
| ADJMP003 | 1059E0 | 105A7C | 101122 | 0078 | 7 |
| KMJ7P003 | 10690C | 1069A8 | 10181A | 0092 | 7 |
| KMJ7V001 | 106A00 | 106A9C | 1017E2 | 0092 | 7 |
| KSJ3P008 | 105BF2 | 105C8E | 101112 | 0078 | 6 |
| KSJ3P010 | 105BC6 | 105C62 | 101124 | 0078 | 6 |
| KSJBI009 | 105BC6 | 105C62 | 101124 | 00CC | 6 |
| KSJBP005 | 105BA2 | 105C3E | 101112 | 0078 | 6 |
| KSJBP007 | 105BC6 | 105C62 | 101124 | 0078 | 6 |

Les neuf groupes sont conditionnés par CMPi.W #0, adresse angulaire (0078/0092/00CC), suivi de BNE.s +10 hex. Le parent (groupe-5C hex) est appelé par BSR.L derrière une seconde garde homologue (CMPi.W #0, BNE.s +0C). ADJMP002 ASM 1010D4–1010DC : division signée par 12 hex (=18), reste stocké en 0078 ; XF3 cr_cylinder_position, facteur 10 degrés. 101114–101122 : appel lorsque reste nul ; 1059D8–1059EC : garde répétée puis groupe. Les XF3 définissent les trois délais en tdcs, événements de point mort haut. Le compteur ne représente pas des millisecondes et ne doit pas être multiplié par le pas nominal 10 ms du test T03. La durée réelle dépend du régime et du nombre d'événements angulaires ; aucune conversion universelle en secondes, fréquence physique ou cadence sur véhicule revendiquée. Le délai inhibition et le compteur accel partagent le même registre (T05-A), mais sont chargés à des phases distinctes.

### 2. Voie 21/61 et réutilisation des fenêtres 23/63

Contrôle ciblé des 295 descripteurs / 805 segments du rapport 36 avec les nouvelles cibles T05-A uniquement : deux états, cinq indicateurs (octets sources), quatre octets de compteurs, deux commandes, deux octets seuil decel calculé, quatre octets vitesse/position feed-off, deux octets du taux de régime, et huit octets de calibration A5. Format ID/masque/nombre BE16 puis segments adresse BE16/espace/longueur, terminateurs FFFF vérifiés. Aucun chevauchement avec segment RAM direct (espace 0) ni A5 pour les mots de calibration. Ce constat est borné aux descripteurs, ne couvre pas les copies indirectes ou chemins spéciaux. Pas de nouveau balayage des cibles T04.

Les cinq octets indicateurs sont déjà inclus dans la fenêtre 21 octets programmée, 45/45 cibles (bits distincts, éventuels octets partagés). Les deux états sont à +11/+12 de la base lambda ; la proposition T04 d'étendre 11 à 14 octets suffit donc également à T05. Les trois mots complémentaires sont situés dans les 30 premiers octets depuis la base de la fenêtre des écarts de régulation, seuil à +16, vitesse à +26, position à +28. La fenêtre de 26 octets proposée T04 ne couvre pas les deux derniers mots. Une longueur 30 entrerait en collision avec la fenêtre injection transitoire de 30 octets ; 31 octets évite toutes les tailles existantes et couvre les trois mots, ainsi que les quatre mots T04, avec un octet terminal non interprété.

| ROM | Offsets des cinq indicateurs (décimaux, dans 21 octets) | Fenêtre combinée proposée 31 octets |
|---|---|---|
| ADJMP002 | 2/14/6/18/20 | 02C0–02DE |
| ADJMP003 | 2/14/6/18/20 | 02C0–02DE |
| KMJ7P003 | 2/14/6/18/20 | 0368–0386 |
| KMJ7V001 | 2/14/6/18/20 | 036C–038A |
| KSJ3P008 | 2/14/6/18/20 | 02D8–02F6 |
| KSJ3P010 | 2/14/6/18/20 | 02D8–02F6 |
| KSJBI009 | 2/14/6/18/20 | 031E–033C |
| KSJBP005 | 2/14/6/18/20 | 02CA–02E8 |
| KSJBP007 | 2/14/6/18/20 | 02CA–02E8 |

Les deux extensions combinées 11→14 et 6→31 représentent +28 octets sur une rotation complète existante, sans nouvelle demande pour les états, indicateurs et trois mots T05, ni les mots T04 ; elles restent des propositions documentaires, pas des changements de SESSION 356. La taille 31 distincte doit rester compatible avec la corrélation, les bornes, la portée par page et la fraîcheur. Pour les deux compteurs, commandes et taux de régime, des lectures complémentaires séparées restent à examiner ; ne pas annoncer tous les champs disponibles sans nouvelle interrogation. Les quatre mots de calibration contigus pourraient être lus en huit octets avec la base active vérifiée avant/après, sous réserve de plage et session valides. Aucune adresse extrapolée, aucun bridage.

### 3. Suite

Restent les tables calibrées id_dtest_enbd et id_atest_ff, consommateurs des résultats, vérification des déclenchements diagnostiques et sorties sûres. Aucun envoi ECU ; aucune validation matérielle. T05 reste ouverte ; T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune compilation ni run.


## T05-C — Tables calibrées, consommateurs des résultats et recherche du lancement (07/12/2026)

Base 52028d1e1e4010edf3f47847595bd8ea181fc10c. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T05-A/B et T04-C/D conservés. Sources effectivement lues : neuf BIN, ASM et XF3 ADJMP002 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, dix MM2 distincts sur main 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71. Extraction nouvelle des tables pointées, sans refaire les quatre mots ni les compteurs T05-A/B.

### 1. Deux tables par calibration (48 tables sur 24 blocs)

ADJMP002 ASM 108D88 et 108FD2 : index de pointeur A5+1D5A (seuil décélération) / A5+1D5C (correction accélération). Routine commune 103EE0 : MOVEA.W (A5,D1.W),A0 puis ADDa.L A5,A0 ; deux dimensions signées positives ; axes et données BE16. Pour dimension Y=1, branche 103FA4–103FC8 : interpolation entière signée MULS/DIVS, utilisation du point d'extrémité hors intervalle, retour D1. Entrées seuil = régime, correction = taux de variation du régime. Vérification des deux indices immédiats dans les helpers homologues neuf BIN, extraction des pointeurs signés et des dimensions/axes/données dans les dix MM2 (SHA déclarés, tailles et identifiants de blocs T03-D contrôlés). Toutes les 48 tables ont Y=1, X entre 2 et 6, axes strictement croissants ; les mots qui suivent les données appartiennent à d'autres structures et ne sont pas inclus.

| ROM | Indices A5 seuil/correction | Pointeurs relatifs blocs nommés | Pointeurs NOSELECT |
|---|---|---|---|
| ADJMP002 | 1D5A/1D5C | 08EC/087C | 07B4/07CC |
| ADJMP003 | 1DF4/1DF6 | 08F2/0882 | 07BA/07D2 |
| KMJ7P003 | 1DF2/1DF4 | 0BF6/0B18 | 081C/0834 |
| KMJ7V001 | 1DE0/1DE2 | MM2 absent | MM2 absent |
| KSJ3P008 | 1D22/1D24 | 0924/08BA | 07A6/07BE |
| KSJ3P010 | 1D20/1D22 | 0922/08B8 | 07A4/07BC |
| KSJBI009 | 1D0C/1D0E | MM2 absent | MM2 absent |
| KSJBP005/007 | 1D0C/1D0E | 091E/08B4 | 0790/07A8 |

| Bloc (nombre) | Axe régime tr/min | Seuil tr/min/s | Axe accélération tr/min/s | Correction brute |
|---|---|---|---|---|
| Mini MPI/VVC (12) | 1100,1500,1775,2075,2400 | -360,-650,-900,-1020,-1480 | 550,1000 | 0,0 |
| KV6 knh7e012 (1) | 1000,2450 | -8000,-8000 | 550,1000 | 0,0 |
| KV6 kph7e012 (1) | 1000,1250,1500,1750,2000,2450 | -1000,-1200,-1350,-1400,-1400,-1450 | 550,1000 | 0,0 |
| NOSELECT (10) | 1850,2000,2500,3000,5000 | 0,-100,-100,-75,-50 | 1850,2000,2500,3000,5000 | 0,-100,-100,-75,-50 |

Les 14 blocs nommés ont une correction de table nulle aux deux points, donc nulle dans l'interpolation de cette table ; cela ne signifie pas absence de mouvement IAC ni correction totale nulle : la position est construite depuis la position interne et peut être modifiée en aval (section 2). Les valeurs NOSELECT de correction sont signées négatives ; conserver les bruts, ne pas les convertir en déplacement physique certain ni présumer cette sélection active. XF3 id_atest_ff : 0,5 pas/unité, mais ne pas transformer une valeur hors plage de définition en verdict de défaut. Le seuil dynamique de décélération est déjà calculé en RAM (T05-A), il serait préférable de lire cette valeur plutôt que de reproduire une calibration d'origine fixe. Lecture active des tables possible en principe via 23/63 avec pointeur de calibration actif, indices de pointeurs puis en-têtes et données, bornes et fraîcheur à contrôler ; tailles constatées 12 à 28 octets, pas une limite universelle de format. Aucune lecture ECU effectuée.

### 2. Consommateurs des signaux sur neuf BIN

Balayage aligné des BTST immédiats absolus courts/longs des trois bits T05-A hors enveloppe et corps accel/decel. Sites homologues : résultat accel et résultat decel testés dans la routine de demande de régulation (branches BNE.s +66 et +5C hex, vers le même chemin que le résultat IAC T04-C), feed-off testé dans deux consommateurs (BEQ.s +1C et +0E). Un ou deux autres tests du résultat decel par ROM.

| ROM | Résultat accel | Résultat decel (régulation) | Feed-off (2 sites) | Autres tests decel |
|---|---|---|---|---|
| ADJMP002 | 10A698 | 10A6A2 | 109A1C/10AA1A | 10E64A/10E6B0 |
| ADJMP003 | 10A698 | 10A6A2 | 109A1C/10AA1A | 10E752/10E7B8 |
| KMJ7P003 | 10BA10 | 10BA1A | 10AD94/10BD92 | 10FB16/10FB7C |
| KMJ7V001 | 10BBF2 | 10BBFC | 10AF76/10BF74 | 1105D4 |
| KSJ3P008 | 10AC0C | 10AC16 | 109F9E/10AF8E | 10ED16 |
| KSJ3P010 | 10AC4E | 10AC58 | 109FD2/10AFD0 | 10EBBE |
| KSJBI009 | 10A852 | 10A85C | 109BD6/10ABD4 | 10E7C2 |
| KSJBP005 | 10A82C | 10A836 | 109BB0/10ABAE | 10E79C |
| KSJBP007 | 10A852 | 10A85C | 109BD6/10ABD4 | 10E7C2 |

ASM ADJMP002 : 109A1C–109A3C, sous garde préalable, modifie la cible 02DC en tenant compte de deux positions auto-feed-forward 02F0/02EC et de la limite A5+0022 (comparaison signée). 10AA1A–10AA30 copie la cible 02DC et la vitesse 02DA vers la position/vitesse commandées 00D0/00D2, identifiées stp_cmd_position/stp_cmd_speed par les XF3 RAM (ne pas confondre avec adresses de calibration homonymes). 10A698/10A6A2 : les résultats contribuent à la demande de régulation, sous gardes prioritaires T04-C. 10E64A et 10E6B0 influencent aussi l'automate orf_calc_pw_mult_sv (coupure/reprise de carburant), identifié par XF3 à 051E ; ce n'est pas un DTC. Autres variantes : sites homologues confirmés, détail des branches vérifié sur ADJMP002 seulement.

### 3. Lancement indépendant : constat négatif borné

Balayage des neuf BIN, toutes formes de branche 6xxx courtes/mots/longues CPU32 (y compris conditionnelles) et JMP/JSR absolus longs, sources hors intervalle enveloppe T04-C jusqu'à entrée moniteur IAC exclue, cibles dans ce même intervalle couvrant les deux automates et helpers. Un seul transfert externe par BIN, BSR.L du parent de régulation vers l'enveloppe (adresses T04-C). Aucun transfert supplémentaire vers le milieu d'un corps. Ce contrôle ne couvre pas les appels calculés, les écritures indirectes ni toutes les formes de transfert. Les résultats sont naturellement produits par les conditions moteur, pas par une commande dédiée démontrée ; ne pas proposer B2/B5 comme lancement ou arrêt de ces tests. Sorties naturelles et effacements de signaux T05-A conservés. Aucun essai actif ni validation mécanique. T05 reste ouverte pour la vérification finale des voies de lecture complémentaires compteurs/taux et des dépendances de déclenchement indirect. T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T05-D — Lectures complémentaires ciblées, gardes communes et clôture documentaire (07/12/2026)

Base 36bd8daacf72cbbc96db294f57c78e9763bbb81a. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T05-A/B/C, T04-D, T03 et acquis 137/140 conservés. Neuf BIN archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 et sources SESSION 356 mems2jprotocol.h b730dcc4bda22d59bda0d73517c1fab3e3221ad3 effectivement lus. Nouveau travail : contrôle des gardes directes et des écritures extérieures des deux états, choix de lectures des compteurs et du taux de variation. Pas de nouveau balayage des tables 21 ni des MM2.

### 1. Gardes et réinitialisation : limites du déclenchement indirect

Balayage aligné des BTST immédiats absolus courts et longs dans les deux automates et helpers (entrée decel à entrée accel+25E hex exclue). Exactement trois couples adresse/bit par ROM : 5 tests de boucle fermée, 9 tests de stratégie injection/allumage de ralenti, 5 tests de fin de ralenti accéléré. Aucun BTST direct du masque de forçage B5, de B2 ou d'un bit de requête diagnostique identifié dans ces corps ; les 19 tests de bits immédiats par ROM sont tous les gardes déjà identifiées symboliquement dans ADJMP002 (T05-A). Ne pas généraliser à d'autres formes de lecture ou aux routines appelées.

Recherche séparée des MOVE.B #imm et CLR.B absolus courts/longs en dehors de ces corps vers les deux octets d'état et les deux commandes de compteur : quatre écritures retrouvées par ROM, toutes MOVE.B #0 vers les états, en deux chemins collectifs. Les deux écritures accel sont chacune à +6 hex des écritures decel du tableau. Les deux chemins sont ceux de remise à zéro de la chaîne de ralenti T04-C ; aucune écriture directe externe de commande compteur parmi les formes examinées. Aucun test déclenché par un arrêt/réarmement volontaire de B5 démontré. Les effets indirects de B5 sur la boucle fermée, de B2 sur la position et d'autres commandes sur les conditions moteur ne constituent pas une commande dédiée ni une garantie de déclenchement ou d'arrêt sûr.

| ROM | Boucle fermée RAM.bit | Stratégie ralenti RAM.bit | Fin ralenti accéléré RAM.bit | Remises à zéro decel ROM |
|---|---|---|---|---|
| ADJMP002 | 056B.0 | 056C.7 | 057F.3 | 10A8DC/10A92E |
| ADJMP003 | 0575.0 | 0576.7 | 0589.3 | 10A8DC/10A92E |
| KMJ7P003 | 0640.0 | 0641.7 | 0654.3 | 10BC54/10BCA6 |
| KMJ7V001 | 0648.0 | 0649.7 | 065C.4 | 10BE36/10BE88 |
| KSJ3P008 | 058F.0 | 0591.0 | 05A3.5 | 10AE50/10AEA2 |
| KSJ3P010 | 058D.0 | 058F.0 | 05A1.5 | 10AE92/10AEE4 |
| KSJBI009 | 05CF.0 | 05D1.0 | 05E3.5 | 10AA96/10AAE8 |
| KSJBP005 | 057B.0 | 057D.0 | 058F.5 | 10AA70/10AAC2 |
| KSJBP007 | 057B.0 | 057D.0 | 058F.5 | 10AA96/10AAE8 |

### 2. Lecture à la demande : trois fenêtres restantes

Les indicateurs, états, seuil dynamique et consignes feed-off sont couverts par la proposition de fenêtres communes T04/T05 de T05-B. Les compteurs, octets de commande et taux de régime ne sont pas inclus dans ces fenêtres. Trois fenêtres exactes de 4, 2 et 2 octets suffisent pour ces cinq informations complémentaires (deux mots compteurs signés, deux octets commande bruts, un mot taux de régime signé) ; 27/27 fenêtres dans les plafonds RAM du lot 140 et sous 34 octets. Adresses T05-A/B/C. Ne pas ajouter ces trois requêtes à la rotation normale. Les tailles 4/2/2 ne sont pas uniques ; elles sont réservées ici à une observation à la demande, exclusive et séquentielle, jamais à une corrélation uniquement par taille dans le polling normal. Variante de réutilisation : le taux commence à six octets avant la fenêtre purge/position de 24 octets (mems2jprotocol.h 529–543) sur 9/9, mais l'extension simple à 30 octets entre en collision avec injection transitoire, et 31 avec la proposition T05-B ; inutile de changer la fenêtre de purge si la mesure n'est pas demandée.

| ROM | Compteurs 4 octets | Commandes 2 octets | Taux régime 2 octets |
|---|---|---|---|
| ADJMP002 | 0168–016B | 0200–0201 | 00B6–00B7 |
| ADJMP003 | 0168–016B | 0200–0201 | 00B6–00B7 |
| KMJ7P003 | 01A0–01A3 | 027A–027B | 00D4–00D5 |
| KMJ7V001 | 01A2–01A5 | 027D–027E | 00D4–00D5 |
| KSJ3P008 | 0172–0175 | 0213–0214 | 00B6–00B7 |
| KSJ3P010 | 0172–0175 | 0213–0214 | 00B6–00B7 |
| KSJBI009 | 01BE–01C1 | 025C–025D | 010A–010B |
| KSJBP005 | 016C–016F | 020A–020B | 00B6–00B7 |
| KSJBP007 | 016C–016F | 020A–020B | 00B6–00B7 |

Total 8 octets utiles, 3 demandes et 3 réponses, 38 octets de sérialisation idéale incluant longueur/checksum (7 octets demande, N+3 réponse), 36,54 ms minimum à 10400 bauds 8N1 hors délais ECU/PC, écho, attente, autres lectures ou erreurs. Le taux de régime est déjà calculé par l'ECU : ne pas le remplacer par une dérivée de deux échantillons PC asynchrones. Le mécanisme de lecture exclusive beginObservationRead, contrôle de l'identité, de la réception fraîche et des séquences est déjà utilisé dans readStoppedIacObservation (2634–2657). Cette fonction existante exige moteur arrêté (2591–2592) ; elle ne doit pas être présentée comme une observation effective des moniteurs en fonctionnement. Toute proposition d'observation moteur tournant doit réutiliser les contrôles de transport sans détourner cette protection ni modifier le polling, conserver horodatages et disponibilité par champ, et corréler aux mesures communes 61/09 régime et 61/14 boucle fermée. Une lecture successive n'est pas atomique ; absence d'une transition n'est pas preuve d'échec. Pas de lecture sur véhicule réalisée.

### 3. Bilan et statut T05

Critère documentaire du plan couvert : deux moniteurs de débrayage par variation du régime, conditions et résultats, paramètres et tables de référence, comptage lié aux PMH, influence sur régulation et injection, voies de lecture complémentaires, recherche bornée du lancement et de l'arrêt. T05 clôturée sur constat documentaire, pas comme fonction de test atelier disponible. Aucun lancement indépendant démontré, aucun arrêt indépendant garanti, pas de valeur active ou validation mécanique ; à conserver dans T11/T12. T03 demeure reportée non cochée. Prochaine recherche T06. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T06-A — Test de charge inconnue : tension batterie et apprentissage IAC (07/12/2026)

Base 5de1767e176c66ccc2d93bb362b91086a0f46935. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), plan T01–T05 conservé. Neuf BIN, sept XF3 et ASM ADJMP002 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau travail : distinguer le test de charge et l'apprentissage de position de base, sans refaire les moniteurs T04/T05. SESSION 356 inchangée.

### 1. Test de charge : quatre états et deux signaux transitoires

Motif aligné sur neuf BIN : deux BCLR immédiats absolus courts suivis de CLR.W D1, MOVE.B état,D1, CMPi.W #4,D1 puis table de quatre cibles. Une occurrence complète par BIN, concordance des sept XF3 pour état et bits ; KSJ3 par homologie de code. Les deux BCLR précèdent le répartiteur : réussite et échec sont effacés à chaque invocation, et non mémorisés comme défauts. La colonne ROM indique le premier BCLR, pas l'entrée de la fonction (quatre octets avant sur ADJMP002). Adresses et bits dans les neuf motifs, ainsi que les deux opérandes tension et les offsets de calibration, vérifiés.

| ROM | Premier BCLR ROM | Etat test RAM | Requête RAM.bit | Réussite RAM.bit | Echec RAM.bit | Tension référence/résidu RAM | Tension courante RAM | A5+ hystérésis/incrément/filtre | BSET requête ROM | BTST réussite/échec ROM |
|---|---|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 10AACA | 04FD | 0575.2 | 0580.2 | 057D.0 | 05A2/05A4 | 0292 | 0210/020E/0160 | 108646/1086B8 | 10868C/1086A8 |
| ADJMP003 | 10AACA | 0507 | 057F.2 | 058A.2 | 0587.0 | 05AA/05AC | 0292 | 0210/020E/0160 | 108646/1086B8 | 10868C/1086A8 |
| KMJ7P003 | 10BE42 | 05C6 | 064A.2 | 0655.2 | 0652.0 | 0676/0678 | 0332 | 022C/022A/017C | 1099BE/109A30 | 109A04/109A20 |
| KMJ7V001 | 10C024 | 05CC | 0652.2 | 065D.3 | 065A.1 | 067E/0680 | 0336 | 0234/0232/0184 | 109BA0/109C12 | 109BE6/109C02 |
| KSJ3P008 | 10B03E | 0520 | 0599.3 | 05A4.4 | 05A1.2 | 05C6/05C8 | 02AA | 0228/0226/017A | 108BC8/108C3A | 108C0E/108C2A |
| KSJ3P010 | 10B080 | 051E | 0597.3 | 05A2.4 | 059F.2 | 05C2/05C4 | 02AA | 0226/0224/0176 | 108BFC/108C6E | 108C42/108C5E |
| KSJBI009 | 10AC84 | 0561 | 05D9.3 | 05E4.4 | 05E1.2 | 0606/0608 | 02F2 | 0212/0210/0162 | 108800/108872 | 108846/108862 |
| KSJBP005 | 10AC5E | 050D | 0585.3 | 0590.4 | 058D.2 | 05B2/05B4 | 029E | 0212/0210/0162 | 1087DA/10884C | 108820/10883C |
| KSJBP007 | 10AC84 | 050D | 0585.3 | 0590.4 | 058D.2 | 05B2/05B4 | 029E | 0212/0210/0162 | 108800/108872 | 108846/108862 |

ASM ADJMP002 10AAC6–10AB8E : état 0 initialise sous garde et passe à 1 ; en état 1, première requête 0575.2 provoque le filtrage de la tension courante dans la référence (10AB90–10ABB8), puis pose le signal d'échec à 10AB16 et passe à 2. Ce premier signal d'échec n'est donc pas une preuve de panne électrique. Etat 2 attend une nouvelle requête et passe à 3. Etat 3 compare la tension courante V à la référence R et à R-H (H = hystérésis) par comparaisons signées :
- V < R-H : échec, retour état 2.
- R-H <= V <= R : réussite, retour état 2.
- V > R : incrément de la référence de A5+020E (10ABBA), réussite, retour état 2.
Le second test V >= R-H est répété dans le code ; en présence de valeurs stables, les trois cas ci-dessus couvrent les comparaisons. Les lectures successives de la tension ne sont pas un échantillon atomique. Ce test ne mesure ni courant ni couple de charge et ne commande pas un consommateur électrique à lui seul. Les XF3 ADJMP002 identifient 0292 ms_battery_voltage et 05A2 id_dbpos_bv_max, facteur 0,001 V/unité. Les mêmes motifs de comparaison, transitions, filtrage et incrément sont visibles sur les neuf BIN. Pas de seuil universel de tension ni de diagnostic batterie établi.

### 2. Relation avec l'apprentissage de base

ASM ADJMP002 108584–1086EA : la routine d'apprentissage (six états, 04EC) appelle le test à 10858C puis efface la requête à 108592 avant son propre répartiteur. Après le délai initial et la stabilité des conditions (compteurs 0160 et 013A), pose de la requête à 108646 et attente en état 4. A 108688–1086D4, l'apprentissage est effectué si réussite ou position de base mémorisée > position interne courante ; en cas d'échec et position de base < position courante, une nouvelle requête est posée. Sur perte de l'autorisation, retour à l'attente. La réussite est donc un critère d'apprentissage, et non un verdict de réparation. La routine 1087D4–10881C filtre la différence position interne 0306 moins correction 0300, conserve le résidu 059C, plafonne par A5+016A et borne à zéro la valeur de base 059A. Unité XF3 : 0,5 pas. Ceci est une position de base apprise, non une mesure de course mécanique.

Contrôle ciblé des BCLR/BSET et BTST immédiats absolus courts/longs des trois bits du tableau hors corps du test : cinq sites homologues par image (un effacement de requête, deux poses, deux lectures de résultat) ; aucune autre occurrence directe de ces formes trouvée. Détail complet des six états lu sur ADJMP002 seulement ; autres variantes à confirmer au prochain lot. Ce balayage ne couvre pas toutes les écritures indirectes ni les appels calculés. Aucun lancement atelier indépendant démontré.

### 3. Première possibilité de lecture

Les trois indicateurs requête/réussite/échec sont dans la fenêtre RAM 21 octets existante de SESSION 356, mems2jprotocol.h b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 308–326, pour les neuf cartes (27/27 cibles). Ne pas confondre les signaux fugitifs avec un DTC ou un échec persistant. L'état du test est à +25 de la base lambda pour les neuf cartes ; la fenêtre actuelle de 11 octets ne le contient pas. L'état de l'apprentissage est nommé sur sept XF3, sa carte complète et les voies 21/23, les calibrations actives et les valeurs des MM2 restent à qualifier. Aucun changement de lecture ni d'affichage effectué. T06 ouverte. T03 reportée non cochée. Aucun programme, DLL, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T06-B — Calibrations de charge et conditions d'apprentissage IAC (07/12/2026)

Base 3f1d4503a179c8d3ad0e454c7ba47e79d190b096. AGENTS.md et REGISTRE.md consultés (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T06-A et travaux antérieurs conservés. Neuf BIN, ASM et XF3 ADJMP002 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 et dix MM2 distincts sur main 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71 effectivement lus. Nouveau travail : automate d'apprentissage, producteurs de l'autorisation, onze mots de calibration ; pas de reprise des MM2 T03–T05.

### 1. Carte d'apprentissage sur neuf firmwares

À partir du BCLR de requête T06-A, le répartiteur à +6 hex comporte CLR.W D1, MOVE.B état,D1, CMPi.W #6,D1 et table de six cibles. Les fenêtres homologues +40 et +15A hex identifient les chargements des deux délais, l'autorisation, les positions de base/résidu, les deux fenêtres de calibration et les gardes. Concordance des sept définitions XF3 du lot T06-A ; deux KSJ3 par homologie. Les adresses de compteurs/commandes sont distinctes des mots de calibration portant parfois la même adresse numérique.

| ROM | BCLR requête ROM | Etat apprentissage RAM | Etat test RAM | Autorisation RAM.bit | Base/résidu RAM | Compteur initial/commande | Compteur stabilité/commande | A5+ huit mots | A5+ trois mots tension |
|---|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 108592 | 04EC | 04FD | 0578.1 | 059A/059C | 0160/01FC | 013A/01E9 | 0160–016F | 020C–0211 |
| ADJMP003 | 108592 | 04F6 | 0507 | 0582.1 | 05A2/05A4 | 0160/01FC | 013A/01E9 | 0160–016F | 020C–0211 |
| KMJ7P003 | 10990A | 05B5 | 05C6 | 064D.1 | 066E/0670 | 0198/0276 | 016A/025F | 017C–018B | 0228–022D |
| KMJ7V001 | 109AEC | 05BB | 05CC | 0655.2 | 0676/0678 | 019A/0279 | 016A/0261 | 0184–0193 | 0230–0235 |
| KSJ3P008 | 108B14 | 050F | 0520 | 059C.3 | 05BE/05C0 | 016A/020F | 013C/01F8 | 017A–0189 | 0224–0229 |
| KSJ3P010 | 108B48 | 050D | 051E | 059A.3 | 05BA/05BC | 016A/020F | 013C/01F8 | 0176–0185 | 0222–0227 |
| KSJBI009 | 10874C | 0550 | 0561 | 05DC.3 | 05FE/0600 | 01B6/0258 | 018E/0244 | 0162–0171 | 020E–0213 |
| KSJBP005 | 108726 | 04FC | 050D | 0588.3 | 05AA/05AC | 0164/0206 | 013C/01F2 | 0162–0171 | 020E–0213 |
| KSJBP007 | 10874C | 04FC | 050D | 0588.3 | 05AA/05AC | 0164/0206 | 013C/01F2 | 0162–0171 | 020E–0213 |

### 2. Conditions d'autorisation (exemple ASM ADJMP002)

108712–1087A0 calcule le bit id_dbpos_learn_status, avec les gardes suivantes identifiées par XF3 RAM :
- paramètre frc_id_dbpos nul ; papillon fermé ; huile complètement chaude ;
- aucune demande de climatisation ni de compensation batterie, adaptation non inhibée par défaut ;
- si capteur de vitesse véhicule présent : véhicule immobile et vitesse valide ;
- température liquide supérieure ou égale à la limite basse, strictement inférieure à la limite haute ;
- vitesse de déplacement IAC demandée (id_req_step_speed) nulle ; bit défaut VVT non posé.

Les mêmes séquences de comparaisons et branches des gardes sont homologues 9/9, signification des noms contrôlée directement sur ADJMP002. L'état 1 attend la fin des rampes de consigne ralenti, charge le délai initial ; état 2 attend son expiration et l'autorisation, charge le délai de stabilité ; état 3 à expiration pose la requête ; les contrôles de boucle fermée, de perte d'autorisation et de sortie de l'état 4 sont détaillés T06-A. L'autorisation seule n'est pas une preuve d'apprentissage achevé. 1086EC initialise la position de base à min(défaut,max) si le bit d'utilisation des données par défaut au démarrage est posé (pd_data_default_warning 0221.1). 1087A2–1087D2 impose également cette valeur lorsque frc_id_dbpos est non nul ou lorsque la garde interne 021F.7 est posée (symbolique NULL, signification non inventée). Cette voie de calibration n'est pas un ordre diagnostique ni une autorisation de modifier la calibration.

### 3. Extraction de onze mots par bloc (264 mots)

Décodage signé BE16 des huit mots contigus à A5+base du tableau, puis trois mots contigus de tension ; contrôle des SHA déclarés, tailles et identifiants de blocs T03-D. Ordre des huit mots : filtre, température basse, température haute, délai stabilité, délai initial, maximum position de base, défaut position de base, paramètre force. Trois mots tension : référence par défaut, incrément, hystérésis. Les deux ROM sans MM2 restent sans valeur de référence.

| Blocs (nombre) | Huit mots bruts | Trois mots tension bruts |
|---|---|---|
| Mini MPI adhme002/005 (2) | 800,3532,3752,300,8,80,40,0 | 13500,10,52 |
| VVC KSJ3 ksh3e005/007 (4) | 800,3532,3732,100,20,130,80,0 | 13500,10,52 |
| VVC KSJBP ksh8e005/008, kshbe005/008 (6) | 800,3532,3772,100,20,130,80,0 | 13500,10,52 |
| KV6 knh7e012 (1) | 400,3582,3732,100,20,100,56,0 | 13500,5,80 |
| KV6 kph7e012 (1) | 400,3582,3732,100,20,100,50,0 | 13500,5,80 |
| NOSELECT (10) | 400,3332,3632,500,30,160,60,0 | 14000,10,52 |

Conversion XF3 (définitions ADJMP002 et T06-A) : température brute ×0,1 −273,2 °C ; délai stabilité ×0,01 s, délai initial ×1 s (bases physiques des compteurs à confirmer dans le prochain lot) ; position de base ×0,5 pas ; tension ×0,001 V. Mini MPI : plage 80 ≤ T <102 °C, 3 s stabilité, 8 s délai initial, maximum de base 40 pas, défaut 20 pas. VVC : 80 ≤ T <100/104 °C, 1 s stabilité, 20 s délai initial, maximum 65 pas, défaut 40 pas. KV6 : 85 ≤ T <100 °C, 1 s stabilité, 20 s délai initial, maximum 50 pas, défaut 28/25 pas. NOSELECT : 60 ≤ T <90 °C, 5 s stabilité, 30 s délai initial, maximum 80 pas, défaut 30 pas. Ces maxima sont des limites de l'apprentissage de base et non des courses mécaniques ou des limites à imposer par le PC. Tous les blocs ont force à zéro ; ne pas en déduire une valeur active universelle.

Référence tension des blocs nommés 13,5 V, incrément 10 mV Mini/VVC ou 5 mV KV6, hystérésis 52 mV Mini/VVC ou 80 mV KV6. NOSELECT 14 V, 10 mV, 52 mV. Référence adaptative : ne pas traiter 13,5 V comme seuil de panne ou condition fixe du véhicule. Routine de filtre ADJMP002 103ECC–103EDE : D4=D2+100*tronc((D1-D2)/D3) avec opérations signées 32 bits ; D3 est le mot filtre brut 800 ou 400, équivalent nominal respectivement à un diviseur de 8 ou 4 en négligeant la troncature. Le mot XF3 affiché 8/4 n'est pas une constante de temps en secondes. Pas d'implantation PC du filtre, ni de division avec calibration non vérifiée.

### 4. Lecture et suite

Les neuf états apprentissage sont à +8 de la base lambda déjà programmée (11 octets SESSION 356, preuve T06-A/B), donc disponibles dans la réponse existante si reçue, mais pas décodés en champ dédié. L'état du test reste à +25 ; ne pas confondre les deux automates. Les deux fenêtres de calibration 16 et 6 octets respectent la taille maximale 34 ; lecture possible à la demande via pointeur actif et contrôle des bornes/fraîcheur/stabilité avant et après (T03-E), aucune lecture réelle. Reste à confirmer les groupes de compteurs, voies 21/23 de l'ensemble, lancement indépendant et arrêt. T06 reste ouverte, T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T06-C — Commandes des temporisateurs et couverture des fenêtres existantes (07/12/2026)

Base 4e6e16b1d5443c6d5a2aa0e21ae84f530396f146, branche fix-documentary-additive-session-161-20261118. AGENTS.md et REGISTRE.md relus ; preuves T06-A/B conservées. Nouveau contrôle ciblé ASM ADJMP002 (blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb), XF3 (38ebfa26bab99893678cebe2dfe541cd1849a0e2) et plan de lecture SESSION 356 (b730dcc4bda22d59bda0d73517c1fab3e3221ad3).

### Temporisateurs ADJMP002

1085DC–1085EE charge la calibration A5+0168 dans RAM 0160, commande 01FC remise à zéro puis à 1. 108608–10861A charge A5+0166 dans RAM 013A, commande 01E9 remise à zéro puis à 1. XF3 confirme commandes 0 = arrêté, 1 = décroissant ; 2 et 5 invalides, 3 croissant, 4 maintien décroissant, 6 maintien croissant. Ces derniers états sont définis par XF3 mais non produits par cette routine. 10862C–108634 efface commande et compteur initial et revient à état 1 si la garde 056B.0 est absente ; 10865C–108664 efface commande et compteur stabilité et revient à état 2 si autorisation perdue alors que compteur positif ; 108676–10867E les efface et revient à état 1 si la garde 056B.0 est absente sur cette voie. Attention : 10863E–10864C teste d'abord l'expiration du compteur stabilité et pose la requête si <=0 avant les contrôles de perte d'autorisation de cette branche. Ne pas assimiler requête à succès. Les unités XF3 sont 1 s et 0,01 s ; routine générique de décompte et cadence réelle non établies. Aucun nouveau contrôle des neuf ROM revendiqué pour ces instructions.

### Couverture calculée des lectures existantes

Comparaison arithmétique des neuf cartes T06-B avec les bases effectivement présentes dans mems2jprotocol.h (fenêtres lambda 11 octets, flags 21 octets). Ce n'est pas une nouvelle extraction ROM.

| ROM | Offset état apprentissage / lambda | Offset état test / lambda | Offset autorisation / flags | Base position RAM |
|---|---:|---:|---:|---|
| ADJMP002 | 8 | 25 | 12 | 059A |
| ADJMP003 | 8 | 25 | 12 | 05A2 |
| KMJ7P003 | 8 | 25 | 12 | 066E |
| KMJ7V001 | 8 | 25 | 12 | 0676 |
| KSJ3P008 | 8 | 25 | 12 | 05BE |
| KSJ3P010 | 8 | 25 | 12 | 05BA |
| KSJBI009 | 8 | 25 | 12 | 05FE |
| KSJBP005 | 8 | 25 | 12 | 05AA |
| KSJBP007 | 8 | 25 | 12 | 05AA |

Résultat : autorisation à +12 dans les neuf fenêtres flags existantes, état apprentissage à +8 dans les neuf fenêtres lambda ; les deux champs ne sont pas explicitement décodés dans les constructions de fenêtres examinées. Etat du test à +25 hors fenêtre lambda actuelle. Une extension à 26 octets couvrirait cet état, mais sa compatibilité avec le routage, les autres lectures et l'intégrité de la réponse reste à contrôler avant proposition. La position de base et son résidu forment quatre octets contigus selon T06-B ; aucune lecture supplémentaire effective ni raccordement établi ici. Aucun lancement indépendant ou arrêt diagnostique démontré. T06 reste ouverte ; T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T06-D — Décompte, service 21 et lecture complémentaire (07/12/2026)

Base df985f3b00292ab481c0bc2105a3a43ba0e5f4cc. AGENTS.md et REGISTRE.md relus, T06-A/B/C conservés. Neuf ASM et neuf BIN effectivement lus depuis ef3a6a52844fa535f903e58dc3a177de55db6ac3 ; SESSION 356 mems2jprotocol.h b730dcc4bda22d59bda0d73517c1fab3e3221ad3. Nouveau contrôle des groupes de décompte et des intersections des descripteurs 21 avec les cibles propres à T06.

### 1. Groupes de temporisation

Pour chaque groupe, A0 pointe après les octets de commande, A1 au premier mot compteur, D0=N. La boucle BTST bit 0,-(A0), DBNE, SUBQ.W #1,D0 associe la commande C à l'adresse A1+2*(N-(A0_initial-C)). Bit 0 autorise l'évolution, bit 1 choisit croissance/décroissance. SUBQ.W #1 suivi de BPL conserve zéro pendant un tick ; au passage négatif, effacement du compteur et de la commande. Donc zéro n'implique pas immédiatement commande arrêtée. Croissance saturée à 32767 et commande effacée. Les 18 correspondances compteur/commande ci-dessous concordent exactement avec T06-B.

| ROM | Routine commune | Groupe stabilité A0/A1/N (hex) | Groupe initial A0/A1/N (hex) | Diviseurs stabilité/initial |
|---|---|---|---|---|
| ADJMP002 | 105A7C | 1F8/128/18 | 200/158/8 | 10/1024 |
| ADJMP003 | 105A7C | 1F8/128/18 | 200/158/8 | 10/1024 |
| KMJ7P003 | 1069A8 | 26F/150/1D | 27A/18A/B | 10/1024 |
| KMJ7V001 | 106A9C | 271/150/1D | 27D/18A/C | 10/1024 |
| KSJ3P008 | 105C8E | 208/12A/19 | 213/15C/B | 10/1024 |
| KSJ3P010 | 105C62 | 208/12A/19 | 213/15C/B | 10/1024 |
| KSJBI009 | 105C62 | 254/17C/19 | 25C/1AE/8 | 10/1024 |
| KSJBP005 | 105C3E | 202/12A/19 | 20A/15C/8 | 10/1024 |
| KSJBP007 | 105C62 | 202/12A/19 | 20A/15C/8 | 10/1024 |

ADJMP002 1059F2–105A2A : groupe stabilité tous les 10 appels, initial tous les 1024 appels. Appel depuis interruption 103FE4–10405E, BSR 103FEE. Initialisation 103FD2–103FE2 avec registre FFFFFA22 chargé 0552. XF3 documente 0,01 s et 1 s respectivement ; la période physique exacte de l'interruption et la tolérance de l'oscillateur ne sont pas prouvées. Le rapport des périodes par logiciel est 102,4, pas 100 ; ne pas annoncer un chronométrage physique exact.

### 2. Voie 21 : contrôle ciblé négatif

Neuf BIN, bases et terminateurs de T04-D réutilisés, nouveau test d'intersection sur 14 groupes par carte : les deux compteurs (2 octets chacun), deux commandes, deux états, position/résidu (4), tension référence/résidu (4), requête/réussite/échec/autorisation (quatre octets), calibration A5 IAC (16) et tension (6). Format des segments identique à T04-D ; espace 0 RAM, 40 hex ROM, autres A5. Résultat : 0 intersection sur 295 entrées/805 segments ; terminateurs FFFF conformes pour les neuf tables. Pas de preuve d'absence de copie indirecte ou de traitement hors table. Les trois bits de T06-A et l'autorisation T06-C restent récupérables via 23, pas via ces descripteurs 21.

### 3. Transport 23 et proposition de lecture à la demande

SESSION 356, lignes 633–666 : adresse 24 bits, longueur 1–34, retour 63 + exactement N octets sans adresse ; décodeur BE signé ou non signé, masques de bit, contrôle des bornes. Lignes 1627–1634 : beginObservationRead utilise le même contexte exclusif, refuse si requête en cours ou identité vide ; 1638–1690 : réponse en attente non terminale, refus terminal sans valeur, réponse de longueur incorrecte non attribuée. 3051–3061 : les retours 63 sont routés au contexte RAM, non à une lecture ordinaire. Une extension à 26 octets est compatible en principe avec le décodeur générique, mais entre en collision de longueur avec la proposition de fenêtre test de régulation T04-D (26 octets) ; ne pas utiliser la longueur seule comme identifiant. Aucune modification du plan courant. Préférer pour les essais une lecture à la demande : état test seul (1 octet), deux compteurs séparés (2 octets chacun), deux octets de commande séparés, et bloc position/résidu plus référence tension/résidu (12 octets contigus, référence à +8 dans les neuf cartes T06-A/B). Ne décoder que les champs prouvés. Pas de polling global ; ne pas supposer que les impulsions fugitives soient toutes capturées. Les fenêtres sont des propositions statiques, non des résultats de lecture ECU. Identité connue pour l'adressage complémentaire uniquement, jamais condition de connexion ou décodage commun.

T06-A avait déjà établi les cinq accès directs aux trois bits hors corps du test : ne pas les recompter. Pas de nouveau déclenchement indépendant ni arrêt diagnostique démontré dans ce lot ; restent les transferts complémentaires et la clôture documentaire. T06 ouverte, T03 reportée non cochée. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T06-E — Recherche du déclenchement et de l'arrêt indépendants, bilan documentaire (07/12/2026)

Base 0330da8f34d607970aaaee5fa95a3ceebdea19a2. AGENTS.md et REGISTRE.md relus (blobs inchangés c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T06-A/B/C/D conservés. Neuf ASM et neuf BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau contrôle : appels externes vers l'intégralité des deux corps d'automates et accès absolus directs aux deux octets d'état (distinct des trois bits déjà contrôlés T06-A).

### 1. Chaîne d'appel sur neuf firmwares

| ROM | Entrée apprentissage | Appel test dans apprentissage | Entrée test | Appel extérieur vers apprentissage |
|---|---|---|---|---|
| ADJMP002 | 108584 | 10858C | 10AAC6 | 109CB8 |
| ADJMP003 | 108584 | 10858C | 10AAC6 | 109CB8 |
| KMJ7P003 | 1098FC | 109904 | 10BE3E | 10B030 |
| KMJ7V001 | 109ADE | 109AE6 | 10C020 | 10B212 |
| KSJ3P008 | 108B06 | 108B0E | 10B03A | 10A23A |
| KSJ3P010 | 108B3A | 108B42 | 10B07C | 10A26E |
| KSJBI009 | 10873E | 108746 | 10AC80 | 109E72 |
| KSJBP005 | 108718 | 108720 | 10AC5A | 109E4C |
| KSJBP007 | 10873E | 108746 | 10AC80 | 109E72 |

Balayage des neuf BIN, origine 100000 hex, pas deux octets, formes BRA/BSR courtes, mots et longues CPU32, JMP/JSR absolus longs et PC relatifs d16. Cibles paires dans [entrée apprentissage, entrée+166 hex] ou [entrée test, entrée+C8 hex] ; sources situées dans ces deux corps exclues. Une seule occurrence externe par image, confirmée par ASM : appel parent vers entrée apprentissage figurant dans le tableau. Aucun autre transfert direct trouvé, y compris vers le milieu des deux corps. Sur ADJMP002 le parent 109C88–109CBE appelle onze routines dont apprentissage en dernier, parent appelé depuis sub_10D77E+1E ; test appelé par apprentissage avant effacement de la requête. Pas de preuve d'une voie atelier séparée. Le balayage ne couvre pas transferts calculés, conditionnels, écritures indirectes ou autres corps auxiliaires.

### 2. Accès directs aux états et abandon naturel

Recherche textuelle intégrale des opérandes absolus courts/longs ($adresse).w/.l des deux octets RAM (cartes T06-A/B) dans chacun des neuf ASM. 12 occurrences apprentissage (1 lecture, 11 écritures immédiates) et 7 occurrences test (1 lecture, 6 écritures immédiates) par image, soit 171 occurrences, toutes dans les deux corps respectifs. Séquences de valeurs écrites identiques : apprentissage 1,2,3,1,4,2,1,5,4,2,1 ; test 1,2,3,2,2,2. Aucun accès direct supplémentaire retrouvé et aucun retour explicite à état 0 par ces écritures. Cela n'exclut ni initialisation de RAM par plage ni réinitialisation collective ni transfert indirect.

Sur ADJMP002 1086C6–1086D4 : en état 4, perte d'autorisation sur cette branche entraîne retour à état 2 ; 1086D8–1086E8, en état 5, perte de la garde 056B.0 entraîne retour état 1. Ces transitions ne sont pas un ordre d'arrêt externe et ne garantissent pas à elles seules la remise à zéro de l'automate de charge. La routine auxiliaire 10ABDE–10ABF2 rétablit la référence batterie depuis A5+020C et efface son résidu sous garde 021F.7 ; elle n'écrit pas l'état du test. Ne pas présenter une réinitialisation d'adaptations (C9, déjà documentée) ni une libération générale comme un arrêt individuel de T06.

### 3. Bilan T06

Rôle, résultats transitoires, conditions d'apprentissage et voies de lecture documentés T06-A–D ; recherche de déclenchement et arrêt distincts menée à un constat négatif borné T06-E. Classer T06 comme surveillance diagnostique potentielle en lecture seule, pas comme test actif disponible : état apprentissage et autorisation dans fenêtres existantes, état test et compteurs en lecture complémentaire proposée, calibrations de référence MM2 distinctes des calibrations actives. Aucun nouveau DTC. Cadence physique, valeurs actives, capture des impulsions et comportement réel restent non validés. Aucune commande indépendante démontrée ; ne pas inventer de commande ni ajouter d'écriture RAM.

Clôture documentaire T06 selon le même critère que T04/T05, sans clôturer les validations matérielles ni prétendre à une intégration. T03 reste reportée non cochée. Prochaine recherche T07 : autotest calculateur, reprendre les preuves T01-G sans refaire l'inventaire C8. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T07-A — C8 : distinction des résultats ROM et conversion analogique (07/12/2026)

Base 6356942c8ecce57080c9c653445f9c12af48c9f2. AGENTS.md et REGISTRE.md relus (blobs c6b9c71075ef938562e89a6aec0f1278adf59c15 / bf6b7a63afd3928d771277d1df85e029c464c5ca), T01-C/G réutilisés ; neuf BIN, neuf ASM, sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau travail : producteurs du résultat C8, portée et garde de lecture, sans recompter le contrôle ROM déjà attribué.

### 1. Deux indicateurs distincts dans le résultat 73 C8 xx

Balayage aligné des neuf BIN pour les accès directs BSET/BCLR/BCHG/BTST immédiats absolus courts/longs et CLR.B/MOVE.B immédiat absolu court/long vers l'octet résultat de T01-G. Trois sites par image : deux BSET #2 dans la routine analogique et un BSET #0 dans le contrôle ROM. Aucun effacement direct de ces formes ni autre producteur de bit immédiat trouvé. Cela ne couvre ni les écritures indirectes, ni les écritures par mot/long ou l'initialisation collective.

| ROM | Octet résultat RAM | Producteur bit 0 ROM | Producteurs bit 2 ROM | Garde de lecture RAM.bit |
|---|---|---|---|---|
| ADJMP002 | 050A | 10368C | 100DA6/100DC2 | 0576.4 |
| ADJMP003 | 0514 | 10368C | 100DA6/100DC2 | 0580.4 |
| KMJ7P003 | 05D4 | 1049C2 | 100DA6/100DC2 | 064B.4 |
| KMJ7V001 | 05E1 | 104ACE | 100D86/100D9C | 0653.4 |
| KSJ3P008 | 052D | 1036D2 | 100DA6/100DC2 | 059A.5 |
| KSJ3P010 | 052B | 10368E | 100DA6/100DC2 | 0598.5 |
| KSJBI009 | 056E | 10368E | 100DA6/100DC2 | 05DA.5 |
| KSJBP005 | 051A | 10367C | 100DA6/100DC2 | 0586.5 |
| KSJBP007 | 051A | 10368E | 100DA6/100DC2 | 0586.5 |

ADJMP002 ASM 100D2E–100DCA : configuration de conversion, attente bit 7 registre matériel FFFFFC1F, lecture de deux mots depuis la zone FFFFFD00, index C et B. Index C : pose bit 2 si résultat signé hors [510,514] inclus ; index B : pose bit 2 si hors [0,2] inclus. Huit ASM homologues ont ces deux comparaisons, sauf KMJ7V001 qui conserve [510,514] pour index C mais ne contrôle que >2 pour index B (100D96–100D9C). Les nombres sont bruts, non des tensions de sonde. Attribution : échec du contrôle interne des conversions analogiques, distinct du bit 0 intégrité ROM. Ne pas attribuer une sonde particulière ni affirmer une panne physique du convertisseur plutôt que de sa référence/circuit sans preuve. Les deux sites de pose de bit 2 partagent le même indicateur, donc un seul nouveau résultat distinct. Les autres bits restent inconnus. Le contrôle 31 C8 appelle la routine ROM, pas cette routine analogique : 33 C8 lit un résultat partagé et ne garantit pas que les conversions ont été retestées à la demande.

### 2. Portée du contrôle ROM et fraîcheur

ADJMP002 ASM 103656–103694 : D1 initial 1FFFF hex, LSR.L #1 donne FFFF ; D2 copie puis SWAP donne zéro dans son mot bas. La boucle DBF D1 réalise 65536 additions de mots depuis 100000 ; D2 décrémenté devient négatif et quitte la boucle. Couverture théorique 131072 octets, plage 100000–11FFFF, somme modulo 65536 comparée à AA55. La signature commune 9/9 est un acquis T01-G. Les BIN disponibles sont plus courts ; aucune complétion artificielle ni affirmation de somme valide des ROM physiques. Les bits 0 et 2 sont des indicateurs de résultat posé, pas une preuve de fraîcheur. C8 n'efface pas bit 0 sur succès. Un résultat nul n'est donc pas à lui seul la preuve qu'un autotest a été exécuté ou que tout le calculateur est sain.

### 3. Lecture et conditions

Format positif contenu 73 C8 xx, trois octets (T01-C), constructeur copie l'octet entier ; vérification complémentaire des chemins de construction ADJMP002, KMJ7V001, KSJBP007. La garde de lecture (tableau) doit être à zéro ; nom XF3 kp_self_test_in_progress confirmé par position de bit dans six fichiers (ADJMP002/003, KMJ7P003, KSJBI009, KSJBP005/007), absent de KMJ7V001 XF3 et non disponible pour KSJ3. Balayage aligné des neuf BIN pour BTST/BSET/BCLR/BCHG immédiats absolus de ce bit : une seule occurrence, BTST au constructeur 33 C8, par image. Aucun producteur direct de ces formes retrouvé ; ne pas conclure que le bit n'est jamais utilisé, les écritures collectives/indirectes restent à qualifier. Les gardes locales d'exécution 31 C8 contrôlent régime nul dans les neuf BIN (CMPi.W #0, RAM B4/D2/108 selon carte ; BNE saute l'appel et pose un drapeau d'erreur). Réutiliser la protection, ne pas confondre refus avec mesure. Aucun envoi réel.

Bilan : un nouveau résultat diagnostique récupérable via 33 C8, masque 04, à distinguer du masque 01 déjà connu. Ce n'est pas encore un DTC standard ni une preuve de panne individuelle de sonde. Le code SESSION 356 mems2jprotocol.h ne contient pas de raccordement C8 explicite repéré par recherche self-test/0xC8/checksum ROM. Pas d'intégration. T07 reste ouverte : initialisation/effacement de l'octet, autres producteurs, accès et fraîcheur du résultat, contrôle analogique et autres autotests. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T07-B — Chemin naturel du contrôle analogique et fraîcheur (07/12/2026)

Base 8239cdab3aed2cde3e65f7c41f27247ca3c60b19 ; AGENTS.md et REGISTRE.md relus, neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau contrôle ciblé sur la provenance temporelle du masque 04, sans recompter T07-A.

Dans les neuf ASM : 10097A lit l'état octet, 10097E compare à 2, 100982 exclut les états >=2 ; 100984–10098A dispatch, entrée 0 à 100996. Appels 100996, 10099A, 10099E (sub_100C48, contenant le contrôle analogique T07-A) puis 1009A2 écrit 1 dans l'état. La deuxième entrée à 1009AC est distincte. Adresses état : ADJMP002/003 01A2 ; KMJ7P003 01E0 ; KMJ7V001 01E2 ; KSJ3P008/010 01AE ; KSJBI009 01FA ; KSJBP005/007 01A8. Aucun CLR ou MOVE.B #0 direct vers ces adresses dans les lignes ASM portant la notation absolue ($adresse) ; les initialisations indirectes ou collectives ne sont pas couvertes. Sur ADJMP002, l'appel 103D88 vers 10094E rejoint 100978 via 100952. Le résultat analogique est donc produit dans un chemin conditionné par l'état 0, qui passe à 1 après retour ; pas une mesure rafraîchie par chaque lecture 33 C8 ni un effet du lancement 31 C8. Le moment de réinitialisation de l'état, l'effacement collectif de l'octet résultat et la durée de conservation restent non établis. Ne pas présenter un masque 04 absent comme réussite fraîche ; conserver la valeur brute et distinguer résultat disponible et test exécuté. Aucun nouveau DTC, aucune intégration, aucune commande ECU, aucun run. T07 reste ouverte.


## T07-C — Initialisation collective du résultat C8 (07/12/2026)

Base bc8f1f9abe6f035035aef2071e45389173a0cbcd ; AGENTS.md, REGISTRE.md, T07-A/B et lot 122 relus. Neuf ASM de ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouvelle preuve : effacement indirect par parcours RAM, pas une répétition des accès absolus T07-A.

Dans les neuf images, les octets de l'entrée vecteur initial +4 donnent 0000041C (adresse relative). La séquence d'initialisation 1007E6/1007EC fixe D0=0 et D1=borne exclusive. 1007F2–1007FC remplit 55 hex octet par octet, 1007FE–10080E vérifie 55 puis écrit AA, 10081C–10082C vérifie AA puis écrit zéro (MOVE.B #0,(a0)+ à 100828). Les deux vérifications conduisent à la suite seulement si le parcours atteint la borne (100812, 100830) ; sinon branche 10094A. Le résultat C8, l'état analogique et l'octet de garde sont tous dans cette plage. Comparaison additionnelle aux intervalles de copie C9 du lot 122, sans refaire l'analyse de C9 : 27/27 adresses couvertes par l'initialisation, 0/27 couvertes par la copie C9.

| ROM | Borne exclue | Résultat C8 | État analogique | Octet garde | Copie C9 inclusive |
|---|---|---|---|---|---|
| ADJMP002 | 071A | 050A | 01A2 | 0576 | 0588–05B3 |
| ADJMP003 | 0722 | 0514 | 01A2 | 0580 | 0590–05BB |
| KMJ7P003 | 07F0 | 05D4 | 01E0 | 064B | 065C–0689 |
| KMJ7V001 | 07F8 | 05E1 | 01E2 | 0653 | 0664–0691 |
| KSJ3P008 | 073E | 052D | 01AE | 059A | 05AC–05D7 |
| KSJ3P010 | 073A | 052B | 01AE | 0598 | 05A8–05D3 |
| KSJBI009 | 0958 | 056E | 01FA | 05DA | 05EC–0617 |
| KSJBP005 | 072A | 051A | 01A8 | 0586 | 0598–05C3 |
| KSJBP007 | 072A | 051A | 01A8 | 0586 | 0598–05C3 |

Conséquence : à l'issue de cette initialisation réussie, les trois octets sont remis à zéro ; un défaut précédemment posé n'est donc pas garanti conservé après une nouvelle exécution complète de cette séquence. Le résultat nul ne prouve toujours pas un autotest achevé. La copie de la page des adaptations C9 ne remet directement à zéro aucun de ces trois octets ; ne pas assimiler C9 à un effacement d'autotest. Les effets indirects éventuels de C9, les autres écritures collectives, les conditions matérielles déclenchant effectivement cette initialisation (contact, alimentation, redémarrage), les autres autotests et la lecture réelle restent à qualifier. Aucun nouveau DTC ni commande, aucun changement de production ni run. T07 reste ouverte.


## T07-D — Autres contrôles d'initialisation et résultat du contrôle de deux mots RAM (07/12/2026)

Base 3e3e85fe707d7997951a78025732dca1ea51e1d6 ; AGENTS.md, REGISTRE.md, plan T01–T07 relus. Neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus et mems2jprotocol.h SESSION 356 consulté. Nouveau travail : distinguer les contrôles de démarrage du résultat C8 et déterminer une lecture exploitable, sans recompter l'initialisation T07-C.

1. Registres CPU : 16 destinations D0–D7, A0–A6 et SP dans les neuf ASM, séquences 10041C–1006D6 avec motifs 55555555/AAAAAAAA, comparaisons et branche d'échec vers 10094A, boucle NOP/BRA à 10094A/10094C. Contrôle RAM initiale T07-C utilise également cette boucle en cas d'échec de comparaison. Ces échecs peuvent empêcher la poursuite normale de l'initialisation ; aucun retour diagnostique individuel établi, ne pas déduire une panne CPU ou RAM d'une seule absence de communication.

2. Marqueur ROM : 100900–100914, compare le mot ROM +410 à A55A, pose bit 0 de D7 si différent, chemin normal conditionné par D7 nul à 100852–100858. Vérification du marqueur, distincte du calcul de somme ROM C8. Aucun résultat séparé exporté démontré. Ne pas assimiler le marqueur à une vérification d'intégrité complète.

3. Contrôle de deux mots RAM : 1008C8–1008FE dans les neuf ASM. Écrit A55A à 0800 et 5AA5 à 0802, compare les deux mots ; si les deux correspondent, pose un bit à 1008EC, sinon saute cette pose. Puis efface ces deux mots dans les deux cas. Il s'agit d'un indicateur positif de réussite de cette vérification précise, pas de preuve de capacité totale ou de panne mémoire en cas d'absence. Sur KSJBI009 ces adresses sont aussi couvertes par la plage initiale T07-C ; ne pas généraliser l'attribution à une mémoire externe ni présumer qu'elle est obligatoire. Sur ADJMP002 le bit est ensuite lu par masque 40 à 11377A–11378C pour sélectionner deux chemins de traitement ; aucune modification de ces chemins.

| ROM | Octet résultat | Masque | Base fenêtre 23 existante (21 octets) | Offset décimal |
|---|---|---|---|---:|
| ADJMP002 | 0571 | 40 | 056C | 5 |
| ADJMP003 | 057B | 40 | 0576 | 5 |
| KMJ7P003 | 0646 | 20 | 0641 | 5 |
| KMJ7V001 | 064E | 20 | 0649 | 5 |
| KSJ3P008 | 0595 | 80 | 0590 | 5 |
| KSJ3P010 | 0593 | 80 | 058E | 5 |
| KSJBI009 | 05D5 | 80 | 05D0 | 5 |
| KSJBP005 | 0581 | 80 | 057C | 5 |
| KSJBP007 | 0581 | 80 | 057C | 5 |

Les neuf adresses résultent des instructions BSET de 1008EC ; la comparaison aux bases de mems2jprotocol.h lignes 306–325 donne 9/9 à +5. Aucun besoin d'une requête supplémentaire lorsque cette fenêtre est effectivement acquise ; ne pas modifier la rotation ni le programme. Le fichier ne contient pas de champ explicitement nommé test/présence mémoire repéré par recherche ram/memory/test/present ; les autres champs de ces octets utilisent des masques distincts. Attribution uniquement sur cartographie prouvée, pas de bridage par firmware. Lecture physique, persistance, réutilisation éventuelle du bit et couverture de voies 21 non encore vérifiées ; aucun nouveau DTC. T07 reste ouverte. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T07-E — Voie 21 et consommateurs de l'indicateur RAM (07/12/2026)

Base 90cecf18908420c538ea6f9711338dedd0c9ee4a ; branche fix-documentary-additive-session-161-20261118. AGENTS.md et REGISTRE.md relus ; preuves T07-D et bases des tables T04-D réutilisées. Neuf BIN et neuf ASM effectivement récupérés de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Contrôle nouveau limité à l'octet de l'indicateur RAM T07-D : pas de reprise des cibles T04/T05/T06.

| ROM | Octet/masque RAM | Entrées/segments 21 | Intersection RAM directe | Lecture et branche conditionnelle ASM | Appel si bit posé |
|---|---|---:|---:|---|---|
| ADJMP002 | 0571/40 | 32/87 | 0 | 11377A–11378C | 11379E |
| ADJMP003 | 057B/40 | 32/87 | 0 | 11386E–113880 | 113892 |
| KMJ7P003 | 0646/20 | 34/91 | 0 | 114CF6–114D08 | 114D1A |
| KMJ7V001 | 064E/20 | 33/88 | 0 | 114992–1149A4 | 1149B6 |
| KSJ3P008 | 0595/80 | 32/88 | 0 | 113DF6–113E08 | 113E1A |
| KSJ3P010 | 0593/80 | 33/91 | 0 | 113F3E–113F50 | 113F62 |
| KSJBI009 | 05D5/80 | 33/91 | 0 | 113FAC–113FBE | 113FD0 |
| KSJBP005 | 0581/80 | 33/91 | 0 | 113ADE–113AF0 | 113B02 |
| KSJBP007 | 0581/80 | 33/91 | 0 | 113B3E–113B50 | 113B62 |

Méthode : décodage base64 des BIN, table à l'adresse ROM T04-D moins 100000 hex ; en-tête ID/masque/nombre BE16, segments adresse BE16/espace/longueur. Intersection si espace 0 et adresse <= cible < adresse+longueur. 295 entrées / 805 segments, neuf terminateurs FFFF conformes aux adresses T04-D, zéro intersection. Le service 21 par ces descripteurs ne donne donc pas directement cet octet. Limite : les copies indirectes et traitements hors table ne sont pas exclus. La fenêtre 23 existante à +5 reste la voie documentée, sans nouveau polling.

Recherche ASM sur les opérandes absolus explicites ($adresse).w/.l : une pose du bit exact à 1008EC par image ; aucune autre instruction BSET/BCLR/BCHG/BTST sur ce bit exact repérée. Un accès non bit-à-bit à l'octet par image : MOVE.B vers D0, ANDI.L du masque, ANDI.L FF, BEQ.S et appels distincts selon le résultat. Cette observation ne démontre pas l'absence d'écriture indirecte, collective, par adresse calculée ou mot englobant. ADJMP002 : enveloppe 113778 appelée à 113012 et 11332A, appel 11379E si bit posé ou 113DC4 sinon ; 11379E lit l'état 12 et répartit neuf cas, dont des sélecteurs diagnostiques C1/C2 à 113874 et 113898. Le résultat RAM influence donc un chemin de traitement diagnostique ; ne pas assimiler son absence à une panne RAM, ni le forcer pour obtenir des fonctions. Pas de nouvelle attribution de commande active, pas de modification des mécanismes de compatibilité.

Bilan nouveau : voie 21 directe écartée pour cet octet sur les neuf tables, consommateur homologue étendu de 1 à 9 images, aucune nouvelle information diagnostique distincte à compter au-delà de T07-D. La persistance réelle, les écritures indirectes, la portée du chemin alternatif et la lecture matérielle restent non établies. T07 reste ouverte ; T03 reste reportée. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T07-F — Portée du chemin alternatif et conservation du résultat RAM (07/12/2026)

Base 45f0ebaba8ac2db505554b557a184ce3379e688c ; AGENTS.md et REGISTRE.md consultés, plan et T07-C/D/E relus. Neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau contrôle des corps des deux répartiteurs (pas de reprise des descripteurs 21) et rapprochement de l'octet RAM T07-D avec les plages déjà prouvées T07-C.

| ROM | Répartiteur bit posé (9 cas) | Répartiteur bit absent (6 cas) | Etats RAM respectifs | Cibles communes C1/C2 |
|---|---|---|---|---|
| ADJMP002 | 11379E | 113DC4 | 12/13 | 1142A4/11438C |
| ADJMP003 | 113892 | 113EB8 | 12/13 | 114398/114480 |
| KMJ7P003 | 114D1A | 115340 | 12/13 | 115820/115908 |
| KMJ7V001 | 1149B6 | 114FDC | 12/13 | 1154BC/1155A4 |
| KSJ3P008 | 113E1A | 114440 | 12/13 | 114920/114A08 |
| KSJ3P010 | 113F62 | 114588 | 12/13 | 114A68/114B50 |
| KSJBI009 | 113FD0 | 1145F6 | 64/65 | 114AD6/114BBE |
| KSJBP005 | 113B02 | 114128 | 12/13 | 114608/1146F0 |
| KSJBP007 | 113B62 | 114188 | 12/13 | 114668/114750 |

Chaque corps a été délimité par son entrée et la fin de fonction ASM (565 et 186 lignes respectivement, commentaires compris). Comparaison des CMPi.B immédiats sur (A2) pour le premier et (A3) pour le second : les neuf chemins alternatifs comportent une borne 7F et les comparaisons exactes C1,C2,C3,C7,DC,F0,F2,F3 ; les cinq cibles directes C1,C2,C3,C7,F0 sont identiques entre les deux répartiteurs dans chaque image (45/45). DC/F2/F3 impliquent des transitions, non des appels identiques démontrés. Le premier répartiteur possède également des comparaisons absentes du second (dont C5/C6/C9). Exemple ADJMP002 : 113DE6–113DFA répartit selon l'état 13, cas 3/4 rejoignent le défaut de table et remettent cet état à zéro à 113F86 ; C1/C2 à 113E3A/113E5E rejoignent les mêmes cibles que 113874/113898. Les gardes propres au chemin restent présentes. Ce sont des comparaisons internes, pas un inventaire de services K-Line ; la portée externe et le transport ne sont pas démontrés par cette seule analyse. Ne pas supprimer une commande K-Line, autoriser une fonction sur cette base ou forcer le bit. Aucun nouveau test actif établi.

Conservation : comparaison des neuf octets T07-D aux bornes exclusives d'initialisation et intervalles inclusifs C9 déjà vérifiés T07-C : 9/9 sous la borne de remise à zéro, 0/9 dans la copie C9. Le bit est donc initialement nul après le parcours RAM réussi avant sa pose conditionnelle à 1008EC ; la copie directe C9 ne le couvre pas. Recherche supplémentaire des instructions ASM à suffixe .b/.w/.l portant un opérande absolu explicite ($adresse).w/.l dans les quatre adresses de départ possibles (cible-3 à cible), filtrée sur la largeur susceptible de chevaucher l'octet sans être un accès byte exact déjà contrôlé T07-E : aucune occurrence retenue. Ce contrôle borné n'exclut pas les autres syntaxes, copies indirectes ou accès calculés. Ne pas promettre la persistance entre lectures, sessions, contacts ou alimentations, ni présenter l'absence du bit comme un DTC. La preuve de remise à zéro concerne l'exécution complète de l'initialisation, pas un simple changement de session diagnostique.

Bilan : aucun gain en nombre de DTC ou commandes actives ; distinction des deux chemins et des limites de fraîcheur précisée. La nature du transport de ces répartiteurs, la lecture réelle et les éventuelles écritures indirectes restent non démontrées. T07 reste ouverte pour la qualification finale des résultats C8 et du statut de test en cours, sans reprendre les inventaires précédents. T03 reportée non cochée. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T07-G — Refus de lecture, indicateur de garde et clôture documentaire (07/12/2026)

Base 230cfe7c63f64c50e6e98533686eb34caabb0f5f ; AGENTS.md, REGISTRE.md et plan relus, T01-G et T07-A/F conservés. Neuf BIN effectivement lus depuis ef3a6a52844fa535f903e58dc3a177de55db6ac3 ; mems2jprotocol.h SESSION 356 lignes 306–370 consultées. Nouveau contrôle : résoudre les branches de refus et leurs appels, vérifier la possibilité d'observer la garde sans nouvelle fenêtre.

| ROM | Constructeur 33 C8 | Appel branche refus | Constructeur refus | Garde RAM/masque | Base fenêtre 23 |
|---|---|---|---|---|---|
| ADJMP002 | 111DA6 | 111DEC | 10BD70 | 0576/10 | 056C |
| ADJMP003 | 111E98 | 111EDE | 10BE78 | 0580/10 | 0576 |
| KMJ7P003 | 113320 | 113366 | 10D0E8 | 064B/10 | 0641 |
| KMJ7V001 | 10D290 | 10D2D4 | 10D56A | 0653/10 | 0649 |
| KSJ3P008 | 112544 | 11258A | 10C2E8 | 059A/20 | 0590 |
| KSJ3P010 | 11256A | 1125B0 | 10C326 | 0598/20 | 058E |
| KSJBI009 | 112152 | 112198 | 10BF2A | 05DA/20 | 05D0 |
| KSJBP005 | 11210A | 112150 | 10BF04 | 0586/20 | 057C |
| KSJBP007 | 112168 | 1121AE | 10BF2A | 0586/20 | 057C |

Neuf constructeurs vérifiés en binaire : BTST immédiat absolu long 0839 (court 0838 sur KMJ7V001), suivi de BNE.S 663C. Si bit nul, longueur utile 3, addition 40 au SID, copie de l'octet résultat dans troisième position ; sinon branche BNE puis BSR.L 61FF (BSR.W 6100 pour KMJ7V001). Cibles résolues par déplacement signé depuis PC+2. Les neuf cibles ont le même corps à adresses RAM près, jusqu'au RTS : choisissent le SID d'origine selon les bits C0 de l'octet de longueur, écrivent longueur 3, 7F et code 10, calculent le checksum et fixent longueur transport 5. Pour la demande 33 C8, refus générique 7F 33 10, distinct du résultat 73 C8 xx. Ce code ne prouve pas à lui seul un autotest en cours, car le constructeur de refus est partagé. Les huit ASM où les constructeurs sont représentés en données ne sont pas utilisés pour affirmer une instruction textuelle ; preuve par BIN, ASM KMJ7V001 concordant à 10D290/10D56A.

Les neuf octets de garde se trouvent à +10 décimal de la fenêtre RAM 23 de 21 octets déjà prévue (lignes 306–325), donc aucune nouvelle requête requise si la fenêtre est réellement acquise. Masques 10/20 hex distincts de l'indicateur failed-start 04 des quatre premières cartes (327–331) et des autres champs concernés examinés ; le nom XF3 kp_self_test_in_progress n'est attesté que sur six variantes (T07-A). Le bit testé est démontré 9/9, sa mise à 1 en fonctionnement et sa dynamique ne sont pas démontrées. Ne pas créer de statut « test terminé » par simple négation, ne pas bloquer une connexion ni effectuer d'interrogations globales.

Bilan de clôture T07 : 31 C8 contrôle de somme ROM sous garde régime nul ; 33 C8 renvoie l'octet partagé (bit 0 échec somme ROM, bit 2 échec contrôle interne analogique, autres bits non attribués) ou refus générique ; zéro n'atteste ni l'exécution récente ni le bon état global. Le contrôle analogique suit une initialisation distincte, non relancé par C8 ; les contrôles CPU/RAM/marqueur de démarrage et le bit positif de contrôle de deux mots RAM restent distincts. Aucune nouvelle commande active ni nouveau DTC dans ce lot. Le critère de recherche documentaire T07 est rempli au sens de l'identification des services, contrôles, résultats, conditions et limites. Producteur de garde, persistance physique, transport externe des répartiteurs T07-F, effets indirects et essais réels restent non démontrés ; à conserver au bilan T12 et ne pas annoncer une validation matérielle. T07 cochée documentaire uniquement ; T08 devient courante ; T03 reste reportée. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T08-A — Qualification documentaire de la lecture de sécurité et contrôle de non-répétition (07/12/2026)

AGENTS.md, REGISTRE.md, plan courant et lot 103 relus sur la branche de travail. T07 est clôturée documentaire (T07-G), T03 reste reportée. Le lot 103 avait déjà établi et intégré deux observations distinctes ; elles ne sont pas de nouvelles découvertes.

Sources externes consultées : [PSCAN MEMS2J](https://pscan.uk/features/mems2j.html), qui annonce la lecture de l'état de l'entrée 5AS et des essais sur Mini, Rover 200 BRM et Lotus Elise VVC ; [Blackbox Solutions SM072, copie TMS Mini](https://tmsmini.com/old_content/cooper/BlackBox/LUCAS%20MEMS%202J%20%28SM072%29.htm), section Other, qui confirme un diagnostic de l'entrée de sécurité, séparé des opérations de programmation. Aucune des deux fiches ne fournit le format de réponse, une énumération fiable des résultats d'un test indépendant ou une preuve que leur fonction de lecture correspond à un nouveau service distinct de la lecture déjà intégrée.

Contrôle du code courant : mems2jprotocol.h (blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3), lignes 423–438 et 2027–2042. Les champs ecu_immobilised et security_input_high sont toujours distincts. La lecture de l'entrée se trouve dans le décodeur de bloc standard ; l'état rapporté par l'ECU est un champ complémentaire déjà prévu dans une fenêtre existante, conformément au lot 103. Il ne faut ni assimiler le niveau électrique à une autorisation de démarrage, ni assimiler une absence de réponse à un état normal, ni créer un DTC à partir de ces observations. Aucune requête supplémentaire proposée pour les deux champs déjà acquis. Le nom de symbole déjà recensé ne suffit pas à démontrer une nouvelle fonction de diagnostic ou son résultat.

Validation matérielle à faire avec les commandes normales du véhicule, moteur arrêté, relevé comparatif de l'entrée et de l'état ECU, horodatage et validité des réponses ; conserver séparément l'état inconnu/non lu. Aucun essai de neutralisation, modification de sécurité, donnée secrète, apprentissage ou commande ECU. T08 reste ouverte : format et résultats éventuels d'une fonction de lecture distincte non établis. Aucun code, DLL, affichage, test ou workflow modifié ; aucune compilation ni run.


## T08-B — États documentés du test et distinction du résultat (07/12/2026)

AGENTS.md, REGISTRE.md, T08-A et lot 103 relus sur la branche de travail. Sept XF3 effectivement récupérés dans `firmwares-extraits/Firmware Archive/Rover MEMS 2J/` à ef3a6a52844fa535f903e58dc3a177de55db6ac3 (noms de fichiers minuscules). Nouveau contrôle des descriptions, sans répéter la cartographie du lot 103.

| XF3 | Ligne état de test | Ligne statut séparé | SHA blob |
|---|---:|---:|---|
| adjmp002 | 854 | 1097 | 38ebfa26bab99893678cebe2dfe541cd1849a0e2 |
| adjmp003 | 859 | 1106 | e189b1c685ad0ea19d285812320d6889619b3730 |
| kmj7p003 | 896 | 1150 | 8e7d29a854b499692dd0ea9aa3550852ca552c2b |
| kmj7v001 | 884 | 1122 | 427297dd799014197301152e2c59660d6a2070d8 |
| ksjbi009 | 854 | 1102 | 46ca2475915e9edd8fc1c4eaee493586bf8f2d4f |
| ksjbp005 | 862 | 1107 | 7b9646d1b48a65ab4c5f35a9ef3fb3bd4c7f6812 |
| ksjbp007 | 862 | 1107 | caf379013c0cf0efcd0896cb179b649ac81873fb |

Les sept descriptions de ri_ctrl_diag_test_sv sont identiques : 0 inactive, 1 not testing security status, 2 testing security status. Ces valeurs décrivent l'état du test, pas une réussite ou un échec. La variable ri_security_status distincte possède une plage déclarée 0–7 et description NULL dans les sept XF3 ; aucune correspondance individuelle ni preuve que les huit valeurs sont effectivement produites en service. Les symboles ri_last_security_status et ri_test_in_progress apparaissent aussi 7/7 sans description interprétable dans les entrées relevées. Ne pas extrapoler une polarité, une fraîcheur ou une signification.

Contrôle de non-répétition : mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, recherche des références security/immobilisation ; seuls les champs passifs du lot 103 apparaissent comme observations de sécurité explicites. Aucun champ de retour indépendant nommé comme tel n'a été identifié dans cette recherche textuelle ; cela ne prouve pas l'absence de tout transport indirect. Le [manuel atelier Mini, 5e édition](https://img1.wsimg.com/blobby/go/ddaa615a-fc66-4b68-ab48-3a7d55571ef5/downloads/Rover%20Mini%20Workshop%20Manual.pdf?ver=1675168983856#page=108), section MEMS Description and Operation p. 2 (PDF p. 108, révision 12/96) et p. 6 (PDF p. 112), consulté visuellement, confirme la distinction entre liaison du boîtier antivol et gestion moteur, mais ne spécifie pas les valeurs de retour du test. Aucun nouveau DTC, commande, format de réponse ou voie de lecture démontré. Les deux ROM sans XF3 ne sont pas couvertes par ce lot. T08 ouverte pour qualification d'une lecture diagnostique autorisée et de ses retours ; aucune modification de sécurité, aucune donnée secrète, aucun changement de production, DLL, affichage, test ou workflow, aucun run.


## T08-C — Indicateurs documentés et contrôle du retour DTC (07/12/2026)

Base 6271ca3930dc67cff8ca52de344c5ac27787c3f2, branche fix-documentary-additive-session-161-20261118. AGENTS.md, REGISTRE.md, lot 103 et plan T08-A/B relus. Sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Nouveau contrôle des tables d'énumérations textuelles, distinctes des déclarations de variables examinées à T08-B : les descriptions de deux indicateurs qui n'avaient pas encore été qualifiées sont disponibles dans ces tables.

| XF3 | Ligne dernier état de ligne | Ligne test en cours | Ligne signal de test |
|---|---:|---:|---:|
| adjmp002 | 1810 | 1859 | 1681 |
| adjmp003 | 1819 | 1868 | 1690 |
| kmj7p003 | 1977 | 2017 | 1848 |
| kmj7v001 | 1855 | 1885 | non trouvée dans la table d'énumérations |
| ksjbi009 | 1833 | 1881 | 1939 |
| ksjbp005 | 1837 | 1885 | 1943 |
| ksjbp007 | 1838 | 1886 | 1944 |

Le dernier état de ligne décrit un niveau électrique précédemment observé, non un résultat de réussite ou une autorisation de démarrage. L'indicateur de test distingue absence de test et test en cours, non un résultat final. Le signal de test est décrit inactif/actif dans six tables ; l'absence de cette énumération dans la septième n'établit pas l'absence de la fonction. Ces descriptions sont des métadonnées, pas une preuve de transport ni de valeur en service. Les sept SHA des fichiers sont ceux du tableau T08-B. Pas de nouvelle attribution des valeurs 0–7.

Audit du retour de défaut standard dans mems2jprotocol.h, blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 840–939 : 81 entrées effectivement comptées dans faultBitLabels, zéro libellé explicite de sécurité/antidémarrage/antivol/5AS (recherche textuelle insensible à la casse). Lignes 960–966 et 1049–1058 : absence de donnée distinguée d'un bit effacé ; bits posés non attribués conservés par unassignedFaultBits sans interprétation. Lignes 423–438 et 2027–2042, les deux observations passives restent distinctes, déjà acquises au lot 103/T08-A. Aucun nouveau DTC ni retour indépendant exploitable n'est démontré par cet audit ; il ne prouve pas l'absence d'un défaut de sécurité dans les bits non attribués. Ne pas déduire un défaut du niveau ou de la progression du test, ne pas annoncer un résultat valide en cas de réponse manquante.

T08 reste ouverte : voie de lecture diagnostique dédiée, signification des valeurs de résultat, deux variantes sans XF3 et validation réelle non établies. Périmètre strictement passif ; aucune commande, modification de sécurité, lecture de secret, changement de code, DLL, affichage, test ou workflow, compilation ou run.


## T08-D — Couverture des lectures RAM déjà déclarées (07/12/2026)

Base 489e86e2e774ad823703ff0495054f63883d7ab2, branche fix-documentary-additive-session-161-20261118. AGENTS.md, REGISTRE.md et plan T08-A/B/C relus. Nouveau contrôle arithmétique des intervalles des lectures déjà déclarées, sans refaire les descriptions ni l'audit DTC de T08-C. Sources : sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 (SHA et lignes du tableau T08-B, effectivement récupérés de nouveau), mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 40–58, 240–329, 352–365, 439–495, 499–554.

Méthode : reconstruire pour chaque variante les 14 intervalles déclarés par documentedRam2JReads : injection corrigée/base, durées démarrage, avance, états transitoires, filtre et gains, lambda, états complémentaires, stratégie, synchronisation, transmission, pile, ralenti, position/purge et PWM purge. Les tailles sont respectivement 16 ou 32, 28, 10, 2, 30, 11, 21, 12, 13, 1, 8, 6, 24 et 4 octets. Comparer à l'intervalle de l'octet d'état (SB) et du mot de statut (SW) figurant dans chaque XF3. Couverture complète si la cible est incluse ; intersection partielle si au moins un octet commun. Les intervalles sont calculés à partir des bases et tailles du code, pas à partir d'une capture ECU ; ne pas assimiler la présence dans le plan à une acquisition systématique sur chaque page.

| XF3 | Fenêtres déclarées | Comparaisons | Intersection état | Intersection statut |
|---|---:|---:|---:|---:|
| adjmp002 | 14 | 28 | 0 | 0 |
| adjmp003 | 14 | 28 | 0 | 0 |
| kmj7p003 | 14 | 28 | 0 | 0 |
| kmj7v001 | 14 | 28 | 0 | 0 |
| ksjbi009 | 14 | 28 | 0 | 0 |
| ksjbp005 | 14 | 28 | 0 | 0 |
| ksjbp007 | 14 | 28 | 0 | 0 |
| Total | 98 | 196 | 0 | 0 |

Aucune intersection, même partielle, sur les 196 comparaisons. Une simple extension du décodeur des fenêtres existantes ne suffirait donc pas pour ces deux variables. Ce constat est borné au plan des lectures RAM documentées de SESSION 356 ; il n'exclut pas un retour standard, une copie indirecte ou une lecture diagnostique dédiée. Les deux autres variantes sans XF3 ne sont pas couvertes. Les indicateurs binaires de T08-C ne font pas partie de cette comparaison. Aucun résultat numérique 0–7 interprété, aucune nouvelle requête proposée, aucune modification de sécurité. Conserver les deux observations du lot 103 sans requête supplémentaire. T08 ouverte pour preuve nouvelle d'un retour diagnostique autorisé, de sa signification et de sa validité. Aucun changement de code, DLL, affichage, test ou workflow, aucune commande ECU, compilation ou run.


## T08-E — Vérification du retour standard dans les descripteurs de lecture (07/12/2026)

Base ee6f60dcc1807c44a66ad897df5c98d3a616b953, branche fix-documentary-additive-session-161-20261118. AGENTS.md, REGISTRE.md, T08-A à D et rapport 36 (blob 505b6a543fe02a40958cd7d605fadf3435cbb393) relus. Nouveau contrôle : comparer les deux variables du test T08-B aux segments de lecture standard des sept BIN homologues, et non aux fenêtres déjà examinées en T08-D. Sept BIN et sept XF3 effectivement récupérés de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Les références XF3 restent celles du tableau T08-B.

Contrôle de structure : descripteur constitué d'un identifiant et d'un masque sur un octet chacun, suivi du nombre de segments BE16 ; chaque segment est de quatre octets. Les deux premiers essais de parseur ont été rejetés (taille d'en-tête puis codage du sélecteur d'espace) ; aucun résultat issu de ces essais n'est utilisé. Parcours corrigé validé par le nombre d'entrées du rapport 36, les longueurs non nulles, les trois sélecteurs d'espace observés et le terminateur FFFF de chaque table. Comparaison des intervalles des deux variables uniquement avec les segments RAM directs ; aucune attribution aux segments d'autres espaces ni lecture de données secrètes.

| BIN | Descripteurs | Segments | Segments RAM directs | Intersection état/statut | SHA blob |
|---|---:|---:|---:|---|---|
| adjmp002 | 32 | 87 | 66 | 0/0 | 3c642b22c1bda885440c5e9f96f43a279abf29f0 |
| adjmp003 | 32 | 87 | 66 | 0/0 | dd5d2a5f37b3f5996a257f121df5f372c8fc9832 |
| kmj7p003 | 34 | 91 | 70 | 0/0 | c55c61fb17fae54f3d6b140f2bc714d49ca9bc9f |
| kmj7v001 | 33 | 88 | 67 | 0/0 | 1a990e2fdb1fd1f068baca3bf5e2869e69f0e49c |
| ksjbi009 | 33 | 91 | 70 | 0/0 | 524ac58bee331f509419c95d2c6e34d6440ade9c |
| ksjbp005 | 33 | 91 | 70 | 0/0 | 54e61e6eaf4e76b147613784acd461c417565684 |
| ksjbp007 | 33 | 91 | 70 | 0/0 | 75533dd76d3220d391537427d55fb602801342e5 |
| Total | 230 | 626 | 479 | 0/0 | — |

Bilan : 958 comparaisons d'intervalles sur les 479 segments RAM directs, aucune intersection même partielle. Aucun transfert direct des deux variables par les descripteurs standard examinés, en complément du constat T08-D. Ce résultat ne prouve ni l'absence de copie indirecte ni l'absence de service spécialisé. Deux ROM sans XF3 non couvertes ; indicateurs T08-C non inclus ; valeurs finales et essais réels non établis. Ne pas déduire d'un test inactif un résultat positif ni inventer de DTC. Aucun nouveau retour exploitable établi, aucune nouvelle requête ni intégration proposée. T08 reste ouverte ; prochaine recherche limitée à une éventuelle documentation ou preuve de retour passif indirect, sans neutralisation ni contournement de sécurité. Aucun changement de programme, DLL, affichage, test ou workflow, aucune commande ECU, compilation ou run.


## T08-F — Périmètre du diagnostic et clôture documentaire bornée (07/12/2026)

Base f3d5683aad18c6c7004fd99b4a7ecd737d612591, branche fix-documentary-additive-session-161-20261118. AGENTS.md, REGISTRE.md et plan T08-A à E relus. Nouveau contrôle documentaire de la portée des fonctions de lecture, sans répéter les comparaisons RAM ou les descripteurs des lots D/E.

1. [Manuel constructeur TestBook 2, deuxième édition](https://www.uscars.biz/uscars/mini-documents/Rave_CD_tb22382e.pdf#page=61), section Diagnostics, page imprimée 7 (PDF page 61), consultée visuellement : le tableau MINI distingue MEMS MPI et Security, tous deux à partir du millésime 1997. Il établit deux périmètres de diagnostic, pas le transport d'un résultat du test interne MEMS ni un DTC. Le diagnostic propre au boîtier antivol ne doit pas être confondu avec les observations du calculateur moteur.
2. [Rover MEMS — documentation technique](https://rovermems.com/diagnostics/technical/), section Commands des MEMS 1.3, 1.6 et 1.9 : la lecture de sécurité mentionnée dans cette table ne constitue pas une preuve de compatibilité MEMS 2J. Ne pas transposer son format ni ses valeurs au 2J. [Guide MEMS Mapper EU2](https://andrewrevill.co.uk/MEMSMapperDataLogMEMS2J.htm), instructions de diagnostic en direct : la page décrit lecture de mesures, défauts et journalisation, mais son texte ne spécifie pas de réponse indépendante de test de sécurité. Ce contrôle ne porte pas sur le logiciel exécutable ni sur toutes ses capacités. La fiche officielle SM072 confirme la distinction déjà établie en T08-A entre lecture de l'entrée et opérations de programmation ; corroboration, non nouvelle découverte.

Bilan T08-A à F : deux observations passives déjà intégrées au lot 103, états du test et indicateurs décrits par métadonnées sur sept XF3, résultat final numérique sans interprétation démontrée. Absence d'intersection directe dans les fenêtres RAM existantes (196 comparaisons) et les descripteurs de lecture standard (958 comparaisons) sur les sept variantes documentées. Aucun nouveau DTC ou retour spécialisé/indirect exploitable établi dans les sources examinées. Les deux variantes sans XF3, les copies indirectes possibles et la validation matérielle restent non établies ; aucune affirmation d'absence universelle. Aucune nouvelle commande ni intégration proposée. Conformément à l'orientation AGENTS.md de ne pas poursuivre indéfiniment une piste sans voie de lecture sûre démontrée, clôture documentaire bornée de T08 (pas validation fonctionnelle ni matérielle), réserves conservées pour T12. Réouverture uniquement sur preuve nouvelle d'un retour passif et de son interprétation. T09 devient courante ; T03 reste reportée. Aucun changement de programme, DLL, affichage, test ou workflow, aucune commande ECU, compilation ou run.


## T09-A — B9 : demande normale et état logique de sortie de consommation (07/12/2026)

Base 874dd7e3d31c3b9a1c31fdf2613c63ab885f36df ; AGENTS.md, REGISTRE.md, plan T01-A/B et lots 132/133 relus. Ne pas reprendre B7 : décision utilisateur consignée après lot 200 (R13 reporté). Les 20 sélecteurs du service 30 sont déjà recensés. Le lot 132 attribuait B9 à la sortie d'information de carburant utilisé mais n'établissait pas de lecture de demande normale ; le présent lot traite cette lacune et la distinction entre la demande et l'état logique sélectionné. Neuf ASM et sept XF3 effectivement récupérés de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Pour B9, neuf chemins homologues : test du masque puis du mot de valeur ; écritures BSET/BCLR bit 3 du registre logiciel de sortie. Si aucun forçage diagnostique, le mot de calibration frc_fuel_used (nom attesté dans sept XF3, plage déclarée 0–2) est testé : valeur 1 sélectionne état bas, valeur 2 état haut, sinon le bit de demande normale est testé. Le nom do_fuel_used_request et les libellés off/on sont présents dans les sept XF3. Les deux KSJ3 disposent de chemins homologues, pas de XF3. La sortie logicielle n'est ni une mesure de carburant, ni une mesure électrique indépendante. Ne pas assimiler libération diagnostique à absence de tout forçage de calibration.

| ROM | Début chemin B9 ROM | Mot calibration A5+ | Demande RAM/bit | État logiciel RAM/bit | Décalages fenêtres existantes demande/état |
|---|---|---|---|---|---|
| ADJMP002 | 102B94 | D4 | 056E.1 | 00C2.3 | +2/+6 |
| ADJMP003 | 102B94 | D4 | 0578.1 | 00C2.3 | +2/+6 |
| KMJ7P003 | 10328C | EC | 0643.0 | 00DE.3 | +2/+4 |
| KMJ7V001 | 1033FA | F4 | 064B.0 | 00DE.3 | +2/+4 |
| KSJ3P008 | 102BDA | DC | 0592.1 | 00C2.3 | +2/+6 |
| KSJ3P010 | 102B96 | D8 | 0590.1 | 00C2.3 | +2/+6 |
| KSJBI009 | 102B96 | D6 | 05D2.1 | 0114.3 | +2/+4 |
| KSJBP005 | 102B84 | D6 | 057E.1 | 00C2.3 | +2/+6 |
| KSJBP007 | 102B96 | D6 | 057E.1 | 00C2.3 | +2/+6 |

SHA ASM dans le même ordre : 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb, 630005ea73a7d1e1955841eeacb896d582a7f313, aecb2b378f3196d8fbbd5f428b39316805600138, 05a41053a58e30f97688b89819dbd7186d181080, d70d1b5a18810738ef3b16f248704b6e86b9530e, 14ff63ae9c24b6143a064f899e381322bab02e57, 2cf9c825a9a2a5e1384690f827ffd161262a0e0d, 75a8b11333db6a8e76432269788fe2634f0ac21b, 2bb77161d5108a289ab4f0bcaebc3e6290b5d559. XF3 : SHA déjà consignés T08-B, descriptions do_fuel_used_request lignes 1738/1747/1913/1790/1750/1754/1755 dans l'ordre des sept variantes avec XF3.

Contrôle SESSION 356, mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 : fenêtre de 21 octets des états complémentaires (lignes 306–329), fenêtre de 24 octets position/purge (521–550), 18/18 cibles incluses, sans extension de taille ni requête supplémentaire lorsque les fenêtres sont lues. Lignes 152–165 : observation du masque et de la valeur B9 déjà existante, distincte des deux nouveaux bits candidats ; lignes 2091–2102 : 61/15 décode les onze demandes usuelles, aucune demande fuel_used nommée. Pas de nouveau DTC. Ne pas prétendre que le décodeur expose déjà les deux nouveaux états, ni que les lectures distinctes sont simultanées ; fraîcheur et corrélation à vérifier. Les valeurs actives de calibration, la sortie physique, le montage et les essais réels restent non établis. T09 ouverte : qualifier A0/AA et les autres lacunes restantes sans reprendre B7 reporté, ni les huit sorties déjà raccordées. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T09-B — A0 et AA : sélection de sortie et couverture des lectures (07/12/2026)

Base c98c291c2370c88e9dd99ce4344d7745cdff78c2 ; AGENTS.md, REGISTRE.md, T09-A et lot 132 relus. Neuf ASM et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 effectivement lus. Les SHA des neuf ASM et des sept XF3 sont consignés en T09-A et T08-B. Les identifiants A0 et AA ainsi que les deux demandes normales sont acquis au lot 132 ; ne pas recompter ces fonctions. B7 demeure reporté.

Nouveau contrôle : rechercher, à partir de la base du masque du lot 132, les deux tests successifs masque/valeur et les branches de sélection de chaque sortie. Un chemin correspondant à chaque commande dans chaque ASM, 18/18. A0 sélectionne un bit de sortie logiciel (bit 5) ; AA écrit directement le bit 0 du registre matériel FFFFFA11. En absence de forçage diagnostique, le mot de calibration est comparé à 1 (bit destination effacé) et 2 (bit destination posé), sinon la demande normale sélectionne la destination. Pour A0, demande posée = bit de sortie posé ; pour AA, demande de désactivation posée = bit du registre effacé. Ne pas confondre polarité logique de la demande, valeur de forçage, registre matériel et tension physique. En particulier, la valeur de forçage AA à 1 entraîne un effacement du bit matériel, et non une pose. Les niveaux physiques et les effets sur le véhicule ne sont pas prouvés.

| ROM | A0 début ROM | AA début ROM | Calibration A0/AA A5+ | Demande A0 RAM.bit | Demande AA RAM.bit | Sortie logicielle A0 RAM.bit | Offsets demande A0/AA et sortie A0 |
|---|---|---|---|---|---|---|---|
| ADJMP002 | 10296C | 102910 | CA/C8 | 0579.6 | 057F.4 | 00C1.5 | 13/19/5 |
| ADJMP003 | 10296C | 102910 | CA/C8 | 0583.6 | 0589.4 | 00C1.5 | 13/19/5 |
| KMJ7P003 | 103064 | 103008 | E2/E0 | 064E.6 | 0654.4 | 00DD.5 | 13/19/3 |
| KMJ7V001 | 103176 | 10311A | E8/E6 | 0656.7 | 065C.5 | 00DD.5 | 13/19/3 |
| KSJ3P008 | 102956 | 1028FA | D0/CE | 059E.0 | 05A3.6 | 00C1.5 | 14/19/5 |
| KSJ3P010 | 10296E | 102912 | CE/CC | 059C.0 | 05A1.6 | 00C1.5 | 14/19/5 |
| KSJBI009 | 10296E | 102912 | CC/CA | 05DE.0 | 05E3.6 | 0113.5 | 14/19/3 |
| KSJBP005 | 10295C | 102900 | CC/CA | 058A.0 | 058F.6 | 00C1.5 | 14/19/5 |
| KSJBP007 | 10296E | 102912 | CC/CA | 058A.0 | 058F.6 | 00C1.5 | 14/19/5 |

Sept XF3 confirment les noms frc_extended_pwdn, frc_cruise_disable (plage déclarée 0–2), do_extended_pwdn_req et do_cruise_disable ; lignes des descriptions de demande A0/AA respectivement 1815/1795, 1824/1804, 1982/1962, 1860/1840, 1785/1809, 1789/1813, 1790/1814. Deux KSJ3 : chaînes ASM homologues, pas de XF3.

Contrôle SESSION 356, mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 : les 18 bits de demande sont dans la fenêtre RAM 21 octets (306–329), les neuf bits de sortie logicielle A0 dans la fenêtre 24 octets (528–543) ; 27/27 cibles incluses. Les deux demandes sont déjà décodées par 61/15 (2091–2105, bits 0 et 10), et les masques de forçage A0/AA par auxiliaryOverrideObservation (152–165). Ne pas dupliquer ces lectures. Le bit de sortie logicielle A0 est une observation supplémentaire candidate, sans nouvelle requête ni extension de longueur si la fenêtre est réellement lue. AA écrit un registre périphérique, distinct des fenêtres RAM ordinaires ; aucun retour électrique ni voie de lecture supplémentaire sûre établie pour ce registre, aucune requête proposée.

Les effets de A0 sur le maintien d'alimentation et la sauvegarde, et de AA sur le régulateur, imposent de ne pas présenter ces commandes comme des tests atelier ordinaires sans qualification matérielle. Aucun nouveau DTC. Calibrations actives, montage, fraîcheur et validation physique restent non établis. T09 ouverte ; poursuivre les lacunes restantes, notamment attribution AF/B0 côté boîte sans répéter la preuve de délégation Jatco du lot 133. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.


## T09-C — AF/B0 : constructeurs Jatco et cycle de réponse (07/12/2026)

Base f264e38d238c3dd9144514573dc4f2cfd46c43e9 ; AGENTS.md, REGISTRE.md, T01-A/B/E, T09-A/B et lot 133 relus. Nouvelle vérification limitée à la deuxième variante KMJ7P003 et aux consommateurs/constructeurs de la liaison Jatco sur les deux variantes. Ne pas recompter la délégation déjà démontrée sur KMJ7V001 au lot 133.

Sources réellement récupérées de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 : kmj7p003.bin blob c55c61fb17fae54f3d6b140f2bc714d49ca9bc9f (89088 octets), kmj7p003.asm aecb2b378f3196d8fbbd5f428b39316805600138, kmj7v001.asm 05a41053a58e30f97688b89819dbd7186d181080, kmj7p003.xf3 8e7d29a854b499692dd0ea9aa3550852ca552c2b, kmj7v001.xf3 427297dd799014197301152e2c59660d6a2070d8. Les corps KMJ7P003 113184–113219 et 11321A–1132AF n'étant pas individualisés en instructions ASM, lecture des mots big-endian du BIN aux pointeurs prouvés T01-B. Les deux chaînes vérifiées distinguent activation, désactivation et demande de libération, avec contrôle et consommation du signal de disponibilité de la liaison. Les sélecteurs internes AF=17 hex, B0=0D hex sont identiques sur les deux variantes. Valeur de durée interne identique (unité non démontrée). Ne pas assimiler la demande de libération à un retour physique confirmé.

| Variante | AF/B0 sélection ROM | Constructeur de demande de sortie | Constructeur de libération | Attente de réponse / expiration |
|---|---|---|---|---|
| KMJ7P003 | 113184 / 11321A | 104918–104936 | 104938–10494A | 1046FE–104756 |
| KMJ7V001 | Lot 133 : 10F05E à 10F188 | 104A24–104A42 | 104A44–104A56 | 10480A–104862 |

Les constructeurs transmettent quatre octets de contenu pour la commande de sortie (sélection, valeur, durée avec type de demande) et deux pour la demande de libération (type et sélection), hors enveloppe de transmission. Les consommateurs 1045D8–1046FC / 1046E4–104808 chargent le délai de calibration jl_request_time et passent jl_diag_req_sv à 2 (attente de réponse). XF3 P003 lignes 236, 869, 1308–1311 ; V001 lignes 239, 864, 1278–1281. Les chemins d'attente vérifient la disponibilité de la liaison, un indicateur de réponse et l'expiration du compteur. Retour à l'état 1 et rétablissement du signal de disponibilité après réponse ou expiration ; état 3 si la liaison n'est plus disponible. La disponibilité rétablie n'est donc pas une preuve de réussite. Délai de demande et durée interne de commande distincts ; aucune durée mécanique ni confirmation physique déduite. Les indicateurs et états sont ceux du dialogue avec la boîte, pas un résultat d'actionneur moteur.

Recherche publique ciblée : la [documentation atelier Jatco Freelander, section DTC](https://workshop-manuals.com/landrover/freelander-a/automatic_gearbox_jatco/description/diagnostic_trouble_codes_%28dtc%29/) décrit un accès diagnostique de boîte distinct ; elle ne fournit pas la correspondance des sélecteurs internes AF/B0 du MEMS 2J. Ne pas transposer les numéros de broches, les identifiants de services d'un autre système ou les DTC à ces sélections. L'attribution physique précise 17/0D reste non démontrée. Aucune commande à essayer, aucun raccordement à la page Actionneurs moteur proposé. Couverture 2/2 des variantes déclarant ces deux sélecteurs, pas une liste d'autorisation par firmware. Pas de nouveau DTC. T09 reste ouverte pour bilan exhaustif des vingt sélecteurs et lacunes restantes, sans reprise de B7 reporté. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.

## T09-D — Audit exhaustif des vingt sélecteurs du service 30 (07/12/2026)

Base 261d51ea51c607b3ab49376db308cb19691c3401 ; AGENTS.md, REGISTRE.md, T01-A/B, T09-A/B/C et lots 132/133 relus. Recompte automatisé des lignes de la matrice T01-B (preuve antérieure, pas de nouvelle extraction des BIN) : 17+17+18+17+17+16+16+16+19 = 153 entrées, union de 20 sélecteurs, 16 communs (144 occurrences) et quatre variables (9 occurrences). Contrôle complémentaire du code SESSION 356 : mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 74–179, 2097–2108, 2712–2739 ; memsinterface.cpp lignes 895–953 ; mems2jtesttab.h lignes 149–156. Aucune reprise de la recherche B7 reportée.

| ID | Occurrences/9 | Attribution documentaire | Voie existante et limite |
|---|---:|---|---|
| A0 | 9 | Maintien alimentation | Observation masque/valeur et demande normale ; état logique candidat T09-B ; pas de test atelier |
| A1 | 9 | Pompe carburant | Test discret existant ; état logique, pas retour électrique indépendant |
| A2 | 3 | MIL | Test expérimental existant ; vérifier compatibilité réellement acceptée |
| A3 | 9 | Climatisation | Test discret existant |
| A4 | 9 | Ventilateur radiateur | Test discret existant |
| A5 | 9 | Ventilateur auxiliaire | Test discret existant |
| A6 | 9 | Chauffage lambda | Test discret existant |
| A7 | 9 | VIS/VVT 1 | Test discret existant ; variante de montage |
| A8 | 9 | VIS/VVT 2 | Test discret existant ; variante de montage |
| A9 | 9 | Ventilateur compartiment moteur | Test discret existant |
| AA | 9 | Désactivation régulateur vitesse | Observation masque/valeur et demande ; polarité inverse T09-B ; pas de test atelier |
| AF | 2 | Délégation Jatco, sélection interne 17 hex | T09-C ; périphérique et unité de durée non établis ; pas de test moteur |
| B0 | 2 | Délégation Jatco, sélection interne 0D hex | T09-C ; mêmes limites |
| B1 | 9 | Purge canister proportionnelle | Test paramétré existant ; masque distinct de la mesure de rapport cyclique |
| B2 | 9 | Forçage IAC | Lecture seule dans le répartiteur examiné : id interne 0 et readStoppedIacObservation ; déplacement et libération à qualifier, voir T04/T11 |
| B5 | 9 | Régulation de ralenti | Observation passive masque/valeur ; test indirect reporté T03 |
| B6 | 9 | Régulation de richesse | Observation passive masque/valeur ; autorisations internes, pas un test physique |
| B7 | 9 | Signal compte-tours | Voie expérimentale existante ; recherche reportée, aucune nouvelle validation |
| B9 | 9 | Signal consommation carburant | Observation masque/valeur ; demande et sortie logique candidates T09-A |
| BA | 2 | Signal PWM jauge température | Voie expérimentale existante ; température affichée non déduite des modes |

Bilan du raccordement (classification disjointe, pas comptage de tests validés) : 8 sorties discrètes + 3 instruments/MIL expérimentaux + 1 purge paramétrée = 12 voies actives présentes dans le code ; 5 observations auxiliaires passives A0/AA/B5/B6/B9 ; 1 voie observation IAC B2 distincte ; 2 délégations AF/B0 sans attribution physique. Les lectures des nouveaux états candidats A0/B9 ne sont pas déclarées intégrées. ACK, retour logiciel et effet physique distincts. Aucune liste de firmwares ne doit autoriser ou interdire la connexion ou les fonctions compatibles. Aucun DTC nouveau.

Clôture documentaire bornée de T09 : inventaire et classification exhaustifs, lacunes résiduelles explicitement conservées pour T11/T12 (arrêt/libération, retour physique, fraîcheur et validations matérielles) ; B5 reste à T03 reportée ; B7 reste reportée ; AF/B0 ne sont pas des tests moteur et leur périphérique demeure non identifié. Réouverture sur preuve nouvelle utile. T10 devient courante. Aucun code, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.

## T09-E — B7 : calibrations du signal compte-tours et cadence (07/12/2026)

Reprise autorisée explicitement par l'utilisateur après le report R13/lot 200. Base e3894f75680f7c2fa82966730e6fe3435180b93e ; AGENTS.md, REGISTRE.md, INDEX_PREUVES.md, lot 132 et lot 140, lot 200 (SUIVI_CORRECTIONS_SESSION_354.md) et T09-D consultés. Ne pas recompter la présence B7, les commandes FF/F0/00, ACK 70 B7 ni le bit 23 déjà prouvés. Nouveau travail : valeurs de calibration de la génération du signal, branches réellement sélectionnées dans les fichiers, cadence et limites de l'essai réel. Aucun changement de production.

### 1. Comparaison des neuf ASM et des dix MM2 distincts

Sources ASM : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J. Toutes les routines calculent le quotient signé entier de 72 divisé par la somme des deux mots de calibration. Si quotient=4, les deux compteurs de demi-période sont initialisés à 5/5 ; si quotient=6, deux écritures de 3 visent la même destination et le second compteur n'est pas initialisé par cette branche (déjà signalé au lot 132) ; sinon 3/2. Le test incrémente le compteur à chaque appel et bascule le bit 6 du registre logiciel de sortie à l'atteinte du seuil, puis écrit le mot de sortie à FFFFE800. F0 force le bit bas ; 00 retire le forçage, ne force pas l'arrêt électrique. Ce n'est pas une valeur de régime libre.

| ROM | Initialisation | A5+ mots on/off | Appel ISR B7 | Compteurs phase 1/2 | Masque/valeur bit 7 | Mot sortie logiciel |
|---|---|---|---|---|---|---|
| ADJMP002/003 | 100F58 | 009A/009C | 104024 | 007E/0080 | 0231/0235 | 00C0 |
| KMJ7P003 | 101650 | 00AC/00AE | 105346 | 0098/009A | 02B1/02B5 | 00DC |
| KMJ7V001 | 101624 | 00AC/00AE | 105446 | 0098/009A | 02AD/02B1 | 00DC |
| KSJ3P008 | 100F54 | 009C/009E | 10404A | 007E/0080 | 0241/0245 | 00C0 |
| KSJ3P010 | 100F5A | 009C/009E | 104012 | 007E/0080 | 0249/024D | 00C0 |
| KSJBI009 | 100F5A | 009C/009E | 104012 | 00D2/00D4 | 0291/0295 | 0112 |
| KSJBP005 | 100F54 | 009C/009E | 103FFA | 007E/0080 | 023D/0241 | 00C0 |
| KSJBP007 | 100F5A | 009C/009E | 104012 | 007E/0080 | 023D/0241 | 00C0 |

Lecture effective en base64 via fetch_file au commit main 69d6bffd7cd044a165ce87f1bdcac4d800cd8b71 des dix MM2 distincts recensés T03-D ; 10/10 SHA Git déclarés et longueurs correspondent à l'inventaire, 24/24 en-têtes identifiés aux bases T03-D. Décodage des deux mots big endian, soit 48 mots : 9 et 9 dans chacun des 24 blocs (14 nommés, 10 NOSELECT). Pour ADJMP002/003 XF3 mc_tacho_on_int/mc_tacho_off_int, facteur 10 degrés ; ces valeurs servent au calcul de sélection, pas directement aux millisecondes du test. Quotient 72/(9+9)=4 : 5 appels par niveau, 10 appels par cycle, rapport cyclique logique 50 %. L'anomalie de la branche quotient 6 ne peut donc pas expliquer R13 avec ces références, y compris MKC104290/291 adhme002 et MKC104292 adhme005. KMJ7V001 et KSJBI009 n'ont pas de MM2 disponible ; les 24 blocs ne prouvent pas la calibration active de tous les calculateurs. Aucune modification du firmware proposée.

### 2. Cadence et confirmation matérielle

Les neuf ASM contiennent la même écriture ORI.W #8 à FFFFFA24 et MOVE.W #0552 à FFFFFA22 dans le chemin d'initialisation, et les neuf appels B7 ci-dessus sont dans une routine terminée par RTE. Selon la documentation Motorola MC68336/376 (https://manualzz.com/doc/52270850/nxp-mc68336-32-bit-microcontroller-user-guide, registre PICR/PITR), FFFA22 est PICR (niveau/vectorisation), FFFA24 PITR (modulus/prédivision) : ne pas prendre 0552 pour la période. Le mode d'horloge, fréquence de référence et prédivision réellement actifs ne sont pas mesurés. Pour un appel nominal de 1 ms, 5+5 appels impliquent 10 ms/cycle, 100 Hz, 50 % ; calcul conditionnel, pas mesure ni valeur universelle garantie. La documentation SM072 (https://tmsmini.com/old_content/cooper/BlackBox/LUCAS%20MEMS%202J%20(SM072).htm) donne la sortie tachymètre connecteur rouge broche 9 et décrit des essais de sorties de 10 s de son outil, sans prouver une durée interne B7 de 10 s. Ne pas transposer les tests MEMS 1.x du site Rover MEMS Agent au 2J. Lot 140 et T03-D : délai global de forçage nominal 50 x 10 ms=500 ms dans les 24 blocs, distinct des 1000 ms côté hôte et de la fréquence du signal ; la durée électrique réelle dépend du compteur actif et de l'ordre des transactions. Ne pas allonger ni réarmer le forçage à l'aveugle. Le rapport lot 200 sépare les temps PC et les ACK mais aucune nouvelle capture physique R13 n'a été fournie.

ADJMP002 : routine normale 10109C exclut son écriture de sortie tant que B7 est forcé ; autre bloc 104078–1040A2 écrit le même bit à partir de la calibration 0248 et d'un mot RAM, sans garde B7 locale. Aucun appel explicite à 104078 n'est identifié dans cet ASM ; ne pas le présenter comme conflit actif ou cause de R13 sans preuve de son exécution. Le retour masque/valeur est une demande logique, pas une mesure électrique. Mesure ciblée proposée sur véhicule/banc adapté : contact mis, moteur arrêté, aucun test simultané, observer la sortie rouge 9 avec oscilloscope à haute impédance référencé à la masse ECU, conserver la charge normale si nécessaire et respecter le câblage ; relever fréquence, rapport cyclique, durée réelle entre premiers/derniers fronts, ACK et libération, puis comparer au comportement de l'aiguille. Aucun raccordement +12 V arbitraire sur la sortie. Si signal absent malgré masque actif, investiguer émission/temporisation/sortie ; si signal présent mais aiguille immobile, contrôler faisceau/instrument et durée observée. Ne pas attribuer une panne sans mesure. Pas de nouveau DTC. B7 clôturable documentairement sur ces preuves, R13 non corrigé et validation physique non acquise ; T09 conserve son statut 8/12 global, T10 courante. Aucun programme, DLL, affichage, test ou workflow modifié ; aucune commande ECU, compilation ou run.

## T10-A — D3 : réapprentissage de la configuration des ventilateurs (07/12/2026)

Base 5e46dedc201ea607b9fcaef4dbb955db70ae01db, branche fix-documentary-additive-session-161-20261118. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md, T01-A/B/F et T09-E consultés. Aucun doublon D3/réapprentissage ventilateurs trouvé dans les trois fichiers de suivi. Sources primaires : neuf BIN, neuf ASM, sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Les 234 entrées 31 (25 sélecteurs communs, DB sur sept tables, CA/CE refus explicites) restent un acquis T01-F, pas de nouveau décompte de tests. Qualification nouvelle limitée à D3. Extraction de huit octets à chaque pointeur D3 T01-B dans le BIN, adresse de base 100000 hex ; vérification des consommateurs homologues dans les ASM, puis noms/états dans XF3.

| ROM | Entrée D3 | Instructions BE16 (BSET puis RTS) | Consommateur BTST / BCLR | État configuration / état double vitesse (RAM) |
|---|---|---|---|---|
| ADJMP002 | 112348 | 08F8 0006 056D 4E75 | 1067BA / 1067CA | 04D4 / 04D8 |
| ADJMP003 | 11243A | 08F8 0006 0577 4E75 | 1067BA / 1067CA | 04DE / 04E2 |
| KMJ7P003 | 1138C2 | 08F8 0005 0642 4E75 | 107ABA / 107ACA | 059C / 05A0 |
| KMJ7V001 | 10EF52 | 08F8 0005 064A 4E75 | 107C9C / 107CAC | 05A2 / 05A6 |
| KSJ3P008 | 112AE0 | 08F8 0006 0591 4E75 | 106996 / 1069A6 | 04F4 / 04FB |
| KSJ3P010 | 112B0C | 08F8 0006 058F 4E75 | 1069CA / 1069DA | 04F2 / 04F9 |
| KSJBI009 | 1126F4 | 08F8 0006 05D1 4E75 | 106974 / 106984 | 0538 / 053C |
| KSJBP005 | 1126AC | 08F8 0006 057D 4E75 | 10694E / 10695E | 04E4 / 04E8 |
| KSJBP007 | 11270A | 08F8 0006 057D 4E75 | 106974 / 106984 | 04E4 / 04E8 |

Le gestionnaire local pose un bit et retourne sur 9/9 ; aucun paramètre additionnel lu dans ce corps local. Le consommateur teste/efface ce même bit, efface un autre indicateur, appelle la gestion de ventilation simple, écrit 0 dans l'état double vitesse et 1 dans l'état configuration, puis rejoint la gestion simple (9/9). Exemple ADJMP002 1067BA–1067F4 ; chemin conditionnel distinct 106782–1067B4 quand le mot de calibration A5+0102 vaut 1. Le chemin de consommation observé est dans la branche état 2 de l'automate ADJMP002 (table 1066D8, troisième entrée), et non un traitement immédiat garanti pour toutes les conditions. Pas de preuve d'une détection physique automatique du nombre de ventilateurs à partir de D3 seul. Le nom kp_relearn_fan_config_sig est explicite sur six XF3, le septième KMJ7V001 ne le nomme pas mais le consommateur homologue et les états sont présents ; deux KSJ3 sans XF3.

Les sept XF3 décrivent fan_no_of_fans_sv (0 inactif, 1 ventilateur simple vitesse, 2 configuration double vitesse, 3 forçage simple), fan_single_ctrl_sv (0–5) et fan_twin_ctrl_sv (0–9). Les états RAM du tableau sont des candidats de retour logiciel, non une mesure physique. Les écritures 0/1 démontrent la transition de configuration, pas la réussite finale du réapprentissage. Il reste à qualifier la couverture des lectures diagnostiques, les conditions/calibrations de sélection et la fraîcheur/terminaison du retour. Ne pas confondre avec A4/A5, ni proposer un test actif avant preuve de sécurité et d'utilité. Aucun DTC nouveau, aucune commande ECU, aucun code/DLL/affichage/test/workflow modifié, aucun run ni compilation. T10 ouverte, 8/12 étapes clôturées documentairement ; prochaine T10-B : voies de lecture des états ventilateurs et conditions de réapprentissage D3.

## T10-B — Conditions de consommation D3 et couverture des états ventilateurs (07/12/2026)

AGENTS.md, REGISTRE.md, INDEX_PREUVES.md et T10-A relus sur la branche de travail. Ne pas recompter l'extraction des gestionnaires D3. Nouveau travail : neuf ASM et sept XF3 réellement récupérés depuis ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J ; comparaison des six cibles RAM de chaque carte aux 14 fenêtres déclarées par documentedRam2JReads dans mems2jprotocol.h SESSION 356 (blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3, lignes 40–58, 240–548).

| ROM | Mot calibration A5+ | Configuration / simple / double (RAM octets) | Demande D3 (adresse.bit) | Indicateur mémorisé par automate (adresse.bit) | Condition binaire de passage à 2 (adresse.bit) |
|---|---|---|---|---|---|
| ADJMP002 | 0102 | 04D4/04D6/04D8 | 056D.6 | 05B2.0 | 0226.7 |
| ADJMP003 | 0102 | 04DE/04E0/04E2 | 0577.6 | 05BA.0 | 0226.7 |
| KMJ7P003 | 011A | 059C/059E/05A0 | 0642.5 | 0688.0 | 02A6.1 |
| KMJ7V001 | 0122 | 05A2/05A4/05A6 | 064A.5 | 0690.0 | 02A9.1 |
| KSJ3P008 | 0108 | 04F4/04F9/04FB | 0591.6 | 05D6.0 | 023B.3 |
| KSJ3P010 | 0104 | 04F2/04F7/04F9 | 058F.6 | 05D2.0 | 023B.3 |
| KSJBI009 | 0104 | 0538/053A/053C | 05D1.6 | 0616.0 | 0284.3 |
| KSJBP005 | 0104 | 04E4/04E6/04E8 | 057D.6 | 05C2.0 | 0232.3 |
| KSJBP007 | 0104 | 04E4/04E6/04E8 | 057D.6 | 05C2.0 | 0232.3 |

Preuve ASM : dans chaque ROM, les blocs entre le consommateur BTST D3 (adresses T10-A) moins C0 hex et plus 40 hex montrent la même logique. Exemple ADJMP002 1066FE–10680E : état 1, calibration 1 impose état 3 ; sinon calibration 2 OU indicateur mémorisé posé OU condition binaire posée conduit à état 2 et pose l'indicateur mémorisé. En état 2, calibration 1 a priorité et impose état 3 sans consommer D3 dans cette branche ; sinon le bit D3 posé est consommé, l'indicateur mémorisé effacé, état double remis à 0, configuration remise à 1. La calibration 2 peut donc conduire à nouveau à état 2 sans qu'une détection physique ait été prouvée. La source et la signification physique de la condition binaire restent à établir, de même que la persistance hors alimentation de l'indicateur. Ne pas annoncer une réussite à la seule réception de l'ACK ni à la seule disparition du bit de demande.

Les sept XF3 confirment les trois états (lignes respectives 794/797/799, 799/802/804, 835/838/840, 820/823/825, 784/787/789, 792/795/797 sur les deux KSJBP). Gestion simple : 0 inactif, 1 arrêt, 2 application compensation, 3 retrait pas, 4 marche, 5 temporisation d'arrêt ; gestion double : 0 inactif, 1 arrêt, 2–3 transitions vers vitesse lente, 4 lente, 5–6 transitions vers rapide, 7 rapide, 8 délai arrêt rapide, 9 délai arrêt lent. États logiciels, pas preuve de rotation ou de tension relais.

Calcul de couverture (756 comparaisons d'adresse avec intervalle, 9 x 6 x 14) : D3 est à +1 de la fenêtre 21 octets sur 9/9 ; condition binaire à +8 (ADJ), +11 (KMJ), +9 (KSJ) de la fenêtre 13 octets sur 9/9. Aucun des 27 octets d'état et aucun des neuf octets de l'indicateur mémorisé n'est dans les 14 fenêtres ordinaires. Une fenêtre candidate débutant à l'adresse configuration du tableau, longueur 5 octets pour sept cartes, 8 pour les deux KSJ3, englobe les trois états ; proposition documentaire non implémentée, à qualifier avec plafond et contexte de transaction (8 existe déjà dans la rotation, ne pas l'insérer à l'aveugle). L'indicateur mémorisé nécessiterait une voie distincte si aucun retour standard n'est retrouvé. Ne pas augmenter la rotation normale. 61/0F bit 2 (entrée demande) et 61/15 bits 4/5/9 (demandes radiateur/auxiliaire/compartiment moteur) déjà décodés lignes 2033–2041 et 2091–2107, ne pas dupliquer ni assimiler à retour physique. Pas de nouveau DTC.

T10 reste ouverte : vérifier producteurs de la condition binaire, valeurs des calibrations des MM2 et éventuel retour standard 21/61 des états/indicateur avant de retenir une nouvelle lecture 23. Fraîcheur et validation matérielle non établies. Aucun code, DLL, affichage, test ni workflow modifié ; aucune commande ECU, compilation ou run. Avancement 8/12.


## T08-G — MEMS Mapper : lecture distincte de l'état de sécurité (08/12/2026)

Nouvelle preuve, ordre utilisateur : rechercher la lecture de l'état activé ou non. Archive utilisateur MEMSTools(7).zip, exécutable Executables/MemsMapper.EU2.32.exe, SHA256 cd0c9f784fe6cd055fe688817a3acb323010695314d4923cf93dda88ebae9384, effectivement relu avec objdump -d -Mintel. RTTI GetImmobiliserStatus TStandardMems3, offset fichier 309FAC, pointeur 728650. Dans la fonction, 7288EF pose 24 et 7288F7 pose 21, 7288FC construit et 72890C effectue l'échange ; 728947–728950 copie le deuxième octet du tableau de données (hors service) dans ASecurityStatus. Lecture seule : 21 24 -> 61 24 XX. RTTI TMems.TSecurityStatus offset 2AA786 : 0 ssNoStatus, 1 ssInsecure, 2 ssSecure. Textes de l'écran Check Immobiliser Status aux offsets UTF-16LE 550CF0 et 550D48 : ECU insecure / secure ; valeur inconnue non reconnue (550E08). Ces libellés décrivent l'état de sécurité rapporté, pas à eux seuls une preuve d'autorisation de démarrage ni l'état physique du boîtier 5AS. Le statut de protection configurée doit être corrélé à un essai réel.

Dans les neuf BIN originaux de la même archive, parcours des tables du rapport 36 (neuf terminateurs FF, 295 entrées cumulées), descripteur de lecture 24 04 00 01 [adresse] 00 01 présent 9/9 : un octet RAM. Adresses de descripteur ROM : ADJMP002 11193A, ADJMP003 111A2C, KMJ7P003 112D72, KMJ7V001 113704, KSJ3P008 1121F8, KSJ3P010 1120EA, KSJBI009 111CD8, KSJBP005 111C90, KSJBP007 111CEE. Le masque 04 est une permission ECU existante, pas une condition d'identité du logiciel. Sept XF3 relus : ri_security_status (SW, 0–7) est une autre variable, ne correspond pas à l'octet retourné par 21/24. Ne pas lui appliquer l'énumération 0–2.

Autre résultat diagnostique, distinct : la même fonction déclenche une routine de diagnostic du signal reçu (31 C0 à 728752/75A), demande son résultat (33 C0 à 728839/841), attend tant que résultat 07 ou réponse négative (728880–891), fenêtre de routine 5000 unités d'horloge (7287F0, horloge 681878 déjà qualifiée). Le résultat est copié à 728897–8A0 dans AImmobiliserStatus. RTTI TMems.TImmobiliserStatus offset 2AA6C6 : huit états de qualité du signal reçu, dont correct, incorrect et en attente ; distincts du statut 21/24. Cette piste explique pourquoi les recherches de transfert direct du résultat T08-D/E n'avaient pas abouti. La prise en charge précise de cette routine par chaque firmware et le comportement matériel ne sont pas validés dans ce lot. Aucune commande envoyée au calculateur, aucune étude de neutralisation ni d'écriture.

Programme actuel, commit 37467f7f31152dc949533e28a7653b899a817b91 : mems2jprotocol.h lignes 1199–1205 inclut 24 dans la rotation de lectures supplémentaires, 2159–2160 conserve service24_raw sans interprétation ; lignes 423–438 état ecu_immobilised déjà intégré au lot 103, et 2109 security_input_high. Pas de nouvelle requête nécessaire pour interpréter 61/24 lorsqu'elle est reçue. Garder les trois états séparés (sécurité, immobilisation moteur, niveau électrique), données inconnues/absentes distinctes de 01. Aucun code, DLL, affichage ni workflow modifié. Aucun nouveau run. SESSION 359 déjà lancée avant cette recherche ; ne pas présenter cette preuve comme intégrée dans le binaire. T08-G résultat statique documenté, validation matérielle à faire.


## T08-H — Bouton de lecture antidémarrage dans Autres calculateurs (08/12/2026)

Ordre utilisateur : bouton de test d'état de l'immobilisateur et contact coupé. Captures MEMS Mapper rapportées par l'utilisateur sur le banc KSJ3P010 sans 5AS : Secure puis Insecure, ligne haute inchangée, état Insecure relu après coupure complète confirmée par l'utilisateur ; initialisation IAC observée normale. Aucun démarrage réel. Le journal de cette nouvelle lecture n'a pas été fourni : la valeur binaire réellement reçue n'est pas confirmée matériellement. La correspondance 0/1/2 de T08-G reste une preuve statique. La capture ne prouve pas que le contact coupé soit une exigence de protocole ; consigne appliquée comme procédure demandée, sans modifier l'alimentation par logiciel.

Intégration autorisée : nouveau bouton dans la colonne Immobilisateur de l'onglet Autres calculateurs, distinct des boutons 5AS ; fenêtre de confirmation moteur arrêté/contact coupé/alimentation permanente conservée. Le bouton utilise la connexion moteur MEMS 2J normale et le propriétaire série existant, token exclusif interne 0xfe (jamais transmis) ; lectures 21/24 et 21/0F, corrélées et séquentielles, sans liste de firmwares, aucune nouvelle requête en fonctionnement normal. Aucun changement de session, écriture, accès de sécurité ou commande d'actionneur. L'état sécurisé/non sécurisé/indéterminé/non disponible est séparé du niveau instantané de la ligne et du contact réellement lu. Les réponses manquantes ou malformées ne sont pas interprétées ; valeur inconnue conservée brute. Si la coupure de contact entraîne une perte de communication, aucun statut n'est déduit. Pas de test temporisé du signal C0 dans cette intégration. Le niveau instantané n'est pas la preuve d'une ligne permanente. Libellés localisés FR/EN/DE/IT/ES/PT/NL selon mécanisme existant de Mems2JTestTab. Tests sources : 256 valeurs 61/24, 256 valeurs 61/0F, réponse courte/mauvaise/negative et token interne distinct, smoke UI bouton présent/désactivé hors connexion, nombre des boutons adapté sans suppression. Aucun run ni compilation ni essai matériel ; aucun changement DLL, autres générations, fonctions existantes ou workflow. L'essai SESSION 359 a été lancé avant ce lot et ne contient pas cette fonction.


## T08-I — Intégration du test temporisé du signal 5AS avant SESSION 360 (08/12/2026)

Ordre utilisateur après run 359 vert : terminer le bouton de diagnostic avant tout nouveau run. Relecture effective de MEMSTools(7).zip, Executables/MemsMapper.EU2.32.exe, SHA256 cd0c9f784fe6cd055fe688817a3acb323010695314d4923cf93dda88ebae9384. Enumération RTTI à 2AA6C6 : 0 isGarbageReceived, 1 isLineHigh, 2 isLineLow, 3 isCorrectCodeReceived, 4 isIncorrectCodeReceived, 5 code de test reçu, 6 isReservedCodeReceived, 7 isPending. La valeur 7 n'est pas un résultat final ; 0 est un résultat valide de signal incohérent, non une absence de réponse. Les huit valeurs sont distinctes de 21/24. Fonction de diagnostic désassemblée 728650 : lancement unique, lectures du résultat, attente sur réponse négative ou valeur 7, délai 5000 unités d'horloge (7287F0) ; aucune étude de programmation de la sécurité. Les libellés de signal ne constituent pas une preuve de cause physique unique ou de démarrage.

Preuve complémentaire 9/9 : neuf BIN de l'archive utilisateur relus aux cibles C0 du plan T01-A. Les neuf corps de lancement sont une seule instruction BSET volatile suivie de RTS (08 F8 ... 4E 75). Sept XF3 de l'archive GitHub relus : ri_security_status SW plage 0–7, résultat T01-C transporté sur un octet, ri_test_in_progress 7/7, kp_test_security_status_sig nommé 6/7. KMJ7V001, constructeur de réponse 10D1F2–10D23C : bit de test en cours vers constructeur négatif ; 10D598–10D5A0 émet 7F 33 10. Les structures 33 C0 sont déjà établies 9/9 au lot T01-C. Ne pas répéter l'inventaire. Pas de preuve de la durée effective du test ECU ni de tous les résultats sur matériel. Le message ligne haute permanente et les états Secure/Insecure ont été observés par l'utilisateur sur KSJ3P010 ; pas de trames brutes de ce test.

Intégration : même bouton et même propriétaire série exclusif T08-H. Lectures 21/24 puis 21/0F conservées avant le test pour obtenir l'état même si le test est refusé ; consigne contact coupé conservée, un état contact mis fraîchement confirmé empêche uniquement ce test et invite à recommencer ; si la lecture est refusée, confirmation physique de l'utilisateur conservée, état non disponible. Lancement diagnostic unique 31 C0, ACK strict 71 C0, ensuite 33 C0 / 73 C0 XX. Seuls résultat 07 et refus générique 7F 33 10 permettent de redemander le résultat, dans une fenêtre hôte de 5 s après ACK. Délai de 50 ms entre interrogations choisi par prudence, non imposé par firmware ; budget RX limité à 400 ms et réserve de 400 ms pour TX. Pas de relance après timeout non résolu, ACK ambigu, refus de lancement ou autre refus de résultat. Annulation, perte de transport, résultat inconnu et expiration distincts d'un défaut confirmé. Pas de relance du lancement, pas de requête parallèle, pas de changement de session ni d'écriture de sécurité ; aucun filtrage firmware, aucun changement DLL, autres générations ou workflow. L'ordre des lectures est une décision de raccordement pour conserver l'état de sécurité indépendamment du test ; le statut instantané reste séparé du signal temporisé. Les résultats sont affichés dans la fenêtre existante, traductions FR/EN/DE/IT/ES/PT/NL. Tests synthétiques ajoutés (256 octets, longueurs/identifiants, sept résultats finaux, refus, pending, timeout, annulation et ordre des requêtes). Ni compilés ni exécutés. Aucun run, aucune version livrable créée. Validation réelle et captures de trames à faire après run autorisé ; aucun succès matériel annoncé.

Contrôle de cohérence complémentaire avant enregistrement : effacement des seules preuves brutes du résultat précédent à chaque nouvelle demande de résultat ; tests synthétiques du résultat malformé après état en attente et du résultat final après refus générique. L'indicateur d'attente historique reste distinct de la dernière réponse.


## T08-J — Validation réelle SESSION 360 sur banc sans 5AS (08/12/2026)

Preuves : run GitHub 48043458808 terminé success, commit ef18d83a15bf86a1ffe5182d7c9b52fd197b4411, artefact 16159268711 ; capture utilisateur SESSION 1.3.60, MEMS 2J COM6 KSJ3P010, résultat Non sécurisé (0x01), contact coupé, ligne haute, niveau haut permanent. Archive utilisateur 2026-12-08_12-11-08-945_a10e7d72f21b4a7981982229a7d3f021_MEMS-2J.zip, SHA256 02483a1a6f5ffc893bcbc7d6713f9cd29f9e8f15f98ab15f66d12b1ac2b83079 ; journal unique 2026-12-08_12-11-08-945_MEMS-2J_KSJ3P010_Communications_ECU.txt, 258714 octets, SHA256 2be3d7d155a84938cf188fd3c38b5547b18d29150e16c211a2480b9a936c678c, 3680 lignes. Archive relue directement et non ajoutée au dépôt.

| Lignes du journal | Heure locale | Observation vérifiée |
|---|---|---|
| 5–43 puis INFO identification | 12:11:08–12:11:13 | Connexion principale, COM6, fast-init 2J, ECU KSJ3P010 identifié |
| 1682–1683 | 12:12:57.908–57.971 | Lecture fraîche état sécurité : 01, non sécurisé |
| 1684–1685 | 12:12:57.971–58.034 | Lecture fraîche états électriques : octet 21 hex, bit contact 0, bit ligne sécurité 1 |
| 1686–1687 | 12:12:58.034–58.099 | Lancement unique du test diagnostique du signal, acquittement positif |
| 1688–1717 | 12:12:58.162–13:00.022 | 15 réponses négatives génériques intermédiaires corrélées, interprétées comme attente dans ce contexte |
| 1718–1719 | 12:13:00.085–00.149 | 16e interrogation de résultat : réponse finale 01, niveau haut permanent |
| 1720–1721 | 12:13:00.149–00.211 | Reprise immédiate de la lecture régime, réponse valide 0 tr/min |
| 3680 | 12:15:04.744 | SESSION_TERMINEE |

Calcul : 2,115 s entre émission du lancement et réception du résultat final ; 2,050 s depuis ACK ; 2,241 s depuis la première lecture de sécurité. Contrôle du journal lignes 1682–1719 : 19 TX, 19 RX, 19 échos et 19 réponses ; enveloppes longueur et somme modulo 256 validées sur les 57 trames (échos inclus). Aucun autre TX intercalé, aucune relance de lancement, aucune absence de réponse dans cette séquence. Le délai hôte de 5 s n'est pas atteint. Les réponses intermédiaires sont des réponses valides, non des corruptions. Le code résultat final 01 confirme le libellé de la capture. L'état de sécurité et le niveau du signal sont deux informations indépendantes. Pas de preuve de démarrage réel, de fonctionnement avec 5AS, de l'état sécurisé sur cette version ni des autres résultats du signal ; ne pas les déclarer validés. Ce lot valide uniquement le chemin effectivement observé sur ce banc. Aucune modification du programme, DLL, affichage, traduction ou workflow ; aucun nouveau run.

### P10-IAC-J — SESSION 361, course réelle et temporisation KSJ3P010 (08/12/2026)

Base a3607a6202b3fb2cac32be884f3add338ceb9882. AGENTS, plan, index, registre, suivi et lots 47, 50, 51, 52, 140, 151 relus. Run 48062241645 vert, archive 16168538166. Utilisateur confirme mouvement mécanique mais ouverture non complète; confirmation modale répétitive signalée. Ne pas confondre mouvement observé et course physique mesurée.

Source matérielle : 2026-12-08_14-01-27-314_df77382bade242b99471c1c8e2ba7e6f_MEMS-2J.zip, SHA256 1d4596d7a5b93106420cdd45338fd4a706a5e59b653d5cda5056f3d3faed3f17, fichier Communications_ECU.txt. Dix bilans B2, lignes 633,758,979,1240,1549,2042,2247,2509,2762,3273. Dix TX 30 B2 FF, dix ACK 70 B2, aucun TX de libération B2, dix natural_release_verified=true et recovery_required=false. Course active brute 360 demi-pas, vitesse brute 125, délai brut 50, positions stables initiales 248/249 demi-pas; fin identique dans chacun des dix essais. Tableau (initial/cible/lecture intermédiaire en pas, délai de réception intermédiaire depuis lancement en ms) :
| Ligne bilan | Initial | Cible | Intermédiaire | ms |
|---|---:|---:|---:|---:|
|633|124|125|125|212|
|758|124|125|125|203|
|979|124|135|135|205|
|1240|124|180|138|191|
|1549|124|180|138,5|191|
|2042|124|125|125|191|
|2247|124|125|125|192|
|2509|124,5|180|138,5|192|
|2762|124,5|180|138,5|193|
|3273|124,5|125,5|125,5|192|
Tous les états durant 127–139 ms montrent B2 actif ; état normal relu à 1066–1078 ms. Les quatre demandes 180 pas montrent mouvement en cours à la lecture d'état intermédiaire; aucune lecture entre environ 0,2 s et 1 s. Exemple lignes 1214–1223 : TX 05 30 B2 FF 01 68 4F, ACK 02 70 B2 24, lecture 2112 -> 0114 (138 pas), puis état normal et 00F8. Pas de preuve du maximum atteint ni de l'instant exact d'expiration. Le logiciel actuel attend passivement 1000 ms, n'envoie pas de maintien (mems2jprotocol.h 3176–3217). Augmenter cette attente seule ne peut prolonger le forçage ECU.

Nouvelle preuve primaire : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/ksj3p010.asm, blob 14ff63ae9c24b6143a064f899e381322bab02e57. Le lot 140 n'avait pas qualifié séparément le groupe temporel KSJ3P010. Ici : 103FC4/103FCA configuration interruption identique KSJ3P008, 103FDC appel 105BD8 depuis interruption fin 10404C RTE; 105BD8–105BDE diviseur F2 rechargé à 10; 105BE4–105BF0 groupe a0=0208, a1=012A, n=25 ; index 16 donne 012A+2*16=014A et 0208-25+16=01FF. 105C62–105C94 routine identique KSJ3P008, bit 0 autorise traitement, bit 1 choisit sens; décrément 105C86, saturation/désarmement 105C8C/105C90. Échelle nominale 10 ms corroborée par groupe homologue lot 52, pas chronométrage physique. 10CA40/10CA86 chargent a5+0244 dans 014A et arment 01FF=1, 052E=2. Calibration active effectivement lue 50 (exemple lignes 1194–1195, 23 115044 02 -> 0032) : délai nominal 500 ms. 10CA9A–10CAA8 expiration puis 112C5C efface masque et appelle 10D91A, type 2 en D4, gestionnaire 104AC8; 104BC4–104BD2 efface forçage interne et remet état 1.

Nouvelle preuve de maintien possible par protocole, sans écriture de calibration/RAM : table 11219A entrée B2 12 00112CE4; branche 10C892–10C8C8 valide FF/00, pose bit 7 RAM 0597 puis appelle handler ; 112CE4–112D0C pose masque et transfère cible vers D0, type 1 D4, gestionnaire. État de forçage 2, 104BB0–104BC2, accepte à nouveau type 1 et appelle 104BDE (D0 vers C6, même cible), conserve état 2 ; pas de référencement imposé par cette branche. 10CA78–10CA98 consomme bit de réarmement et recharge compteur avant expiration. C'est une preuve statique spécifique du maintien de la même consigne via B2 reconnu, non une validation de renouvellement réel, ni preuve universelle des autres ROM. Ne pas répéter les arrêts ni réémettre un départ ambigu. Aucun maintien automatique introduit. Avant intégration, mesurer pendant le forçage les lectures 014A/01FF/052E et 2112, préciser l'échelle de vitesse, déterminer le budget d'un renouvellement borné de même cible uniquement si état actif confirmé et moteur toujours arrêté, avec arrêt unique prioritaire, aucune extension illimitée et repli naturel; comparer les huit autres ROM. Ne jamais dépasser la course active, ne pas forcer une butée mécanique inconnue. Ne pas déduire d'un retour normal une atteinte de cible. Prévoir confirmation unique par connexion, sans supprimer les précontrôles à chaque mouvement, séparément. P10 ouverte, aucun code, DLL, affichage, test compilé ni run modifié/lancé dans ce lot.

### P10-IAC-K — maintien IAC : comparaison des neuf ROM et préparation de la transaction surveillée (08/12/2026)

Base afcf2075276cbb2d61406bce57916cea9ff4298b ; ordre CONTINUE après lot J. AGENTS, plan, index, registre, suivi, plan recherche et lots 140/149/152 relus. Lot J conservé, pas de répétition du scan d'arrêt. Source primaire : ASM intégrales du commit archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Pour chacune des huit ROM restantes : suivi du sélecteur B2, de la branche FF, du type interne 1, de la sous-machine déjà en état 2, de la copie de consigne et du bit de réarmement vers rechargement du compteur. KSJ3P010 issu du lot J. Adresses hexadécimales ROM sauf colonnes RAM.

| ROM | Blob ASM | Sélecteur / table | Pose signal réarmement | Handler départ B2 | Branche état 2 type 1 | Copie de consigne RAM | Recharge compteur |
|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb | 1119DC B212 -> 112520 | 10C2F6 (0575.6) | 112520–11254E | 1049CA–1049DC | 1049F8 D0->C6 | 10C4D0–10C4E2 |
| ADJMP003 | 630005ea73a7d1e1955841eeacb896d582a7f313 | 111ACE B212 -> 112612 | 10C3FE (057F.6) | 112612–112640 | 1049CA–1049DC | 1049F8 D0->C6 | 10C5D8–10C5EA |
| KMJ7P003 | aecb2b378f3196d8fbbd5f428b39316805600138 | 112E2A B212 -> 113A9A | 10D66E (064A.6) | 113A9A–113AC8 | 105EDC–105EEE | 105F0A EC->E2 | 10D848–10D85A |
| KMJ7V001 | 05a41053a58e30f97688b89819dbd7186d181080 | 113756 table directe B212, 10DEB8–10DEBE | 10DD5A (0652.6) | 10F018–10F02E | 105FD0–105FE2 | 105FFE EC->E2 | 10E04A–10E05C |
| KSJ3P008 | d70d1b5a18810738ef3b16f248704b6e86b9530e | 112248 table directe B212, 10C8C4–10C8CA | 10C766 (0599.7) | 10D8EC–10D902 | 104BDC–104BEE | 104C0A D0->C6 | 10CA60–10CA72 |
| KSJ3P010 | 14ff63ae9c24b6143a064f899e381322bab02e57 | 1121A0 B212 -> 112CE4 | 10C8AC (0597.7) | 112CE4–112D12 | 104BB0–104BC2 | 104BDE D0->C6 | 10CA86–10CA98 |
| KSJBI009 | 2cf9c825a9a2a5e1384690f827ffd161262a0e0d | 111D88 B212 -> 1128CC | 10C4B0 (05D9.7) | 1128CC–1128FA | 104BB0–104BC2 | 104BDE 122->118 | 10C68A–10C69C |
| KSJBP005 | 75a8b11333db6a8e76432269788fe2634f0ac21b | 111D40 B212 -> 112884 | 10C48A (0585.7) | 112884–1128B2 | 104B8C–104B9E | 104BBA D0->C6 | 10C664–10C676 |
| KSJBP007 | 2bb77161d5108a289ab4f0bcaebc3e6290b5d559 | 111D9E B212 -> 1128E2 | 10C4B0 (0585.7) | 1128E2–112910 | 104BB0–104BC2 | 104BDE D0->C6 | 10C68A–10C69C |

Résultat nouveau 8/8 (9/9 avec lot J) : état interne 2 accepte type 1, recopie la position et réécrit état 2 sans passer par référencement dans cette branche. Bit de réarmement consommé avant le contrôle d'expiration dans les neuf automates. Pour les deux répartiteurs directs le type 1 charge explicitement d6=B2 et appelle le helper : la lacune d6 de l'arrêt type 2 demeure distincte, non résolue par cette preuve. Réarmement global, donc ne pas utiliser les autres actionneurs comme keepalive, ne pas répéter les arrêts, ne pas renouveler un départ incertain. Aucun nouveau mode ni écriture de calibration/RAM nécessaire. Ce résultat n'est pas une liste d'autorisation par nom, ni une validation matérielle.

### Budget de communication mesuré sur SESSION 361

Archive utilisateur rouverte et vérifiée SHA256 1d4596d7a5b93106420cdd45338fd4a706a5e59b653d5cda5056f3d3faed3f17 ; statistiques sur TX suivis immédiatement de RX dans le fichier Communications_ECU.txt (intervalle horodaté, pas temps d'application interne). Correction des renvois de lignes du lot J : calibration délai lignes 1209–1210 (23 115044 02 -> 0032), départ ouverture lignes 1229–1230, état actif 1231–1232, position 1233–1234, état normal 1235–1236, position finale 1237–1238, bilan 1240. Les valeurs sont inchangées.

| Lecture/commande | n | Min ms | Médiane ms | Max ms |
|---|---:|---:|---:|---:|
| 30 B2 FF (départ) | 10 | 62 | 64 | 68 |
| 23 état IAC 0232/1A | 50 | 61 | 64 | 76 |
| 21 12 position | 350 | 61 | 64 | 74 |
| 21 09 régime | 31 | 14 | 64 | 74 |
| 23 014A/02 compteur | 10 | 62 | 63,5 | 73 |
| 23 01FF/01 commande timer | 10 | 62 | 64 | 72 |
| 23 052E/01 état timer | 10 | 62 | 63,5 | 65 |

Les trois lectures timer du journal sont AVANT départ, donc aucun compteur actif observé. La preuve nominale 500 ms n'est pas un chronométrage. Avec les maxima observés, départ + état + position + régime + compteur + éventuel renouvellement = 68+76+74+74+73+68 = 433 ms (médianes ~384 ms), hors traitement, retard OS, trame fragmentée et variations ECU. Ajouter commande et état timer séparément dans chaque cycle avant renouvellement porterait ce budget à 570 ms ; ce serait incompatible avec les 500 ms nominaux sur ce banc. Les 433 ms ne sont pas un plafond garanti. Les attentes individuelles existantes jusqu'à 400 ms excluent un simple test « délai fixe » ; chaque échéance doit être contrôlée avant TX et au retour, sans abandonner une réponse ambiguë. La calibration vitesse brute 125 pas/s (unités XF3 documentées dans 149, non vitesse effective mesurée), demande ouverture 56 pas -> 448 ms au plafond calibré, fermeture 124 pas -> 992 ms au même plafond. Ne pas en déduire une durée garantie. Position estimée, pas de capteur de position physique.

### Transaction à préparer (pas d'activation nouvelle dans ce lot)

1. Conserver intégralement le précontrôle existant : moteur arrêté confirmé, session, course/vitesse/délai actifs, position stable, aucune autre force, absence verrou/référencement/calibration forcée, limites de course. Un seul propriétaire série, token et annulation existants. Lire le compteur restant avec carte RAM démontrée, pas d'adresse supposée. Pas de restriction de connexion ni de lecture commune.
2. Remplacer l'attente aveugle de 1000 ms par des observations séquencées et horodatées de position, état et compteur ; préserver le retour utilisateur rapide sur annulation. Pour le premier essai discriminant, au plus un renouvellement de la même trame de départ, et uniquement si le premier ACK est exact, la position a progressé dans le sens attendu sans dépasser la cible, le masque B2 et la demande interne sont toujours actifs, aucune autre force/lock/referencing/calibration forcée, régime nul fraîchement confirmé et compteur positif avec marge calculée tenant compte du temps de lecture, d'émission et du délai hôte. Si la cible est déjà atteinte, ne pas renouveler ; conserver observation/arrêt. Aucun réenvoi d'une trame incertaine ni nouvelle activation après retour normal. Contrôle du compteur après renouvellement pour observer sa remontée, sans affirmer à l'avance que la marge mesurée sera suffisante. Les lectures commande et état timer complémentaires sont à répartir hors chemin critique ou après renouvellement ; pas d'empilement.
3. Échéance hôte totale finie, distincte du délai ECU, et nombre de renouvellements borné. Première preuve = un renouvellement maximum pour observer la remontée effective et la progression. Pour la course complète ultérieure, calcul du budget depuis distance et vitesse calibrées (borne basse du temps de déplacement, pas garantie) et délai actif ; plafond d'essai indépendant à définir/valider, progression obligatoire entre renouvellements, pas de maintien indéfini à la cible. Si retard, manque de preuve, absence de progression, inversion, régime non nul, réponse perdue/ambiguë ou annulation : aucun nouveau départ. Reprendre le nettoyage unique existant avec fenêtre RX seule pour 23 en attente ; relecture fraîche du retour normal, expiration ECU comme secours, avertissement/récupération si incertitude. Les deux variantes directes conservent leur limite de preuve d'arrêt manuel.
4. Rapport : cible, position initiale/max observée/échantillons horodatés, position atteinte estimée ou non, compteur avant/après, ACK distincts par départ/renouvellement/stop, raison de fin, retour logique normal, preuve physique séparée. Ne jamais présenter le maximum échantillonné comme maximum mécanique. Conserver journal JSON et UI ; confirmation unique par connexion à traiter avec accord sur ce changement déjà proposé, précontrôle à chaque mouvement.
5. Contrôles sources/Qt à préparer : petite cible sans renouvellement, cible longue et un renouvellement, compteur insuffisant, cible atteinte, position hors course/stagnante/inversée, lecture absente, perte/ambiguïté d'ACK, retour normal avant renouvellement, régime non nul, autre force, annulation à chaque étape, expiration, lecture 23 tardive, fermeture, aucun double TX stop, aucune preuve physique inventée. Premier essai réel sur banc sécurisé, course intermédiaire avant extrêmes mécaniques, vérification du montage, puis ouverture/fermeture calibrées après preuve du maintien et de l'arrêt manuel. Aucun test de fermeture forcée d'un IAC démonté en butée non vérifiée.

Décision : ne pas introduire aujourd'hui de renouvellement automatique aveugle ni prolonger arbitrairement le délai de la SESSION 361. La prochaine correction doit intégrer le chemin surveillé borné, avec cas de renoncement quand le budget réel est insuffisant, et distinguer l'essai de maintien de l'essai final de course complète. Aucun code, DLL, affichage, workflow modifié, aucun run ni essai matériel lancé. P10 ouverte.

### P10-IAC-L — premier renouvellement surveillé B2 et confirmation unique (08/12/2026)

Base 2ea6c6c2dcf7fb93d74595e4cfd0c322e7b85c98. AGENTS et suivis relus ; ordre CONTINUE après proposition précise K. Correction limitée au protocole IAC et à la répétition de sa confirmation. Un seul renouvellement supplémentaire possible dans l'échéance hôte de 1000 ms existante, pour le premier essai de preuve de maintien (pas encore déplacement complet garanti). Précontrôle initial intact. Masque complet vérifié dans la même fenêtre RAM que les drapeaux IAC : masque B2 seul, demande interne, mouvement, pas de verrou, référencement ni forçage calibration. Position estimée fraîche et progression stricte vers cible, régime 0 relu, compteur restant lu via 23/63 avec tracker, génération et fraîcheur contrôlées. Budget nominal min((calibration-1)*10 - durée depuis lancement, (compteur-1)*10 - durée depuis début lecture), borné à zéro ; marge d'admission >100 ms (choix conservateur d'essai, non plafond garanti, maxima observés ~76 ms par échange), contrôle refait après précontrôle et avant unique émission de la même trame. Échéance de renouvellement séparée, aucune réémission après ACK absent/refusé/ambigu ou retour normal, aucune prolongation hôte. Compteur lu après ACK renouvellement, rapport horodaté, comparaison avant/après, lectures de position et état bornées à la fenêtre initiale. En cas d'incertitude d'ACK renouvellement, cette incertitude est transmise au coordinateur de libération existant ; pas de succès attribué à un ACK tardif. Nettoyage unique, précontrôle RX seul conservé, retour logique séparé du mouvement physique. Cible estimée observée, échantillons, position la plus avancée dans le segment et raison de renouvellement consignés ; aucune preuve mécanique annoncée. Si marge insuffisante, premier mouvement sans renouvellement ; pas de boucle de maintien. La fermeture complète peut demander davantage de temps que ce premier budget ; on ne promet pas la course entière. L'unité 10 ms nominale ne garantit pas la cadence réelle.

Confirmation IAC unique par connexion : cache uniquement après admission du premier test confirmé, effacé lors d'un changement d'epoch connexion/déconnexion et après récupération requise ; contrôle modal refusé ou nouvelle connexion => aucune commande. Arrêt manuel avant confirmation, sortie onglet, token, précontrôles worker inchangés. Tous les autres messages/modalités, boutons, dispositions, DLL et générations préservés. Tests unitaires de décision et budget ajoutés au selftest 2J existant ; garde source ajoutée au test journal existant ; ni compilation ni exécution de tests ni run. Contrôle différentiel source et lecture après commit requis. P10 ouverte pour essai du renouvellement et retour manuel, pas de SESSION 362 créée dans ce lot.

### P10-IAC-M — contrôle différentiel et préparation SESSION 362 (08/12/2026)

SESSION 361 : run 48062241645 success, commit a3607a6202b3fb2cac32be884f3add338ceb9882, artefact 16168538166 SESSION-361-EXE-X64-TRADUCTIONS non expiré. Diff exact entre ce commit et ecf9c0c586f12950ca0942ad67558a13acc1de62 : neuf fichiers (ecupages.cpp, mems2jprotocol.h, mems2jprotocol_test.cpp, tools/test_iac2j_journal_source.py et cinq suivis). Pas de DLL, commandes 1.6, modification de géométrie, transport générique ni CMake. Relecture du patch L : un seul renouvellement possible, marge strictement supérieure à 100 ms, échéance initiale 1000 ms, sens et course active, état exclusif B2 et régime nul, ACK exact, arrêt et retour logique séparés, confirmation IAC par connexion remise à zéro sur transition ou récupération. Limites : preuves temporelles nominales et échantillonnées ; aucune garantie de renouvellement ou de course complète, aucun test compilé ni matériel exécuté. Contrôles de décision et de journalisation présents. Derniers runs du dépôt et répertoire workflows de la branche vérifiés : 361 dernière session observée, 362 absente. Nouveau workflow .github/workflows/session-362-full-validation.yml dérivé du 361, MEMS_BUILD_NUMBER=362 -> 1.3.62, x64, archive SESSION-362-EXE-X64-TRADUCTIONS (EXE et traductions seulement), validations cumulatives conservées. Déclenchement manuel uniquement, aucun push automatique ajouté, aucun lancement, Setup ou publication. P10 et P12 non cochées ; autres cases inchangées. Prochaine étape : lancement uniquement sur ordre explicite utilisateur, puis contrôle du résultat et essai réel ciblé.

### P10-IAC-N — SESSION 362, course logique atteinte et limite de maintien (08/12/2026)

Run 48071189565 terminé success, commit `2d4920f84f94efbc5935bbc7472f5785a96965e8`, artefact 16173552615. Archive utilisateur `2026-12-08_15-03-52-084_42f9a3cd3f924b2faf213973fc6ef943_MEMS-2J.zip`, SHA256 `b56a4c8dd1558444a434d352a82cad052608dc096b07cd4d6fc08b80494ad813`, journal SHA256 `979d356e6238802f3e51e7a8ad0e06373f893526977b0f7a3cc75529619b0577`. KSJ3P010, COM7. Neuf comptes rendus B2 JSON : 9/9 ACK, 9/9 cible estimée observée, 9/9 retour naturel logique, 3/3 renouvellements acquittés (compteur 25 -> 43), aucun physical_confirmed. Course calibrée 360 demi-pas, position normale 248 demi-pas.

| Heure du reçu | Cible (pas) | Dernière position du test (pas) | Renouvellement |
|---|---:|---:|---:|
|15:04:23.589|125|124|0|
|15:04:28.163|125|124|0|
|15:04:36.809|45|74,5|1|
|15:04:44.419|90|119,5|1|
|15:04:53.629|135|124|0|
|15:05:03.275|180|150,5|1|
|15:05:20.702|125|124|0|
|15:05:24.714|125|124|0|
|15:05:33.429|125|124|0|

Preuve brute 100 % : première TX 15:05:02.132 `05 30 B2 FF 01 68 4F`, ACK 02.196 ; RX 02.325 `04 61 12 01 15 8D` (138,5 pas) ; renouvellement même cible TX 02.454, ACK 02.517 ; RX 02.711 `04 61 12 01 68 E0` (180 pas, journal hôte 578 ms) ; RX 03.275 `04 61 12 01 2D A5` (150,5) ; RX 03.467 `04 61 12 00 FE 75` (127) ; RX 03.977 `04 61 12 00 F8 6F` (124), puis stable. Le retour logique et le mouvement physique sont distincts. Aucune durée exacte de présence à 180 pas mesurée entre les échantillons.

Audit source du commit compilé : mainwindow.cpp 1808–1854 affiche idle_steps issu de 61/12, facteur 0,5 (mems2jprotocol.h 2345), échelle de base 200 pas et non course calibrée 180. La lecture 124 après stabilisation est réelle, ne pas la remplacer par la consigne. testIacMove 3185–3400 : les lectures pendant le test sont décodées dans m_values et consignées ; le moniteur quitte la boucle à targetObserved, puis attend la limite hôte 1000 ms, le firmware pouvant libérer avant. iacFirstRenewalAllowed exige mouvement, cible non atteinte et renewalCount==0 ; iacRenewalRemainingMs borne le budget depuis la première TX. Pour le renouvellement à 100 %, TX hôte 322 ms, ACK 385 ms, compteur relu à 449 ms (43), cible observée 578 ms, retour normal constaté 1078 ms. Un simple allongement de la limite hôte ou la répétition de B2 après cible sans nouvelle admission ne suffit pas. Le budget 500 ms nominal et le coût des échanges (environ 64 ms chacun dans ce test) interdisent de présumer qu'un nouveau contrôle complet à partir de la cible permettra un renouvellement fiable.

Suite P10-IAC-O : établir un budget réarmé à chaque ACK avec lecture du compteur et marge réelle ; distinguer progression de maintien à cible, régime nul et état exclusif, bornage explicite de la durée/nombre de renouvellements, arrêt manuel et libération vérifiée sur le même propriétaire série. Étudier une publication passive des seules positions déjà reçues sans interrogation additionnelle. Tester les cas de réponse tardive, cible non atteinte, compteur expiré, arrêt, mouvement moteur et échec de libération avant modification du maintien. Ne pas augmenter la course ni imposer 180 pas aux autres ECU. Aucune preuve mécanique ni validation arrêt manuel dans cette archive. Aucun changement de programme, DLL, affichage, 1.6 ou workflow dans N ; aucun run lancé. P10 et P12 restent ouvertes, plan 7/12.

### P10-IAC-O — premier maintien absolu borné et surveillé (08/12/2026)

Reprise du journal SESSION 362 vérifiée : archive SHA256 b56a4c8dd1558444a434d352a82cad052608dc096b07cd4d6fc08b80494ad813, journal 979d356e6238802f3e51e7a8ad0e06373f893526977b0f7a3cc75529619b0577. 9/9 cibles estimées observées, 3/3 renouvellements acquittés, compteur 25 -> 43, calibration 50 ticks de 10 ms nominal, 180 pas au test 100 %, retour 124. À partir du renouvellement 100 % à 322 ms et du compteur 43 reçu à 449 ms (lecture commencée vers 385), budget conservateur à 641 ms = 164 ms ; à 705 ms = 100 ms, refus strict. Les échanges réellement constatés n'établissent aucune garantie pour les futurs renouvellements.

Code expérimental réservé au sélecteur absolu par quarts : échéance hôte 3000 ms depuis la première TX et au plus 8 tentatives supplémentaires (choix technique provisoire, pas de durée mécanique garantie). Chemin relatif +/- de 362 maintenu. Nouveau budget ancré à la dernière TX uniquement après ACK corrélé et relecture démontrant le réarmement au-dessus de la borne nominale haute de l'ancien compteur ; marge strictement >100 ms. Chaque renouvellement demande régime nul, état B2 exclusif, progression dans le segment calibré ou position exactement à la cible ; pas de réarmement après dérive, perte d'état, arrêt, compteur non confirmé ou délai. Après ACK et compteur, nouvelle séquence régime/état/position sur le propriétaire série unique, sans lire deux fois le compteur et sans requêtes concurrentes. Libération normale ou explicite unique par le chemin déjà existant, avertissement de récupération inchangé. Pas de nouvelle limite de course arbitraire. Historique par tentative et intervalle entre observations à cible dans le journal ; aucune preuve mécanique ni durée continue déduite. Tests de décision et contrat source adaptés, à contrôler/ compiler séparément. P10-IAC-P : transmission passive des positions réellement reçues à la barre pendant le test, sans lecture supplémentaire ni consigne affichée comme mesure ; audit et validation cumulative à suivre. DLL, commandes 1.6, interface/ géométrie et workflows non modifiés. P10 et P12 restent ouvertes ; aucun run lancé.

### P10-IAC-P — publication passive de la position IAC pendant B2 (08/12/2026)

Base P10-IAC-O a087def1efdc53b413ca6203b322b0851b5448a3. Cause vérifiée : testIacMove reçoit 61/12 et décode dans m_values pendant la transaction, mais service2JDiscreteTest se termine avant la boucle de lecture qui publie structuredDiagnosticReceipt. La barre reste donc sur la position précédente jusqu'à la reprise du polling ; aucun indice de fausse position ECU. Nouvelle publication locale à chaque lecture 61/12 positive et décodée, en demi-pas signés, y compris position initiale, pendant déplacement et lecture finale existante. Pas de nouvelle TX ni interrogation, pas de traitement d'événements dans le propriétaire série. Signal Qt queued iac2JPositionObserved(token,halfSteps) vers la barre existante exclusivement. Refus des anciens tokens, autre test, autre epoch, déconnexion, autre ECU, autre page. Les lectures échouées ne publient pas une consigne, zéro fictif ou valeur cache. La reprise du cycle normal réactualise ensuite la position. Conservation du format à une décimale, unité traduite, échelle existante (0–200 de base, extension identique), métadonnées de restauration et géométrie ; pas de changement du curseur de consigne, des autres cadrans ou du logger. Les échantillons bruts déjà journalisés restent inchangés. Tests unitaires ajoutés (124, 138,5, 180, retour 150,5, valeur négative, vrai zéro, refus court/autre/négatif, observateur optionnel) et contrat source adapté. Validation statique différentielle à effectuer ; compilation et essai réel encore à faire. DLL, commandes 1.6, workflows inchangés ; aucun run lancé. P10 et P12 restent ouvertes, 7/12. Suite P10-IAC-Q : audit cumulatif du maintien O et publication P, vérifier séquencement/retour manuel et préparer SESSION 363 sans déclenchement.

### P10-IAC-Q — audit cumulatif et préparation SESSION 363 (08/12/2026)

Base compilée : SESSION 362, run 48071189565 success, commit 2d4920f84f94efbc5935bbc7472f5785a96965e8, artefact 16173552615 (non expiré lors de la vérification). Comparaison GitHub de cette base avec efde8711e7de25517bd234fee94ebe0bb7ad90f0 : trois commits N/O/P, onze fichiers (ecupages.cpp, mems2jprotocol.h, mems2jprotocol_test.cpp, memsinterface.cpp, memsinterface.h, tools/test_iac2j_journal_source.py et cinq suivis). Aucun changement DLL, commandes 1.6, CMake, géométrie ou transport générique. 14/14 contrôles statiques ciblés par lecture des sources exactes : borne hôte 3000 ms/8 tentatives, cible ou progression, budget réarmé seulement sur preuve de compteur, nouvelles vérifications régime/état/position, non-redémarrage, chemin relatif inchangé, annulation manuelle, changement de page/déconnexion, nettoyage et récupération, séquencement série et absence de nouvelle lecture pour l'affichage, signal avant fin, filtrage token/epoch/famille/page, unité et format inchangés, tests présents. Ce contrôle n'est pas l'exécution des tests C++/Python ni la compilation. Durée de 3 s et 8 renouvellements = bornes expérimentales, pas une durée de maintien garantie ni une preuve mécanique. La barre représente toujours la position estimée ECU, pas la consigne.

Workflow .github/workflows/session-363-full-validation.yml créé à partir de la SESSION 362 verte, version 1.3.63 (MEMS_BUILD_NUMBER=363), tests cumulatifs Linux/Windows conservés, dont tests IAC actualisés et selftest 2J. Artefact SESSION-363-EXE-X64-TRADUCTIONS, uniquement EXE x64 et arborescence complète des traductions vérifiée ; aucun Setup, aucune publication ni DLL livrée. Recompilation temporaire de la DLL pour les tests existants, sources inchangées. Déclenchement manuel uniquement, retrait du push ciblé hérité de 362 dans le nouveau workflow ; aucun lancement dans ce lot. P10 et P12 restent ouvertes, plan général 7/12. Prochaine étape : lancement SESSION 363 sur autorisation explicite, puis contrôle du résultat et essai réel du déplacement/maintien/arrêt.

### P10-IAC-R — indicateur de connexion permanent, demande utilisateur avant SESSION 363 (08/12/2026)

Demande explicite : conserver la petite barre du bandeau en permanence, orange pendant connexion, verte animée de droite à gauche quand connecté, rien d'actif hors connexion, enlever les deux voyants de communication. Précision utilisateur : indicateur représentatif de la connexion seulement, pas besoin de le synchroniser aux trames. La piste grise reste vide et immobile hors connexion (pas de texte dans cet état) ; dimensions et animation existantes conservées ; texte Connecté / Connexion en cours localisé. Vert selon état Connected de la politique existante et connexion worker, orange Connecting/Reconnecting/RetryWaiting ; arrêt à perte, annulation et fermeture. Aucune lecture supplémentaire, aucun changement de protocole ou de politique de connexion. Anciens voyants et libellé redondant masqués, conservés dans le parent historique pour les références existantes ; autres voyants non touchés. Test smoke du bandeau adapté aux trois états, à la visibilité constante, aux dimensions identiques et aux deux voyants masqués ; marqueur CONNECTION_PROGRESS_HEADER_PASS conservé. Source à contrôler après commit, test compilé/visuel non exécuté. SESSION 363 conserve numéro et workflow manuel ; aucun run, DLL ou commandes 1.6 modifiés. P10/P12 restent ouvertes.

### P10-IAC-S — retour réel SESSION 363 (08/12/2026)

Run 48082292668 terminé success, commit 37886534a2a2b502cf49e311a2bf02ebda1ecdb7, artefact 16178925179. Journal utilisateur COM6 KSJ3P010, session 15:51:29–15:53:57. Archive SHA256 427686dae0430284d5b01957d2f06a4f501f5387df3ee6380a722cc62a55e266 ; journal SHA256 c5ea883fc3a14496007d63bbd7ea0bf333bfabbcb83aab3a422847132a07a4e4, 236703 octets. Observation physique utilisateur : volet s'ouvre de 5 mm au plus. Sept tests B2, tous partent de 248 demi-pas (124 pas), calibration 360 demi-pas (180 pas), vitesse brute 125, temporisateur 50 ticks. Cibles 125 / 90 / 135 / 180 / 180 / 180 / 180 pas : 7/7 observées. Six tests absolus : 8 renouvellements chacun, 48/48 ACK et 48/48 réarmements confirmés, 7/7 libérations logiques (1 naturelle, 6 explicites), aucun interrupted ni recovery_required. Intervalle entre première/dernière position cible : 0/1903/2364/1924/1924/1942/1925 ms. Dernier essai à 100 % : 190 ms 138,5 pas ; 638/958/1280/1598/1921/2241/2563 ms 180 pas ; libération envoyée 2756 ms, ACK 2819 ms, position finale 166 pas puis retour 124. Le déplacement à partir de la position normale jusqu'au maximum calibré représente 56 pas, pas la course totale de 180 pas. Les positions sont estimées, pas une mesure mécanique. Aucun arrêt manuel ni cible 0 dans ce journal ; pas de validation visuelle de l'indicateur de connexion ou de la barre IAC par le fichier seul. Ne pas dépasser la calibration et ne pas assimiler 180 pas à une ouverture complète du volet sans contrôle du mécanisme. Prochaine vérification : comparaison de positions 0/180 à mécanisme correctement monté, moteur arrêté, si la course est libre, avec identification du volet observé et mesure entre extrêmes ; ne pas forcer au-delà. Aucun code ni workflow modifié, aucun run lancé. P10/P12 restent ouvertes.

### P10-IAC-T — deuxième essai réel SESSION 363 (08/12/2026, 16:00)

Archive utilisateur 2026-12-08_16-00-24-069_b44efe153c2e41d0ae66600c2e1270cc_MEMS-2J.7z, SHA256 82ee15d84f9dd70fe457473333d449a339d0d71c016939d4e6d31767a29e70a1 ; journal extrait intégralement, 155850 octets, SHA256 fe0fd49a0d41faf5e452c32f04abc038946882ee2e9ff2debe7bea4d804cded3. COM6 échec ouverture puis COM7 connecté KSJ3P010. Rectification du port : la connexion de ce journal est COM7. Cinq reçus B2 à 16:00:42.077 / 16:01:27.660 / 16:01:32.867 / 16:01:49.007 / 16:01:57.746. Initial 248 demi-pas, calibration 360 demi-pas, vitesse brute 125, temporisateur 50, moteur arrêté. Cibles en demi-pas 0/360/360/0/0. Cibles observées true/true/false/true/true ; maintien observé 1280/1918/non atteint/1283/0 ms (une seule observation cible dans le dernier essai). Renouvellements 8/8/1/8/4, total 29/29 acquittés et 29/29 réarmements confirmés. Libérations explicites acquittées et vérifiées 5/5, recovery_required false 5/5. Interruption true aux troisième et cinquième essais, motif exclusive_force_unconfirmed ; origine manuelle non démontrée par le journal, à confirmer utilisateur. Positions finales à libération 30/330/330/28/29 demi-pas, puis retour effectif à 248 demi-pas dans les trames 61 12 à 16:00:43.306 / 16:01:28.359 / 16:01:33.579 / 16:01:50.221 / 16:01:58.927. Troisième essai : échantillon de maintien 277 demi-pas, lecture à libération 330 demi-pas, pas de preuve de cible 360. Premier et quatrième essais confirment 0, second confirme 360 ; les deux extrêmes calibrés sont donc atteints séparément en estimation ECU. Pas de preuve de déplacement mécanique ni de mesure des 5 mm entre les extrêmes, ni de validation visuelle du bandeau. Ne pas augmenter la calibration. Attendre observation physique des deux extrêmes et confirmation des interruptions avant clôture. Aucun changement de code/DLL, aucun run lancé.

### P10-IAC-U — confirmation utilisateur après essai 363

L'utilisateur confirme avoir volontairement interrompu deux fois le mouvement pour tester l'arrêt. En rapprochement avec les deux reçus interrompus du lot T, libération logique confirmée 2/2 : arrêt manuel validé sur ce banc. Observation physique toujours 5 mm ; hypothèse utilisateur : 124 pas pourrait correspondre au zéro mécanique, ouverture utile limitée à 124–180. Le journal réexaminé montre également 124 → 0 en 1280/1285 ms, et 124 → 180 en 638 ms, position estimée et non mesurée. L'hypothèse d'une butée ou d'un décalage de référence mécanique n'est pas prouvée. Vérifier si le mouvement physique existe entre 124 et 0, et l'identité/compatibilité de l'actionneur monté ; ne pas décaler le zéro logiciel, modifier la calibration ni forcer au-delà. Course mécanique reste ouverte. Aucun code, DLL ou run modifié.

### P10-IAC-V — confirmation physique des deux sens, SESSION 363

L'utilisateur confirme que lors de la commande de fermeture vers 0 pas le moteur se déplace également un peu dans l'autre sens. Le déplacement bidirectionnel est donc observé physiquement sur le banc, en complément des reçus B2 des lots S/T et des deux arrêts volontaires confirmés au lot U. Cela ne démontre ni une course complète ni une correspondance proportionnelle entre position mécanique et compteur ECU. Ouverture observée environ 5 mm ; amplitude de fermeture non mesurée, amplitude totale entre 0 et 180 pas non établie. Ne pas traiter 124 comme zéro mécanique, ne pas augmenter la course calibrée ni modifier le protocole. Prochaine vérification : référence exacte de l'actionneur monté (compatibilité avec le calculateur de banc) et mesure entre extrêmes si mécanisme correctement monté et libre. P10 : commandes fonctionnelles sur banc, amplitude mécanique non validée ; P12 reste ouverte. Aucun code, DLL ou workflow modifié, aucun run lancé.

### P10-IAC-W — identification actionneur de banc et comparaison SPI/MPI

Utilisateur confirme : actionneur de Mini SPI précédemment utilisé sur banc 1.9, maintenant sur 2J KSJ3P010. Sources consultées : https://memsfcr.co.uk/stepper-motor/ (SPI : quatre enroulements à commun positif, commande de la butée de papillon, environ 180 pas, compteur non garant du déplacement en cas de perte de pas) ; https://www.plminishop.com/Classic_Mini_Electrical_Parts/5761/CLASSIC_MINI_STEPPER_MOTOR_FOR_SPI_THROTTLE_ASSEMBLY.html (SPI agit sur papillon, MPI sur dérivation d'air) ; https://www.datch.fr/en/injection-c-8_45_4524_452419.html (ensemble MPI MLZ100090 et moteur MDQ100040 distincts). Le moteur SPI est un actionneur de ralenti, pas d'ouverture intégrale du papillon. Les 5 mm ne permettent pas de conclure à une anomalie ni à une course nominale ; référence exacte et équivalence électrique non vérifiées. Compteur 0–180 et mouvement bidirectionnel, maintien logique, arrêt et retour normal validés par lots précédents. Contrôle physique définitif sur actionneur adapté au calculateur/ véhicule 2J, ou comparaison du même SPI sur banc 1.9 à conditions comparables. Pas de modification de calibration, de code, de DLL ni de workflow ; aucun run lancé.

### P10 — présentation Actionneurs 2J et surveillance du ralenti (08/12/2026)

Ordre utilisateur « OK FAIT SA. » : les cadrans jauge et compte-tours sont retirés de la présentation 2J seulement, commandes B7/BA conservées dans Test ECU 2J (mems2jtesttab.h : sélecteurs B7 FF, BA FF/F0, arrêt temporisé et annulation existants), autres générations et commande B2 inchangées. Les pages Test ECU 1.9 et 2J sont provisoires et ne seront retirées qu'à la fin du projet après transfert des fonctions utiles ; aucune suppression actuelle. Nouveau panneau à droite sous le pas-à-pas : sept observations de régulation déjà décodées, deux signaux du moniteur IAC T04-A/B, phase et autorisation d'apprentissage T06-B/C. Les quatre nouveaux champs sont lus dans les fenêtres existantes lambda +8 et flags +12/+13, masques des preuves T04/T06 ; pas de nouvelle adresse de requête ni longueur. Périmètre Actuators demande seulement les trois fenêtres 11/21/6 octets ; aucune acquisition globale nouvelle hors page et pas de lecture concurrente durant tests actifs. Les champs absolus restent soumis à leur preuve d'adresse, sans restriction de connexion ni de commandes pour firmware inconnu. Code d'état affiché sans inventer de verdict, Oui/Non/-- et aides permanentes traduites ; signal inactif ne prouve pas un échec. Pas de test de ralenti forcé ni de modification de course IAC. Position de base apprise non intégrée (fenêtre séparée et facteur à confirmer), phase du moniteur IAC non intégrée (extension de fenêtre à qualifier) ; pas de fausse mesure. Tests sources/fixtures préparés pour neuf cartes, sélection des trois fenêtres, restitution 1.9 et hors connexion, non exécutés. Autodiagnostic ECU/ROSCO et affichage des nouveaux défauts restent à intégrer séparément. Aucun run, DLL ou Setup modifié.

### P10 — qualification complémentaire de la surveillance du ralenti (08/12/2026)

Base e8870021463f5e30544764c02546754b5aef24e5. AGENTS.md, REGISTRE.md, plan P01–P12 et preuves T04-A/B/D, T06-A/B/D relus. Nouvelle vérification limitée à leur raccordement potentiel aux sources actuelles, pas une nouvelle extraction des ROM. SESSION 363 déjà verte sur 37886534a2a2b502cf49e311a2bf02ebda1ecdb7 (run 48082292668) ; les changements P08/P10 ultérieurs ne sont pas inclus dans ce binaire.

- Position de base apprise : facteur 0,5 pas/unité confirmé par la définition XF3 et le calcul documenté T06-A/B (mot BE, distinct du compteur instantané IAC 61/12, du résidu et de la consigne). Comparaison des neuf adresses T06-B avec la base de fenêtre flags actuelle (mems2jprotocol.h 347–355) : ADJMP002 059A/+46, ADJMP003 05A2/+44, KMJ7P003 066E/+45, KMJ7V001 0676/+45, KSJ3P008 05BE/+46, KSJ3P010 05BA/+44, KSJBI009 05FE/+46, KSJBP005/007 05AA/+46. Inclure le mot demanderait 46 à 48 octets depuis cette base, au-delà de la limite 34 du constructeur de requête (681–690). Ne pas étendre cette fenêtre. Lecture séparée 23 de deux octets envisageable, mais longueur déjà utilisée pour les états injection (299–301) ; quatre octets avec résidu également déjà utilisés pour purge (579–581). Aucune attribution par longueur seule. Préférer qualifier une lecture à la demande dans le contexte exclusif existant avant d'ajouter une quatrième fenêtre au cycle Actionneurs. Les valeurs actives et les réponses réelles restent non vérifiées.
- Phase du moniteur de réponse IAC : 9/9 adresses T04-B exactement à +13 de la fenêtre lambda actuelle (318–340). Une extension 11 à 14 octets suffit ; 14 absent des autres longueurs du plan actuel (1, 2, 4, 6, 8, 10, 11, 12, 13, 16/32, 21, 24, 28, 30). Même nombre de requêtes dans la rotation Actionneurs, trois octets supplémentaires en réponse, minimum série théorique 2,88 ms à 10400 8N1 hors latence. Codes documentés T04-A : 0 inactif, 1 sans contrôle de réponse, 2 recherche hausse régime, 3 recherche baisse régime, 4 ralenti stabilisé ; code hors plage conservé sans verdict inventé. Ni le succès ni l'abandon ne constitue à lui seul un DTC. Ne pas confondre avec phase de test +9 ni apprentissage +8.
- Contrôle du Ram2JTracker (1838–2035) : une demande 23 en attente interdit une nouvelle demande ; expiration avec émission possible conserve le contexte réservé, refus terminal ne produit pas de mesure, réponse 63 contrôlée sur longueur et contexte d'origine, changement d'identité invalide la projection, portée par page et reset apprentissage invalident les anciennes valeurs. Les nouvelles lectures devront conserver ces protections, la disponibilité réelle et le zéro authentique, sans condition de firmware pour la connexion ou les commandes communes. Les adresses spécifiques ne sont pas extrapolées aux ROM non documentées.

Décision du lot : qualification statique, aucune intégration visuelle ou modification de source de production, aucun changement DLL, commande B2, calibration, workflow, page Test ECU 1.9/2J ni run. Les deux champs sont distincts et qualifiés sur preuves documentaires ; intégration et validation compilée/matérielle restent ouvertes. Suite : raccordement de la phase dans la surveillance existante, puis lecture séparée de la base apprise, après accord sur les ajouts visibles et contrôle ciblé de l'acquisition. P01/P04/P08/P10/P12 restent ouvertes ; 7/12 sur sources. Aucun nouvel essai utilisateur intermédiaire demandé.


### P10 — raccordement des deux mesures complémentaires du ralenti (08/12/2026)

Ordre utilisateur de terminer les deux mesures proposées. Base dca6aab04f3162f0eda5ff5dbe44f2c0e2dce95d. Intégration de iac_monitor_phase (octet non signé, lambda +13, fenêtre étendue 11→14 octets) et idle_learned_base_steps (mot signé BE, facteur 0,5 pas, neuf adresses T06-B). Nouvelle fenêtre de trois octets de longueur distincte dans la rotation, seul le mot prouvé est interprété et le troisième octet reste brut. Une requête complémentaire limitée à Actionneurs ou enregistrement complet ; même tracker exclusif, rejet des réponses tronquées, invalidation après refus, reset, changement de portée et d’identité. Deux lignes et aides permanentes traduites dans le panneau existant ; catalogue structuré complété également pour les quatre champs T04/T06 déjà raccordés mais absents du catalogue. Aucun changement de commande, calibration, DLL, autre génération, protocole de connexion ou workflow. Tests sources adaptés pour les neuf cartes, valeur zéro, demi-pas, réponse courte, attribution, sélection par page, conservation JSON et aperçu hors connexion. Pas de compilation, test exécutable ni essai matériel : P10 et P12 restent ouvertes ; 7/12 sur sources. Autodiagnostic ECU non intégré dans ce lot.


### P10/T07 — première intégration interne de l'autodiagnostic ECU (08/12/2026)

Base f7bc0716b72e2d586015da33ceeda57a9b05941c. Reprise des preuves T07-A/G, sans nouvelle recherche ROM. Décodeur strict du résultat 73 C8 xx (masque 01 échec somme ROM, 04 échec contrôle analogique, FA bits non attribués conservés). Lecture explicite 33 C8 sur le propriétaire série existant, après préparation de transaction exclusive, sans identité de firmware requise, sans lancement 31 C8 ni interrogation périodique. Refus 7F 33 10 distinct d'un résultat et sans affirmation de test en cours ; zéro reçu ne vaut ni réussite ni fraîcheur. Fixtures préparées pour les 256 octets, réponse malformée, refus, timeout, interruption et requête unique. Aucun changement de présentation, DLL, MEMS 1.6, actionneurs ou workflow. Méthode interne disponible mais non raccordée à l'interface : restent le raccordement autorisé, les deux indicateurs RAM T07-D/G, la commande de lancement avec garde régime nul et confirmation, et les validations compilée et matérielle. Aucun run lancé. P10/P12 restent ouvertes.


### P10/T07 — deux observations RAM internes (08/12/2026)

Base b5ba9df527abe9f950e577a7dca51e5dd5621a96. Reprise exclusive des preuves T07-D/G : résultat positif du contrôle de deux mots RAM à +5 de la fenêtre existante 21 octets (masques 40/20/80), garde de lecture C8 à +10 (10/20). Deux champs décodés dans la rotation existante, disponibles en Erreurs et enregistrement complet, sans nouvelle requête ni changement de longueur; invalidation par le suivi RAM existant et qualification complémentaire. Aucun verdict global, aucun échec déduit d'un bit nul, aucun état de test en cours déduit de la garde. Cartographies absolues prouvées uniquement, lecture C8 commune indépendante du firmware. Fixtures sources pour neuf cartes et toutes valeurs des octets, conservation des valeurs brutes, contrôle des portées; assertions antérieures préservées et indices ajustés. Pas de nouveau libellé ni d'affichage, pas de DLL, MEMS 1.6, actionneurs, workflow ou run. Reste raccordement utilisateur, lancement C8 et validation compilée/matérielle. P10/P12 ouvertes.


### P10/T07 — déclenchement manuel du contrôle ROM (08/12/2026)

Base 8cd04d4d36f343980fbcd1d3edcd994dfb3d2ed7. Séquence interne explicitement confirmée : 21 09 avec régime nul frais, 31 C8, acquittement 71 C8 exact, puis une lecture 33 C8 sur même propriétaire série et contexte strict. Pas de relance automatique; refus, interruption ou acquittement ambigu distincts, verrou de récupération existant si émission ambiguë. Délai hôte de réponse au lancement 1000 ms, non présenté comme durée ECU prouvée. Aucun verdict de réussite ni fraîcheur déduit de l'acquittement ou du résultat nul. Pas de déclenchement des contrôles analogique/RAM, pas d'identité firmware requise. Fixtures de séquence ajoutées, non exécutées. Aucun changement de présentation, DLL, MEMS 1.6, actionneurs, workflow ni run. Reste raccordement au travailleur et à l'interface, soumis au périmètre d'affichage autorisé; validation compilée et matérielle ouverte. Fonction de faible priorité selon utilisateur, ne pas prolonger les recherches documentaires sans preuve nouvelle.
