# Lot 104 — Audit statique des raccordements 88–103 et continuité des preuves RAM

04/12/2026. Base `5ec9b499533483dc406d2e6bf196ee16f40336d7`. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md et les 16 rapports des lots 88–103 relus. Aucun nouveau balayage ROM. Contrôle de sources, pas compilation ni validation matérielle.

## Raccordements

- 88/89 : lambda, coupure, boucle; catalogue, erreurs complémentaires distinctes des DTC, journal et filtre Analyse.
- 90 : cinq états 61/14; catalogue, pas de transformation en DTC.
- 91 : secours MAP/air; 92 : papillon/MAP numériques, démarrage et synchronisation; 93 : SCI/ralenti/adaptation; 94 : SCI et sauvegarde. Chemins d'Erreurs séparés (ecupages.cpp 1374–1408), clés des helpers mems_structured_sample_qt.h 268–312. Les états numériques restent données, non DTC.
- 95 : inhibition et demande arrêt bobines, données et non défaut électrique; 96 : deux mots bruts conservés dans le journal et les tableaux, exclus du tracé physique (mems_structured_sample.h 43–52, analysistab_impl_part3.inc 365–389).
- 97 : références MM2 uniquement rapport, non mesurées; 32 entrées analogiques et 14 paramètres, association ROM/calibration dans mems_structured_sample_qt.h 227–241, diagnosticpanel.cpp 785–801.
- 98 : entrées 61/0F, 99 : lambda par variante, 100 : vitesse et VVC; catalogue et lecture commune indépendants de l'autorisation de firmware, attribution variant selon preuves. 101/102 : test interne du ralenti, sept champs; 103 : état passif d'immobilisation, distinct de l'entrée électrique, sans action ni DTC.
- Contrôle lexical du plan RAM (mems2jprotocol.h 69–307) : 68 clés distinctes potentielles, expansion des six clés à indice de banc incluse, toutes présentes dans le catalogue. Ce nombre inclut les champs antérieurs au lot 88 et ne correspond pas au nombre de nouveaux défauts. Les 3 clés d'injection banc 2 n'ont pas de littéral de test individuel; ne pas en déduire absence totale de test.
- Consommateurs communs : summarytab.cpp 688–715, rawpage.cpp 99, mems_structured_sample_qt.h 489–511, logger.cpp 117–121/185–203, diagnosticpanel.cpp 765–801, analysistab_impl_part3.inc 365–430/603–610/755–785. Le chemin direct de l'Analyse et le rejeu appliquent les gardes complémentaires et lambda variant. Aucun ancien libellé ni disposition modifié.
- 81 correspondances DTC standard inchangées. Ce contrôle ne constitue pas un test de bout en bout de chaque valeur, écran ou variante.

## Défaut de continuité d'identité corrigé

Avant : Ram2JTracker::synchronize invalidait les valeurs et changeait la position, mais ne marquait pas la requête en attente comme non projetable. Si une identité A devient contradictoire puis revient à A avant le résultat de la requête, accept vérifie seulement l'identité au moment de la réponse; l'ancien résultat peut être projeté comme courant malgré la discontinuité. La synchronisation avait lieu seulement après la boucle ordinaire.

Après : invalider la projection en attente dès tout changement d'identité, même transitoire, et synchroniser immédiatement après les trois réponses d'identification ordinaires (0E/32/33). Conserver le résultat brut, attendre la réponse terminale, puis reprendre la rotation sur preuve valide. Renommage interne du drapeau pour couvrir aussi l'effacement DTC. Aucun changement de commandes, adresses, cadence, règles de compatibilité ou lectures ordinaires. Test source ajouté : A -> contradiction -> A, RPM conservé, résultat RAM antérieur uniquement brut, nouvelle réponse légitime projetée. Test non compilé/non exécuté.

## Acquisition : limites confirmées, non corrigées dans ce lot

- Une absence définitive de 63 ou refus terminal 7F 23 maintient une requête RAM en attente; aucune nouvelle RAM ne peut être émise jusqu'à résolution tardive ou fermeture de session. La réponse 63 n'écho pas l'adresse, et 7F 23 n'identifie pas la fenêtre. Un délai arbitraire ou la longueur seule ne suffit pas à prouver la corrélation (notamment après rotation); ne pas supprimer la protection. Une reprise sûre doit être établie sur les preuves du protocole et testée.
- 8 requêtes ordinaires nominales par cycle, 1 RAM maximum, 12 fenêtres RAM sur cartes documentées; rotation RAM complète nominale de 12 cycles. Chaque échange de lecture a un délai de réception maximal de 400 ms, hors envoi, et le repli ordinaire peut dépasser 8 requêtes. Le seuil rapport de 3000 ms (mems_structured_sample.h 5–7, mems_structured_sample_qt.h 50–51) est distinct de la disponibilité passive; aucun délai réel mesuré. Ne pas modifier les seuils utilisés pour la sécurité ou les libellés sans autorisation.
- La traduction des libellés bruts et les fonctions actives manquantes restent à traiter séparément. Pas de parité ou supériorité PSCAN démontrée. Pas de nouvelle comparaison des captures, aucune validation visuelle/matérielle.
- Aucun changement DLL, autres familles, workflow, Setup, publication ou déclenchement manuel de run.
