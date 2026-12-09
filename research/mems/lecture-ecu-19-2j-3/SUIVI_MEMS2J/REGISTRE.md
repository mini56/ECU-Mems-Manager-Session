# Registre anti-répétition

| Sujet | État à la base 61 | Preuve | Condition de reprise |
|---|---|---|---|
| Mesures 21/61, unités, layouts | Décodage et raccordement documentés | 35–38,40–43 | Nouvelle donnée utile ou anomalie réelle; pas de reprise générale |
| Commandes actives IAC/purge | Recherche suspendue par priorité DTC; libération d6/calibration/banc non résolus | 44–52 | Reprise après décision de priorité; pas de raccordement non prouvé |
| 61/19 neuf blocs | 28 octets, longueurs 4,4,4,4,4,2,2,1,1; conservation des neuf blocs | 53,60 | Nouvelle variante ou perte de données démontrée |
| Masques analogiques | 17 voies nommées × 3 états | 53,58,59,60 | Nouvelle preuve de signification, pas de nouveau balayage identique |
| 15 indices analogiques restants | 45 positions possibles, pas 45 défauts certifiés; calibration effective absente | 60,61 | Image de calibration ou chaîne indirecte donnant une attribution |
| Multiplexeur | Compteur et non capteur supplémentaire | 61 | Ne pas relancer cette hypothèse sans élément nouveau |
| VIS/VVT | Incohérence et historique intégrés | 54 | Nouvelle preuve sur variantes ou capture |
| Étages de commande | Quatre entrées détectées et quatre historiques; A/B/C établis, quatrième entrée non nommée | 53–57 | Schéma des étages/liaison physique ou nouvelle preuve indirecte; pas de répétition BSET |
| Corrections carburant | Présent et historique pour deux bancs | 55 | Distinction avec défaut propre de sonde lambda |
| Second groupe capteurs | Bits 0,2,3 reliés à refroidissement, huile, secours pression; bit 1 air admission non certifié | 55,59,60 | Écriture indirecte ou preuve de calibration; pas de répétition BSET direct |
| Synchronisation | Historique 61/19 + deuxième voie 61/11 bit 2 | 53,55,61 | Nouvelle lecture indépendante, pas de nouveau DTC pour le même défaut |
| Offset 28 | Trois entrées héritées hors layout des neuf ROM | 39,55,60 | Capture plus longue ou descripteur supplémentaire; ne pas effacer l'existant |
| Défaut propre de sonde lambda | Deux registres identifiés; trois chemins de déclenchement; sélection de banc et fenêtre 23/63 de quatre octets établies statiquement | [62](LOT_62_RECHERCHE.md), [63](LOT_63_LAMBDA.md), [64](LOT_64_LAMBDA_DECLENCHEMENT.md) | Préparer décodage par masque et tests de fraîcheur/effacement, puis raccordement autorisé; ne pas refaire le balayage direct |
| Erreurs série internes | 4 indicateurs SCI qualifiés par neuf ASM; aucun export direct par table 21; fenêtre de cinq octets pour trois indicateurs | [65](LOT_65_ERREURS_SCI.md) | Qualifier conservation/effacement et lecture 23/63; pas de nouveau balayage direct 21 |
| Statut diagnostic 61/18 | 0 initial, 1 session par défaut, 2 partiel, 3 total; états de session, pas DTC | [65](LOT_65_ERREURS_SCI.md) | Préparer interprétation sans changer les anciens libellés ni créer de filtre |
| Autres erreurs internes | Tampon et deux avertissements 9/9; structure 9/9; pile liée à 49 vecteurs/ROM; 0 export direct sur 45 zones; masques directs préservant bit 2; initialisation complète remet tampon et pile à zéro 9/9 | [66](LOT_66_ERREURS_INTERNES.md), [67](LOT_67_EXPORT_ERREURS.md), [68](LOT_68_STRUCTURE_REPONSE_NEGATIVE.md), [69](LOT_69_INITIALISATION_RAM.md) | Structure : voie 7F SID 10 partagée; examiner éventuelles copies persistantes et format cadre (31 CB établi au lot 70); pas de nouveau balayage direct ni de la boucle d'initialisation |
| Effacement DTC 31 CB | 9/9 gestionnaires : cinq historiques, 15 octets AND ; quatre autres blocs non écrits directement | [70](LOT_70_EFFACEMENT_DTC_31_CB.md) | Déclenchement réel de sauvegarde (transferts établis au lot 71), chaîne acquittement et nouvelle lecture ; ne pas refaire le décodage du gestionnaire |
| Persistance DTC EEPROM | 9/9 chemins sauvegarde/restauration/défauts ROM, 45/45 inclusions des historiques | [71](LOT_71_PERSISTANCE_DTC_EEPROM.md) | Machine d'état et choix/validation établis au lot 72; réactivation et exploitation; ne pas refaire les recherches de bases de transfert |
| Déclenchement EEPROM | 9/9 conditions de stockage et sélection A/5, contrôle de somme sur 28 bits; producteur direct demande 8/9 | [72](LOT_72_DECLENCHEMENT_SAUVEGARDE_DTC.md) | Réactivation partiellement qualifiée au lot 73, exploitation complémentaire; ne pas refaire sélection et transferts |
| Réactivation après effacement | 9/9 comparateurs analogiques, 36 chemins commande bits 1–4, 18 contrôles température, 9/9 états 3 lambda sans réinscription | [73](LOT_73_REACTIVATION_HISTORIQUES_DTC.md) | Corrélation des lectures et exploitation complémentaire; cadence et autres producteurs seulement avec preuve nouvelle |
| Intégration erreurs RAM | Audit source : conversion signée sans masque, collision théorique de tailles, 63 sans attente non conservé dans le tracker, fraîcheur après effacement non qualifiée | [74](LOT_74_CORRELATION_ERREURS_COMPLEMENTAIRES.md) | Préparer corrélation et décodage; pas de nouveau balayage ROM |
| Cadre d'exception CPU32 | Préfixe de huit octets interprété (SR, PC, format, déplacement vecteur); format 0/2/C documenté; limites BGND et fraîcheur | [75](LOT_75_FORMAT_EXCEPTION_CPU32.md) | Vérifier validité de la copie et exploitation; pas de nouveau balayage des vecteurs |
| Sondes d'air et secours | 2 indicateurs, 9/9 ROM; sélection de remplacement, aucun export direct 21 | [76](LOT_76_DEFAUTS_SONDES_AIR_SECOURS.md) | Qualifier autres sondes et moteur; ne pas refaire les neuf adresses |
| MAP : causes et état du secours | 2 causes, 1 état actif, automate 0–3 sur neuf ROM; 36 adresses sans export direct 21 | [77](LOT_77_MAP_CAUSES_MODE_SECOURS.md) | Ne pas refaire lot 55 ni les transitions du lot 77; qualifier compteur/calibration seulement si utile, poursuivre papillon et démarrage |
| Papillon : état de stratégie | 9/9 ROM, défaut électrique déjà 61/19 offset 13/04; état 3, drapeau et seuil rapide bas non exportés directement | [78](LOT_78_PAPILLON_ETAT_DEFAUT.md) | Ne pas refaire les transitions ou recompter le DTC; poursuivre démarrage et synchronisation non documentée |
| Démarrage et validation dent manquante | Échec validation et retour état 1 sur 9 ROM; échec démarrage prouvé 4/9; 22 zones sans export direct | [79](LOT_79_DEMARRAGE_SYNCHRONISATION.md) | Ne pas refaire les 18 chemins ni le lot 61; cinq variantes démarrage non résolues, poursuivre arbre à cames et injection/allumage |
| Variantes démarrage et perte synchro AAC | Cinq KSJ : branche arrêt sans mémorisation spécifique échec; deux KMJ perte AAC et récupération; 23 zones sans export direct | [80](LOT_80_DEMARRAGE_KSJ_SYNCHRO_AAC.md) | Ne pas refaire les cinq chemins arrêt; ne pas inventer ms_failed_start sur KSJ; chercher autres défauts AAC puis injection/allumage |
| Intervalle dent manquante et signal AAC | 9/9 incompatibilité table cr_bad_mt_int_det, 7/7 conditions AAC hors KMJ; 16 zones sans export direct | [81](LOT_81_INTERVALLE_DENT_SIGNAL_AAC.md) | Ne pas refaire les BSET ni les deux voies AAC; effacement indirect et autres BCLR non qualifiés; priorité injection/allumage |
| Injection et allumage : états de stratégie | 9/9 ROM, inhibition démarrage, coupure carburant et demande d'arrêt bobines, 81 écritures directes; pas de nouveau DTC | [82](LOT_82_INHIBITION_INJECTION_ALLUMAGE.md) | Ne pas refaire les BSET/BCLR; établir export et attribution électrique injecteurs/bobines |
| Export injection et recherche électrique | 9/9 copies sf_hispfco_status vers 61/14 offset 2 masque 80; 27 sources sans export direct; sept XF3 sans nouveau symbole de panne individualisée | [83](LOT_83_EXPORT_COUPURE_INJECTION_DEFAUTS_ELECTRIQUES.md) | Ne pas refaire les neuf copies ni le balayage symbolique; rechercher liaison matérielle des groupes et copies des deux autres états |
| Effets aval injection/allumage et port E | 36 BTST consommateurs, 19 accès absolus port E par ROM, bits 6/7 attribués sur ADJMP002 à demande ventilateur/contact | [84](LOT_84_CONSOMMATEURS_INJECTION_ALLUMAGE_PORT_E.md) | Ne pas refaire les BTST ni les accès absolus port E; nouvelle preuve indirecte ou schéma pour attribution physique |
| Ralenti et désactivation adaptations | 7 XF3, 9 ASM, 36 sites directs : abandon boucle ralenti et adaptation désactivée; conditions partielles | [85](LOT_85_ABANDON_RALENTI_ADAPTATIONS.md) | Ne pas recompter cliquetis du lot 53 ni refaire les 36 sites; établir export, autres causes de désactivation et test de régulation |
| Exploitation lambda | 7 XF3 : état fitted à +2 dans la fenêtre 23/63; bit 1 de 61/13 non projeté; trames et cas de contrôle documentés | [86](LOT_86_EXPLOITATION_LAMBDA.md) | Ne pas refaire fenêtre, producteurs ni vecteurs; résoudre fraîcheur et raccordement autorisé; autres erreurs lisibles |
| Traductions, essais compilés, contrôle visuel/matériel | Non validés pour l'ensemble des lots récents | 53–61 | Regrouper et exécuter uniquement après autorisation |

## Ordre de reprise

**ORDRE DU 04/12/2026 APRÈS LE LOT 86 : RECHERCHE DES PANNES EXCLUSIVEMENT. ARRÊT DES RECHERCHES SUR LE FONCTIONNEMENT INTERNE DU CALCULATEUR ET SUSPENSION DE L'INTÉGRATION DES RÉSULTATS ACTUELS JUSQU'À NOUVEL ORDRE EXPLICITE.** Priorité aux sondes et capteurs, puis aux autres organes et pannes moteur de toutes les générations compatibles. Voir AGENTS.md et [nouvel ordre de reprise](REGISTRE.md#ordre-de-reprise). Les anciennes orientations et propositions d'intégration sont historiques.

### Campagne de recherche des pannes

1. Établir la couverture des défauts des sondes/capteurs par génération MEMS 1.3, 1.6, 1.9, 2J, 3 et variantes compatibles : température liquide/air/huile/carburant/extérieure, MAP/pression atmosphérique, papillon, lambda, vilebrequin, arbre à cames, cliquetis, vitesse et autres capteurs selon équipement démontré. Ne pas présumer que chacun existe sur chaque variante.
2. Pour chaque composant, rechercher les types de panne distincts : ouvert, courts-circuits, tensions haute/basse, hors plage, signal absent/intermittent/incohérent, défaut de réponse. Recenser ce qui est déjà programmé, ce qui est nouveau avec preuve, et ce qui reste à établir; ne pas compter les états présent et historique comme deux pannes physiques.
3. Étendre aux pannes moteur : injecteurs, bobines, ratés de combustion, richesse, synchronisation, démarrage, ralenti, actionneurs, relais, électrovannes et circuits associés. Rechercher des défaillances, pas les stratégies normales ou les mécanismes internes.
4. Utiliser les tables DTC, sources techniques, décodeurs, captures et preuves de firmware directement pertinentes. Établir code/masque, sens et lecture lorsque possible. Toute analyse interne doit être strictement limitée à la preuve d'une panne précise; ne pas reprendre les pistes de fonctionnement des anciens lots pour elles-mêmes.
5. Pour chaque lot, conserver un relevé de couverture par génération, composant, type de panne, provenance, voie de lecture, état de preuve et doublons. Séparer DTC ECU, anomalies de mesures à critères démontrés, pistes non confirmées et informations normales. Pas d'objectif chiffré arbitraire, pas de nombre gonflé.
6. L'inventaire d'intégration des lots 1–86 reste archivé mais suspendu. Aucune intégration, aucune modification de production, de DLL, d'affichage, de tests, aucun run ni commande ECU dans cette campagne. Reprendre uniquement sur autorisation explicite de l'utilisateur.

Le compteur de 81 correspondances offset/masque est historique, pas un nombre de pannes physiques distinctes. Les 45 positions analogiques non attribuées ne sont pas 45 pannes certifiées. Les nouvelles recherches doivent élargir la couverture effective des pannes, et non accumuler des adresses ou des descriptions de fonctionnement. Les anciens résultats restent conservés sans validation matérielle supplémentaire.

## Lot 87 — calibration Mini MPI réellement fournie

[Preuves MM2](LOT_87_PANNES_CAPTEURS_CALIBRATIONS_MM2.md) : trois fichiers, deux images distinctes; correspondance exacte des préfixes avec BIN archivés; 32 paires de seuils et 32 valeurs de secours identiques; 11 plages restrictives, 21 plages 0–1023, dont les 15 indices inconnus. Les sélections de ces deux calibrations ne sélectionnent pas les indices 17–31 dans les chemins examinés. Ne pas refaire ces extractions. Reprendre uniquement sur une autre calibration ou preuve de panne précise. 14 paramètres de diagnostic fonctionnel extraits, pas de nouveau DTC. **Périmètre actif exclusivement MEMS 2J; pas de recherche MEMS 3 ni intégration.**

## Intégration 88 — reprise autorisée du 04/12/2026

Ordre utilisateur : terminer et intégrer les résultats déjà réalisés avant toute nouvelle recherche; dépasser PSCAN. Lots 64/83/86 : fenêtre lambda en lecture seule et masques, état coupure haut régime et second bit régulation. Raccordement aux lignes complémentaires existantes; aucune nouvelle géométrie, aucun ancien libellé changé. Page Erreurs et vérification des autres consommateurs restent à traiter. Les 81 correspondances 61/19 sont inchangées. Tests sources ajoutés, non exécutés. Voir LOT_88_INTEGRATION_LAMBDA_ETATS.md. Pas de nouvelle recherche ROM.

## Intégration 89 — exploitation défauts lambda

Lot 88 repris, sans nouveau balayage ROM : les quatre états de défaut lambda 23/63 sont raccordés à la liste existante de la page Erreurs, séparément des 81 correspondances 61/19. Absence, réponse périmée ou effacement ne vaut pas absence de défaut. Analyse : filtrage des points complémentaires lambda non courants, en direct et en relecture JSON/CSV. Les champs du lot 88 sont déjà repris par les catalogues du journal et du rapport. Tests sources non exécutés. Voir LOT_89_EXPLOITATION_DEFAUTS_LAMBDA.md.

## Intégration 90 — états moteur 61/14

Cinq états (ralenti en boucle fermée, démarrage, démarré, arrêté, coupure en décélération) intégrés à partir du lot 62, masques contrôlés sur neuf copies et sept XF3. Aucun nouveau polling ni DTC. Bit 02 non attribué; bit 04 papillon déjà lu. Tests sources 256 valeurs, non exécutés. Voir [lot 90](LOT_90_INTEGRATION_ETATS_MOTEUR.md). Prochaine intégration : causes de secours MAP et sondes d'air.

## Intégration 91 — secours MAP et sondes d'air

Cinq informations des lots 76/77 intégrées par une fenêtre 23/63 de 11 octets à masques documentés (9 ROM). Raccordement catalogue et liste Erreurs existante, invalidation après effacement et Analyse. L'état détaillé MAP reste à intégrer. Aucun nouveau DTC. Tests non exécutés. Voir [lot 91](LOT_91_INTEGRATION_SECOURS_CAPTEURS.md).

## Intégration 92 — papillon, démarrage et synchronisation

Sept informations lots 77–81 intégrées : deux états numériques, échec démarrage (4 ROM, fenêtre existante), validation et intervalle dent manquante, signal AAC (9 ROM), perte spécifique AAC (2 KMJ). Deux fenêtres complémentaires distinctes. Aucun nouveau DTC. Voir [lot 92](LOT_92_INTEGRATION_PAPILLON_DEMARRAGE_SYNC.md). Tests non exécutés.

## Intégration 93 — SCI, ralenti et adaptations

Six champs des lots 65/85 intégrés sur les neuf cartes documentées; neuf fenêtres conservées, extension capteurs 11→19 octets, interruption SCI dans fenêtre synchro existante. Distinction DTC/états. Tests sources non exécutés. Voir [lot 93](LOT_93_INTEGRATION_SCI_RALENTI.md).

## Intégration 94 — sauvegarde et erreurs internes

Quatre champs lots 66–69 sur neuf cartes documentées, trois dans fenêtres existantes, une nouvelle fenêtre tampon d'un octet. Pile CPU32 non projetée en panne faute de preuve de validité. Tests sources non exécutés. Voir [lot 94](LOT_94_INTEGRATION_SAUVEGARDE_ERREURS.md).

## Intégration 95 — inhibition injection et demande arrêt bobines

Deux états lots 82–84 intégrés sur les neuf cartes, même fenêtre de 19 octets, aucune requête supplémentaire. Ni DTC ni retour électrique. Pas de doublon 61/14. MM2 : conditions d'application des seuils à qualifier avant règle automatique. Tests sources non exécutés. Voir [lot 95](LOT_95_INTEGRATION_INJECTION_ALLUMAGE.md).

## Intégration 96 — copie brute pile CPU32

Deux mots bruts (lots 66/67/69/75) raccordés aux données reçues et à la conservation des preuves, neuf cartes, nouvelle fenêtre de 8 octets. Pas de diagnostic d'exception ni de graphique physique. Tests non exécutés. Voir [lot 96](LOT_96_INTEGRATION_PILE_CPU32.md).

## Intégration 97 — références diagnostiques MM2

32 entrées analogiques et 14 paramètres fonctionnels du lot 87 raccordés au rapport en références non mesurées, sélection par paire ROM/calibration annoncée 61/32. Aucune règle automatique, aucune restriction des lectures, aucun nouveau DTC. Tests non exécutés. Voir [lot 97](LOT_97_INTEGRATION_REFERENCES_MM2.md).

## Intégration 98 — entrées 61/0F

Quatre champs manquants ajoutés, copies et descripteurs vérifiés sur neuf ROM, noms dans sept XF3; aucune requête supplémentaire. Aucun DTC inventé, sécurité niveau haut distincte de l'autorisation de démarrage. Tests sources non exécutés. Voir [lot 98](LOT_98_INTEGRATION_ENTREES_0F.md).

## Intégration 99 — attribution lambda 61/0A et 61/13

Quatre projections supplémentaires : correction/tension/boucle du banc 2 (deux KMJ) et correction moyenne du banc 1 (cinq XF3). Champs neutres et acquisition indépendants de l'identité, aucune lecture supplémentaire. Tests non exécutés. Voir [lot 99](LOT_99_INTEGRATION_LAMBDA_VARIANTES.md).

## Intégration 100 — vitesse et VVC

Cinq projections supplémentaires : vitesse de l'octet 0D (9 ROM, 7 XF3), quatre mots 25 (5 ROM, 3 XF3 et 2 producteurs homologues). Positions 11 déjà décodées, échelles conservées. Aucune requête supplémentaire. Tests non exécutés. Voir [lot 100](LOT_100_INTEGRATION_VITESSE_VVC.md).

## Intégration 101 — test automatique de régulation du ralenti

Trois observations distinctes (conditions, signal de réussite, écart maximal dans les limites) : sept XF3 et producteurs de neuf ASM, aucune copie directe dans les descripteurs 21 examinés. Fenêtre existante 19→21 octets, onze fenêtres, cadence inchangée. Aucun DTC, pas de commande active. Tests sources non exécutés. Voir [lot 101](LOT_101_INTEGRATION_TEST_RALENTI.md).

## Intégration 102 — phase et mesures du test automatique de ralenti

Quatre champs (phase et trois mots signés de régime) raccordés : neuf cartes, sept XF3, deux homologues ASM, aucune copie directe 21 aux cibles. Fenêtre lambda 4→11, nouvelle fenêtre de six octets en fin de rotation (12 fenêtres), toujours au plus une requête RAM par cycle. Sentinelles conservées, aucune panne déduite. Tests sources non exécutés. Voir [lot 102](LOT_102_INTEGRATION_PHASE_MESURES_RALENTI.md).

## Intégration 103 — comparaison PSCAN et immobilisation moteur

Comparaison ciblée des fonctions de lecture; une lacune corrigée : état ECU d'immobilisation distinct du niveau de l'entrée 61/0F, neuf cartes, déjà dans fenêtre 21 octets; aucune requête supplémentaire. Aucun DTC ni commande active. Audit ciblé des consommateurs, comparaison complète des captures et validation matérielle non réalisées. Voir [lot 103](LOT_103_COMPARAISON_PSCAN_IMMOBILISATION.md).

## Lot 104 — audit des raccordements et continuité RAM

16 rapports 88–103 relus, 68 clés RAM potentielles présentes au catalogue, chemins génériques contrôlés. Correction de la projection d'une réponse RAM en attente à travers une discontinuité d'identité; conservation brute et lectures ordinaires préservées. Test source non exécuté. Blocage RAM après absence définitive de réponse, fraîcheur rapport, vitesse mesurée et traductions restent à traiter. Voir [lot 104](LOT_104_AUDIT_RACCORDEMENTS_CONTINUITE_RAM.md).

## Lot 105 — reprise RAM après absence prouvée de soumission

Distinction requête non soumise / émission possible; libération du premier cas seulement. Conservation des réponses RAM orphelines et non terminales dans le JSON sans projection. Blocage après émission sans réponse toujours ouvert, cadence non modifiée. Tests sources non exécutés. Voir [lot 105](LOT_105_REPRISE_RAM_PREUVES_TRANSPORT.md).

## Lot 106 — optimisation réception et plan RAM

Lecture des octets déjà disponibles sans attente supplémentaire, cache du plan par identité effective. 34 ID, 12 fenêtres, 108 requêtes nominales inchangés. Tests sources de 216 demandes synthétiques et délais, non exécutés. Aucun gain matériel mesuré. Voir [lot 106](LOT_106_OPTIMISATION_RECEPTION_PLAN_RAM.md).

## Lot 107 — intégrité de l'émission et cadence

Attente bornée du vidage de la file Qt après écritures partielles, suppression de l'attente de signal si file vide. Aucun retrait de lecture ni changement de cadence nominale. Tests sources non exécutés. Voir [lot 107](LOT_107_INTEGRITE_EMISSION_CADENCE.md).

## Lot 108 — corrélation tampon avant RAM

Traitement des réponses déjà disponibles sous l'ancien contexte avant ouverture d'une nouvelle lecture 23. Fragments conservés, refus orphelins non attribués, lectures 21 inchangées. Pas de preuve de reprise après disparition définitive d'une réponse. Tests sources non exécutés. Voir [lot 108](LOT_108_CORRELATION_TAMPON_AVANT_RAM.md).

## Lot 109 — retour passif IAC

Deux demandes internes indépendantes forçage/verrouillage ajoutées à la fenêtre 13 octets déjà lue, 7 XF3 et 2 ASM homologues. Pas de nouvelle requête ni commande, pas de DTC, 81 inchangés. Tests sources non exécutés. Voir [lot 109](LOT_109_INTEGRATION_RETOUR_IAC.md).

## Lot 110 — positions IAC

Trois positions stockées supplémentaires, distinctes de 61/12. Vérification des neuf tables 21, nouvelle fenêtre RAM 14 octets en fin de rotation, 13 fenêtres et 117 requêtes nominales. Pas de commande active. Tests sources non exécutés. Voir [lot 110](LOT_110_INTEGRATION_POSITIONS_IAC.md).

## Lot 111 — mouvement IAC et qualification adaptations

Un retour de mouvement ECU ajouté à la fenêtre sync existante, 7 XF3 et 2 ASM homologues, sans nouvelle requête. Deux candidats 31 C9/DB ADJMP002 ne prouvent pas une réinitialisation générale. Aucune commande active. Tests sources non exécutés. Voir [lot 111](LOT_111_INTEGRATION_MOUVEMENT_IAC_QUALIFICATION_ADAPTATIONS.md).

## Lot 112 — inhibitions diagnostiques

Deux retours d'état distincts injection/allumage ajoutés à la fenêtre existante, preuves du lot 46 et vérification des tables 21. Qualification de l'initialisation carburant ADJMP002, valeur de départ de calibration et non nécessairement zéro. Pas de commande active. Tests sources non exécutés. Voir [lot 112](LOT_112_INTEGRATION_INHIBITIONS_DIAGNOSTIQUES.md).

## Lot 113 — retour de purge

Quatre observations distinctes intégrées sur les neuf cartes documentées; regroupement de deux avec la fenêtre IAC, une fenêtre supplémentaire pour les durées. 14 fenêtres / 126 requêtes nominales, aucune modification des lectures ordinaires. Tests sources non exécutés. Voir [lot 113](LOT_113_INTEGRATION_RETOUR_PURGE.md).

## Lot 114 — contrôle transversal des fenêtres RAM

80 clés RAM potentielles rapprochées du catalogue, aucune manquante ni dupliquée. Contrôles sources ajoutés pour 9 × 14 fenêtres, preuve brute/JSON/tableau et refus indépendants. Tests non exécutés. Voir [lot 114](LOT_114_AUDIT_TRANSVERSAL_FENETRES_RAM.md).

## Lot 115 — réponses ordinaires tardives et cadence

Perte des réponses 61 hors transaction dans les preuves structurées corrigée; 7F 21 hors contexte et attente conservés sans attribution. Tests sources préparés, non exécutés. Cadence et fonctions actives contrôlées sans changer les commandes ni ajouter de requête. Voir [lot 115](LOT_115_CONSERVATION_REPONSES_TARDIVES_CADENCE.md).

## Lot 116 — prévalidation et réceptions pendant effacement

Correction ciblée du journal post-échange 2J avant mise à jour du cache ou sortie sur annulation. Tests synthétiques ajoutés, non exécutés. Cible CMake vérifiée et 147 libellés complémentaires sans identifiant de traduction recensés. Aucun nouveau DTC ni commande active. Voir [lot 116](LOT_116_PREVALIDATION_JOURNAL_EFFACEMENT.md).

## Lot 117 — optimisation des projections

Mises à jour de métadonnées 61 et 63 regroupées par réponse, accès aux maps des tableaux mis en commun. Tests de conservation et de statut préparés, non exécutés. Aucun gain mesuré, aucun changement de commande, délai, DLL ou présentation. Voir [lot 117](LOT_117_OPTIMISATION_PROJECTION_PAR_TRAME.md).

## Lot 118 — traductions complémentaires

147 clés supplémentaires, 80 RAM, 735 traductions proposées en cinq langues et français repris sans modification. Catalogue documentaire et chemins de raccordement consignés. Pas d'intégration ni contrôle visuel, aucun changement de production. Voir [lot 118](LOT_118_TRADUCTIONS_2J.md).

## Lot 119 — raccordement des traductions

147 clés × six langues (882 libellés), modules embarqués séparés des identifiants historiques, quatre consommateurs raccordés. Français inchangé, tests sources renforcés, aucune compilation. Voir [lot 119](LOT_119_RACCORDEMENT_TRADUCTIONS_2J.md).

## Lot 120 — prévalidation

Traitement de l'ancien tampon avant les échanges ordinaires 2J et effacement, sans attente supplémentaire ni changement des requêtes. C7 ADJMP002 identifié comme correction de richesse, pas une réinitialisation générale. Contrôles de compilation et de traduction à exécuter au prochain run autorisé; commandes actives non qualifiées matériellement. Voir [lot 120](LOT_120_PREVALIDATION_CORRELATION_ET_COMMANDES.md).

## Lot 121 — textes secondaires

37 chaînes des nouvelles fonctions 2J raccordées dans les six langues. Français, données, clés et unités techniques préservés. Contrôles de couverture et paramètres %1/%2/%3 préparés. Aucun run. Voir [lot 121](LOT_121_TRADUCTIONS_SECONDAIRES_2J.md).

## Lot 122 — réinitialisation des données apprises

- [Lot 122](LOT_122_QUALIFICATION_RESET_PAGE_ADAPTATIONS.md) — chemin C9 confirmé statiquement dans neuf ROM ; réinitialisation de page, adaptations et historiques ; erratum BSET du lot 111. Aucun envoi ECU ni run.

**Rectification utilisateur (04/12/2026).** La remise à zéro C9 concerne les données internes du calculateur. L'effacement des historiques internes est un effet normal de cette commande, et non un motif de blocage. Aucune sauvegarde préalable obligatoire ni action sur les journaux PC. Correction documentaire uniquement ; format d'émission et raccordement actif encore à établir. Aucun run.

- [Lot 123](LOT_123_RACCORDEMENT_RESET_C9.md) — raccordement C9 au bouton de réinitialisation ECU, acquittement distinct de CB, relecture normale priorisée, sans restriction par firmware. Tests sources non exécutés.

- [Lot 124](LOT_124_PREUVE_RECEPTION_C9.md) — format court C9 démontré par les neuf récepteurs ASM et répartiteurs 31 ; trame existante conservée, tests de longueur/checksum renforcés. Aucun run.

- [Lot 125](LOT_125_CORRECTION_VALIDATION_C9.md) — correction de l'annonce prématurée C9 : lecture du niveau de session sans condition d'autorisation, relecture effective 19/3A avant confirmation, données indépendantes conservées, tests sources renforcés. Aucun run.

- [Lot 126](LOT_126_LIBERATION_IAC_PREUVES_TRANSITIVES.md) — preuve supplémentaire : d6 réutilisé dans l'acquisition analogique entre transactions; le format court B2 efface uniquement le masque, sans appeler le gestionnaire IAC. Libération universelle et délai effectif non démontrés, aucune commande active ajoutée.

- [Lot 127](LOT_127_LIBERATION_GLOBALE_SESSION.md) — rectification du lot 113 : cancellation du forçage par changement de session présente dans les neuf ROM, y compris KMJ7V001; service 20 classe 2 et nettoyage global reliés, ACK distinct de la libération. Arrêt individuel B2 et validation matérielle restent ouverts.

- [Lot 128](LOT_128_AUDIT_LIBERATION_VERROU_IAC.md) — audit des deux ASM directs : la libération de type 2 ne traite pas le verrou IAC indépendant (type 6) ; la confirmation du retour normal exige de distinguer les deux états. Aucune commande active ni validation matérielle.

- [Lot 129](LOT_129_VERIFICATION_C9_CINQUIEME_HISTORIQUE.md) — preuve croisée du cinquième historique 61/19 octet 27 initialisé à zéro par C9 sur les neuf ROM; correction du prédicat de relecture et tests sources des 15 octets historiques. Aucun nouveau DTC, aucune commande modifiée, aucun run.

- [Lot 130](LOT_130_DEFAUTS_COHERENCE_TEMPERATURES.md) — deux défauts de cohérence huile/liquide : comparaison interne de la température utilisée et acquise, seuil strict de 50 unités brutes (5 °C avec les facteurs XF3), neuf ROM, lecture commune 61/00 déjà disponible. Distinction des défauts électriques et de la mémorisation. Aucun nouveau DTC ajouté, aucune modification d'affichage, aucun run.

- [Lot 131](LOT_131_CONDITIONS_TEST_COHERENCE_TEMPERATURES.md) — conditions d'exécution des comparateurs de cohérence huile/liquide : phase 1 et absence de drapeau défaut de la sonde ; sélection des chemins de secours par le bit moteur démarré. Neuf ASM, sept XF3, lecture 61/14 déjà raccordée. Aucun nouveau DTC, export des phases à vérifier, aucun run.

- [Lot 132](LOT_132_COMMANDES_ACTIONNEURS_SORTIES_INSTRUMENTS.md) — attribution des commandes 30 : onze sorties communes, B7 compte-tours neuf ROM, BA jauge deux ROM, A2 MIL trois ROM ; VIS/VVT distincts. Formats et preuves antérieures référencés, proposition de présentation sans raccordement. Injection/allumage et arrêt IAC restent à qualifier. Aucun run.

- [Lot 133](LOT_133_ACTIONNEURS_B5_B6_JATCO_C2.md) — B5 régulation de ralenti, B6 autorisation de régulation de richesse, chaînes homologues neuf ASM ; AF/B0 transfert Jatco sur KMJ7V001. C2 service 31 : accès TPU et sollicitation matérielle établis sur KMJ7V001, attribution des voies et sécurité encore à prouver. Aucun test physique déclaré opérationnel, aucun run.

- [Lot 134](LOT_134_TESTS_INJECTEURS_BOBINES_C1_C2.md) — C1 bobines/mesure de charge et C2 voies d'injection identifiés sur neuf ROM ; quatre/six voies logicielles, deux/trois sélections bobines, contrôle régime nul C1 et accès total. Indice C2 supplémentaire non attribué, durée/calibration, options, retour sûr et validation matérielle encore ouverts. Aucun run.

- [Lot 135](LOT_135_LECTURE_RESULTAT_BOBINES_C1_CALIBRATION_C2.md) — résultat C1 : écriture et lecture RAM 23/63 localisées sur neuf ROM, trois adresses sans symbole XF3 qualifiées par ASM ; séparation code/calibration C2 prouvée sur ADJMP002/KMJ7V001. Durée, achèvement, arrêt individuel IAC et raccordement restent ouverts. Aucun run.

- [Lot 136](LOT_136_FIN_TEST_C1_C2_OPTIONS_ACQUITTEMENT.md) — chaîne synchrone répartiteur/constructeur/TX et refus C1 vérifiés sur neuf ROM ; option haute C1 modifie la condition d'attente sur huit ROM, longueur utile C1/C2 de trois octets sans validation stricte démontrée. ACK C1 corrélé après retour de routine, C2 ne confirme pas la fin de l'impulsion. Aucun run.

- [Lot 137](LOT_137_LECTURE_CALIBRATION_ACTIVE_C2.md) — lecture de la calibration C2 : pointeur RAM actif et fenêtre 23/63 couvrant les deux octets de calibration sur neuf ROM ; valeur active, conversion temporelle et achèvement matériel non validés. Aucun run.

- [Lot 138](LOT_138_SIGNATURES_GENERIQUES_CALIBRATION_C2.md) — découverte structurelle C2 sans nom firmware : trois signatures uniques sur chacun des neuf BIN, pointeur RAM et offset retrouvés indépendamment des adresses connues; lecture en ligne et durée physique non démontrées. Aucun run.

- [Lot 139](LOT_139_ECHELLE_TEMPORELLE_C2_INJECTION_ASYNCHRONE.md) — même paramètre TPU et demande HSR pour C2 et injection asynchrone : neuf BIN homologues, sept XF3 à 1 µs en entrée, division par deux avant écriture; échelle nominale candidate C2 de 2 µs/unité, durée physique et fin non démontrées. Aucun run.

- [Lot 140](LOT_140_SURVEILLANCE_TEMPORISATION_ACTIONNEURS.md) — surveillance du délai de libération : compteur restant, octet de commande et état automate localisés par motif sur neuf BIN et dans les bornes 23/63; calibration KSJ3P010 0244 retrouvée. Aucun arrêt individuel garanti ni validation matérielle. Aucun run.

- [Lot 141](LOT_141_RETOUR_FORCAGE_SORTIES_ET_ARRET_IAC.md) — lecture groupée 23/63 des huit octets masque/valeur de forçage sur neuf cartes, signatures binaires et critères de confirmation logique ON/OFF/libération; audit des appels IAC directs sur deux ASM, aucun nouvel arrêt individuel garanti. Aucun run.

- [Lot 142](LOT_142_SOCLE_RACCORDEMENT_SORTIES_DISCRETES.md) — socle protocolaire 30 A1/A3–A9, trois états, lecture logique 23/63 à la demande via contexte exclusif; tests sources ajoutés, transport actif et boutons non raccordés. Aucun run.

- [Lot 143](LOT_143_TRANSACTION_TEST_SORTIES_DISCRETES.md) — transaction série des huit sorties, contrôle session/régime, temporisation PC, libération après émission possible et distinction ACK ambigu/retour logique; tests sources non exécutés, dispatch et interface non raccordés. Aucun run.

- [Lot 144](LOT_144_DISPATCH_SORTIES_DISCRETES_2J.md) — admission par jeton et annulation directe, exécution exclusive par le worker 2J, libération avant fermeture, rapport séparé des ACK et états; boutons non raccordés, tests non exécutés. Aucun run.

- [Lot 145](LOT_145_RACCORDEMENT_BOUTONS_ACTIONNEURS_2J.md) — huit sorties raccordées à la page Actionneurs 2J, tests marche/arrêt forcés et arrêt individuel de transaction, affichage hors connexion inactif, confirmation physique et résultat par jeton; validation logicielle/matérielle restante. Aucun run.

- [Lot 146](LOT_146_RACCORDEMENT_PURGE_B1_LIBERATION_COURTE.md) — libération courte B1 qualifiée sur neuf ASM, purge proportionnelle 0–100 % raccordée au transport, worker et page, tests sources ajoutés non exécutés; B2 non résolu. Aucun run.

- [Lot 147](LOT_147_CONTROLE_COHERENT_IAC_ET_VOIES_LIBERATION.md) — audit des pointeurs et écritures type 2 sur deux BIN directs, aucun nouvel arrêt individuel prouvé; lecture cohérente à la demande masque B2/force/verrou/mouvement sur neuf cartes, tests sources non exécutés. Aucun run.

- [Lot 148](LOT_148_RECALAGE_IAC_ET_LIMITES_DE_DEPLACEMENT.md) — recalage IAC distinct du forçage/verrou sur neuf ROM, cinquième état intégré à la même lecture à la demande; limites de régulation distinctes de la course mécanique (trois ASM), arrêt individuel restant ouvert. Aucun run.

- [Lot 149](LOT_149_COURSE_IAC_CALIBRATION_ACTIVE_ET_ARRET.md) — saturation aval course/vitesse par calibration sur neuf ROM, signature unique indépendante du nom et voie de lecture active établie statiquement; service 32 écarté pour arrêt IAC sur deux répartiteurs directs. Recherche seule, arrêt individuel universel et valeurs actives non validés. Aucun run.

- [Lot 150](LOT_150_IAC_ENTREE_REPARTITEUR_ET_SOURCES_MM2.md) — classification et deux chemins d'appel direct du service 30 sans rechargement de d6, erreur de paramètre à mot non bloquante dans les deux répartiteurs; source publique MM2 retrouvée (dont KSJ3P008), téléchargement binaire non disponible. Arrêt individuel et valeurs actives toujours ouverts. Recherche seule, aucun run.

- [Lot 151](LOT_151_IAC_RECEPTION_ET_REARMEMENT_ARRET.md) — réception série normale : d6 sauvegardé/restauré, checksum en RAM; demandes d'arrêt B2 courtes ou à mot reconnues réarment le temporisateur global avant traitement dans les deux répartiteurs directs, risque de repousser la libération de secours par répétition. Aucun nouvel arrêt individuel prouvé, valeurs actives et mécanique non validées. Recherche seule, aucun run.

- [Lot 152](LOT_152_IAC_FORCAGE_CALIBRATION_ET_RETOUR_ETAT.md) — forçage indépendant par calibration frc_stepper_posn, sentinelle FFFF, drapeau spécifique dans les fenêtres de retour sur neuf ROM; réactivation conditionnelle après libération démontrée; scan binaire ciblé des écritures directes. Aucun nouvel arrêt individuel prouvé, valeurs actives non lues. Recherche seule, aucun run.

- [Lot 153 — Intégration des essais 2J](LOT_153_INTEGRATION_ESSAIS_2J.md) : intégration partielle, lectures IAC/calibrations et essais instrumentaux, contrôles sources ; compilation et validation physique non effectuées.

- [Lot 154 — Lecture C1 mémorisée et IAC commune](LOT_154_INTEGRATION_LECTURE_C1_ET_IAC_COMMUNE.md) : lecture passive C1 sur neuf cartes, position commune 61/12 sans carte RAM, contrôles sources ajoutés non exécutés ; pas de test actif C1/C2/B2 ni run.

- [Lot 155 — États auxiliaires](LOT_155_INTEGRATION_ETATS_AUXILIAIRES.md) : cinq forçages en observation passive, fraîcheur du retour logique renforcée, tests sources non exécutés ; pas de nouvelles commandes actives ni run.

- [Lot 156 — Observations avant/après](LOT_156_INTEGRATION_OBSERVATIONS_AVANT_APRES.md) : deux états/positions IAC, lectures communes fraîches, chronologie PC des essais déjà raccordés ; tests sources non exécutés, aucune nouvelle commande active ni run.

- [Lot 157 — Clôture version voiture](LOT_157_CLOTURE_VERSION_ESSAI_VOITURE.md) : neutralisation des commandes non qualifiées, journal des actionneurs, contrôle UI ciblé ; préparation SESSION 354, aucune validation matérielle.

- [Lot 158 — Suivi permanent des corrections SESSION 354](SUIVI_CORRECTIONS_SESSION_354.md) : inventaire R01–R16, constats utilisateur, audit initial du transport 2J et ordre de reprise ; aucun correctif source ni run à l'ouverture du chantier.

- [Lot 159 — Correction ciblée R01](SUIVI_CORRECTIONS_SESSION_354.md#lot-159--r01--correction-ciblée-dune-enveloppe-ram-corrompue) : octets et checksum du journal réel, 16 réponses ordinaires récupérées dans le rejeu Python, tests C++ non exécutés ; autres corruptions et reprise du contexte RAM encore ouvertes. Aucun run.

- [Lot 160 — Isolation des fragments expirés](SUIVI_CORRECTIONS_SESSION_354.md#lot-160--r01--isolation-des-fragments-expirés) : 4 403 échanges relus ; simulation des lectures ordinaires sans propagation des 51 anomalies ; 590 réponses ordinaires récupérées par le modèle, tests C++ non exécutés, R02 ouvert. Aucun run.

- [Lot 161 — Continuité des courbes 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-161--r02--limite-de-reprise-ram--r07--correction-des-courbes-à-cadences-différentes) : distinction absence de nouvelle mesure/perte réelle en direct et relecture ; R02 sans barrière universelle prouvée. Contrôle de modèle synthétique, tests C++ non exécutés. Aucun run.

- [Lot 162 — Comparaison 1.6/2J et acquisition RAM selon besoin](SUIVI_CORRECTIONS_SESSION_354.md#lot-162--comparaison-162j-et-acquisition-ram-suivant-le-besoin) : preuve du contrôle des lectures RAM par page sur 1.6, rotation 2J indépendante de la page, 14 fenêtres, publication composite ; planification à définir. Aucun correctif source ni run.

- [Lot 163 — Cadran injection calculée Aperçu 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-163--aperçu-2j--remplacement-autorisé-du-cadran-davance-par-linjection-calculée) : remplacement autorisé, source 61/0C existante, six traductions, retour aux autres générations, tests sources non exécutés. Rotation RAM inchangée, planification à traiter. Aucun run.

- [Lot 164 — Suspension RAM automatique Aperçu 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-164--suspension-de-la-rotation-ram-automatique-dans-aperçu-2j) : demande atomique par page/journalisation, maintien du contexte et de l'historique, lectures ordinaires préservées, tests sources non exécutés ; autres pages et R02 restent ouverts. Aucun run.

- [Lot 165 — Acquisition prioritaire Aperçu et audit des conversions](SUIVI_CORRECTIONS_SESSION_354.md#lot-165--stabilité-et-exactitude-des-mesures--acquisition-prioritaire-aperçu-et-audit-de-conversions) : journal réel, 10 blocs prioritaires et 24 complémentaires, 34 IDs conservés, repli par champs, incompatibilité échelle lambda démontrée, autres signaux atypiques à qualifier. Tests sources non exécutés, aucun run.

- [Lot 166 — Tension lambda et amplification](SUIVI_CORRECTIONS_SESSION_354.md#lot-166--tension-lambda--distinction-signal-de-sonde-et-amplification-interne) : valeurs normales, schéma LM1964V, gain nominal 4,5, rejeu 239 réponses, 111–968 mV estimés après division, preuve directe ADC/firmware à compléter. Aucun changement de programme ni run.

- [Lot 167 — Confirmation domaine ADC lambda](SUIVI_CORRECTIONS_SESSION_354.md#lot-167--confirmation-du-domaine-adc-de-la-tension-lambda-adjmp002) : ASM et XF3 publics retrouvés, acquisition 0050 et filtrage vers 0458, 239/239 valeurs acquises exactement sur grille entière 5000*n/1023 ; gain nominal 4,5 corroboré, calibration active et mesure physique non validées. Aucun changement de programme ni run.

- [Lot 168 — Gain nominal constructeur LM1964](SUIVI_CORRECTIONS_SESSION_354.md#lot-168--confirmation-constructeur-du-gain-nominal-et-préparation-de-la-correction-lambda) : gain 4,5 et sortie de remplacement documentés, audit des consommateurs, limites de calibration et intégration à autoriser. Aucun changement de programme ni run.

- [Lot 169 — Correction nominale lambda 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-169--intégration-de-lestimation-lambda-nominale-mems-2j) : clé distincte, deux cadrans 0–1000 mV, catalogue et journal, relecture sans double conversion, six catalogues vérifiés ; tests C++ non exécutés et mesure physique à valider. Aucun run.

- [Lot 170 — Audit et corrections stabilité](SUIVI_CORRECTIONS_SESSION_354.md#lot-170--audit-de-la-session-354-et-corrections-ciblées-r03r04) : priorité Aperçu indépendante de la journalisation, échelles injection/IAC sans contraction, affichage signé et demi-pas, preuves ASM du recalage et des angles; R02 et qualification thermique restent ouverts. Tests sources non exécutés, aucun run.

- **Ordre utilisateur du 05/12/2026 — fiabilisation exclusivement :** priorité à la régression d'affichage/session 354 et aux fonctions existantes. Suspendre les recherches de nouvelles fonctionnalités et les enrichissements; ne pas reprendre les lots terminés sans anomalie nouvelle démontrée. Voir [ordre prioritaire dans le suivi permanent](SUIVI_CORRECTIONS_SESSION_354.md#ordre-prioritaire-utilisateur--05122026--fiabilisation-exclusivement). Aucun changement source ni run pour cet ordre documentaire.

- [Lot 171 — Stabilisation des lignes R05/R06](SUIVI_CORRECTIONS_SESSION_354.md#lot-171--r05r06--stabilisation-des-lignes-et-suppression-des-restaurations-répétées) : identité stable et ajout sans redistribution, widgets conservés, absence sans valeur fictive, suppression de la restauration legacy répétée. Validation visuelle et tests C++ non réalisés. Aucun run.

- [Lot 172 — Cohérence provenance/disponibilité des mesures](SUIVI_CORRECTIONS_SESSION_354.md#lot-172--r03r04r05r06--cohérence-de-la-provenance-et-de-la-disponibilité-des-valeurs) : statut passif commun et historique distingué, source réelle des champs groupés, refus attribués à la bonne source; tests sources non exécutés. Aucun run.

- [Lot 173 — Tampon PC 128 Mio](SUIVI_CORRECTIONS_SESSION_354.md#lot-173--tampon-pc-128-mio-et-séparation-de-la-journalisation) : CSV et trace native établie 2J/3, écrivain indépendant, sauvegarde finale, plan de lecture indépendant du CSV; trace legacy DLL et détection inchangées, tests sources non exécutés. Aucun run.

- **Contrôle obligatoire MEMS 1.6 — 05/12/2026 :** essai véhicule du lot 173 à effectuer ; conserver le mode actuel jusqu'au résultat. Si régression prouvée, rétablir le mode d'enregistrement antérieur du 1.6, sans annuler les corrections 2J. [Suivi](SUIVI_CORRECTIONS_SESSION_354.md#contrôle-obligatoire-mems-16--décision-utilisateur-du-05122026). Aucun changement source ni run.

- **Plan de travail obligatoire P01–P12 — décision utilisateur du 05/12/2026 :** [plan unique de fiabilisation SESSION 354](PLAN_TRAVAIL_FIABILISATION_354.md). Ordre fixe, cases cochées uniquement après achèvement prouvé, tableau complet à chaque fin de discussion. Étape courante P01. Documentation uniquement, aucun run.

- [Lot 174 — P01 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-174--p01--clôture-de-la-réception-et-de-la-cadence-sur-sources) : audit du chemin effectif, modèle JS 41/33 découpages et 6 couples, couverture 34 IDs, décision de lecture partagée et tests ciblés préparés. P02 devient courante. Aucun test C++ exécuté ni run.

- [Lot 175 — P02 reprise bornée par nouvelle session](SUIVI_CORRECTIONS_SESSION_354.md#lot-175--p02--récupération-par-une-nouvelle-session-sans-libération-ambiguë) : quatre chemins 23, état unresolved, quota de reprise, fermeture/reconnexion existante, maintien du contexte et des protections. Contrôle de fin restant, P02 non cochée. Aucun run.

- [Lot 176 — P02 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-176--p02--contrôle-de-fin-et-correction-des-dernières-conditions-de-reprise) : génération distincte par 23, dernier contrôle RX, retour actionneur incertain, quota partagé avec tests et reconnexion après fermeture. P03 devient courante; essais matériels P12, aucun run.

- [Lot 177 — P03 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-177--p03--contrôle-de-fin-du-tampon-128-mio-et-de-la-sauvegarde) : barrière multifichier, acceptation RAM pendant erreur transitoire, derniers reçus à la fermeture 2J, erreurs de finalisation et tests ciblés. P04 courante; essais P12, aucun run.

- [Lot 178 — P04 stabilité des cadrans et faux zéros](SUIVI_CORRECTIONS_SESSION_354.md#lot-178--p04--correction-des-dernières-instabilités-de-cadrans-et-des-faux-zéros) : disponibilité numérique unique, échelles non contractantes, papillon degré 2J, aiguille absente si indisponible en live 2J. P04 ouverte, tests non exécutés. Aucun run.

- [Lot 179 — P04 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-179--p04--clôture-des-conversions-et-des-dernières-incohérences-physiques-sur-sources) : concordance exacte secours 252/593 avec −248/−213,9 °C, contrôle des unités, mots de charge négatifs 1–3 et historique; P05 courante, preuves matérielles P12, aucun run.

- [Lot 180 — P05 géométrie des tableaux](SUIVI_CORRECTIONS_SESSION_354.md#lot-180--p05--stabilisation-de-la-géométrie-des-deux-pages) : minima non contractants, largeur de barre stable, ancrage du défilement, géométrie 2J et restauration. Contrôle de fin restant; aucun run.

- [Lot 181 — P05 restauration et cache géométrique](SUIVI_CORRECTIONS_SESSION_354.md#lot-181--p05--contrôle-de-restauration-et-réduction-du-coût-de-mise-en-page) : sauvegarde avant masquage, transition offline/live, mesure seulement sur texte/contexte modifié, alignement, tests de restauration. P05 ouverte. Aucun run.

- [Lot 182 — P05 ancrage avant actualisation](SUIVI_CORRECTIONS_SESSION_354.md#lot-182--p05--ancrage-de-lecture-avant-actualisation) : ancrage Summary avant mutation, description Raw dans le viewport, assertions de défilement; revue de fin restante, aucun run.

- [Lot 183 — P05 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-183--p05--contrôle-de-fin-sur-sources) : plage de défilement Qt 5, ancrage dans le contexte stable, revue des assertions; P06 courante, validation P12, aucun run.

- [Lot 184 — P06 cohérence CSV/JSON](SUIVI_CORRECTIONS_SESSION_354.md#lot-184--p06--cohérence-des-preuves-csv-et-json-en-relecture) : contradiction exclue du tracé sans altérer la preuve originale; ancien CSV conservé; tests sources non exécutés; P06 ouverte. Aucun run.

- [Lot 185 — P06 horodatage individuel](SUIVI_CORRECTIONS_SESSION_354.md#lot-185--p06--horodatage-individuel-des-courbes) : temps de réception par champ, direct/relecture et deux modes de tracé; cache sans nouveau point; tests sources préparés, P06 ouverte. Aucun run.

- [Lot 186 — P06 étendue et transitions](SUIVI_CORRECTIONS_SESSION_354.md#lot-186--p06--étendue-temporelle-et-transitions-des-courbes) : cache exclu du domaine temporel, nettoyage du tracé superposé lors des transitions 2J; assertions sources non exécutées; P06 ouverte. Aucun run.

- [Lot 187 — P06 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-187--p06--contrôle-de-relecture-et-clôture-sur-sources) : fixture CSV synthétique, vecteurs de courbe et transitions direct/relecture; tests non exécutés, archive réelle et essais P12. P07 courante, aucun run.

- [Lot 188 — P07 regroupement des reconnexions 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-188--p07--regroupement-des-reconnexions-automatiques-2j) : dossier initial conservé, traces distinctes, demande manuelle séparée; tests sources préparés; P07 ouverte. Aucun run.

- [Lot 189 — P07 noms et chemins 2J](SUIVI_CORRECTIONS_SESSION_354.md#lot-189--p07--cohérence-des-chemins-et-des-noms-des-mesures-2j) : date unique du segment, nom personnalisé préservé, résolution du dossier de test et catalogue CSV mis en cache; P07 ouverte, aucun run.

- [Lot 190 — P07 répétitions et sauvegarde](SUIVI_CORRECTIONS_SESSION_354.md#lot-190--p07--répétitions-strictes-et-sauvegarde-des-dossiers-2j) : schéma 1 conservé, doublons stricts de cycles numérotés uniquement, contexte de reconnexion invalidé en cas d'échec CSV; tests sources non exécutés; P07 ouverte. Aucun run.

- [Lot 191 — P07 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-191--p07--encodage-et-revue-finale-sur-sources) : UTF-8 avec BOM, compatibilité du schéma, revue du cycle des dossiers et tests sources préparés; volume réel et essais P12. P08 courante, aucun run.

- [Lot 192 — P08 états et identités DTC](SUIVI_CORRECTIONS_SESSION_354.md#lot-192--p08--états-et-identités-des-dtc-2j) : rôles et états distincts, identités offset/masque, regroupement interne, liste et voyants même reçu; tests sources non exécutés; P08 ouverte. Aucun run.

- [Lot 193 — P08 regroupement raccordé](SUIVI_CORRECTIONS_SESSION_354.md#lot-193--p08--raccordement-du-regroupement-par-composant) : un voyant par composant 2J, états et masques individuels conservés; tests sources non exécutés; P08 ouverte. Aucun run.

- [Lot 194 — P08 rapport et relecture CB](SUIVI_CORRECTIONS_SESSION_354.md#lot-194--p08--rapports-et-relecture-après-effacement-cb) : relecture unique, quinze octets historiques contrôlés, rapport ancré sur reçu réel, ACK et état vérifié séparés; tests sources non exécutés; P08 ouverte. Aucun run.

- [Lot 195 — P08 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-195--p08--revue-finale-des-états-et-alertes) : états issus du même reçu, alertes par position reçue, tests ACK/relecture et octet facultatif; essais réels P12, P09 courante. Aucun run.

- [Lot 196 — P09 Analyse](SUIVI_CORRECTIONS_SESSION_354.md#lot-196--p09--traductions-analyse-2j-direct-et-relecture) : catalogue 148 clés × six langues raccordé, 23 clés spécifiques, assertions direct/relecture; P09 ouverte, aucun run.

- [Lot 197 — P09 DTC](SUIVI_CORRECTIONS_SESSION_354.md#lot-197--p09--traductions-dtc-2j-et-rapports) : 81 positions couvertes, 42 clés × six langues, présentation et rapport raccordés, tests source non exécutés. P09 ouverte; aucun run.

- [Lot 198 — P09 raccordements résiduels (reprise)](SUIVI_CORRECTIONS_SESSION_354.md#lot-198--p09--raccordements-résiduels-reprise-sur-sources) : libellés communs, adaptation, Test 2J et réponses IA; contrôle final restant, P09 ouverte, aucun run.

- [Lot 199 — P09 clôturée sur sources](SUIVI_CORRECTIONS_SESSION_354.md#lot-199--p09--injection-et-contrôle-de-fin-sur-sources) : Injection raccordée, cinq clés × six langues, formats préservés, assertions source préparées. P10 courante; aucun run.

- [Lot 200 — P10 chronologie et annulation](SUIVI_CORRECTIONS_SESSION_354.md#lot-200--p10--chronologie-des-essais-actifs-et-annulation-pendant-la-libération) : B7 audité, preuves ACK et chronologie host, interruption pendant nettoyage corrigée; cause physique et R14 non résolus. Aucun run.

- Décision utilisateur après lot 200 : compte-tours B7 mis de côté, défaut R13 non résolu; ne pas reprendre sans nouvel ordre. P10 non cochée, R14 restant.

- Décision utilisateur : passage direct à P11; P10 reportée non cochée, R13/R14 ouverts. Aucun run ni changement de production.

- [Lot 201 — P11 audit comparatif](SUIVI_CORRECTIONS_SESSION_354.md#lot-201--p11--audit-comparatif-final-sur-sources) : 68 fichiers comparés au run 354, DLL/anciens noyaux inchangés, huit fonctions identiques, six catalogues DTC/Analyse contrôlés, avertissement de sauvegarde raccordé sur échec de connexion. P12 attend ordre de run; P10 reportée.

- Lot 202 : P12 run 47580859515, raw-audit vert, erreur C1083 QSerialPort du test autonome; dépendance CMake corrigée, relance x64, validation restante.

- Lot 203 : P12 run 47581212166, tests 1.6 autonomes verts; fixture RAM du lot 114 complétée par identité reçue, assertions existantes conservées, contrôle négatif ajouté. Relance x64.

- Lot 204 : P12 run 47581737488, test RAM 2J franchi; C2248 du smoke test UI corrigée en utilisant les transitions publiques existantes; relance x64.

- Lot 205 : SESSION 354 déjà validée (run 47525971496, artifact 15935347428); nouvelle livraison SESSION 355, workflow distinct et numéro de compilation 355; P12 en cours.

- Lot 206 : SESSION 355 verte, run 47630760718, trois jobs success, artefact 15979668891 disponible. P12 reste ouverte jusqu'aux essais physiques 2J et 1.6.

- Lot 207 : archive Session0612.7z, échec de connexion COM6 sur checksum de sécurité (FB attendu/F9 reçu), seconde connexion journalisée barre supérieure, reprise RAM sur enveloppe corrompue (5D attendu/3D reçu), 44 checksums invalides en session, aucun test actif. Voir rapport permanent; P12 ouverte, aucune modification de code ni run.

- Lot 208 : captures 1263–1276 SESSION 355 et CSV réel 187 × 381, 187 JSON valides; RAM non actualisée durant tout l'enregistrement; relecture refusée, lisibilité, cadrans et état système non validés. P01/P02/P04/P05/P06/P08/P11 rouvertes; retour P01. Voir rapport permanent. Aucun run.

- Lot 209 : captures 1277–1278, relecture réelle réussie; sélection directe des fichiers de mesures et exclusion des horodatages des voies graphiques à traiter en P06. Dossier unique conservé, P01 prioritaire. Aucun run.

- Lot 210 : régression du choix des courbes confirmée par utilisateur, comparaison à la version antérieure fonctionnelle à faire en P06; P01 prioritaire, aucun run.

- Lot 211 : P01, reprise complète bornée avant clé après expiration réelle de réception 10/A0 ou 27/01, jamais après refus/pending/échec de clé; test source des deux réponses réelles du lot 207 et du budget, non exécuté. P01 ouverte (COM, réception/cadence). Ordre utilisateur : toutes les régressions SESSION 355; P05 doit retrouver la lisibilité 1.6, sans trames brutes ou symboles internes dans les tableaux de diagnostic, preuves conservées. Aucun run.

- Lot 212 : P01, port configuré distinct des candidats réellement tentés dans le journal; vidage complet du réveil 2J via drainQueuedWrite (délai inchangé), tests existants du lot 107 non exécutés. P01 ouverte, cause physique des corruptions non établie; aucun run.

- Lot 213 : P01, réponse RAM corrompue SESSION 355 (5D attendu/3D reçu, 24 octets), fragmentation et reprise de lecture ordinaire synthétique; rotation pleine page sans doublon et découverte conservée. Assertions source préparées non exécutées; aucun changement de production. P01 ouverte, cause physique/cadence réelle non établies; aucun run.

- Lot 214 : P01, frontière RX 2J après attente et avant réveil; résidus visibles tracés, purge d'entrée vérifiée, annulation et échec traités. Ordre 1.9/2J/3 et délais inchangés; lien causal 1.9 non démontré. Tests sources non exécutés. P01 ouverte, aucun run.

- Lot 215 : P01, délais de connexion 2J 100 ms après réveil puis 50 ms entre demandes, fondés sur capture ACR4; temporisation annulable, aucun changement de commande, détection, checksum ni tests actifs. Tests sources non exécutés. Cause physique non établie, P01 ouverte; aucun run.

- Lot 216 : P01 clôturée sur sources, traitement des octets déjà reçus avant chaque demande de connexion, aucune attribution prématurée ni libération RAM, tests source préparés. Espacement inter-octets et cadence ordinaire inchangés faute de preuve de nécessité; essai comparatif et cause physique à vérifier P12. P02 courante. Aucun run.

- Lot 217 : P02, crédit de reprise RAM non cumulable restauré après un tour complet de fenêtres distinctes positivement décodées en fond, jamais par reconnexion ou lectures ordinaires seules; protections 23/63 et actionneurs maintenues. Tests sources non exécutés. P02 ouverte, efficacité réelle à vérifier; aucun run.

- Lot 218 : P02, un tour RAM terminal complet avec au moins une réponse décodée peut restaurer un crédit même si certaines fenêtres sont refusées; refus seuls, pending, timeout, requête non soumise et contexte invalide ne suffisent pas. Assertions sources sur neuf cartes, non exécutées; P02 ouverte, aucun run.

- Lot 219 : P02, couverture RAM conservée au timeout transmis sous contexte réservé, crédit uniquement sur terminal valide corrélé; fermeture, non-soumission et identité contradictoire effacent la progression. Tests sources neuf cartes préparés non exécutés. P02 ouverte sur pertes répétées avant un tour productif; aucun run.

- Lot 220 : P02, budget de reprise RAM borné au plafond existant de trois, restauré uniquement par tour productif ou connexion manuelle; reprise de rotation après fenêtre perdue sur nouvelle session confirmée, port et identité concordants, sans transfert d'anciennes valeurs ni contexte. Tests sources neuf cartes préparés non exécutés; P02 ouverte, aucun run.

- Lot 221 : P02 clôturée sur sources. Contrôle de dépendances et scénario source de bout en bout (enveloppe corrompue du lot 207, reste synthétique) : reprise bornée, ordre de rotation, valeurs RAM et ordinaires, preuves JSON et consommateurs numériques. Tests non exécutés; validation réelle et limite du quota en P12. P04 courante; aucun run.

- Lot 222 : P04, cadrans Injection 2J (aiguille indisponible, stabilité des bornes, source numérique commune) et décimales du diagnostic automatique corrigés, autres familles et données originales préservées. Courbes réservées à P06; tests sources non exécutés; P04 ouverte, aucun run.

- Lot 223 : retrait ciblé du masquage de l'aiguille Injection refusé par l'utilisateur; recherche de la cause des valeurs indisponibles (RAM, invalidation, cadence RX→TX, volume de requêtes). 50 ms ACR4 documentés, pas de changement de temporisation sans décision ni preuve d'efficacité. P04 ouverte, aucun run.

- Lot 224 : lecture automatique 2J 21/23, réception 450 ms dans le même échange (sans retransmission), repos 50 ms après tentative, annulation et commandes actives préservées. Tests source préparés, non exécutés. P04 ouverte : exclusivité après timeout, pending et rotation à examiner; aucun run.

- Lot 225 : pending explicite 21/23 en lecture automatique, même contexte sans retransmission, plafond 900 ms absolu puis arrêt de cycle si irrésolu. Délai normal 450 ms et repos 50 ms conservés; silence sans pending et rotation à examiner. Tests sources non exécutés; aucun run.

- Lot 226 : P04, sept lectures prévues hors Aperçu au lieu de huit, blocs rapides groupés 06/0C/0A à chaque cycle, températures et DTC en rotation; 34 ID conservés et replis sur champs manquants. Tests source 84 cycles non exécutés; silence et Aperçu restant, aucun run.

- Lot 227 : ordre utilisateur 06/12 — en mode normal, acquisition limitée à la page et tampon PC passif permanent; fonction Enregistrement explicite = acquisition complète, arrêt = retour à la page. Première correction : demande d'enregistrement prise en compte et publiée à l'ouverture réussie, contrôle source préparé. Sélection des autres pages encore à terminer P04. Aucun run.

- Lot 228 : acquisition 2J par page (Aperçu, Injection, Réglages, Erreurs, Actionneurs), sélection des fenêtres RAM, enregistrement explicite complet, aucun balayage général en pages ciblées; tests sources préparés non exécutés. Transitions et autres onglets à contrôler. 1.6 exclu, aucun run.

- Lot 229 : P04, Analyse fichier auparavant Full; nouveau périmètre relecture limité à 09/19 et découverte d'identité si nécessaire, sans RAM; changements de source publiés même silencieux, enregistrement Full prioritaire. Deux modes directs et cinq plans 228 conservés. Tests sources non exécutés; P04 ouverte, aucun run.

- Lot 230 : P04, curseur par page conservé lors des transitions; cinq pages documentaires/techniques sans mesures moteur directes passent à la surveillance 09/19, enregistrement Full prioritaire; champs ordinaires hors rotation marqués historiques sans perte de preuves. Plans 228/229 inchangés; tests sources non exécutés. P04 ouverte sur pages d'essai et bilan charge/silences, aucun run.

- Lot 231 : P04 clôturée sur sources; deux pages d'essai qualifiées, Test 2J ciblé sur régime/MAP/batterie/DTC, Test 1.9 passif sur liaison 2J; contrôle de liaison supplémentaire uniquement si plan ciblé entièrement silencieux; rotation Full 34 ID en silence conservée pour compatibilité. Bilan charge statique, validation matérielle P12; P05 courante. Tests sources non exécutés, aucun run.

- Lot 232 : P05, projection des deux tableaux 2J sans trames/octet isolé/registres bruts, champs utiles et mots reçus associés préservés, preuves techniques et autres consommateurs inchangés. Tests sources adaptés, non exécutés; hauteur constante/ancrage restant, aucun run.

- Lot 233 : P05 clôturée sur sources, hauteur fixe identique par tableau 2J indépendamment des valeurs et de leur état, ancrages conservés, texte complet au survol en cas de débordement sans nouvelle bulle. Référence Portman déjà archivée, SHA identiques. P06 courante; essais visuels P12; aucun run.

- Lot 234 : P06, sélecteur relecture 2J aligné sur plotColumn, métadonnées non traçables exclues sans renuméroter les mesures ni perdre les preuves; comparaison sources historiques, tests sélection individuelle/tout/rien/superposition préparés. P06 ouverte sur choix fichier et Injection. Aucun run.

- Lot 235 : P06 clôturée sur sources, dossier du dernier fichier de mesures compatible et filtre de contenu par défaut; courbe Injection 2J sur réception réelle, cache sans point, coupure explicite, tracé Mode 4 préservé. Tests sources non exécutés; P08 courante, validation P12, aucun run.

- Lot 236 : P08 clôturée sur sources; état général 2J qualifié avec composants, restauration de routine supprimée, vrais échecs DTC toujours orange, 81 positions et CB préservés. Cause réelle de l'alternance non prouvée, à confirmer en P12; P11 courante. Tests sources non exécutés, aucun run.

- Lot 237 : P11 ouverte; 109 commits/59 fichiers depuis référence 354, DLL et cœurs protocoles non-2J inchangés par empreintes; assertion reset Injection obsolète corrigée sans changement de production. Blocage prouvé du banc C++ extrait dans le workflow 355 (journalisation des ports non déclarée), adaptation ciblée à autoriser; workflow intact, aucun run.

- Lot 238 : P11 clôturée sur audit ciblé des sources; banc 355 adapté à la journalisation des ports, contrôle de notification et cas multiports, assertions antérieures préservées. Seul bloc test du workflow modifié; déclencheurs, x64, livrable et autres validations intacts. [skip ci], aucun run demandé; P12 attend autorisation explicite. Tests non compilés/non exécutés.

- Lot 239 : sur autorisation utilisateur, retrait du suffixe « à tester » du seul MEMS 2J dans À propos (six langues, clé 6206 conservée pour 1.2/3) et encadré de l’avertissement ECU par défaut identique à celui de la barre Windows dans les deux thèmes. Textes, réglages, DLL et acquisition inchangés. Contrôle du diff source uniquement; P10 reportée, P12 en attente, aucun run.

- Lot 240 : présentation Actionneurs MEMS 2J alignée sur la référence 1.6 : suppression du stretch réservé à la grille historique masquée, titre et lignes réparties, libellés existants Activé/Désactivé/Tester, arrêt individuel distinct du forçage OFF. Ajout visuel des boutons injecteur, bobine et désactivation générale, sans connexion ni activation (exclus du rafraîchissement des commandes). Panneaux instruments et pas-à-pas conservés hors connexion 2J, commandes non qualifiées désactivées; slider 2J désactivé et restauré au changement de famille. Aucun changement de commande, temporisation, protection, DLL ou présentation 1.6. Contrôle sur sources seulement; P10 reportée, P12 en attente, aucun run.

- Lot 241 : run SESSION 355 n°2 (47678667303) rouge au contrôle SESSION_350_OFFLINE_PRESENTATION_FAIL après compilation x64, audit DLL et protocoles, traductions et géométrie Raw 2J réussis. Assertion historique de 26 boutons incompatible avec les 3 placeholders autorisés au lot 240. Correctif c3404274fad5f66f6f49ef515b607a504cf2248f : 29 boutons exactement, dont 26 commandes et 3 placeholders nommés, visibles, désactivés et sans propriétés discreteAction/discreteId; assertions existantes conservées. Aucun changement de production, DLL ni affichage. Relance x64 autorisée par utilisateur, résultat à vérifier; P10 reportée et P12 non cochée.

- Lot 242 : chantier aides et affichage défauts 2J autorisé le 06/12. Run 355 n°3 vert (47680241379), essais physiques encore ouverts. Aide permanente par clé technique commune aux deux tableaux, hors connexion/en connexion : 56 clés avec aide (52 nouvelles + 4 existantes de température), six langues réellement embarquées FR/EN/DE/ES/IT/PT; suppression des unités seules, valeurs instantanées, dates et refus dans les bulles 2J; aide absente lorsque non documentée. Bornes de purge 0–100 % et périodes 0–100 ms documentées lot 146, estimation lambda nominale 4,5 issue du décodeur; aucun seuil de panne inventé. 22 indicateurs explicites positifs mis en évidence; 15 associations mesure/composant issues de faultComponentId/61/19, nature du défaut affichée sur la ligne même sans valeur numérique, ligne complémentaire créée si le défaut ECU est réellement reçu sans mesure; état historique distingué, pas de déduction à partir d'une plage. Couleur de défaut existante orange conservée. Sources : mems2jrowhelp.h, rawpage.cpp, mainwindow.cpp, summarytab.cpp, uishellsmoketest.cpp; vérification unitaire préparée, non compilée/non exécutée. Reste : documenter les autres clés et bornes prouvées, étendre les associations uniquement si démontrées, vérifier visuellement les deux modes/6 langues et réaliser les essais matériels. P09 rouverte pour le complément d'aide; P10 reportée, P12 non cochée. Aucun run, aucune modification DLL/protocole/MEMS 1.6 ni des hauteurs de ligne. Prochaine compilation autorisée uniquement avec nouvelle SESSION conforme à AGENTS.md.

- Lot 243 — aides permanentes et défauts sur les lignes : 111 nouvelles clés renseignées, quatre aides de température complétées; couverture exacte 167/167 clés et 1 002 textes FR/EN/DE/ES/IT/PT, sans clé dupliquée, texte vide, ni aide française réduite au libellé, vérifiée après relecture du blob. Sources documentaires : rapports 40/42, lots 78, 82, 85, 90, 92, 94, 98–102, 110–112 et code du décodeur; plages documentaires AAC −1..10 sans unité angulaire établie, vilebrequin −100..710°, VVC 0–720°, représentation vitesse 0–255 km/h, phase de test ralenti 0–5, résolution IAC 0,5 pas. Ces valeurs ne sont pas des seuils de panne. Les états d'injection transitoire/asynchrone et compteur ont des limites sémantiques déclarées; pas de plage normale ou mécanique inventée. Ajout de 11 associations de valeurs acquises/traitées au même canal DTC, soit 26 clés (15 canoniques et 11 alias); création de ligne sans mesure uniquement pour la clé canonique et le défaut réellement reçu. Défaut prioritaire en début de cellule interprétée, valeur préservée; l'abandon de régulation ralenti (lot 85) n'est plus coloré comme défaut, état papillon 3 (lot 78) coloré sur retour ECU réel. 21 indicateurs binaires et un état numérique qualifié. Les textes tronqués se consultent séparément des bulles fixes; aucune modification des hauteurs, des valeurs reçues ou des autres générations. Tests sources préparés : couverture 167 × 6, lecture partielle DTC sans mesure, aliases, état de stratégie non fautif, équivalence hors connexion/en connexion sur SummaryTab, aides Raw 141/141 et géométrie existante. Diff de production et de test : a273ed23648fb9f144bb3610dde64f46d83cfe6a; aucun test compilé ni exécuté, aucun run. P09 reste ouverte pour audit des bornes encore établissables et validation des raccordements restants, puis nouvel audit P11 avant compilation autorisée SESSION 356 ou prochain numéro disponible. P10 reportée, P12 essais réels en attente. DLL, transport, protocole, MEMS 1.6 et workflows inchangés.

- Lot 244 — approfondissement des aides et priorité des défauts : 11 clés enrichies dans les six langues, 167/167 conservées (1 002 textes). Rapports 35, 38, 41, 42, 48, 55, lots 77/78/73 et suivi 166/167 relus. Codes transitoire 0–3, asynchrone 0/1; compteur signé −32768..32767 (représentation, pas limite de fonctionnement), incrément après commande, débordement/remise à zéro selon rapport 38; correction transitoire 100 % neutre selon multiplication /10000; tension sonde zirconium étroite estimée, repère à chaud en boucle fermée 100–900 mV selon références consignées au lot 166, aucun seuil automatique; papillon tension acquise/angle traité et seuils relatifs à la référence fermée et calibration; purge demandée/sélectionnée et durées active/inactive nominales 0–100 ms sur période 100 ms, sans prétendre à une saturation ECU. Ajout alias lambda_bank1_average_percent vers fuel_feedback_1 (rapports 35/55, lot 99), 27 clés associées dont 15 canoniques et 12 alias; champ neutre multivariant lambda_other_correction_percent non attribué. Priorité des défauts présents puis détectés puis historiques, conservation des libellés et des bits distincts. Contrôles sources supplémentaires préparés (ordre DTC, alias, absence d'inférence de panne à partir de la plage lambda). Sources commits 20a7eee94c08743d2c8214e1773147ead72ce5b2, 5ef9fdcef2fd99e088a9b2152f1fde91a7c285e2 et fa35399c035b7b2d07fbe2ad70304e3879354ca5, relus après enregistrement. Limite : fichiers XF3 originaux non retrouvés dans le commit référencé, serveur public inaccessible par l'outil web à cette tentative; les nouvelles bornes de calibration et plages non établies ne sont pas inventées. P09 ouverte pour audit des raccordements et limites restantes; nouvel audit P11 puis validation P12 sous autorisation explicite. P10 reportée. Aucun run ni compilation ni test physique; DLL, transport, protocole, autres générations et géométrie inchangés.

- Lot 245 — reprise des preuves de calibration du lot 87 et audit des raccordements. Les deux images MM2 distinctes ADHME002/ADHME005 sont documentées dans LOT_87_PANNES_CAPTEURS_CALIBRATIONS_MM2.md; les valeurs existantes miniMpiAnalogReference2J() sont réutilisées en aide statique par clé, sans lecture de calibration active, sans condition de firmware ni seuil PC. Huit voies (MAP, air admission, papillon, batterie, liquide, carburant, huile, extérieur), seize clés acquises/traitées, seuils et secours bruts ADC, distinction explicite de la valeur convertie affichée. Deux clés correction lambda banc 1/moyenne : paramètres de boucle 80/120 %, 60/120 s, sans prétendre que le seuil s'applique à la moyenne ni à toutes les variantes. 18 aides complétées en six langues; couverture 167/167 conservée. Tests sources ajoutés pour les valeurs exactes et l'attribution limitée, ainsi que l'égalité des aides du vrai renderer Raw complémentaire entre modes, le défaut sans mesure, sa couleur et sa disparition sur relecture saine; tests non compilés/non exécutés. Audit des 81 entrées DTC : 28 composants, 15 reliés à 27 clés de mesure; 13 groupes non reliés faute de mesure correspondante suffisamment spécifique (alimentation capteurs, pression atmosphérique, système, cliquetis, EGR, VIS/VVT, quatre étages de commande, synchronisation générique, boîte auto, correction carburant variante). Ils restent tous traités dans Erreurs par faultComponents/faultComponentId et update2JFaultIndicators (ecupages.cpp), sans perte ni association arbitraire. Point résiduel découvert : les bulles de la page Erreurs (composants, neuf groupes DTC et six états) utilisent encore des octets et états variables; distinctes des aides des deux tableaux déjà corrigées. P09 demeure ouverte pour leur mise en conformité et la conservation de l'accès aux preuves techniques; aucun changement effectué sur cette page dans ce lot. Sources commits 878e5c684ba9b6d59959be941192987fec28bec4, 4f0477919e92949d985a1fdae0d2891763f6951c, f2cd6aa3c1dd5140408ce305a65ec5251149117d relus. Valeurs actives et autres calibrations non établies; aucun seuil de panne inventé. Aucune modification DLL, protocole, acquisition, MEMS 1.6, géométrie ou workflow. Aucun run ni compilation. P10 reportée; P11 nouvel audit après P09, P12 sur ordre.

- Lot 246 — mise en conformité des aides de la page Erreurs MEMS 2J, ordre utilisateur du 06/12. 43 aides permanentes (28 composants, 9 groupes DTC, 6 états moteur) dans les six langues FR/EN/DE/ES/IT/PT. 15 explications de composants réutilisent les aides des mesures déjà documentées, 13 autres ont une explication propre (les quatre étages de commande restent sans attribution physique inventée); 9 descriptions de groupe et légende de disponibilité; 6 états réutilisent leur aide statique. Les 81 références de bit/masque restent consultables dans les aides par composant, y compris les informations de cohérence des températures. L'aide et son titre sont indépendants des octets reçus, valeurs, défauts actifs, état de connexion et disponibilité; le titre fixe est pris en charge dans tooltipbubblemanager.cpp uniquement pour les labels marqués et supprimé à la restauration des labels partagés. Le texte des défauts, voyants, regroupements, octets DTC, liste structurée, preuves brutes et rapport existants restent inchangés. Le détail dynamique auparavant dans les bulles n'est plus dupliqué : les défauts sont affichés sur les lignes et dans la liste; les octets et registres bruts restent consultables dans les lignes DTC, le rapport et les journaux. Aucun changement de hauteur, disposition, couleurs, DLL, protocole, acquisition ou MEMS 1.6. Contrôle statique exhaustif : 28/28 identifiants de composants uniques, 9/9 groupes, 81 masques, 6 états. Tests sources complémentaires préparés pour chaque langue, égalité titre/corps hors connexion, réponse positive, partielle, indisponible et nulle complète, conservation des voyants/liste/masques et restauration des aides partagées. Aucun test compilé ni exécuté; présentation réelle à vérifier P12. Sources commits 46efc626d76db0d19f85316e8d92a45fcc4bbbc6, fcf4f931a1c3ae07a94318ca0cada0bd6ad47676, 5bad3723ee0021bfd10f8431c4f23fb91b5e0415, 56eac745be2bb96f0fdf964581c13a870134a727, 87dd7771e2cd0f789c18d8eeb915507f49cc194e et da98cf8154c7cfc4870832734f65698cfa5ebc1e, relus après enregistrement. P09 terminée sur sources dans le périmètre autorisé des deux tableaux et de la page Erreurs (167 + 43 aides); limites/calibrations non démontrées laissées inconnues, pas de seuil automatique ajouté. P10 reportée sur ordre utilisateur; P11 rouverte pour audit global après les lots 239–246, P12 sur ordre explicite avec nouveau numéro SESSION disponible. Aucun run ni compilation.

- Lot 247 — P11 audit complémentaire après les lots 239–246. AGENTS.md et plan relus. Comparaison GitHub depuis la référence ecd6f76e3b4cc4b0d0cbb5fdadcc6c2726543b15 : 175 commits, 65 fichiers avant enregistrement du suivi; depuis le commit réellement compilé b8017e4601da1f9960ea9cb2e3e3123dff9cccf9 (355 n°3) : 54 commits, 13 fichiers (AGENTS, quatre suivis, cinq sources de présentation, deux en-têtes d'aide, test UI; décompte détaillé par diff GitHub). Aucun changement DLL, librosco, CMake racine, mainwindow.ui, protocoles 1.9/3 ni en-têtes 1.6 depuis la référence; depuis le dernier run, pas de changement acquisition, transport, protocole, enregistrement ni workflow. Les chemins communs restent soumis aux essais P12. Revue du raccordement des aides, titre statique, retour des widgets partagés à l'autre famille, 167 clés uniques et 1002 textes non vides, 28 composants, 9 groupes, 6 états, 81 masques, qualification 61/19 indépendamment de la mesure. Correctif ciblé : dans les deux tableaux 2J, une ancienne valeur d'indicateur complémentaire dont la réception n'est plus qualifiée ne conserve pas la couleur de défaut courant; valeur et mention historique conservées. Les défauts réellement reçus dans 61/19 restent prioritaires, y compris sans mesure et sur réponse partielle. Test source préparé sur 61/11 positif puis disponibilité retirée, deux renderers. Commits d5c968d5ef62bb8aed4e6235b2217874bf4486ca, 851d49adb4caebb4b535113037806fb4805198a6, 15ab2cc79f5cfae5c04cf94b4c22133f5c0f848d relus. Vérification du mécanisme version CMake : MEMS_BUILD_NUMBER numérique détermine version 1.<centaines>.<reste>; 356 correspond à 1.3.56, aucun changement CMake nécessaire. Workflow 356 absent sur branche active (404); recherche de commits SESSION 356 sans résultat, disponibilité à confirmer globalement au moment de la création autorisée. Workflow historique 355 intact depuis son dernier run. P11 terminé sur sources; P10 reportée; P12 demeure non autorisée, nouvelle version/workflow à préparer sur ordre, puis vérification x64 et essai réel 2J/1.6. Aucun run ni compilation ni test exécuté, pas de certification de non-régression matérielle.

- Lot 248 — P12 lancement autorisé SESSION 356 / 1.3.56. AGENTS.md et plan relus, absence du workflow 356 sur branche active et recherches commits SESSION 356/357 sans résultat, dernier run 355 confirmé vert. Nouveau workflow .github/workflows/session-356-full-validation.yml créé au commit 89c548f67d98d127c237bfa1528c688b87122d33, relu identique; ancien workflow 355 inchangé (blob f8a9d167ec8bd48cb75ee7d2c12aa2c76d4f5cf4). MEMS_BUILD_NUMBER=356, CMake dérive 1.3.56, x64, archive SESSION-356-EXE-X64-TRADUCTIONS uniquement EXE et traductions; tests précédents conservés, contrôle explicite du nouveau marqueur SESSION_356_STATIC_HELP_AND_FAULT_WITHOUT_MEASURE_PASS ajouté. Run 47691622340 n°1 confirmé in_progress sur ce commit. Aucun changement de source fonctionnelle ni DLL; aucune réussite de compilation ou disponibilité d'artefact encore confirmée. P12 ouverte jusqu'à validation CI et essais véhicules; P10 reportée.

- Lot 249 — relance autorisée de SESSION 356 / 1.3.56 après suppression d'anciens artefacts par l'utilisateur. Premier run 47691622340 : compilation x64, tests Windows et aides statiques réussis, EXE SHA256 45CA2EEE95507200D657B6AC487BE3B24E383A20770D1D5854A2F9DA0B0CF2E2, 344 fichiers de traductions, échec exclusivement au dépôt (Artifact storage quota has been hit), dernier D1 Linux non exécuté. Premier run désormais inaccessible (404 jobs, aucun run retourné sur son commit). Relance du même contenu par ajout d'un commentaire au seul workflow 356, commit 4793572d799fb41afc4519cdb1c31b25f61f46f7. Comparaison avec le commit initial : uniquement commentaire du workflow et quatre fichiers de suivi; aucun changement fonctionnel, DLL, tests ou version. Nouveau run 47695613193 n°2 confirmé in_progress. Quota et résultat final non confirmés. P12 ouverte, P10 reportée.

- Lot 250 — deuxième relance autorisée de SESSION 356 / 1.3.56. Le run 47695613193 a échoué de nouveau uniquement à la création de l'artefact, quota de stockage atteint. Compilation x64, tests Windows, aides statiques et 344 fichiers de traductions validés; EXE SHA256 5D087579CB27BB0766544893CB14AE7194229842FDB7B2AAC2AD75769B52D0D9; dernier D1 Linux ignoré en raison de l'échec du job Windows. Sur ordre utilisateur après changement de visibilité indiqué par lui, relance des jobs en échec du même run, même commit 4793572d799fb41afc4519cdb1c31b25f61f46f7. API de relance success=true, état du run vérifié queued. Audit raw-audit précédent réussi conservé, aucune modification du workflow, du programme, de la DLL ni de la version. Le lien entre visibilité et quota reste à confirmer par le résultat de la relance; aucun artefact encore confirmé. P12 ouverte, P10 reportée.


## T08-A — Diagnostic passif antidémarrage (07/12/2026)

[Plan T08-A](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md#t08-a--qualification-documentaire-de-la-lecture-de-sécurité-et-contrôle-de-non-répétition-07122026), commit 947176f76b95d3db616e55d09a488335350f7abd. Deux sources d'outils confirment la lecture de l'entrée ; les deux observations du lot 103 restent distinctes dans le code courant. Ne pas répéter le lot 103 ni assimiler cette corroboration à une nouvelle fonction ou un DTC. Reprise uniquement pour preuve nouvelle d'un retour diagnostique indépendant, sa signification et sa validité ; aucune modification de sécurité. T08 ouverte, 6/12 clôturées documentaire. Aucun run.


## T08-B — États du test antidémarrage (07/12/2026)

[Plan T08-B](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md#t08-b--états-documentés-du-test-et-distinction-du-résultat-07122026), commit ba825f9e430b2fee4cfd3e1479142fb159b4eab1. Sept XF3 lus, trois états du test explicitement documentés 7/7 ; variable de statut distincte plage déclarée 0–7 sans énumération. Aucun nouveau DTC, déclenchement ou format de réponse établi. Pas de déduction des résultats à partir de l'état du test ; deux ROM non couvertes ; aucun essai réel. Ne pas répéter les lectures du lot 103, ni la corroboration T08-A, ni les descriptions XF3 T08-B. Suite : voie de lecture diagnostique autorisée et interprétation vérifiable des retours, sans modification de sécurité. T08 ouverte, 6/12 clôturées documentaire. Aucun run.


## T08-C — Indicateurs et DTC antidémarrage (07/12/2026)

[Plan T08-C](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit d580de6e1cd2be948ff7fee49e6e4b23de860f33. Tables d'énumérations des sept XF3 lues : dernier niveau et test en cours décrits 7/7, signal de test décrit 6/7. Audit des 81 libellés DTC du décodeur : aucun explicitement antidémarrage, bits inconnus conservés sans attribution. Ne pas répéter ces contrôles ni confondre indicateurs, résultat et DTC. Aucun nouveau retour indépendant, aucune interprétation 0–7, aucun essai réel. T08 ouverte, 6/12 clôturées documentaire. Aucun run.


## T08-D — Couverture des lectures passives existantes (07/12/2026)

[Plan T08-D](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit 5af6ab1383bf7c95c55d275f198b0a398acc16dd. Sept XF3 et 14 fenêtres RAM déclarées par variante dans SESSION 356 : 196 comparaisons des intervalles des deux variables d'état et de résultat ; aucune intersection, même partielle. Ne pas répéter ce calcul, ne pas déduire une absence de retour standard ou indirect. Deux ROM sans XF3, indicateurs binaires de T08-C et signification des valeurs finales non couverts par ce contrôle. Aucune nouvelle requête ni intégration proposée. T08 ouverte, 6/12 clôturées documentaire. Aucun run.


## T08-E — Retour standard antidémarrage (07/12/2026)

[Plan T08-E](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit 6c1bac26404aaea156a871fa7a95a54e64c0258b. Sept BIN/XF3, 230 descripteurs, 626 segments dont 479 RAM directs, 958 comparaisons sans intersection des deux variables T08-B. Parseur corrigé après deux essais rejetés, sept terminateurs vérifiés. Ne pas répéter le contrôle T08-D ni ce parcours ; aucun retour direct standard démontré. Copies indirectes, service spécialisé, deux ROM sans XF3 et valeurs finales non établis. T08 ouverte, 6/12 clôturées documentaire. Aucun run ni intégration.


## T08-F — Clôture documentaire antidémarrage (07/12/2026)

[Plan T08-F](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit 874dd7e3d31c3b9a1c31fdf2613c63ab885f36df. Clôture documentaire bornée inscrite au plan ; aucun nouveau retour indépendant exploitable. Résultat final, deux ROM sans XF3, copies indirectes et matériel non établis. Ne rouvrir que sur preuve nouvelle. T09 courante, 7/12 clôturées documentaire. Aucun run.


## T09-A — B9 demande normale et état logique de sortie (07/12/2026)

[Plan T09-A](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit 29b5117bce04660f0740b43d520122c6a69a9ad0. Neuf ASM et sept XF3 ; demande normale et état logiciel B9 distincts du masque/valeur déjà étudiés ; 18/18 cibles dans fenêtres existantes, sélection par calibration lorsque forçage diagnostique absent. Pas de preuve électrique, de mesure de consommation ni de calibration active. Ne pas répéter le lot 132 ni reprendre B7 reporté après lot 200. T09 ouverte, 7/12 clôturées documentaire. Aucun run ni intégration.


## T09-B — Maintien alimentation A0 et régulateur AA (07/12/2026)

[Plan T09-B](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit da40c76261eb72e1f8f82984b4beaf6e04399813. Neuf ASM et sept XF3, 18 chaînes de sélection masque/valeur/calibration/demande, 27/27 cibles RAM dans fenêtres existantes. Demandes A0/AA déjà décodées par 61/15, ne pas dupliquer. Sortie logicielle A0 nouvelle observation candidate sans requête supplémentaire. AA registre matériel de polarité inverse à la demande ; aucun retour électrique ni lecture complémentaire sûre démontrés. Ne pas répéter lot 132 ni T09-B ; ne pas reprendre B7 reporté. T09 ouverte, 7/12 clôturées documentaire. Aucun run ni intégration.


## T09-C — AF/B0 et cycle de réponse Jatco (07/12/2026)

[Plan T09-C](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit 01cfbf91384a53046d4399481038c2964f095007. BIN P003 et ASM/XF3 P003/V001 : sélections internes AF=17 hex/B0=0D hex, constructeurs de commande et libération, attente et expiration vérifiés 2/2. Retour disponibilité après réponse ou expiration : ne pas assimiler à réussite physique. Attribution précise des périphériques et unité de durée non établies, aucun nouveau DTC. Ne pas répéter lot 133 ni T09-C, pas de test moteur proposé. T09 ouverte, 7/12 clôturées documentaire. Aucun run ni intégration.

## T09-D — Clôture documentaire du service 30 (07/12/2026)

[Plan T09-D](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md), commit cf906c2b1756874358948cc0d1ac14bfea97751d. Recompte de la matrice T01-B : 153 entrées sur neuf tables, 20/20 sélecteurs classés, 16 communs et quatre variables. Audit du code SESSION 356 : 12 voies actives existantes, 5 observations auxiliaires passives, B2 lecture seule dans le répartiteur examiné, 2 délégations Jatco. Aucun nouveau DTC. Ne pas refaire T01-B, lots 132/133 ni T09-A à D ; B7 et T03 restent reportés. Périphériques AF/B0 non identifiés, état physique et arrêt/libération à qualifier, états candidats A0/B9 non intégrés ; réserves T11/T12. 8/12 étapes clôturées documentairement, T10 courante. Aucun changement de programme, DLL, affichage, test ou workflow ; aucun run ni commande ECU.

## T09-E — Reprise B7 sur ordre utilisateur (07/12/2026)

[Plan T09-E](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md#t09-e--b7--calibrations-du-signal-compte-tours-et-cadence-07122026). Neuf ASM, dix MM2 distincts (24 blocs, 48 mots) : tous les blocs 9/9, quotient 4 et 5+5 appels, rapport cyclique logique 50 %. Branche double écriture quotient 6 non sélectionnée dans ces références. Appels ISR et configuration PICR/PITR 9/9 ; 100 Hz seulement sous hypothèse 1 ms/appel. Retour logique distinct de la mesure de sortie. R13 physique non résolu ; pas d'augmentation de durée ni réarmement. Ne pas refaire lot 132/140/200 ou T09-E sans nouvelle preuve. T09 documentaire clôturée, 8/12 ; T10 courante. Aucun run ni intégration.

## T10-A — D3, réapprentissage configuration ventilateurs (07/12/2026)

[Plan T10-A](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md#t10-a--d3--réapprentissage-de-la-configuration-des-ventilateurs-07122026). Neuf BIN et ASM, sept XF3 : D3 pose un bit, consommateur homologue efface la demande et réinitialise configuration simple et état double vitesse sur 9/9 ; noms des trois états sur 7/7 XF3, signal explicitement nommé sur 6/7. Conditions de consommation, accès diagnostic et résultat final à qualifier. Ne pas refaire T01-F ni l'extraction D3. Aucun nouveau DTC, aucun run ni intégration. T10 ouverte, 8/12.

## T10-B — Conditions D3 et couverture RAM (07/12/2026)

[Plan T10-B](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md). Neuf ASM, sept XF3, 756 comparaisons : demande D3 et condition binaire couvertes 18/18, trois états et indicateur mémorisé absents des 14 fenêtres ordinaires 36/36. Priorité calibration 1, retour possible à état 2 sur calibration 2 ; ACK et disparition du bit ne prouvent pas le résultat physique. Ne pas répéter T10-A/B. Producteur de condition, MM2, voies standard et matériel restent à qualifier. T10 ouverte, 8/12. Aucun run ni intégration.

## Fiabilisation SESSION 356 — F01, F02-A/B (07/12/2026)

[Plan permanent](PLAN_TRAVAIL_FIABILISATION_356.md). Recherches T10 suspendues. F01 clôturée sur sources seulement : reprises RAM provoquant les trois fermetures, 34 anomalies de réponse, garde régime nul frais, retry borné des lectures ordinaires identifiables, garde émission et journal série. F02-A : audit des émissions et garde avant nouveau forçage avec RAM réservée. Aucune conclusion sur l'accélération signalée, instant inconnu et accélérations volontaires confirmées. F02-B : propagation de l'incertitude d'une commande active à la politique de fermeture, reprise manuelle dans ce cas seulement ; reconnexions ordinaires inchangées. Tests source eb198906d09d8788b5f83ea2e83781e234acbcdf. Ne pas refaire F01 et F02-A/B sans élément nouveau. F02 ouverte, 1/14, aucune compilation ni run.


## F02-C — Audit CB/C9 (07/12/2026)

[Plan 356](PLAN_TRAVAIL_FIABILISATION_356.md#f02-c--audit-des-commandes-cbc9-et-réponses-07122026). Audit sur sources : CB sans ACK peut reprendre polling ; preflight CB/C9 incomplet ; relecture C9 StoppedPositive peut qualifier un résultat historique ; longueur CB à confirmer sans inventer de restriction. Ne pas refaire les lots 70/124 ni F02-A/B. Corrections et tests à poursuivre F02-C ; 1/14, aucun run, aucun changement de production.


## F02-C2 — Corrections sources CB/C9 (07/12/2026)

[Plan 356](PLAN_TRAVAIL_FIABILISATION_356.md). Six commits sources/tests edaa7e067849c23c472d7604f54c7f585a1addc2 à 7ed5cf65e56392896e68e2fb089384f5cacc5d69 : frontière RX/RAM/TX, distinction refus/non-émis/incertain, verrou de reprise manuelle, relecture C9 fraîche, préservation preuves. Tests préparés non exécutés. Ne pas répéter les corrections F02-C2 sans nouvelle preuve ; format CB et frontières de reprise restent à vérifier. F02 ouverte, 1/14, aucun run.


## F02-C3 — Format CB et relectures non résolues (07/12/2026)

[Plan 356](PLAN_TRAVAIL_FIABILISATION_356.md). Rapport 46 déjà prouvé : ACK CB 02 71 CB 3E, format exact raccordé, pas de nouveau décompte de recherches. Correction 9f065e44236907bc25481997b0c256b4f0ac5be5 ; tests 2342aa9b003442817575453b70ec51dffa7c354a. Lecture préalable ou post-ACK possiblement émise sans terminal : arrêt de chemin, aucune réémission mutation. RAM non résolue : attendre terminal ou nouvelle session sûre, limite de disponibilité à examiner sans supprimer la protection. Corrélation tardive des lectures ordinaires à poursuivre. F02 ouverte 1/14 ; aucun run, aucun test exécuté.


## F02-D1 — Réception tardive et attente RAM (07/12/2026)

[Plan 356](PLAN_TRAVAIL_FIABILISATION_356.md). Corrections 10fd7292f4448c9a4891eed09666cd0d99512201 et 8cb3480fd9099dc63ed83b92ee0100cfc8012719, tests c90003f22dc9e856615efd59858427acda4f06b9. Réponse 21 arrivée dans intervalle avant autre TX traitée sous contexte encore inchangé ; attente CB/C9 RX seule max 400 ms si RAM non résolue, adresse conservée, aucun nouveau TX sans terminal valide. Pas de nouvelle règle de reconnexion. Corrélation des réponses d'une demande 21 plus ancienne après autre TX et disponibilité si silence RAM permanent restent ouvertes ; ne pas refaire D1 sans preuve nouvelle. 1/14, aucun run ni test exécuté.


## P08 — Détail gauche, DTC droite (07/12/2026)

Ordre utilisateur, capture 1.9 : présentation 2J seule corrigée dans 475491e96d359a4d07c7594a9c65e0008ec901c5, contrôles 6a6fef8f471113d3e93acb1b0e01c4a6e1ceab26. Noms exacts par DTC à gauche, état interprété et voyants à droite, journaux inchangés. Ne pas refaire sans nouvelle preuve. P08 ouverte, aucun run.


## P08 — Deux boutons d'effacement 2J (07/12/2026)

Correction 5b746d5c89ad8bff030e2ed5b1772d45b54bc76d, contrôle préparé 0598d6a44280f0a8fa229e02c62a9d65b62d52ee. Les deux boutons envoient CB par le worker existant, relecture des cinq historiques ; chemin local legacy préservé. P08 ouverte, aucun run ni validation matérielle. Ne pas refaire sans preuve nouvelle.


P08 — Comparaison MM2/BIN : 10 blobs distincts, sept firmware, CB identique 10/10 ; 9 BIN égaux sur leur longueur, 2 octets différents dans le MM2 Kumschick. Agent indépendant confirme CB. Journal 20h43 : C9 seul, CB non testé. Voir [plan permanent](PLAN_TRAVAIL_FIABILISATION_354.md). Aucun changement source ni run ; ne pas répéter cette comparaison sans nouveaux fichiers.


P08 — Divergence MEMS Mapper 26/27 : neuf BIN contrôlés directement (descripteurs, AND.B CB et paires BSET #4/#5) et sept XF3 (vs_sensor_fault/log, jl_link_failure/log). Octet 26 courant, 27 historique, code actuel conforme. Les deux octets étaient nuls dans la relecture 20h43 ; n'explique pas les historiques analogiques. Voir [plan permanent](PLAN_TRAVAIL_FIABILISATION_354.md). Aucun changement source ni run ; ne pas répéter sans nouvelle preuve. Interprétation exacte de la table Mapper encore à vérifier.


P08 — MEMSTools(7).zip / MEMS Mapper EU2.32 analysé directement, SHA256 cd0c9f784fe6cd055fe688817a3acb323010695314d4923cf93dda88ebae9384. Clic AB99D0, boucle 9BD146 renouvelle 10 A0 puis 27 01 et 27 02 si graine non nulle avant CB (9BD156, VMT 708EE4, 726A14) ; relecture cyclique 9BD203. Notre code fait CB directement après préflight RX/RAM, authentification à connexion seulement. Différence démontrée, cause matérielle non prouvée. Ne pas refaire l'extraction ou le décodage CB ; voir [plan permanent](PLAN_TRAVAIL_FIABILISATION_354.md). Aucun changement source ni run.


P08 — Correction autorisée de l'effacement MEMS 2J : renouvellement 10A0/2701/2702 si nécessaire avant CB, délai NRC 78 effectivement prolongé (10000 ms par défaut, délai ECU si présent, plafond), ACK 71CB et relecture conservés. Preuves Mapper relues, voir [plan permanent](PLAN_TRAVAIL_FIABILISATION_354.md). Sources et tests préparés, sans run, sans validation matérielle. Ne pas répéter le décodage CB ; vérifier le résultat sur calculateur.


T08-G — Lecture de l'état de sécurité : MEMS Mapper EU2.32, GetImmobiliserStatus 728650, 21 24 à 7288EF–72890C, enum 0 non déterminé / 1 insecure / 2 secure. Descripteurs de lecture contrôlés dans neuf BIN originaux, 9/9. Programme actuel conserve service24_raw sans interpréter. Distinct de ecu_immobilised, entrée 5AS et diagnostic de signal. Voir [plan T08-G](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md#t08-g--mems-mapper--lecture-distincte-de-létat-de-sécurité-08122026). Aucun changement source ni nouveau run, validation matérielle restante.


T08-H — Intégration autorisée du bouton de lecture seule de l'état de sécurité MEMS 2J dans Autres calculateurs. Voir [plan T08-H](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md). Contact coupé demandé, lectures fraîches via worker moteur, signal instantané et sécurité séparés, aucun run ni validation matérielle.


T08-I — Test temporisé du signal 5AS raccordé au bouton existant ; huit états RTTI vérifiés, lancement et résultat 9/9 documentés, attente bornée et erreurs séparées, tests sources et traductions prêts. Voir [plan T08-I](PLAN_RECHERCHE_TESTS_ACTIFS_2J.md). Aucun run ni validation matérielle.


T08-J — SESSION 360 verte, preuve matérielle sur KSJ3P010 sans 5AS : sécurité non sécurisée, contact coupé, ligne haute permanente, 15 réponses intermédiaires valides puis résultat final, 2,115 s, retour acquisition normale. Voir PLAN_RECHERCHE_TESTS_ACTIFS_2J.md T08-J (SHA256 et lignes de journal). Autres résultats et essai avec 5AS non validés. Aucun run supplémentaire.


P08 — SESSION 360 : trois CB acquittés après renouvellement, mais six bits historiques restent non nuls aux six relectures ; un septième revient entre deux lectures espacées de 62–64 ms. Effacement complet non validé, cause non déterminée. Preuves détaillées, SHA256 et lignes dans PLAN_TRAVAIL_FIABILISATION_354.md. Comparaison réelle Mapper à faire ; ne pas répéter la correction de session. Connexion principale confirmée sur banc. Aucun run.


P08 — Essai LDR SESSION 360 : 113 lectures valides ; défaut primaire disparaît au rebranchement, deux historiques LDR restent présents puis effacés par CB acquitté, restent nuls 24 lectures / 14,259 s. Bit détecté second groupe reste 1. Preuves horodatées et SHA256 dans PLAN_TRAVAIL_FIABILISATION_354.md. Effacement ciblé validé KSJ3P010, pas tous historiques ni persistance après coupure. Aucun changement source ni run.


P10-IAC-A — Reprise IAC autorisée ; audit SESSION 360 : lecture IAC/calibrations existante dans Test ECU 2J, rapport journal MEMS2J experiment 00 ; boutons actifs B2 non raccordés. Prochaine preuve : lire valeurs actives sur banc, sans commande ni nouveau run. Voir PLAN_TRAVAIL_FIABILISATION_354.md. P08 persistance LDR corroborée par capture après coupure, sans trames jointes.


P10-IAC-B — Rapport utilisateur 13:09:35–37, KSJ3P010 : course 180 pas, vitesse 125 pas/s, position 124 pas, pointeur stable, aucun forçage, temporisation 50 brute (500 ms hypothétiques, facteur propre KSJ3P010 à confirmer). Lecture matérielle de référence acquise, journal brut non transmis ; déplacement/arrêt actifs à préparer. Voir PLAN_TRAVAIL_FIABILISATION_354.md. Aucun code ni run.


P10-IAC-C — Noyau B2 préparé dans mems2jprotocol.h, tests sources ciblés : course active, cible relative/absolue, libération longue, retour logique frais, délai hôte distinct, arrêt sans répétition. Pas encore appelé par worker/UI ; aucun run ni validation physique. Voir PLAN_TRAVAIL_FIABILISATION_354.md.


P10-IAC-C complément — retour normal spontané après forçage observé : pas de commande d'arrêt supplémentaire, tests sources et distinction de la preuve logique ; aucun run.


P10-IAC-D — B2 raccordé au worker et boutons existants +/−/curseur/arrêt central temporaire ; même token, une cible par demande, course active, autres générations conservées. Tests sources curseur, journal et statut existants. Voir PLAN_TRAVAIL_FIABILISATION_354.md. Pas de compilation ni run ni validation physique.

P10-IAC-E — contrôle source du cycle B2 : lacune d'arrêt pendant lecture RAM 23/63 non résolue (mems2jprotocol.h:1727–1735, 2032–2039, 2897–2904, 3183–3200, 3408–3430, 3617–3622). Matrice de 12 cas et proposition RX seule bornée dans PLAN_TRAVAIL_FIABILISATION_354.md. Pas de modification fonctionnelle, de run ni de validation matérielle. P10 ouverte.

P10-IAC-F — correction source B2 : précontrôle RX seul borné avant unique libération, maintien contexte 23/63 et récupération si absence de preuve. Décision/coordinateur réel testables ; vecteurs synthétiques sept contextes RAM et sept résultats stop préparés dans selftest existant ; pas de test exécuté, compilation, run ou validation physique. Pas de modification DLL, 1.6 ni affichage. Voir plan P10-IAC-F.

P10-IAC-G — audit intégration B2 : 22 conditions textuelles vérifiées, lacune de journalisation JSON lors de closeEvent (callback panneau hors récepteur drainé). Proposition journalisation B2 unique avant finish, sans modification UI/DLL/1.6. Dernier run 360 vert 48043458808, 361 non créée sur branche active. Voir plan ; aucun run, compilation ou validation physique.

P10-IAC-H — journal B2 découplé du panneau, résultat unique avec chemin capturé, drain avant clôture ; test source dédié préparé. SESSION 361/1.3.61 workflow préparé sans déclencheur push, EXE x64 + traductions ; aucun run, compilation ou validation physique. DLL/1.6/affichage et commandes inchangés. Voir plan.

P10-IAC-I — SESSION 361 / 1.3.61 : ordre explicite utilisateur « OK GO » le 08/12/2026. Avant déclenchement, tête 63fafcd66a3bc2b5635d3268bbe6f7fefeb6c1b5, dernier run 360 success 48043458808, workflow 361 préparé non lancé ; diff depuis 360 contrôlé (B2, tests, documentation, aucun fichier DLL ni MEMS 1.6 modifié). Version calculée par CMake avec MEMS_BUILD_NUMBER=361 (1.3.61), livrable SESSION-361-EXE-X64-TRADUCTIONS uniquement EXE x64 et traductions. Déclenchement par rétablissement du filtre push spécifique au workflow 361 sur branche active ; pas de modification fonctionnelle supplémentaire. Résultat du run et livrable à vérifier séparément ; aucune validation physique déduite.

P10-IAC-J — SESSION 361, run vert et 10 mouvements B2 acquittés/retour naturel confirmé, mouvement physique déclaré par utilisateur, course complète non validée. KSJ3P010 : groupe temporel vérifié statiquement (014A/01FF, 10 ms nominal, calibration active 50 -> 500 ms), maintien même cible par B2 reconnu et état 2 prouvé dans ASM, renouvellement réel non testé. Journal et adresses dans plan. Aucun changement de programme, DLL, affichage ou run.

P10-IAC-K — maintien même cible B2 et réarmement ECU confirmés dans 9/9 ASM (8 nouveaux), limites d'arrêt direct inchangées. Archive SESSION 361 rouverte : budget observé 433 ms pour six échanges avec renouvellement hypothétique, non garantie ; compteur actif non mesuré, plan transaction surveillée à un renouvellement initial puis course complète, aucun code ni run. Voir plan.

P10-IAC-L — premier renouvellement B2 surveillé, maximum un essai additionnel dans fenêtre hôte 1000 ms, compteur 23/63 et marge >100 ms, progression, état exclusif et régime nul ; ACK et mesures consignés. Confirmation IAC unique par connexion, réinitialisée à l'epoch et récupération. Tests préparés non exécutés. DLL, affichage hors modal, autres générations et workflow inchangés. Voir plan.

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

### P08 — Page Erreurs 2J, présentation inspirée du 1.9 (08/12/2026)

Autorisation utilisateur « ok go » après validation de la maquette : DTC 0–8 à droite avec uniquement les défauts réellement signalés, remplacer la liste texte gauche par voyants et lignes stables, conserver le 1.9. Cause source : updateErrorStructuredFaults reconstruisait QPlainTextEdit par setPlainText lors des variations des données complémentaires. Correctif ecupages.cpp : noms traduits des bits effectivement posés par groupe, état partiel/inconnu préservé ; suppression du doublon gauche uniquement en 2J, QPlainTextEdit conservé pour les autres familles. Panneau de gauche créé une fois, cinq sections existantes 23/63 et lignes fixes issues du catalogue déjà décodé, LED et libellé Oui/Non/-- ; LED rouge seulement pour explicitFaultFlag, verte pour état non DTC, historique identifié par le champ, aucune mémoire locale inventée. Défilement indépendant et stable, aucune reconstruction à chaque réception ; DTC à droite dans une zone défilante pour éviter d'étirer toute la page ; avertissement bits non interprétés conservé. Aucune lecture supplémentaire, aucune commande active, aucun changement de protocole/DLL/1.9/1.6. Réutilisation des traductions et aides permanentes. Smoke tests adaptés aux noms réels, lectures partielles, inconnues, effacement et restauration legacy, six langues. Contrôles source seulement, compilation et rendu réel non exécutés. Nouvelle intégration C8, moniteurs supplémentaires et autres découvertes non incluse dans cette correction de présentation. P08/P12 ouvertes.

### P08 — contrôle complémentaire de présentation Erreurs 2J

Commit précédent c063a93aae4e30d1e897a3b0a3cc9f73ed2b7573 vérifié, six fichiers. Smoke test supplémentaire préparé sur les 24 signaux complémentaires (4 lambda, 5 secours, 7 démarrage/synchronisation, 6 communication, 2 sauvegarde) : réception synthétique qualifiée, défaut présent distinct de l'historique, état normal distinct du défaut, passage à indisponible, stabilité des pointeurs widgets, position de défilement et aide permanente. Ce test n'émet aucune commande ECU. La présence d'un défilement non nul dépendra de la taille réelle de la fenêtre lors de l'exécution ; le rendu 1024x768 doit être validé. Aucun run ou test compilé exécuté, aucun changement de protocole ou DLL.

### P10 — présentation Actionneurs 2J et surveillance du ralenti (08/12/2026)

Ordre utilisateur « OK FAIT SA. » : les cadrans jauge et compte-tours sont retirés de la présentation 2J seulement, commandes B7/BA conservées dans Test ECU 2J (mems2jtesttab.h : sélecteurs B7 FF, BA FF/F0, arrêt temporisé et annulation existants), autres générations et commande B2 inchangées. Les pages Test ECU 1.9 et 2J sont provisoires et ne seront retirées qu'à la fin du projet après transfert des fonctions utiles ; aucune suppression actuelle. Nouveau panneau à droite sous le pas-à-pas : sept observations de régulation déjà décodées, deux signaux du moniteur IAC T04-A/B, phase et autorisation d'apprentissage T06-B/C. Les quatre nouveaux champs sont lus dans les fenêtres existantes lambda +8 et flags +12/+13, masques des preuves T04/T06 ; pas de nouvelle adresse de requête ni longueur. Périmètre Actuators demande seulement les trois fenêtres 11/21/6 octets ; aucune acquisition globale nouvelle hors page et pas de lecture concurrente durant tests actifs. Les champs absolus restent soumis à leur preuve d'adresse, sans restriction de connexion ni de commandes pour firmware inconnu. Code d'état affiché sans inventer de verdict, Oui/Non/-- et aides permanentes traduites ; signal inactif ne prouve pas un échec. Pas de test de ralenti forcé ni de modification de course IAC. Position de base apprise non intégrée (fenêtre séparée et facteur à confirmer), phase du moniteur IAC non intégrée (extension de fenêtre à qualifier) ; pas de fausse mesure. Tests sources/fixtures préparés pour neuf cartes, sélection des trois fenêtres, restitution 1.9 et hors connexion, non exécutés. Autodiagnostic ECU/ROSCO et affichage des nouveaux défauts restent à intégrer séparément. Aucun run, DLL ou Setup modifié.

### P10 — qualification complémentaire de la surveillance du ralenti (08/12/2026)

Base e8870021463f5e30544764c02546754b5aef24e5. AGENTS.md, REGISTRE.md, plan P01–P12 et preuves T04-A/B/D, T06-A/B/D relus. Nouvelle vérification limitée à leur raccordement potentiel aux sources actuelles, pas une nouvelle extraction des ROM. SESSION 363 déjà verte sur 37886534a2a2b502cf49e311a2bf02ebda1ecdb7 (run 48082292668) ; les changements P08/P10 ultérieurs ne sont pas inclus dans ce binaire.

- Position de base apprise : facteur 0,5 pas/unité confirmé par la définition XF3 et le calcul documenté T06-A/B (mot BE, distinct du compteur instantané IAC 61/12, du résidu et de la consigne). Comparaison des neuf adresses T06-B avec la base de fenêtre flags actuelle (mems2jprotocol.h 347–355) : ADJMP002 059A/+46, ADJMP003 05A2/+44, KMJ7P003 066E/+45, KMJ7V001 0676/+45, KSJ3P008 05BE/+46, KSJ3P010 05BA/+44, KSJBI009 05FE/+46, KSJBP005/007 05AA/+46. Inclure le mot demanderait 46 à 48 octets depuis cette base, au-delà de la limite 34 du constructeur de requête (681–690). Ne pas étendre cette fenêtre. Lecture séparée 23 de deux octets envisageable, mais longueur déjà utilisée pour les états injection (299–301) ; quatre octets avec résidu également déjà utilisés pour purge (579–581). Aucune attribution par longueur seule. Préférer qualifier une lecture à la demande dans le contexte exclusif existant avant d'ajouter une quatrième fenêtre au cycle Actionneurs. Les valeurs actives et les réponses réelles restent non vérifiées.
- Phase du moniteur de réponse IAC : 9/9 adresses T04-B exactement à +13 de la fenêtre lambda actuelle (318–340). Une extension 11 à 14 octets suffit ; 14 absent des autres longueurs du plan actuel (1, 2, 4, 6, 8, 10, 11, 12, 13, 16/32, 21, 24, 28, 30). Même nombre de requêtes dans la rotation Actionneurs, trois octets supplémentaires en réponse, minimum série théorique 2,88 ms à 10400 8N1 hors latence. Codes documentés T04-A : 0 inactif, 1 sans contrôle de réponse, 2 recherche hausse régime, 3 recherche baisse régime, 4 ralenti stabilisé ; code hors plage conservé sans verdict inventé. Ni le succès ni l'abandon ne constitue à lui seul un DTC. Ne pas confondre avec phase de test +9 ni apprentissage +8.
- Contrôle du Ram2JTracker (1838–2035) : une demande 23 en attente interdit une nouvelle demande ; expiration avec émission possible conserve le contexte réservé, refus terminal ne produit pas de mesure, réponse 63 contrôlée sur longueur et contexte d'origine, changement d'identité invalide la projection, portée par page et reset apprentissage invalident les anciennes valeurs. Les nouvelles lectures devront conserver ces protections, la disponibilité réelle et le zéro authentique, sans condition de firmware pour la connexion ou les commandes communes. Les adresses spécifiques ne sont pas extrapolées aux ROM non documentées.

Décision du lot : qualification statique, aucune intégration visuelle ou modification de source de production, aucun changement DLL, commande B2, calibration, workflow, page Test ECU 1.9/2J ni run. Les deux champs sont distincts et qualifiés sur preuves documentaires ; intégration et validation compilée/matérielle restent ouvertes. Suite : raccordement de la phase dans la surveillance existante, puis lecture séparée de la base apprise, après accord sur les ajouts visibles et contrôle ciblé de l'acquisition. P01/P04/P08/P10/P12 restent ouvertes ; 7/12 sur sources. Aucun nouvel essai utilisateur intermédiaire demandé.

## T08-I — Présentation des commandes de sécurité ECU (08/12/2026)

Ordre utilisateur : ajouter dans Autres calculateurs, colonne Antidémarrage, les boutons d’activation et de désactivation sous le bouton de test existant. Commit cb21c68bf6f4f60dd1d236c3e18a4ab1db59c43a : deux boutons côte à côte, libellés et aides traduits, même thème, aucun raccordement à une commande de modification de sécurité. Le bouton d’activation reste grisé faute de commande d’activation validée dans les preuves relues ; désactivation réservée sans commande. Lecture/test existants inchangés. Commit d2201e1aac6d0cc96cb7446f183ae8f20401fab9 : test source adapté à douze boutons et contrôle des deux nouveaux boutons grisés. Aucun run ni validation visuelle compilée, aucune DLL modifiée. Activation effective restant à traiter séparément par procédure de réarmement documentée et validée.


## T08-K — Qualification du réapprentissage de sécurité MEMS 2J (08/12/2026)

Périmètre : rétablissement de la protection d'origine avec le 5AS associé, sans neutralisation ni modification du firmware. AGENTS.md et registre relus sur la branche active. MEMS Mapper EU4.64 fourni par l'utilisateur, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8, désassemblage x86-64 : corps 0x87FAD0, demande à 0x87FC22–0x87FC3A, interrogation à 0x87FCEF–0x87FD07, traitement d'attente 0x87FD45–0x87FD87 (fenêtre 5000 unités, pas une durée ECU garantie). Neuf BIN originaux de ef3a6a52844fa535f903e58dc3a177de55db6ac3 : corps homologues de demande présents 9/9 ; six XF3 attribuent exactement le bit à kp_learn_security_code_sig (ADJMP002 ligne 1857, ADJMP003 1866, KMJ7P003 2015, KSJBI009 1879, KSJBP005 1883, KSJBP007 1884), KMJ7V001 sans attribution symbolique exacte retrouvée, deux KSJ3 par homologie. ADJMP002 ASM 10FB90–10FBB8, 10FC06–10FC26 et 10FC74–10FC9C : la demande déclenche l'indicateur d'apprentissage et une demande de mémorisation, puis transition vers l'état 4 ; XF3 lignes 855, 1857–1858 et 1891 nomment respectivement programmation du nouveau code, demande d'apprentissage, demande de mémorisation et apprentissage en cours. Effacement du drapeau de demande à 10FCE4 : non assimilable à une réussite. PSCAN https://pscan.uk/features/mems2j.html confirme l'apprentissage du code EMS du 5AS sur MEMS 2J. La présence d'une demande de mémorisation ne démontre ni l'acceptation d'un code valide ni la persistance de la protection après coupure. Banc KSJ3P010 sans 5AS selon T08-J : pas de validation de réappairage possible dans cette configuration. Ne pas déclencher d'apprentissage sur le banc sans boîtier associé ; aucune activation annoncée sur ACK seul. Critère de validation : état Secure relu après appairage avec le 5AS légitime et après coupure complète, puis contrôle fonctionnel normal. Boutons existants inchangés, commande de désactivation laissée vide ; aucune DLL, source de production, commande ECU ni run modifiés ou exécutés.


## T08-L — Sortie de l’apprentissage et sauvegarde, rétablissement de la protection d’origine (08/12/2026)

Sources relues : ADJMP002 ASM blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb et XF3 blob 38ebfa26bab99893678cebe2dfe541cd1849a0e2, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Manuel atelier Rover Mini, 5e édition, section MEMS Repairs p.8 (PDF p.128), vérifié visuellement : TestBook programme le calculateur moteur avec le code du boîtier antivol après remplacement de l'ECM. PSCAN https://pscan.uk/features/mems2j.html confirme l'apprentissage EMS du 5AS. Analyse statique ADJMP002 : l'état de programmation du nouveau code (XF3 ligne 855) attend la fin de la réception, traite le résultat, actualise le statut de sécurité et quitte l'apprentissage (ASM lignes 28321–28334 et 28427–28437). La sortie de l'apprentissage n'est pas à elle seule une preuve d'acceptation. Le chemin de mémorisation de l'état est distinct du traitement du code reçu ; le corps de transfert vers le contrôleur de mémoire et son attente de fin ont été relus (ASM lignes 6436–6446 et 6145–6168). Ceci confirme l'existence d'un chemin interne de sauvegarde, sans établir à lui seul la persistance du code nouvellement appris ni la réactivation effective sur KSJ3P010. Ne pas confondre état Secure, apprentissage terminé et preuve de persistance. Validation restante : appairage légitime, relecture Secure après coupure complète et contrôle normal du démarrage avec le boîtier d'origine. Aucun changement de programme, DLL, firmware, commande de désactivation, test réel ou run. Les résultats restent statiques et limités à ADJMP002 pour ce lot.


## T08-M — Distinction mode Secure ECU moteur / apprentissage / Lucas 5AS (08/12/2026)

Précision utilisateur : objectif exclusif de rétablissement du mode Secure dans le MEMS 2J ; ne modifier ni la configuration ni le fonctionnement du Lucas 5AS. L'utilisateur rapporte un état Insecure persistant après coupure sur son banc KSJ3P010 sans 5AS ; ne pas assimiler cette observation à un désarmement temporaire du boîtier antivol ni à une preuve du mécanisme de modification. T08-K/L documentent l'apprentissage et ne constituent pas une preuve de commande autonome de réactivation. Contrôle nouveau de l'exécutable fourni MemsMapper.EU4.64.exe, 37876626 octets, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8 : extraction UTF-16LE des quatre messages « Immobiliser reinstated OK. » et contrôle des libellés adjacents. Une occurrence est voisine de « Immobiliser Delete », trois de « Firmware Immobiliser Delete ». Les voisinages de chaînes seuls ne prouvent pas les appels de fonctions. Documentation de l'auteur https://andrewrevill.co.uk/MEMSMapperEU2.htm : les assistants de modification de projet sont distincts des opérations d'entretien diagnostique ; la présence de messages de rétablissement n'établit pas une commande K-Line directe applicable à un ECU d'origine. PSCAN https://pscan.uk/features/mems2j.html documente l'apprentissage 5AS et la lecture de son entrée mais pas de commande autonome Secure dans la liste publique. Conclusion : commande directe de rétablissement non démontrée ; ne pas raccorder l'apprentissage au bouton Activer en le renommant. Conserver le test de lecture de l'état Secure/Insecure, les boutons existants et la commande de désactivation vide. Aucune modification du programme, du 5AS, de la DLL ou des firmwares, aucune émission ECU ni run. Validation du rétablissement : lecture Secure après intervention autorisée et après coupure complète, puis vérification normale avec le 5AS associé.


## T08-N — Recherche du rétablissement Secure sans reprogrammation complète (08/12/2026)

Précision utilisateur : l'essai sur banc KSJ3P010 sans 5AS n'a pas nécessité de reprogrammation du firmware, état Insecure persistant rapporté après coupure. Nouvelle inspection directe, en lecture seule, du fichier MemsMapper.EU4.64.exe fourni : SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8. Recherche de chaînes ASCII (sans distinction de casse) et UTF-16LE : aucun libellé exact Set ECU to Secure, SetECUtoSecure ou Set ECU Secure ; Learn Immobiliser Code quatre occurrences ASCII ; message The ECU is in a secure condition. une occurrence UTF-16LE ; Immobiliser reinstated OK. quatre occurrences UTF-16LE. Ce constat lexical n'exclut pas une routine interne sans ce nom. Documentation publique de l'auteur MEMSMapperEU2.htm et MEMSMapperMems19.htm consultée : les fonctions de projet/cartographie et de modification firmware ne constituent pas une preuve de commande diagnostique autonome de réactivation. PSCAN https://pscan.uk/features/mems2j.html documente l'apprentissage du code EMS du 5AS, pas de rétablissement autonome nommé Secure. Aucun journal de trames de l'intervention de ce matin disponible pour vérification dans ce lot. Ne pas confondre lecture Secure et commande de rétablissement, ni présenter l'apprentissage comme équivalent sans validation. Objectif inchangé : protection d'origine rétablie dans ECU moteur, 5AS inchangé, contrôle après coupure complète. Aucun changement de programme, DLL, commande ECU ni run ; bouton de désactivation sans commande.


## T08-O — Confirmation du périmètre de restauration et comparaison des outils (08/12/2026)

Exécutable MemsMapper.EU4.64.exe relu directement (37 876 626 octets, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8). Recherche exacte ASCII et UTF-16LE sans distinction de casse : le menu utilisé lors de l'essai rapporté est présent, distinct de Learn Immobiliser Code et Check Immobiliser Status. Aucune chaîne « The ECU is now in a secure condition. » ni Set ECU to Secure ; la chaîne de lecture « The ECU is in a secure condition. » est présente une fois en UTF-16LE (offset fichier 0x776e58). Ne pas confondre message de lecture et confirmation de modification. Ce constat lexical confirme T08-N, ne constitue pas un nouveau service. La documentation publique Faultmate SM072 (https://www.blackbox-solutions.com/site/product?sku=SM072) décrit l'apprentissage du code de mobilisation du MEMS 2J et la lecture du signal de sécurité, sans commande autonome de réactivation indiquée ; comparaison PSCAN (https://pscan.uk/features/mems2j.html) concordante. La documentation d'Andrew Revill sur EU2 précise que la réécriture firmware/cartographie par MEMS Mapper nécessite un ECU modifié remappable ; elle ne doit pas être assimilée à la manipulation de diagnostic rapportée par l'utilisateur sur le banc. Aucun journal de l'intervention initiale retrouvé ; la commande de restauration indépendante de l'apprentissage n'est pas démontrée. Critère : vérification Secure après intervention de restauration et coupure complète, sans modification Lucas 5AS. Ne pas répéter le balayage lexical à chaque lot. Aucun changement de programme, DLL, firmware, commande ECU ni run ; désactivation non raccordée.


## T08-P — Résultats explicites de l'apprentissage EMS (08/12/2026)

Contrôle direct du fichier fourni MemsMapper.EU4.64.exe, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8 : extraction UTF-16LE confirmant les messages New EMS code received., Learned EMS code received., Correct EMS code received., Incorrect EMS code received., Learn immobiliser code routine timed out., ainsi que la confirmation d'apprentissage d'un nouveau code et d'autorisation de démarrage. Présence de chaînes, pas preuve de leur attribution exclusive au MEMS 2J. Documentation SM072, https://tmsmini.com/old_content/cooper/BlackBox/LUCAS%20MEMS%202J%20%28SM072%29.htm, rubrique Diagnostic Capabilities (Other), confirme que Security learn mode sert au réappairage après remplacement ECU ou antivol et demande un cycle de contact. PSCAN https://pscan.uk/features/mems2j.html confirme Learn 5AS EMS code. Ces sources ne démontrent pas explicitement la transition Insecure vers Secure. Critère restant : réappairage autorisé avec boîtier 5AS associé et relecture Secure après coupure complète. Aucun nouveau raccordement, commande de désactivation, changement de DLL, programme, firmware, 5AS ou run.


## T08-Q — Distinction entre réussite d'apprentissage et confirmation Secure (08/12/2026)

Contrôle local réel de MemsMapper.EU4.64.exe, PE32+ x86-64, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8. Les messages UTF-16LE aux offsets fichier 0x77424C et 0x774374 distinguent la reconnaissance d'un code préalablement appris de la réception et de l'apprentissage d'un nouveau code ; les deux mentionnent l'autorisation de démarrage, aucun ne confirme explicitement le mode Secure. Les limites des deux corps étudiés précédemment (apprentissage et lecture de l'état) ont été contrôlées dans la table d'exceptions PE (.pdata), puis désassemblées intégralement avec objdump. Respectivement 18 et 25 appels directs ; aucun appel direct de l'un à l'entrée de l'autre. Limite : ne couvre pas les appels indirects, les fonctions appelantes ou l'effet interne de la procédure sur l'ECU. PSCAN https://pscan.uk/features/mems2j.html relu : apprentissage EMS du 5AS documenté, transition Insecure vers Secure non explicitée. Ne pas traiter la réussite d'apprentissage ou une autorisation de démarrage comme une confirmation Secure. Critère fonctionnel de rétablissement : lecture explicite Secure, puis nouvelle lecture après coupure complète et contrôle normal avec le 5AS associé inchangé. Le banc sans 5AS ne démontre pas à lui seul la réussite d'un réappairage. La commande autonome de réactivation n'est pas établie. Aucun changement de programme, DLL, firmware, 5AS ni run. Désactivation non raccordée.


## T08-R — Vérification des gestionnaires de menu apprentissage et contrôle Secure (08/12/2026)

Contrôle réel du fichier MemsMapper.EU4.64.exe, SHA256 cee67d8631a159fc8a5aa0b9169f2139e6650c4218ba1f78215f3fbd640c20e8. Recherche des CALL relatifs directs dans .text vers les deux entrées de T08-Q : zéro référence directe pour chacune ; cinq occurrences de pointeurs 64 bits pour chacune, dont la métadonnée nommée. Les métadonnées des gestionnaires d'interface donnent ToolsLearnImmobiliserCode1Click à B74330 et ToolsCheckImmobiliserStatus1Click à B76530. Bornes .pdata B74330–B74889 et B76530–B76BA3 ; désassemblage objdump. Les deux gestionnaires utilisent des appels virtuels distincts. Dans le chemin normal d'apprentissage, l'objet de communication est libéré à B7461D, puis le résultat est converti en texte : notamment « Learned EMS code received » et « New EMS code received ». Le contrôle d'état libère son objet à B7683B, puis interprète deux résultats distincts : réception du code et état Secure/Insecure. Les messages « Correct EMS code received » et « Incorrect EMS code received » appartiennent au contrôle d'état dans ces gestionnaires, et non au gestionnaire d'apprentissage : précision de T08-P. Aucune nouvelle interrogation Secure explicite observée dans la partie de présentation du résultat d'apprentissage ; les appels indirects internes et l'effet permanent dans l'ECU ne sont pas entièrement résolus. Il faut donc distinguer un apprentissage réussi de la confirmation du mode Secure après coupure. Rétablissement par réappairage légitime à vérifier avec le 5AS associé inchangé ; bouton Activer non raccordé tant que cette transition reste non démontrée. Aucun changement de programme, DLL, firmware, 5AS ni run. Désactivation non raccordée.


## T08-S — Correspondance entre apprentissage et état Secure rapporté (08/12/2026)

Nouveau contrôle réel : neuf BIN originaux de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 récupérés par GitHub et décodés en octets. Descripteurs de lecture du statut de T08-G relus aux neuf emplacements déjà documentés ; le champ de lecture est l'octet bas du mot de classification de sécurité. ADJMP002 XF3 blob 38ebfa26bab99893678cebe2dfe541cd1849a0e2 ligne 1094 nomme ce mot ri_ecu_type. ADJMP002 ASM blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb lignes 28321–28334 : la sortie de l'état de programmation traite le nouveau code reçu puis appelle la classification. Le cas Secure de cette classification produit exactement l'état 2 interprété par la lecture diagnostique existante (T08-G). Recherche alignée sur chacun des neuf BIN, comparaison de la destination du cas Secure à l'octet lu par le descripteur et contrôle de la signature de classification précédant ce cas : une occurrence concordante par image, 9/9 (ADJMP002, ADJMP003, KMJ7P003, KMJ7V001, KSJ3P008, KSJ3P010, KSJBI009, KSJBP005, KSJBP007). Résultat nouveau : il ne s'agit pas seulement d'un indicateur d'apprentissage terminé ; l'automate ADJMP002 actualise le même état de sécurité que celui rapporté au diagnostic. Homologie de classification sur neuf ROM, chemin complet de l'automate vérifié sur ADJMP002 seulement dans ce lot. Ne pas assimiler réception d'un code ou ACK à réussite Secure ; persistance matérielle du réappairage après coupure à vérifier avec le 5AS légitime associé, inchangé. Aucune commande de neutralisation ni donnée de sécurité ajoutée. Boutons, programme, DLL, firmwares et workflows inchangés, aucun run ni essai matériel.


## T08-T — Chemin de fin d’apprentissage vers la classification Secure, neuf ROM (08/12/2026)

Nouveau contrôle réel : neuf BIN de l’archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 récupérés et décodés en octets. À partir des neuf entrées de classification établies au lot T08-S, résolution des appels relatifs BSR courts et mots, avec déplacement signé depuis PC+2 : cinq appels directs par ROM, soit 45 sites. Le dernier site de chaque ROM est précédé d’un appel au traitement du résultat d’apprentissage. Les neuf cibles de ce premier appel ont été comparées : même structure de 18 octets, même condition de résultat, même transfert du code reçu vers le mot consommé par la classification suivante (égalité des destinations vérifiée 9/9). Ordre des sites de classification en fin d’apprentissage, ADJMP002 10FCCC, ADJMP003 10FDBE, KMJ7P003 1110F0, KMJ7V001 111B36, KSJ3P008 110194, KSJ3P010 110054, KSJBI009 10FC42, KSJBP005 10FC1C, KSJBP007 10FC58. Conclusion : le lien interne entre traitement d’un apprentissage valide et actualisation de l’état de sécurité est maintenant confirmé statiquement 9/9, et non uniquement sur ADJMP002. Cette preuve ne démontre ni l’obtention d’un code valide sur banc sans 5AS ni sa persistance matérielle après coupure. Validation restante : réappairage autorisé avec boîtier associé inchangé, lecture Secure explicite, coupure complète puis relecture Secure. Aucun changement de programme, DLL, firmware, 5AS ni run. Commande de désactivation toujours non raccordée.


## T08-U — Sauvegarde non volatile du code appris (08/12/2026)

Nouveau contrôle réel : ADJMP002 ASM blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb et XF3 blob 38ebfa26bab99893678cebe2dfe541cd1849a0e2 relus à ef3a6a52844fa535f903e58dc3a177de55db6ac3. XF3 ligne 792 : ee_ctrl_write_sv distingue explicitement writing security code to eeprom (état 3) et écriture de l'état de mobilisation (état 4) ; ligne 1621 : ri_ee_write_sec_code_sig. ASM lignes 28321–28334 : la sortie de l'apprentissage demande la sauvegarde ; lignes 5752–5770 : le gestionnaire consomme cette demande et passe à l'état 3 ; lignes 6248–6253 et 6145–6168 : transfert du code appris vers le contrôleur de mémoire avec attente de fin ; lignes 5873–5885 : poursuite des écritures selon le compteur restant ; lignes 5563–5573 et 6275–6290 : chemin de récupération et reconstruction du code mémorisé. Vérification croisée sur les neuf BIN originaux effectivement récupérés : en prenant le mot consommé par la classification T08-S/T, une signature homologue de sauvegarde et une de reconstruction retrouvées par ROM, 9/9 chacune ; deux appels relatifs directs vers le corps de sauvegarde par ROM (18 au total), appel au corps de transfert périphérique confirmé 9/9 après résolution du déplacement signé. Ce lot établit la présence des chemins de sauvegarde et récupération sur neuf ROM et le raccordement de la demande à l'automate d'écriture sur ADJMP002. Les signatures homologues ne constituent pas une validation physique de l'EEPROM ni une preuve exhaustive de tous les chemins sur les huit autres ROM. Aucun code secret, commande de neutralisation ou écriture directe ajouté. Validation restante : réappairage autorisé avec boîtier associé inchangé, lecture explicite Secure, coupure complète puis relecture et contrôle normal du démarrage. Aucun programme, DLL, firmware, 5AS ou workflow modifié ; aucun run ni essai matériel. Commande de désactivation toujours vide.


## T08-V — Liaison entre fin d’apprentissage et automate EEPROM, neuf ROM (08/12/2026)

Nouveau contrôle statique : neuf BIN originaux effectivement récupérés à ef3a6a52844fa535f903e58dc3a177de55db6ac3, décodés et parcourus par mots alignés. À partir du site de classification de fin d’apprentissage de T08-T, vérification de la demande de sauvegarde suivant immédiatement l’appel, puis recherche du consommateur testant et effaçant le même indicateur. Pour chaque ROM, une occurrence de consommateur appelant la routine de sauvegarde qualifiée T08-U, avec résolution du déplacement signé des appels relatifs, et présence dans le même chemin de l’affectation de l’état d’écriture 3 (nommé writing security code to eeprom dans le XF3 ADJMP002). Résultat 9/9 pour demande, consommateur et appel de sauvegarde, une occurrence par ROM ; motif d’affectation de l’état 3 retrouvé dans les neuf fenêtres correspondantes. Couverture : ADJMP002, ADJMP003, KMJ7P003, KMJ7V001, KSJ3P008, KSJ3P010, KSJBI009, KSJBP005, KSJBP007. Ce contrôle complète T08-U sans répétition de son inventaire. Il établit le chemin interne prévu pour enregistrer le code appris lors d’un réappairage autorisé ; il ne valide pas matériellement l’EEPROM, la réussite de la réception d’un code valide ou la persistance après coupure. Critère fonctionnel restant : avec 5AS légitime associé et inchangé, réappairage, lecture Secure, coupure complète et relecture Secure, puis fonctionnement normal. Aucun nouvel accès ECU, modification de programme, DLL, firmware, 5AS ou workflow, aucun run. Désactivation non raccordée. Ne pas déclarer la fonction de restauration testée en réel sur ces seules preuves.


## T08-Z — Périmètre du banc et preuve de réactivation (08/12/2026)

Ordres utilisateur : aucun essai sur la Mini, aucune utilisation de son 5AS, pas de filtrage par identité de firmware, conservation du journal de communication. Documentation publique relue : Blackbox Solutions SM072 https://www.blackbox-solutions.com/site/product?sku=SM072 rubrique Diagnostic Capabilities (Other), distingue la lecture de l'entrée de sécurité et le réapprentissage d'un code de mobilisation après remplacement ECU ou alarme ; mention d'un cycle de contact. PSCAN https://pscan.uk/features/mems2j.html confirme l'apprentissage EMS du 5AS. Guide Andrew Revill https://andrewrevill.co.uk/MEMSMapperDataLogMEMS2J.htm : export documenté des mesures Live Diagnostics et des défauts, pas de preuve d'export du journal brut des transactions des fonctions d'entretien. Ne pas confondre CSV de mesures et journal TX/RX. Sur le banc actuel sans 5AS, le diagnostic de l'état est possible ; aucune procédure autonome de restauration Secure sans code valide n'a été démontrée. La réception d'un code valide et la relecture Secure après coupure demeurent deux critères distincts. Pour qualifier la restauration d'origine, prévoir si nécessaire un 5AS dédié au banc avec sa télécommande associée, sans toucher à la Mini ; conserver les journaux des sessions avant/après coupure. Aucune identité de firmware imposée. Le bouton Activer reste non raccordé : aucune commande autonome démontrée pour la configuration actuelle. Ne pas refaire les recherches statiques T08-S à V sans nouvel élément. Ce lot ne modifie que le registre, pas le programme, l'affichage, les DLL, le firmware ou les workflows ; aucun run ni essai matériel.


### P10 — raccordement des deux mesures complémentaires du ralenti (08/12/2026)

Ordre utilisateur de terminer les deux mesures proposées. Base dca6aab04f3162f0eda5ff5dbe44f2c0e2dce95d. Intégration de iac_monitor_phase (octet non signé, lambda +13, fenêtre étendue 11→14 octets) et idle_learned_base_steps (mot signé BE, facteur 0,5 pas, neuf adresses T06-B). Nouvelle fenêtre de trois octets de longueur distincte dans la rotation, seul le mot prouvé est interprété et le troisième octet reste brut. Une requête complémentaire limitée à Actionneurs ou enregistrement complet ; même tracker exclusif, rejet des réponses tronquées, invalidation après refus, reset, changement de portée et d’identité. Deux lignes et aides permanentes traduites dans le panneau existant ; catalogue structuré complété également pour les quatre champs T04/T06 déjà raccordés mais absents du catalogue. Aucun changement de commande, calibration, DLL, autre génération, protocole de connexion ou workflow. Tests sources adaptés pour les neuf cartes, valeur zéro, demi-pas, réponse courte, attribution, sélection par page, conservation JSON et aperçu hors connexion. Pas de compilation, test exécutable ni essai matériel : P10 et P12 restent ouvertes ; 7/12 sur sources. Autodiagnostic ECU non intégré dans ce lot.


### P10/T07 — première intégration interne de l'autodiagnostic ECU (08/12/2026)

Base f7bc0716b72e2d586015da33ceeda57a9b05941c. Reprise des preuves T07-A/G, sans nouvelle recherche ROM. Décodeur strict du résultat 73 C8 xx (masque 01 échec somme ROM, 04 échec contrôle analogique, FA bits non attribués conservés). Lecture explicite 33 C8 sur le propriétaire série existant, après préparation de transaction exclusive, sans identité de firmware requise, sans lancement 31 C8 ni interrogation périodique. Refus 7F 33 10 distinct d'un résultat et sans affirmation de test en cours ; zéro reçu ne vaut ni réussite ni fraîcheur. Fixtures préparées pour les 256 octets, réponse malformée, refus, timeout, interruption et requête unique. Aucun changement de présentation, DLL, MEMS 1.6, actionneurs ou workflow. Méthode interne disponible mais non raccordée à l'interface : restent le raccordement autorisé, les deux indicateurs RAM T07-D/G, la commande de lancement avec garde régime nul et confirmation, et les validations compilée et matérielle. Aucun run lancé. P10/P12 restent ouvertes.


### P10/T07 — deux observations RAM internes (08/12/2026)

Base b5ba9df527abe9f950e577a7dca51e5dd5621a96. Reprise exclusive des preuves T07-D/G : résultat positif du contrôle de deux mots RAM à +5 de la fenêtre existante 21 octets (masques 40/20/80), garde de lecture C8 à +10 (10/20). Deux champs décodés dans la rotation existante, disponibles en Erreurs et enregistrement complet, sans nouvelle requête ni changement de longueur; invalidation par le suivi RAM existant et qualification complémentaire. Aucun verdict global, aucun échec déduit d'un bit nul, aucun état de test en cours déduit de la garde. Cartographies absolues prouvées uniquement, lecture C8 commune indépendante du firmware. Fixtures sources pour neuf cartes et toutes valeurs des octets, conservation des valeurs brutes, contrôle des portées; assertions antérieures préservées et indices ajustés. Pas de nouveau libellé ni d'affichage, pas de DLL, MEMS 1.6, actionneurs, workflow ou run. Reste raccordement utilisateur, lancement C8 et validation compilée/matérielle. P10/P12 ouvertes.


### P10/T07 — déclenchement manuel du contrôle ROM (08/12/2026)

Base 8cd04d4d36f343980fbcd1d3edcd994dfb3d2ed7. Séquence interne explicitement confirmée : 21 09 avec régime nul frais, 31 C8, acquittement 71 C8 exact, puis une lecture 33 C8 sur même propriétaire série et contexte strict. Pas de relance automatique; refus, interruption ou acquittement ambigu distincts, verrou de récupération existant si émission ambiguë. Délai hôte de réponse au lancement 1000 ms, non présenté comme durée ECU prouvée. Aucun verdict de réussite ni fraîcheur déduit de l'acquittement ou du résultat nul. Pas de déclenchement des contrôles analogique/RAM, pas d'identité firmware requise. Fixtures de séquence ajoutées, non exécutées. Aucun changement de présentation, DLL, MEMS 1.6, actionneurs, workflow ni run. Reste raccordement au travailleur et à l'interface, soumis au périmètre d'affichage autorisé; validation compilée et matérielle ouverte. Fonction de faible priorité selon utilisateur, ne pas prolonger les recherches documentaires sans preuve nouvelle.


### P08 — comparaison utile au dépannage après effacement CB (08/12/2026)

Nouvel ordre utilisateur : privilégier les fonctions utiles au dépannage moteur, pas les autotests internes sans action de réparation. Base 8a416431ae254ae99ec73ce0d00b4f7e698f15c7. Preuve : essai LDR SESSION 360 déjà consigné, deux historiques réellement disparus alors que le bilan global reste « historiques non nuls » et un contrôle détecté reste posé. Correction : comparer les bits nommés du relevé qualifié avant effacement avec la relecture existante après ACK; journaliser par défaut les historiques disparus, encore signalés, nouvellement observés, non vérifiables, défauts présents et contrôles détectés après, plus bits non interprétés. Ne jamais déduire une réparation physique, une réinscription ou un effacement d'une lecture manquante. Aucun changement de commande, requête supplémentaire, affichage, DLL, MEMS 1.6 ou workflow. Vecteurs sources préparés sur scénario LDR, lecture partielle, manquante et absence de référence; pas de compilation ni run. Autodiagnostic T07 conservé au niveau interne déjà enregistré, raccordement interface non achevé à la suite de la nouvelle priorité utilisateur; aucun ajout visuel T07 enregistré. P08/P12 restent ouvertes.


### P08 — résultat de contrôle après réparation directement accessible (08/12/2026)

Base 078bce9ebd3d60c8f9080e7c74150d24db841f87. Priorité utilisateur : dépannage réel. Raccordement du comparatif CB déjà intégré à la boîte de confirmation existante (pas de nouvelle page ni bouton, pas de fenêtre supplémentaire). Reçu immutable émis avant le signal de fin, consommé une seule fois; pas de reconstruction depuis un échantillon ultérieur. Résumé des indications disparues, persistantes, nouvellement observées, présentes, détectées et non vérifiables; détails par composant traduits dans les six langues existantes, avertissements lecture incomplète et bits non attribués. Pas de preuve de réparation durable déduite d'un effacement. Tests sources d'affichage multilingue et absence de lecture ajoutés, non exécutés. Aucun changement de commande, requête supplémentaire, DLL, MEMS 1.6, disposition des pages ou workflow; aucun run. P08/P12 restent ouvertes pour validation compilée et matérielle. Autodiagnostic interne inchangé, non raccordé à l'interface et non prioritaire.


### T08 — fiabilisation de la transaction de diagnostic existante (08/12/2026)

Base 18f15b67cea8cff26a83ecf7a2f9ecf5d4b44aab. AGENTS.md relu intégralement : priorité utilisateur aux fonctions antidémarrage de l'onglet Autres calculateurs. Contrôle du chemin existant : othercontrolunitstab.h (bouton de test raccordé, deux boutons de configuration réservés), memsinterface.cpp (token de transaction unique), mems2jprotocol.h (lecture d'état et test du signal). Défaut constaté sur sources : une transaction ayant possiblement émis une requête et expiré sans réponse terminale n'activait pas la récupération de contexte ; une acquisition ordinaire pouvait suivre immédiatement. Correction ciblée : tracer la soumission réelle des échanges existants, demander la fermeture de session uniquement si émission possible et absence de réponse terminale, empêcher la lecture suivante dans cette situation. Aucun nouveau service, nouvelle commande de sécurité, modification de firmware, identité imposée, libellé, disposition, DLL ou autre génération. Les réponses terminales et les demandes non émises n'activent pas ce verrou. Tests sources de la matrice réponse/émission ajoutés, non exécutés. Réactivation autonome non démontrée sur le banc sans 5AS (T08-Z) ; aucune activation ni neutralisation intégrée. P08/P12 et autres états du plan inchangés. Aucun run ni validation matérielle.


### SESSION 365 — correction de production après échec des tests RAM (09/12/2026)

Base 4f95fb86107dd01881a63a8fffae6f7de359b28e, run 48146396566 : téléchargement NuGet ONNX signé réussi, raw-audit vert, test MEMS 2J compilé puis 36 assertions en échec (18 catalogue et 18 projection JSON, deux champs sur neuf cartes). Défaut réel : les deux observations T07-D/G décodées n’étaient pas inscrites au catalogue commun ; pas de défaut établi de leur conversion ou du stockage JSON. Correction de production : deux entrées 63 booléennes ajoutées en fin de catalogue avec descriptions techniques dans les six langues. Le catalogue est utilisable par la projection technique et les colonnes CSV avec leurs horodatages ; les autres entrées et valeurs restent inchangées. Aucun nouveau tableau, commande, courbe ou ligne mécanicien pour ces deux indicateurs internes dont la présentation n’a pas été autorisée. Audit des dépendances : six autres champs T04/T06 déjà présents dans les tableaux et le panneau de surveillance du ralenti n’avaient pas de traductions dans les dictionnaires ni d’aide permanente commune. Les six libellés existants FR sont conservés ; traductions et aides réutilisent les textes déjà présents dans le panneau Actionneurs. Les contrôles de protocole MEMS 2J, y compris les 36 assertions en échec, restent strictement identiques. Dans uishellsmoketest.cpp seulement, les deux comptages d’aide passent de 167 à 173 pour imposer la vérification des six lignes déjà présentes, sans retirer aucune vérification. Vérification statique : 156 clés supplémentaires uniques et concordance des six dictionnaires, 173 champs mécanicien couverts par les aides, anciennes entrées des dictionnaires inchangées. Aucun changement de DLL, firmware, commandes ECU ni autre génération. P12 reste ouverte, aucune compilation ni run supplémentaire sans ordre explicite.

**SESSION 370 — raccordement sauvegarde et remise à zéro ciblée des corrections (09/12/2026).** Base ceda3ad43383b3f3764b653e6bec5914a29fa5db. Preuves existantes T03-B, lot 72, lot 122 et SESSION 370 réutilisées sans nouvelle extraction. Sauvegarder : lecture fraîche 61/3A, écriture 31 C5 de la valeur d'allumage déjà lue (demande de mise à jour non volatile démontrée 9/9), ACK exact, relecture intégrale identique ; demande acquittée, persistance non prouvée. Réinitialiser les réglages : remise à zéro ciblée des seules corrections C5/C6/DB, saut des valeurs déjà nulles, lecture après chaque écriture, DB sur deux bancs seulement dans cette opération globale explicite, résultat partiel distinct, arrêt sans répétition sur refus/ambiguïté. Ne pas utiliser C9 ni CB ; position de base apprise non modifiée. Aucun filtre de firmware ni nouveau plan RAM. Les deux boutons sont activés en connexion 2J ; autres générations, DLL et géométrie conservées. Tests synthétiques ajoutés mais non exécutés ; pas de compilation/run, validation matérielle à faire. Les deux boutons position ralenti chaud restent sans commande de modification prouvée (T06-E, service 23 lecture seule) : ne pas substituer B2 ou inventer une écriture. P04/P08/P10/P12 restent ouverts.

**09/12/2026 — Position ralenti chaud +/- : preuves d'écriture.** [Compte rendu ciblé](REGLAGES_2J_POSITION_RALENTI_CHAUD_PREUVES_ECRITURE_20261209.md). 9 ASM, 9 BIN ; 54 écritures directes du mot appris, 36 appels aux helpers tous internes à la chaîne naturelle ; aucune commande de modification directe établie. Distinction importante entre forçage temporaire ROSCO, déplacement B2, valeur apprise et mode atelier T4/PSCAN (réglage par vis). Sources et limites consignées ; ne pas refaire ce contrôle sans nouvel élément. Aucun code modifié, aucun run, deux boutons encore ouverts, cases P01–P12 inchangées.

**09/12/2026 — MEMS Mapper EU2 : assistant de butée du papillon.** [Preuves de désassemblage de l'exécutable fourni](REGLAGES_2J_MEMSMAPPER_ASSISTANT_BUTEE_PAPILLON_20261209.md). Commande active 30 B5 FF réellement construite par le worker, surveillance 21/09, 01, 02, 0F, 15, 12 ; distinction avec les boutons du 1.9. La procédure de réglage mécanique est désormais identifiée, pas une écriture du mot appris ; sortie effective à confirmer avant intégration. Aucun changement de code, DLL, affichage ou run ; deux boutons non raccordés. P01/P04/P08/P10/P12 inchangées.

**09/12/2026 — Complément MEMS Mapper : session et sortie du mode atelier.** [Preuves, §5](REGLAGES_2J_MEMSMAPPER_ASSISTANT_BUTEE_PAPILLON_20261209.md). Entrée 10 A0 établie jusqu'au constructeur du message. Done/Cancel ferme le dialogue, arrête les renouvellements et libère la communication ; aucun ordre de sortie explicite retrouvé dans les chemins inspectés, appels indirects restants. Confirmation ECU du retour normal nécessaire, pas de prétendue commande +/- trouvée. Aucun changement de programme, DLL, affichage ou run ; cases du plan inchangées.


### T08 — journalisation du diagnostic antidémarrage (09/12/2026)

Base SESSION 371, commit 2869a1c0bda49db9ea6c44e1259c31e7691df74e. Ordre utilisateur : terminer en priorité Autres calculateurs. Comparaison réelle des trois fichiers MM2 fournis : 131756 octets chacun, original et relecture ECU identiques intégralement (SHA256 4798a8d7eb6b6f1d1c1bfcf7bda9985959f34d341c6083394a4a3412ddb9bfb9), fichier modifié différent de six octets. Ce contrôle confirme l'identité des fichiers, pas une modification physique du firmware. Diagnostic utilisateur sur SESSION 370 : état non sécurisé, contact coupé, ligne haute permanente, cohérent avec le banc sans 5AS. Correction de traçabilité : capture du chemin du journal à l'admission de la transaction de diagnostic existante, résultat structuré émis indépendamment de la fenêtre, y compris interruption et annulation avant envoi, chemin effacé à la fin, réception GUI différée via le récepteur déjà vidé avant fermeture de session et comparaison du chemin courant. Aucun changement de commande, du protocole, de l'affichage, de la DLL ni des boutons réservés. Contrat source ajouté au test journal existant ; diff et cohérence source contrôlés, pas de compilation ni run. Réappairage et vérification Secure après coupure non validés ; fonction d'activation non raccordée. P01–P12 inchangées.


### T08 — Vérification hors ligne d'une relecture originale (09/12/2026)

Base a3392d80d6b83eb733459695edec833b6c897825. Outil indépendant tools/verify_original_readback.py : comparaison de taille et empreinte SHA-256 de deux exports distincts, lecture seule sur fichiers locaux, aucune communication ECU, aucune extraction de différences ou modification des images. Utilisation : python tools/verify_original_readback.py "ORIGINE.mm2" "RELECTURE.mm2". Retour 0 identique, 1 différent, 2 lecture impossible ou fichiers invalides. Contrôle local réellement exécuté sur les exports original et nouvellement relu du banc : 131756 octets et empreinte commune 4798a8d7eb6b6f1d1c1bfcf7bda9985959f34d341c6083394a4a3412ddb9bfb9 ; égalité binaire contrôlée indépendamment. Six scénarios locaux réussis (identique, différent même taille, taille différente, vide, même fichier, absent). Le contrôle porte sur l'export complet, ne certifie pas sa provenance, n'isole pas le code firmware de la cartographie et ne déduit pas la protection active ou la possibilité de démarrer. Outil non raccordé à l'interface : aucune modification d'affichage, de DLL, de protocole ou de programme compilé ; aucun run GitHub. Activation et réappairage non raccordés. P01–P12 inchangées.


### T08 — Contrôle de protection après réparation (09/12/2026)

Base b85b8fbf84dd5c2f8068d378a5aa0e34ba8ee95d. Critère de contrôle intégré au résultat du bouton de diagnostic existant : état Secure explicitement reçu, contact coupé effectivement lu, test de signal acquitté puis terminé avec résultat code correct, sans interruption ni récupération requise. Concordance des valeurs interprétées et brutes exigée. Le résultat structuré protection_observed_now indique uniquement la réunion de ces observations lors de ce test, non une activation, une persistance après coupure ni une autorisation de démarrage. Finalisation de l'annulation sous mutex avant émission. Tests synthétiques ajoutés (527 cas, non compilés ni exécutés), aucun nouveau service ECU ni changement d'affichage, de DLL ou de firmware. Les preuves existantes T08-S à Z ne fournissent pas une procédure autonome de réactivation validée sur banc sans 5AS. Boutons de configuration inchangés. P01–P12 inchangées ; aucun run.


### T08 — Préparation du banc 5AS et télécommande 17TN (09/12/2026)

Base f4278de0547e430a0fb812c9c463905352d76612. L'utilisateur prévoit un 5AS de banc et une télécommande 17TN 433 MHz non associée ; référence du boîtier encore inconnue. Audit othercontrolunitstab.h, lucas5asreader.h et lucas5asplipmonitor.h : début et fin d'apprentissage déjà raccordés, indication d'émission distincte d'une confirmation de réussite. Correctif ciblé : effacer les anciens instantanés au début d'un apprentissage explicitement confirmé, relire une fois l'état ordinaire du 5AS après fin émise et cycle inactif, effacer l'instantané en cas de lecture refusée, préserver les traces mais ignorer les résultats tardifs pendant une déconnexion demandée. Aucun changement de commande d'apprentissage, géométrie, libellé, DLL ni protocole moteur. Aucun succès d'association déduit du STOP ni d'une variation PLIP. Assertions sources ajoutées ; compilation et essais physiques non exécutés. Association EMS du 5AS au 2J toujours non raccordée ; vérifier sur matériel dédié la protection et sa persistance après coupure. P01–P12 inchangées ; aucun run.


### T08 — Interruption de la lecture de protection MEMS 2J (09/12/2026)

Base 2d3500bf458822ba5e7b818ecaa59d5ff9947f75. Correction limitée au diagnostic déjà raccordé : le résultat interrompu est marqué lors d'une annulation, d'une perte du transport, d'une réponse terminale reçue pendant l'arrêt ou d'une demande émise sans réponse. Les observations partielles restent journalisées mais ne valident pas la protection. Les refus terminaux avec transport valide restent distincts des interruptions. Aucun changement de commande ECU, d'affichage, de DLL, de firmware ni de procédure de contact. Vingt cas synthétiques de classification ajoutés aux tests sources, non compilés ni exécutés. Ce correctif PC ne démontre pas l'annulation interne d'un apprentissage EMS et ne raccorde pas le réappairage. P01–P12 inchangées. Aucun run.
