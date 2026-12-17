# ISO0023 — recoupement 01 des tactiques MEMS avec le code existant
17/12/2026. Suite du balayage clos par 9111cdab. Sources : INVENTAIRE_06.md et INVENTAIRE_07.md ; diagnosticpanel.cpp (blob b25006b65063eb1dc1dadd4b38e2440cc7632185) et memsinterface.h (blob fba61cac7a3f87f29aebf8dac72ca8da01aac85c), branche fix/session398-workshop-finish. Audit statique ciblé, pas validation matérielle. Branche de session 400 non établie.
| Tactique du CD2 (offset DAT) | Correspondance dans le code examiné | Décision |
|---|---|---|
| MEMS 1 initialisation/arrêt 106782910–106790103 | DDBC3904 contrôle des réceptions, DDBC4702 cycle contact/reprise (lignes 2743–2824, 3445, 3456) | Recouper séquence exacte, pas de nouveau bouton en doublon |
| MEMS 1 test contact/EEPROM 106430105–106461001 | DDBC4702 cycle explicitement sans commande de test mémoire ; résultat EEPROM non certifié (2810, 2863) | Partie EEPROM non établie |
| MEMS 1 Force & Measure 106474832/106499123 | DDBC4601 actionneurs, DDBC6901 courant externe (3452, 3448, 2732) | Comparer conditions/mesures et sortie du forçage, ne pas recréer les entrées |
| MEMS 2J Init/Shutdown, Map End/Abort 107404918–107432310, 108165078/108171220 | DDBR3904/2905 reprise contrôlée (3501, 4009–4038) | Équivalence complète non démontrée |
| MEMS 2J System Test 107458059/107486012 | DDBR4406 autotest ECM et DDBR3901 bilan initial (3464, 3500, 4089–4125 ; résultat stocké) | Identifier différence éventuelle entre autotest et tactique système complète |
| MEMS 2J test contact 107545858–107565029 | DDBR4702 et DDBR3908 (3473, 3487) | Déjà des entrées ; variantes Dragonfly à qualifier |
| MEMS 2J Force & Drain / Force & Probe 107592904/107623339 | Tests injecteurs, bobines, sorties et mesures externes (3465, 3471, 3475–3483) ; request2JMaintenanceActuator dans interface | Pas de correspondance exacte des tactiques démontrée |
| MEMS 2J Periodic Force 107635119/107656561 | Cycles instruments 3496–3498, request2JInstrumentCycle ligne 116 de memsinterface.h | Rapprocher DAVP0057 et procédures déjà consignées ; éviter doublons |
| MEMS 2J Stepper Motor Test 107658901/107682388 | DDBR5201, DDBR9200, observation passive distincte (3469, 3485, 3503, 3947) ; request2JIacObservation et request2JIacMove dans interface | Priorité : retrouver séquence constructeur et comparer aux fonctions actives existantes, ne pas assimiler observation ou déplacement manuel à la tactique entière |
| MEMS 2J/Thunder Fault Reporting 107684785/107712311 | DDBR3600 et DDBR3900 (3488, 3495) | Comparer parcours exact, pas une nouvelle fonction sur simple titre |
| MEMS2J Throttle Stop Screw Adjustment 107822275 | DDBR5203 (3470), procédure corrective (6086–6094) | Déjà présente, vérifier seulement différences CD2 |
| MEMS 1.6 Turbo Clear EEPROM 108071123/108080258 | Aucun équivalent établi par cet audit ; DDBC4702 ne certifie pas EEPROM | Ne pas confondre avec remise à zéro adaptations ; commande/conditions non établies |
## Reprise
Ne pas relancer balayage global. Prochaine recherche ciblée : identifier les objets indexés couvrant les deux occurrences de Stepper Motor Test (107658901/107682388) et leur exécutable/routine ; confronter à la procédure DDBR5201 et aux contrôles IAC existants. Ensuite Force & Drain / Probe et différences System Test. MEMS 3 différé ; SRS et 5AS distincts. Aucune commande nouvelle validée, aucun ajout logiciel justifié par des intitulés seuls, aucune modification DLL/firmware/UI, aucun run.
