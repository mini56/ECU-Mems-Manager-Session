# Inventaire complet du code source DLL — audit étendu du 29 novembre 2026
Référence initiale 253 d09459fce3aff2e1e74ec68d50f8a13bdae3a93a. Référence actuelle de production 254 686e92333a5439e015491b54b5897db4069e9edc. Audit exécuté sur 3f0bfdc7afeb0f8c875b8bd3722f556940302ef8 (code DLL identique à 254). Aucune modification des sources de production par cet audit. Le rapport initial reste conservé.
## Décompte
12 anomalies distinctes du code/contrat de la DLL, dont 2 corrigées dans 254 et 10 ouvertes ; 1 anomalie du validateur ouverte. Total historique constaté 13, total ouvert 11. Ne pas compter les symptômes multiples ni les deux transports comme des erreurs indépendantes. D09 à D12 complètent l'audit initial. Les risques non qualifiés sont séparés.
## Registre
| ID | Fichier:lignes | Défaut et preuve | État |
|---|---|---|---|
| D01 | protocol.c:114–147 | Lecture historique de 28/32 octets au lieu de longueur annoncée. Trois cas reproduits : 14 rejetés, 33 acceptés avec un octet non consommé, annonce incorrecte acceptée. | Ouvert |
| D02 | protocol.c:151–238,328–369 | Champs non reçus remplacés par 0. 80 et 7D de 15 octets acceptées : IAC et DTC5 deviennent zéro alors que les octets ne sont pas reçus. Aucune disponibilité dans l'ABI. | Ouvert |
| D03 | setup.c:133–136 (253) | Handle NULL traité comme connexion. | Corrigé 254, testé |
| D04 | setup.c:74–131 (253) | Réouverture directe écrase le handle déjà détenu. | Corrigé 254, testé : refus sans nouvel appel CreateFile |
| D05 | protocol.c:74–99 | F4 init historique accepte statut non nul, contrairement à K-Line et à la cartographie locale (statut normal 00). Test 7F suivi D0 donne succès. Vérifier les variantes réelles avant correction. | Ouvert |
| D06 | protocol.c:284–307,388–416 | Cible IAC supérieure à 180 acceptée ; position 179 puis 180 puis 181 : succès et trois commandes dans chaque transport. | Ouvert |
| D07 | protocol.c:7–45 | Quantité uint16_t, retour int16_t ; 32768 octets réellement échangés donnent valeur négative. | Ouvert |
| D08 | protocol.c:101–112, setup.c:42–71 | WAIT_ABANDONED acquiert le mutex mais est considéré comme échec sans libération. Simulation profondeur 1 après faux retour. | Ouvert |
| D09 | setup.c:3–13,58–72 | CreateMutexA avec propriétaire initial TRUE ; acquisition récursive par connect puis une seule libération : propriété initiale conservée. Un autre thread peut rester bloqué si le propriétaire est vivant. Worker unique explique le succès normal ; pas de blocage réel observé. | Ouvert |
| D10 | setup.c:94–120 | DCB reprend la configuration précédente sans neutraliser fNull, fDsrSensitivity, fAbortOnError, fErrorChar. Simulation confirme ces quatre valeurs héritées. fNull peut éliminer des zéros ; fDsrSensitivity dépend de DSR ; fErrorChar n'est pas actif lorsque parité désactivée. Configuration non déterministe, pas perte réelle mesurée. | Ouvert |
| D11 | protocol.c:328–349 | Rejet d'une longueur trop courte avant consommation du reste : paquet de 14 laisse 13 octets en file. Pas de resynchronisation dans la primitive. Le caller peut fermer le port, ce qui limite l'impact. Distinct de D01 (lecture fixe sur autre transport). | Ouvert |
| D12 | protocol.c:284–307,388–416 | Direction IAC fixée une fois. Cible 11, position 10, retour 12 puis 13 : poursuit l'ouverture au lieu d'arrêter/inverser, sur les deux transports simulés. Distinct de D06 (cible elle-même hors limites). | Ouvert |
| V01 | validate_protocol_guards.py:10–32 | Liste attendue 22, fichier def 26 : échec du script reproduit. README et ancien marqueur d'exports obsolètes liés au même défaut. | Ouvert |
## Inventaire des 26 exports et 4 fonctions internes
Chaque fonction a été lue dans les sources et parcourue directement ou indirectement dans le test simulé. Ceci ne signifie pas une couverture de toutes les branches.
| Fonction | Résultat de revue / rattachement |
|---|---|
| mems_init | D09 ; réinitialisation répétée sans nettoyage : précondition à documenter |
| mems_cleanup | fermeture simple vérifiée ; concurrence et échec CloseHandle non qualifiés |
| mems_get_lib_version | version de compatibilité 0.1.12 conservée, pas d'anomalie démontrée |
| mems_connect | D08/D09 ; chemin port ouvert réutilisé, identité du chemin non vérifiée |
| mems_disconnect | D08/D09 ; fermeture normale simulée |
| mems_is_connected | D03 corrigé ; état du handle et non preuve de présence ECU |
| mems_openserial | D04 corrigé ; D10 ; délais d'écriture hérités |
| mems_lock | D08/D09, attente INFINITE |
| mems_unlock | libération normale vérifiée ; résultat ReleaseMutex ignoré, contrat void |
| mems_read_serial | D07 ; boucle de lectures partielles, pas d'échéance globale |
| mems_write_serial | D07 ; refus écriture partielle, délais hérités |
| mems_send_command | écho discordant rejeté ; primitive ne verrouille pas elle-même |
| mems_init_link | D05 ; absence de verrou transactionnel propre |
| mems_init_link_kline19 | statut 00 contrôlé ; absence de verrou transactionnel propre |
| mems_read_raw | D01 ; partiellement rempli sur échec, précondition d'usage du booléen |
| mems_read | D01, mapping commun |
| mems_read_kline19 | D02/D11 |
| mems_read_iac_position | lecture initiale contrôlée |
| mems_move_iac | D06/D12 |
| mems_move_iac_kline19 | D06/D12 |
| mems_test_actuator | échange et réponse contrôlés en longueur, sens de la réponse dépend de la commande |
| mems_command_kline19 | même constat ; échos K-Line traités séparément |
| mems_clear_faults | retourne échange, ne prouve pas effacement effectif |
| mems_reset_ECU | retourne échange, ne prouve pas reset effectif |
| mems_reset_adjustments | retourne échange, ne prouve pas reset effectif |
| mems_heartbeat | retourne échange, signification F4 dépend du mode |
| (interne) mems_decode_frames | D02 ; 56 champs affectés sur 56 ; deux octets longueur exclus de l'ABI, pas de preuve de sémantique universelle |
| (interne) mems19_send | écho local optionnel puis écho ECU, contrôle positif avec et sans écho |
| (interne) mems19_packet | D02/D11 ; queues au-delà de la structure consommées mais non exportées |
| (interne) send_command_with_one_byte_reply | réponse quelconque acceptée, sens à qualifier |
## Risques / limites du contrat non ajoutés au total
R01 : délais d'écriture non initialisés (simulation zéro conservé), absence d'échéance totale pour lecture et verrou ; blocage matériel non reproduit.
R02 : déjà reclassé D12, ne pas compter deux fois.
R03 : réponses 0xFF acceptées par clear/reset/heartbeat, reproduit. Le statut d'erreur n'est pas universellement démontré pour chaque commande/firmware. Ne pas imposer un statut arbitraire.
R04 : primitives et initialisations non verrouillées au niveau transaction complet ; verrou IAC par commande, nettoyage sans verrou. Le modèle worker unique peut protéger les chemins usuels ; concurrence réelle non exécutée.
R05 : données de sortie partielles après échec de read_raw, read_serial ou init ; contrat appelant doit ignorer sortie en cas d'échec. Pas d'incident prouvé.
R06 : libération des ressources et réinitialisation répétée ; CloseHandle/ReleaseMutex sans résultat propagé, mems_cleanup absent du destructeur MEMSInterface et des deux fichiers principaux inspectés, audit de cycle de vie applicatif restant.
R07 : enregistrement de trace ignore WriteFile/quantité écrite ; l'observateur applicatif dépend du fichier (memsinterface.cpp:401–452). Absence de trace peut empêcher qualification. Pas de panne disque simulée.
R08 : formats courts 1.2/1.3, sens exact de tous les champs et statuts selon firmware, aucune extrapolation. La seule comparaison de champs ne qualifie pas les conversions physiques.
## Exécution et preuves
Run 46249120355, job 141303028886, terminé avec succès, reproduit D01/D02/D05–D11 et premier cas D12 ; 254 D03/D04 vérifiés. Run 46249297740, job simulation 141303601408 terminé avec succès, test C compilé avec GCC contre doubles Win32, sources de production intactes. Le succès signifie reproduction des anomalies attendues, pas réparation. Traces du second job :
```
AUDIT_REPRODUCED D01_SHORT_REJECTED
AUDIT_REPRODUCED D01_LONG_RESIDUE
AUDIT_REPRODUCED D01_WRONG_ANNOUNCEMENT_ACCEPTED
AUDIT_REPRODUCED D02_MISSING_ZERO
AUDIT_254_FIXES_D03_D04_PRESENT
AUDIT_REPRODUCED D05_NONZERO_INIT_ACCEPTED
AUDIT_REPRODUCED D06_LEGACY_IAC_OVER_LIMIT
AUDIT_REPRODUCED D06_KLINE_IAC_OVER_LIMIT
AUDIT_REPRODUCED D07_SUCCESS_NEGATIVE
AUDIT_REPRODUCED D08_ABANDONED_ACQUIRED_NOT_RELEASED
AUDIT_REPRODUCED D09_INITIAL_OWNERSHIP_RETAINED
AUDIT_REPRODUCED D10_INHERITED_DCB
AUDIT_REPRODUCED R01_WRITE_TIMEOUT_NOT_CONFIGURED
AUDIT_REPRODUCED D11_REJECTED_PACKET_RESIDUE
AUDIT_REPRODUCED D12_LEGACY_IAC_OVERSHOOT_CONTINUES
AUDIT_REPRODUCED D12_KLINE_IAC_OVERSHOOT_CONTINUES
AUDIT_CONTROL_KLINE_LOCAL_ECHO_OK
AUDIT_CONTROL_BAD_ECHO_REJECTED
AUDIT_CONTROL_TRUNCATED_32_REJECTED
AUDIT_REPRODUCED R03_REPLY_VALUE_NOT_CHECKED
AUDIT_REPRODUCED R03_OTHER_REPLY_VALUES_NOT_CHECKED
AUDIT_MOCK_COMPLETE
AUDIT_REPRODUCED V01
```
Job Windows 141303670314: completed, conclusion success.
2026-11-29T09:50:34.5146235Z 100% tests passed out of 1
2026-11-29T09:50:36.0155136Z AUDIT_NATIVE_PE32PLUS_AMD64_OK
2026-11-29T09:50:36.0155542Z AUDIT_NATIVE_SIZE 21504
2026-11-29T09:50:36.0155949Z AUDIT_NATIVE_SHA256 f5a6cf44a0bbba94fd923472b314de725e1c9dd144c47e8ea30199efe56a9ab9
2026-11-29T09:50:36.0161984Z AUDIT_NATIVE_EXPORTS 26 mems_cleanup,mems_clear_faults,mems_command_kline19,mems_connect,mems_disconnect,mems_get_lib_version,mems_heartbeat,mems_init,mems_init_link,mems_init_link_kline19,mems_is_connected,mems_lock,mems_move_iac,mems_move_iac_kline19,mems_openserial,mems_read,mems_read_iac_position,mems_read_kline19,mems_read_raw,mems_read_serial,mems_reset_ECU,mems_reset_adjustments,mems_send_command,mems_test_actuator,mems_unlock,mems_write_serial
Le job natif compile le binaire x64 isolé de 254 et vérifie ABI, entête PE, exports. Il ne vérifie pas le binaire déjà installé.
## Autres vérifications
41 constantes de commande dans chacun des deux headers, 41 identiques. 56 champs mems_data affectés ; 27/28 champs 80 et 31/32 champs 7D utilisés (seules longueurs exclues). Aucun champ de destination oublié par le mapping structurel. Headers Windows cohérents et 22 exports historiques présents dans la liste des 26. Le binaire historique 49 672 octets est PE32 x86. Le binaire x64 des runs 253/254 n'était pas archivé, donc impossibilité de comparer son hash avec un exemplaire installé ; les seuls artefacts 241/242 sont anciens Setup d'environ 602 Mo. Tests natifs sans matériel, aucun essai réel de toutes les variantes. 2J/3 et 5AS hors DLL. Aucun Setup ni publication.
## Périmètre final
Inventaire statique de l'ensemble des fonctions du code DLL terminé, tests ciblés reproduits. Pas de certification d'exhaustivité des défauts en fonctionnement : binaire installé, pilotes/câbles, délais réels, variantes firmware et effets physiques non validés. Les 13 anomalies sont le nombre démontré dans ce périmètre ; 11 restent ouvertes. Aucun changement de production dans ce lot d'audit.
