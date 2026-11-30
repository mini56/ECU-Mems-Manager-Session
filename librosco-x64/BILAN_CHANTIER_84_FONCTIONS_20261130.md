# Bilan du chantier DLL — 30 novembre 2026, après lot 68

Révision de code examinée : 2e96cbc3bc92b91838d9d6fdd9f33d087dfb0d2a. Branche dll-manager. Référence Manager : Session 298, 143e12f23c5ff203303914676ab8a838b909b18b. Le plan du 23 novembre fixait un découpage hypothétique de 84 propositions, pas une obligation de créer des alias. L'audit de reprise distinguait 34 E, 18 G, 10 P et 22 A.

E = nom exact et implémentation présente dans les sources, dans le périmètre documenté ; G = comportement regroupé ; P = comportement présent mais contrat ou périmètre limité ; A = non réalisé/faute de preuve. Aucune catégorie ne signifie validation matérielle.

| État | Nombre |
|---|---:|
| E | 43 |
| G | 30 |
| P | 6 |
| A | 5 |
| Total | 84 |

79/84 propositions disposent d'un traitement source, dont 6 partiels. 5 restent non réalisées. Le chantier ne peut pas être déclaré terminé à 100 %.

| ID | Proposition | État | Constat |
|---|---|---|---|
| T01 | `mems_manager_list_serial_adapters` | E | mems_manager_list_serial_adapters |
| T02 | `mems_manager_get_adapter_details` | E | mems_manager_get_adapter_details |
| T03 | `mems_manager_detect_adapter_family` | E | mems_manager_detect_adapter_family |
| T04 | `mems_manager_auto_connect` | E | mems_manager_auto_connect |
| T05 | `mems_manager_get_session_identity` | E | mems_manager_get_session_identity |
| T06 | `mems_manager_get_session_family` | E | mems_manager_get_session_family |
| T07 | `mems_manager_get_session_capabilities` | P | Capacités du protocole sélectionné ; pas de permission modèle/ECU spécifique démontrée. |
| T08 | `mems_manager_disconnect_auto` | E | mems_manager_disconnect_auto |
| T09 | `mems_manager_cancel_current` | E | mems_manager_cancel_current |
| T10 | `mems_manager_set_session_timeouts` | E | mems_manager_set_session_timeouts |
| T11 | `mems_manager_get_session_timeouts` | E | mems_manager_get_session_timeouts |
| T12 | `mems_manager_get_transport_error` | E | mems_manager_get_transport_error |
| T13 | `mems_manager_get_next_trace_event` | E | mems_manager_get_next_trace_event |
| T14 | `mems_manager_clear_trace` | E | mems_manager_clear_trace |
| T15 | `mems_manager_get_response_timing` | P | Durée de l'opération côté hôte, non latence ECU isolée. |
| L01 | `mems_manager_rosco_read_d1` | E | Lot 55 : lecture contextualisée D1. |
| L02 | `mems_manager_rosco_read_d2` | E | Lot 55 : lecture contextualisée D2. |
| L03 | `mems_manager_rosco_read_f0` | E | Lot 55 : mode F0. |
| L04 | `mems_manager_rosco_read_adjustments` | E | Lot 57 : instantané brut des réglages, aucune conversion inventée. |
| L05 | `mems_manager_rosco_get_unknown_raw` | G | Lot 57 : adjustment_snapshot, 31 emplacements, présence et octet brut ; pas d'alias. |
| L06 | `mems_manager_rosco_decode_variant_dtc` | P | Lots 58/68 : décodeur DTC et catalogue intégral des 123 profils NA documentés ; hors profils qualifiés, données brutes. |
| L07 | `mems_manager_rosco_timed_actuator` | E | Lot 59 : START/STOP borné, annulation et restauration. |
| L08 | `mems_manager_rosco_test_fan3` | G | Lot 59 : test ventilateur 3 via timed_actuator, support à confirmer par l'appelant. |
| L09 | `mems_manager_rosco_test_rpm_gauge` | E | Lot 65 : 56 profils documentés, jauge/compte-tours avec contrôles et restauration. |
| N01 | `mems_manager_mems19_slow_wakeup` | G | mems_manager_mems19_wakeup / wakeup_locked |
| N02 | `mems_manager_mems19_read_sync_keys` | G | receive_sync_keys dans wakeup_locked |
| N03 | `mems_manager_mems19_ack_keys` | G | WriteFile clé complémentée dans wakeup_locked |
| N04 | `mems_manager_mems19_detect_local_echo` | G | receive_address_confirmation + local_echo |
| N05 | `mems_manager_mems19_open_full_session` | G | mems_manager_mems19_connect_identify |
| N06 | `mems_manager_mems19_get_injection_profile` | G | Lot 60 : catalogue injection commun de 296 profils incluant les variantes 1.9 documentées. |
| J01 | `mems_manager_mems2j_open_transport` | G | mems_manager_mems2j_connect / configure_port |
| J02 | `mems_manager_mems2j_fast_wakeup` | G | mems_manager_mems2j_connect / BREAK |
| J03 | `mems_manager_mems2j_start_diagnostic` | G | mems_manager_mems2j_connect / start_service |
| J04 | `mems_manager_mems2j_authenticate` | G | mems_manager_mems2j_connect / seed/key |
| J05 | `mems_manager_mems2j_keepalive` | E | mems_manager_mems2j_keepalive |
| J06 | `mems_manager_mems2j_read_measurement` | E | mems_manager_mems2j_read_measurement |
| J07 | `mems_manager_mems2j_read_cycle` | E | mems_manager_mems2j_read_cycle |
| J08 | `mems_manager_mems2j_read_faults` | E | mems_manager_mems2j_read_faults |
| J09 | `mems_manager_mems2j_decode_fault_states` | P | Lot 58 : 44 positions documentées Mini MPi, ambiguïtés et autres variantes conservées en brut. |
| J10 | `mems_manager_mems2j_clear_faults` | E | mems_manager_mems2j_clear_faults |
| J11 | `mems_manager_mems2j_transaction` | P | Lot 66 : transaction 21/3E/23 bornée ; lecture par adresse soumise à qualification, pas de transaction arbitraire. |
| J12 | `mems_manager_mems2j_close_session` | G | mems_manager_mems2j_close |
| K01 | `mems_manager_mems3_open_transport` | G | mems_manager_mems3_connect / configure_port |
| K02 | `mems_manager_mems3_initialise` | G | mems_manager_mems3_connect / wake |
| K03 | `mems_manager_mems3_start_diagnostic` | G | mems_manager_mems3_connect / start_service |
| K04 | `mems_manager_mems3_authenticate` | G | mems_manager_mems3_connect / seed/key |
| K05 | `mems_manager_mems3_keepalive` | E | mems_manager_mems3_keepalive |
| K06 | `mems_manager_mems3_read_measurement` | E | mems_manager_mems3_read_measurement |
| K07 | `mems_manager_mems3_read_cycle` | E | mems_manager_mems3_read_cycle |
| K08 | `mems_manager_mems3_read_faults` | E | mems_manager_mems3_read_faults |
| K09 | `mems_manager_mems3_clear_faults` | E | mems_manager_mems3_clear_faults |
| K10 | `mems_manager_mems3_close_session` | G | mems_manager_mems3_close |
| R01 | `mems_manager_rc5_open_transport` | E | mems_manager_rc5_open_transport |
| R02 | `mems_manager_rc5_wakeup` | E | mems_manager_rc5_wakeup |
| R03 | `mems_manager_rc5_ping` | E | mems_manager_rc5_ping |
| R04 | `mems_manager_rc5_read_faults` | E | mems_manager_rc5_read_faults |
| R05 | `mems_manager_rc5_decode_fault_detail` | E | mems_manager_rc5_decode_fault_detail |
| R06 | `mems_manager_rc5_clear_faults` | E | mems_manager_rc5_clear_faults |
| R07 | `mems_manager_rc5_close_session` | E | mems_manager_rc5_close_session |
| S01 | `mems_manager_lucas5as_open_transport` | G | mems_manager_lucas5as_open_normal / configure_serial |
| S02 | `mems_manager_lucas5as_slow_wakeup` | G | mems_manager_lucas5as_open_normal / transmit_slow_address |
| S03 | `mems_manager_lucas5as_read_status` | E | mems_manager_lucas5as_read_status |
| S04 | `mems_manager_lucas5as_decode_status` | E | mems_manager_lucas5as_decode_status |
| S05 | `mems_manager_lucas5as_get_identity` | G | decode_status : série/description et présence. |
| S06 | `mems_manager_lucas5as_get_fob_state` | P | decode_status : quatre compteurs bruts ; association physique non démontrée. |
| S07 | `mems_manager_lucas5as_pulse_output` | E | Lot 63 : impulsion de sortie, STOP systématique. |
| S08 | `mems_manager_lucas5as_start_fob_learning` | E | Lot 64 : démarrage explicite de l'apprentissage. |
| S09 | `mems_manager_lucas5as_stop_fob_learning` | E | Lot 64 : arrêt explicite et réessai si incertain. |
| S10 | `mems_manager_lucas5as_get_learning_state` | E | Lot 64 : état local, pas de confirmation de clé apprise. |
| S11 | `mems_manager_lucas5as_close_session` | G | mems_manager_lucas5as_close |
| Q01 | `mems_manager_mode4_get_mode` | G | Lot 55 : read_f0, contexte de session établi. |
| Q02 | `mems_manager_mode4_enter` | G | Lots 56/67 : entrée mode 4 intégrée à la transaction RAM. |
| Q03 | `mems_manager_mode4_exit` | G | Lots 56/67 : restauration et vérification mode normal. |
| Q04 | `mems_manager_mode4_select_bank` | A | Sélection de banque ROM non qualifiée par famille. Sélection de bloc RAM ne prouve pas une banque ROM. |
| Q05 | `mems_manager_mode4_select_block` | G | Lots 56/67 : sélection de bloc intégrée. |
| Q06 | `mems_manager_mode4_read_ram_byte` | G | Lot 56 : lecture octet à partir du mot et de l'adresse. |
| Q07 | `mems_manager_mode4_read_ram_word` | G | Lot 56 : lecture mot RAM. |
| Q08 | `mems_manager_mode4_read_rom_byte` | A | Adresse ROM lisible, cartographie et contrat de retour non qualifiés. |
| Q09 | `mems_manager_mode4_read_rom_block` | A | Lecture ROM par bloc non qualifiée. |
| Q10 | `mems_manager_mode4_read_rom_full` | A | Lecture ROM intégrale non qualifiée. |
| Q11 | `mems_manager_mode4_rom_checksum` | A | Algorithme checksum ECU non qualifié ; aucun CRC arbitraire présenté comme checksum constructeur. |
| Q12 | `mems_manager_injection_transient_acquire` | G | Lots 61/62/67 : échantillon, série, fenêtre rapide 64 mesures/2 s de démarrage de mesures ; profils génériques. |
| Q13 | `mems_manager_injection_transient_stop` | G | Lots 61/62/67 : annulation et restauration incluses dans les transactions. |
| Q14 | `mems_manager_injection_read_firmware_profile` | E | Lot 60 : catalogue 296 profils, sélection sur identité indépendante. |

## Contrôle de cohérence réellement effectué
- Tables DEF : 172 noms actifs (ordinals 1..175 sauf 67, 70, 71, retirés précédemment) ; 151/151 noms et ordinaux du dernier binaire compilé conservés ; 54/54 du DEF Manager Session 298 conservés.
- 172/172 noms ont exactement une déclaration publique et une implémentation identifiées par analyse textuelle des 21 en-têtes et 28 sources C du target, plus mems2j_transaction.inc inclus. Analyse par les expressions du garde source, en deux lots disjoints : implémentations 88+84, déclarations 156+16. Ce n'est pas une édition de liens.
- 33 tests déclarés dans CMake. GCC et Clang avec ASan/UBSan, tests locaux ciblés du présent passage : lot 64 1759/1759, lot 65 62308/62308, lot 66 22251/22251, lot 67 741102/741102, lot 68 39608/39608, chacun avec les simulations/structures décrites dans leurs rapports. Ne pas additionner ces assertions comme des fonctions ni des ECU distincts. Pas d'exécution de l'intégralité des CTest Windows.
- Dernier binaire Windows compilé : révision b167b5c4a75117a16e27bb4ac4a11f225c671f3d, 151 exports. Les nouveaux 172 exports sont à ce stade des sources, pas un nouveau binaire certifié.

## Blocage ROM (Q04, Q08–Q11)
Session 298 mappedinjection_helpers.inc et mappedinjection_runtime_part4.inc prouvent le dialogue de lecture RAM, pas la couverture mémoire ROM ou un checksum constructeur. MEMS_MANAGER_FUTURE_FUNCTIONS.md décrit encore readROM comme un stub. La référence RoverMEMS archivée contient un lecteur ROM 2J commenté. Les revues v169–v172 de la branche research/mems-firmwares-20261126 (ef3a6a52844fa535f903e58dc3a177de55db6ac3) établissent des chemins/états locaux mais pas un contrat externe de dump ROM. C5/C6 ou les sélecteurs de tables ne suffisent pas à établir une sélection de banque ROM générique ; le sens des commandes dépend du mode et du firmware. Pas de stub exporté, ni commande de programmation, ni checksum inventé. Il reste à établir par variante : accès lecture seule, adresses et limites, format de réponse, restauration, algorithme d'intégrité et références de vérification. Les services exploratoires hors des 84 restent hors qualification.

## Limites de livraison
Aucun changement des sources de Manager, aucune modification de workflow et aucun lancement de CI. Compatibilité des noms/ordinaux vérifiée, mais compilation Windows complète du nouveau code, chargement réel par Manager et essais sur banc ECU non réalisés. Une preuve matérielle ou une spécification fiable est nécessaire pour les cinq propositions ROM et les sémantiques non établies. Ne pas déclarer la DLL finale ni 100 % fonctionnelle.
