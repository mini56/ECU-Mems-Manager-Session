# ROVER-DAT-04 — Audit du raccordement des mesures RTI MEMS 2J
17/12/2026. Reprise de 7b58cadc4b090bdbe8c4117d49bec17fc205f66e après lecture du registre unique. Comparaison statique de la branche fix/session398-workshop-finish, pas de nouveau décodage du CD.
| Mesure | Clés | Bloc |
|---|---|---|
| Température carburant | fuel_temp_c | 61/00, 61/05 |
| Distribution variable | vvc_requested_period_deg, vvc_measured_period_deg, vvc_start_angle_deg, vvc_end_angle_deg | 61/25 |
| Lambda KV6 banc 2 | lambda_bank2_feedback_percent, lambda_bank2_voltage_v, lambda_bank2_closed_loop | 61/0A, 61/13 |
| Entrées | fan_request_input, drive_neutral_input | 61/0F |
| Synchronisation | primary_sync, secondary_sync | 61/11 |
| Position IAC calculée | idle_steps | 61/12 |

13 clés distinctes : toutes présentes au décodeur mems2jprotocol.h (blob 5462b0423494eae55a1b2f26e1f3b5c4fae91926, lignes 2939–3166), au catalogue mems_structured_display.h (624090675a8a2ecf55f0e0ee3a9175b8af28f74d, 147–159, 204–205, 220–221) et aux aides mems2jrowhelp.h (68b2cbb90854ae80461830bbccfca888164694e2).
- Présentation : rawpage.cpp (21a74f79639e455a8df53b8db6a2e1ded0324074, 206–220) appelle received2JDisplayRows(...,false). mems_structured_sample_qt.h (6024e8eebb4e4abbd368c01f8dbe8086edba2bd0, 139–156, 663–700) exige valeur, octets reçus et horodatage ; filtre les mots bruts et autotests internes. Les 13 clés sont des mesures/états mécanicien. Le deuxième banc dépend d'un layout reconnu/annoncé (338–352) ; pas de valeur inventée. Aucun contrôle de la connexion ECU déduit de ce filtre.
- Acquisition : mems2jprotocol.h 2087–2105, 2185–2238 : tous les blocs sont dans le plan complet et dans les lectures atelier ordinaires ; lectures spécifiques à la page, pas tous les blocs sur toutes les pages. mems2j_acquisition_scope.h (e25fe3e0816e91c050b0904274b2a2a5ffbc798f) : enregistrement demande Full sauf Workshop ; ne pas en conclure une fréquence garantie. memsinterface.cpp (5f930703ea498beab79a43aac9310b6dd8579582, 610–622) transmet la réception structurée et sa date.
- Journal : mainwindow.cpp (fbe03bb16e4cd3fb8282ca644dbd23d6d26c6c78, 345–365) connecte structuredDiagnosticReceipt au logger. logger.cpp (2b5f8514ff2d07ae503c404b1e1b833432561edd, 127–170, 207–240) forme les colonnes MEMS2J par union base et catalogues, avec date de réception par clé, puis écrit le journal pendant l'enregistrement. Les 13 champs sont donc raccordés au schéma existant, non nécessairement présents dans chaque ligne.
- Tests existants lus mais non exécutés : mems2jprotocol_test.cpp (0f3c7d7f3e787516e4c54aea4bc7c4a576a05a22) 1129–1157 IAC, 2209–2220 entrées, 2318–2385 lambda selon layout, 2407–2435 VVC.
- MAP : les repères RTI4/RTI6 divergents restent documentaires, aucun seuil universel ajouté. Correspondance exacte des descripteurs SML VVC et signification électrique Fahrschalter encore non prouvées. Aucun nouveau contrôle d'actionneur ou nouvelle requête démontré. Les 13 mesures ne constituent pas 13 nouvelles fonctions.
Suite : reprendre les cartes SML non rapprochées dans le catalogue 58, identifier les paramètres réellement nouveaux avant intégration ; rechercher DAXX0009/DAVP0078 dans les entrées ISO hors ROVER.DAT seulement si preuve nécessaire et non déjà présente dans les lots. Honda III écarté. Aucun changement production/DLL/firmware/UI, aucun run ni essai matériel.
