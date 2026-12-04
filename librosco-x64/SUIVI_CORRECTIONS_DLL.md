# Registre permanent de suivi — chantier DLL

Branche unique : `dll-manager`. Création : 2026-12-04.
Révision de reprise : `2366923af09474e84e5ef4791e9c134a567c8a69`. Programme actif consulté : `113b289837b39c89a11bb997aa39fcf75cc4c82b`, branche `fix-documentary-additive-session-161-20261118`.
Consignes relues : [DLL](../AGENT.md) et [Manager](https://github.com/mini56/ECU-Mems-Manager-Session/blob/113b289837b39c89a11bb997aa39fcf75cc4c82b/AGENTS.md).

## Règle de reprise

Avant chaque intervention, lire les deux fichiers de consignes, ce registre et les preuves du sujet concerné. Reprendre uniquement les points ouverts, les contrôles réellement manquants ou les régressions démontrées. Ne pas répéter une recherche ou correction déjà enregistrée sans motif précis (nouvelle preuve, source modifiée, échec de test, périmètre non couvert). Inscrire ce motif dans le registre. Après chaque lot, compléter ce même fichier : identifiant stable, révision de base, fichiers/fonctions/conditions, preuve, correction, contrôles réellement effectués, statut, prochaine action. Lien Git vers les sources et tests ; distinguer code modifié, contrôle statique, test exécuté, compilation et matériel. Ne jamais assimiler un inventaire ou un run vert à une validation exhaustive. Aucune compilation ou run sans autorisation et respect des conditions d'AGENT.md.

## État de reprise et index des preuves

- [Journal détaillé historique](AUDIT_DEBRIDAGE_20261202.md) : les lots ci-dessous sont déjà consignés, pas à refaire par défaut. Les conclusions historiques sont à vérifier au besoin sur leur révision exacte ; elles ne sont pas toutes revérifiées ici.
- [Bilan des 84 propositions](BILAN_CHANTIER_84_FONCTIONS_20261130.md) et [reprise](REPRISE_CHANTIER_84_FONCTIONS_20261130.md) : ne pas considérer leurs nombres historiques comme état courant.
- [Dernier audit GitHub des conditions](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/47100782365) : terminé avec succès selon l'API GitHub ; [artefact](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/47100782365/artifacts/15716300082). Inventaire des conditions et effets, pas certification des fonctions. Contenu de l'archive non examiné dans ce lot.
- DEF lu à la révision de reprise : 252 lignes d'exports. Ce nombre ne prouve pas 252 implémentations fonctionnelles. Les deux architectures partagent les sources.
- [Première correction groupée du 4 décembre](CORRECTION_DTC_PROFIL_PARTIEL_20261204.md) : preuves et limites.

### Index des lots historiques (ordre du journal, à conserver)

1. Correction groupée complémentaire (base `563de08c00eecd813ee0ab42d7ce0a95e896a33c`)
2. Nouvelle recherche des restrictions — révision e407adae57568c23da9dfa401d25ff93c8ef38d1
3. Lot regroupé suivant — base `83bd2c3521e4b5c16e2361749dad6519a09823ea`
4. Lot complémentaire — base `4d8fad5b1f7bd03b393923ce2245b6d705ab2f43`
5. Correction suivante — base `6640282604f1f03d54ce9fbb2d565e6c6cf91c0a`
6. Lot regroupé — base `66652d273c269f0ad5c911e86f625c9559ef03c1`
7. Vérification statique des exports — base `2366172d1a1d41ecdaca5dc26bfad98c6974200f`
8. Lot de correction groupée — base `50e515f5f318e5f0299de85250ebe0eff8123a6b`
9. Lot Lucas 5AS — base `2e4a66d1ba5ef8f307bc4d3340907718c7894063`
10. Lot de suppression et preuve statique — base `8bea354839b355a909e788f6328c24b95ed4a062`
11. Lot temporisations synchrones — base `5300462c81b9be93dfa5d5cf9a0e463b7260122e`
12. Lot regroupé — base `949866eabef95ea752567a62d9f517099cc9afb3`
13. Lot injection — base `314650e7a3ac45423b66abca6c800436f973d0f0`
14. Lot regroupé conservation et cohérence des preuves — base `eba0629e1c0fc50582afc25375cff8393eb40aca`
15. Lot projection legacy et journalisation — base `66ca1abb1a2a9e6b1ca3b130e1ec5fcd22e21358`
16. Lot documentaire XF1/XF3 — base `1f395921033c307d6e0c8d3aa925d69481c8a89b`
17. Lot regroupé — intégration des preuves partielles dans l'auto-session — base `801177cb209ab39a4fa0dfbdef3301292c7e6163`
18. Lot auto-session — réponses natives et compteurs de trace — base `cc70f130b4eabc421fee11b7a9a610416d40ea8a`
19. Lot réception native — qualification locale après arrêt — base `2db69f0e750b3f941e921f07614c5c91d32d63f5`
20. Lot périphériques — conservation des preuves d'ouverture et de réception — base `634eebc54beda778cfc628c0d13c4c47f708d626`
21. Lot Mode 4 — conservation du mot en cours — base `54dbeb70c7726771de1c1d8b8abcd5d0cdd109bb`
22. Lot analyse ROM hors ligne — fenêtre Intel HEX — base `73948588eceba897d7ca0977bd57f16f6e28ef33`
23. Lot XF1/XF3 — indépendance de la reconnaissance et des champs — base `ac2207c9b24c220512fde219aed28422323a3e2d`
24. Lot checksums — conservation des champs indépendants — base `09c785b2a6e8931058d2f605f8c310becb66a790`
25. Lot DTC — qualification indépendante des groupes — base `4e70f1af97fd582fc2617149a6a948b95636302a`
26. Lot regroupé — réponses natives positives après arrêt et tables XF1/XF3 — base `30ec8c0ccfc37f550258b2974887e9d117738377`
27. Lot regroupé — observations 80/7D et qualification DTC indépendante — base `ad69fc6d83833a9dcacb26f89a00e3ab44cb98c1`
28. Lot regroupé — cycles 2J/3 et preuves négatives après arrêt — base `daa17b98bdf40412dd0f8bf304eb8ea0ed786f54`
29. Lot regroupé — ports série explicites et résultats partiels Windows — base `db87a303ce7fd91a582746ec526e6c12a7254100`
30. Lot regroupé — présence RPM et annulation des actionneurs — base `6f15b8547644c0b12559c0cc664de8ea7b2bc0b1`
31. Lot regroupé — limites de couverture ROM et observations de démarrage — base `e8b21effc6b9173d5e6dd1e705b3a4156969d365`
32. Lot regroupé — SAVE 81 et rotation des mesures 2J — base `abb3e13711c16acb67944d86892edbfe732fa7fc`
33. Lot regroupé — blocs ROM 2J et conservation des réponses périphériques — base `72511585f171b59caa524a374167f4aad949ba5e`
34. Lot regroupé — série d'injection et champs documentaires XF1 — base `068dc7f29d2b5374d959f878dc65eb0be998f00f`
35. Lot regroupé — statut natif indépendant et préfixes DOS valides — base `0423e433918560555f8928c66af3b80794fda035`
36. Lot regroupé — stockage réel D1/D2 et identité du port de récupération — base `e650e64edf5e9cec6734dac8d5664058d3a01ef4`
37. Lot regroupé — conservation du refus ECU et durée de réponse dans les deux transports — base `aab670dd502738637a4ea58a64f6c32002ae267c`
38. Lot regroupé — fragmentation des mots Mode 4 et compatibilité programme effective — base `2b64afa04063dc038c0d314de1641215857382d2`
39. Recherche checksums historiques — reprise du 3 décembre 2026 — base `f7dbfacccc82c8f9d1a3f7e528cd0ccfd4f8fbda`
40. Lot regroupé — conservation des champs documentaires non ASCII — base `867c5dbbd7bb50575398cdd8ef55ffb49bbf7559`
41. Lot regroupé — couverture utile des reconnaisseurs ROM — base `e9bbe37fe7bad20d72c7d8e99b15099e120a40be`
42. Lot regroupé — conservation des réponses périphériques sans nouvelle transmission — base `ca20215c7dcfb533b2e514f8798b8ca4c107588c`
43. Lot regroupé — fragmentation des confirmations Mode 4 — base `823cac58d2a5cfd33e49c4de33946d6f2e1dbaa3`
44. Lot regroupé — découverte COM et noms réellement représentables — base `9622347a2838695a705f4b6677641f0b23b88a79`
45. Lot regroupé — indépendance des bits DTC dans un layout qualifié — base `f86295cb0e6f1d670e4b7beabe1b9ec977b8cae1`
46. Lot regroupé — conservation de la réponse brute générique et attribution des refus — base `042e44b2f350101093ee2bea6d50576b5b0efe56`
47. Lot regroupé — fragmentation des diagnostics normaux et séparation des états historiques — base `d8175cb2b7d65d5111a73d97c482cff5e300c1a5`
48. Lot regroupé — continuité du journal brut des sessions natives — base `c8d67a3a2c127aa4307617d63afce66bd350db5f`
49. Lot regroupé — couverture CRC et représentations documentaires — base `3fed252c70c40a878df3f26c095b2777677bd99a`
50. Lot regroupé — isolation des contradictions de bits DTC — base `fac51a1aa1e5c03b83addba48683523b7559c154`
51. Lot regroupé — conservation du journal des connexions échouées — base `4c0a12ec54d69fa832a709b1a53aad5cada3a996`
52. Lot regroupé — lecture des métadonnées Windows sans plafond intermédiaire — base `b31cc563e05b975c56d9105f5c78ee9af2da2751`
53. Lot regroupé — indépendance de la couverture ROM et des preuves de checksum — base `70a61e8269b41b0c8e4fd61e82bc8dccc097667f`
54. Lot regroupé — séparation et calcul des sommes EEPROM historiques — base `59ace1a82c83ab549c61b3b53edddf31fce0c344`
55. Q11 — distinction des fenêtres ROM 1.3 et quatrième image externe — base `80fb08e9883acb6c373a7103e1f6fde9c4435e0e`
56. Compilation autorisée — correction du run 47082771525
57. Relance de compilation autorisée — run 47083801661

## Registre des nouvelles interventions

| ID | Sujet et preuves | État | Reprise |
|---|---|---|---|
| DLL-20261204-001 | DTC historiques, `fault_states.c` : circuit 0 inconnu, trois champs du profil ; [détail](CORRECTION_DTC_PROFIL_PARTIEL_20261204.md), tests dans `fault_states_selftest.c` | Sources corrigées ; contrôle statique ; tests écrits non exécutés | Ne pas refaire la correction sauf preuve de régression. Exécuter les tests après autorisation de compilation. |
| DLL-20261204-002 | Couverture de tous les exports et dépendances ; audit 47100782365 | Ouvert ; inventaire disponible, démonstration exhaustive non établie | Examiner les conditions une par une, inclure les effets indirects ; consigner les preuves de chaque correction et de chaque protection conservée. |
| DLL-20261204-003 | Q11 ROM 1.2/1.3/1.6 ; historique des hypothèses et calculs dans le journal | Ouvert ; aucun nouvel algorithme ROM historique démontré dans le dernier lot Q11 | Poursuivre les hypothèses non traitées et l'analyse des routines, sans répéter les sommes des fenêtres déjà testées. Ne pas confondre EEPROM et ROM. |
| DLL-20261204-004 | Compatibilité ABI et comportement avec la branche active de Manager | Ouvert ; contrôle complet de la dernière révision non réalisé ici | Comparaison effective des contrats et consommateurs ; ne pas modifier Manager dans ce chantier. |
| DLL-20261204-005 | Validation x86/x64, non-régression et matériel | En attente des conditions et autorisations | Aucun run ni compilation déclenché par cette intervention. |

Les points ouverts ne constituent pas une liste limitative : toute condition, tout export et toute dépendance restent dans le périmètre de l'ordre. Ne jamais classer une restriction comme acceptable sans preuve. Aucun changement de programme, affichage, workflow ou binaire dans ce lot.

### DLL-20261204-006 — observations des lectures historiques 80/7D

- Base : `fe174b30f4079dd95222641bb46652180a44e767`. Les deux consignes et le registre ont été relus. La correction DTC-001 n'est pas reprise.
- Défaut : `auto_connect.c`, ancienne fonction `mems_manager_auto_read_legacy` (lignes 542–554) ne renseignait aucun compteur de réception individuel, contrairement à `mems_manager_auto_read_legacy_partial`. Ainsi des trames cohérentes, y compris celles d'une paire dont l'autre trame échoue, étaient absentes des observations 80/7D pour la voie historique. L'exclusion était explicitement inscrite dans le contrat de l'ancien compteur ; elle est supprimée en conservant la sortie historique atomique.
- Correction : chemin d'acquisition commun `read_legacy_pair`, une seule paire sur le fil, comptage indépendant des trames et du statut de l'appel, sans profil ni restriction par firmware. Le 7D non demandé n'est pas compté. Le résultat historique `mems_data` exige toujours les deux structures complètes car il ne comporte aucun indicateur de présence ; les lectures brutes/partielles restent indépendantes de cette condition. La projection utilise la même fonction `project_frames` via `mems_manager_rosco_read_partial` que l'ancien décodeur. Aucun nouvel export, changement ABI, commande ou adresse. Le cache des lectures individuelles reste distinct.
- Fichiers : `auto_connect.c`, `auto_connect.h`, `auto_connect_selftest.c`, ce registre. Contrôle statique : ancres de remplacement uniques, comparaison des deux chemins sources et des contrats, arithmétique des nouveaux compteurs relue ; tests ajoutés pour ROSCO et K-Line 1.9, paire courte, 7D absent, 80 absent, annulation et succès après annulation. Aucun test compilé ni exécuté, aucune validation matérielle. Aucun run demandé ou workflow modifié.
- Reprise : contrôle exhaustif des autres exports et dépendances (DLL-20261204-002), compatibilité effective et Q11 encore ouverts. Ne pas répéter ce lot sans régression ou preuve nouvelle.

### DLL-20261204-007 — séparation observation réelle / restitution de l'appel

- Base : `d916c73b5f28dbf9f2ef620c3e9bc5605566f62d`. Deux consignes et registre relus ; lot 006 conservé. Défaut distinct : `finish_operation` ne renseignait `observed` que si l'appel public réussissait (ligne 387), alors que `record_read` (ligne 511) reconnaissait une réponse positive indépendamment du statut. Une première réponse valide pouvait donc rester absente des observations cumulées de session malgré sa présence dans le compteur individuel. Une réponse 2J 21/19 était en outre classée uniquement selon le point d'entrée choisi, alors que `mems_manager_mems2j_read_faults` et la lecture 21/19 utilisent exactement le même `read_id`.
- Correction : `record_read` enrichit les observations cumulées lorsqu'une réponse brute qualifiée est reconnue, y compris capacité insuffisante, annulation, délai natif ou paire historique incomplète. Les statuts, compteurs, sorties atomiques et `last_success` ne sont pas promus en succès. Sur 2J seulement, la réponse 21/19 renseigne les deux catégories de lecture ; MEMS3 garde son service DTC distinct 18/58. Aucun décodage inventé ni autorisation de commande, aucune nouvelle requête, aucun changement de structure, signature, DEF ou ordinal.
- Fichiers : `auto_connect.c`, `auto_connect.h`, `auto_connect_selftest.c`, ce registre. Contrôle statique : appels à `record_read` et provenance de leurs booléens examinés ; tests ajoutés sur sessions neuves ROSCO, 1.9, 2J, 3, refus sans observation, capacité insuffisante, annulation avec réponse conservée, et distinction des deux services DTC. Tests non compilés/non exécutés ; pas de validation matérielle. Aucun workflow modifié ni run demandé.
- Reprise : contrôle exhaustif DLL-20261204-002, compatibilité effective et Q11 ouverts. Ne pas répéter 006/007 sauf preuve nouvelle.

### DLL-20261204-008 — cycle automatique 2J incomplet par rapport au programme actuel

- Base DLL : `ac7df1e1d3011a1a1fd5f3bd8869531b24d65af9`. Les deux consignes et le registre ont été relus. Source programme consultée : `mems2jprotocol.h` blob `124052842c830af6078e063bd1a6a2f2f66feff2` (branche active, tête observée `8680f7325e6ab4826da7ee353c5b49e05b15fecb`), fonctions `pollPlan`, `scheduledPollCount`, `PollCoverage` et boucle de lecture. La DLL utilisait encore le plan Session 205 (7 requêtes, 11 IDs supplémentaires) : 12 IDs ajoutés dans le programme, dont 04/0E/14/15/16/17/18/20/24/32/33/35, n'étaient jamais atteints par son cycle automatique. La lecture directe de chaque ID était déjà indépendante.
- Correction : 23 IDs supplémentaires, deux slots tournants, huit requêtes ordinaires. En absence de réponse positive ou refus terminal, parcourir les IDs documentés restants, une fois chacun, sans duplicata, jusqu'à preuve de communication ou arrêt. Aucun filtre de firmware ni blacklist. Rotation avancée uniquement après transmission complète des slots ordinaires, comme avant ; aucune lecture RAM ajoutée. Contrat bool historique conservé (au moins un appel de lecture réussi, session ouverte, pas d'annulation) ; un refus arrête seulement le parcours de secours, ne constitue pas un succès de lecture. Les réponses valides tardives restent transmises aux callbacks sans modifier le statut historique. Différence de longueur du cycle assumée pour aligner la couverture automatique avec le programme actuel ; signatures, structures publiques et ordinaux inchangés.
- Tests préparés : contrôle de la liste indépendante des 34 IDs (12 cycles, 96 requêtes), refus sur huit slots, absence de réponse sur 34 IDs, réponse du dernier ID, absence de doublons, conservation des tests d'arrêt/expiration et de rotation. Contrôle statique : liste comparée au programme ; bornes du tableau (2+9+23=34), slots, progression et conditions vérifiées. Pas de compilation ni exécution de tests, pas de validation matérielle. Aucun workflow ni fichier Manager modifié.
- Autres écarts repérés, non corrigés ici : table DTC de la DLL (ancienne ABI de 44 entrées et table documentaire de 39) face aux 81 correspondances du programme, dont certaines ne sont pas certifiées ; nécessité de préserver les structures existantes. Reprise dans DLL-20261204-004 et audit exhaustif 002. Ne pas répéter 008 sans preuve nouvelle.

### DLL-20261204-009 — décodeur commun DTC MEMS 2J à jour sans condition de firmware

- Base DLL `105ba69f4620446099ff3b86973d91dc80ca566a`. Deux consignes et registre relus. Table `faultBitLabels` de `mems2jprotocol.h` blob `124052842c830af6078e063bd1a6a2f2f66feff2`, inventaire DTC_INTEGRES.md et rapports 53–59 (branche programme, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3) comparés aux deux décodeurs DLL historiques (44 entrées MPI et 39 symboles XF3). Le premier exige un profil MPI pour interpréter et ne considère complet qu'à 29 octets ; le second dépend d'une référence connue. La réponse commune documentée sur neuf ROM est de 28 octets. L'ancien ABI ne peut être agrandi sans casser ses consommateurs.
- Correction additive : `mems_manager_mems2j_decode_common_faults`, ordinal 256, 81 couples uniques offset/masque et libellés UTF-8 du programme, sans paramètre firmware. 74 correspondances documentaires communes, deux VIS/VVT dépendantes des variantes (rapport 54 : sept ROM), cinq candidates non certifiées (23/02,25/02 et trois à 28). Classement documentaire, pas des défauts physiques certifiés. Les bits de commande sont des indications accumulées, non preuve de défaut instantané. Le nouveau décodeur sépare présence, état brut, qualification et masque non attribué ; 2..255 octets, conservation intégrale des octets, aucune valeur absente présentée comme zéro confirmé. Les sept correspondances non communes restent dans les bits non attribués. Aucun accès ECU ou lecture RAM. Deux anciens décodeurs, structures et ordinaux préservés, pas de modification de leur comportement.
- Contrôles statiques : extraction des 81 couples du blob applicatif, unicité, vérification des niveaux documentaires, capacité des libellés, ajout des contrôles DEF/ABI x86/x64 et des tests sur 254 longueurs et 2024 bits isolés, invalidité et conservation des sorties. CMake compile déjà fault_states.c et son selftest : pas de nouvelle unité. 253 exports actifs dans les sources, non 253 fonctions validées. Aucun test compilé ni exécuté, aucun run ni modification de workflow ou programme. L'intégration par le programme reste distincte et non autorisée ; couverture complète et attribution physique restent à démontrer. Reprendre 002/003/004 sans répéter 009.

### DLL-20261204-010 — mesures MEMS 2J actuelles et conservation des réponses non décodées

- Base DLL `d2d35bf3c840a579a43eae1dad0185c296c18f44`. Deux consignes et registre relus. Comparaison de `protocol_catalogue.c/.h` avec `mems2jprotocol.h` blob 124052842c830af6078e063bd1a6a2f2f66feff2 et `mems3protocol.h` blob 0e34f6d94f2ea00281b380a639a1e82f1ee6e702. MEMS3 conserve les mêmes conversions que le programme. L'ancien décodeur 2J (six métriques maximum) ne traite pas les 10 températures du bloc 00, le bloc 06, les nouveaux champs 04/14/15/16/18/20/24/35, les mesures signées/complémentaires et les nouveaux layouts 0B/0C/3A. Le papillon est inversé par rapport au programme actuel, batterie ancienne prise à l'offset 4, injection et charge anciennes lues par octets au lieu des mots établis. Modifier le sens des IDs historiques ou agrandir leur structure changerait leur contrat.
- Ajout ordinal 257 `mems2j_decode_measurement_full` : projection de tous les champs numériques du switch applicatif 2J (y compris les alias raw/mV), sans firmware ni condition d'identité ; raw intégral pour chaque réponse positive valide 2..255, y compris ID inconnu ou aucun champ complet. Chaque métrique porte clé, unité ASCII, position/largeur/masque, valeur et brut. Respect des longueurs qualifiant les layouts 0B/0C/3A, des mots signés, du sens papillon, des 11 demandes de sortie, du bit historique de synchronisation ; les charges négatives restent brutes. Capacité 16, maximum démontré 14 (0C à 30 octets). Aucun accès ECU, nouvelle requête ou adresse. Les anciens exports et structures restent inchangés ; les consommateurs doivent sélectionner le nouveau contrat pour les mesures corrigées. Le décodeur historique reste un écart de compatibilité comportementale à traiter lors de l'intégration autorisée, pas une correction de ses anciennes valeurs.
- Tests préparés : toutes les longueurs et 256 IDs avec allocations exactes, bornes de chaque champ, brut original, absence de doublons de clé, sorties inchangées en cas de réponse invalide, valeurs de référence, layouts 0B/0C et états partiels. Contrôle statique : lecture croisée des deux switchs, maximum de métriques, dimensions de clés/unités, ordinal ajouté, contrôles ABI/DEF mis à jour. 254 exports actifs, non 254 fonctions validées. Aucun test compilé ni exécuté, aucun workflow, programme ou affichage modifié. Reprise 002/003/004, vérification des autres chemins et intégration distincte.

### DLL-20261204-011 — correction du décodeur compact existant, sans ajout d'export

- Base `d5b474ea3c62541c4b3dd00aec90d5277b211abe`. Deux consignes et registre relus ; reprise 004 et 010 car le décodeur compact reste le chemin de `mems_manager_mems2j_read_measurement` et du dispatcher auto. Sources programme : mems2jprotocol.h blob 124052842c830af6078e063bd1a6a2f2f66feff2. Les erreurs de polarité, offset et largeur demeuraient dans l'ancien export malgré l'ajout du décodeur complet. Correction à la source dans `mems2j_decode_measurement_impl`, sans modifier les signatures ni la structure de six métriques.
- 00 et 06 : restitution des champs principaux déjà représentables ; 01/02/03/07/08/09/0A/12 : mots signés conformes à l'application ; 0F : papillon fermé = bit 0 à zéro ; 10 : tension utilisée à l'offset 2, indépendante de la mesure acquise à 4 ; 0B : deux mots de charge, 0C : quatre slots de durée sur 32 bits à partir de 4. Une partie d'un mot n'est plus présentée comme une mesure indépendante. Les IDs de champ restent identiques. Les valeurs RAW 0B/0C sont intentionnellement corrigées pour correspondre aux vrais mots, pas aux octets erronés de l'ancien décodeur. Les champs non représentables dans l'ancienne ABI et les sens historiques 3A restent distincts : utiliser le décodeur complet 010 pour les corrections 3A et l'ensemble des mesures. Pas de modification MEMS3, pas de nouveau filtre de firmware ni commande ECU.
- Vérification statique des chemins natif et auto, bornes de chaque champ, positions et conversions comparées au programme. Tests adaptés aux mots effectivement complets, ajout des trames partielles et contrôles polarité/tension/signe ; pas d'affaiblissement des contrôles de bornes. Aucun nouveau nom ni ordinal. Aucun run, compilation ou test exécuté. Couverture exhaustive et validation matérielle restent ouvertes ; ne pas répéter 011 sans nouvelle preuve.

### DLL-20261204-012 — suppression des anciennes interprétations 3A et extension du chemin compact

- Base `c05d5040867967b4640b32c88cad6dbe2b38a523`. Deux consignes et registre relus ; suite de 011 sur l'écart 3A explicitement laissé ouvert. Source applicative `mems2jprotocol.h` blob 124052842c830af6078e063bd1a6a2f2f66feff2. Le bloc 3A est une correction d'avance, de consigne ralenti et d'adaptation injection, pas la consigne absolue de ralenti. L'ancien décodeur émettait deux libellés et des valeurs non signées non conformes.
- Correction : 3A renvoie les quatre champs signés établis (deuxième adaptation seulement dans le layout 10 octets). Nouveaux IDs 33–54 ajoutés à l'enum, anciens 1–32 conservés sans renumérotation. 27/28 ne sont plus émis comme interprétations erronées de 3A. Aucun export, signature, structure ni ordinal modifié. Extension cohérente du chemin compact : cinq températures 00, ambiante 04, carburant 05 brut et converti, MAP acquis 06, troisième bobine et deux slots injection supplémentaires sur layouts 21/30, tension acquise 10, synchronisation et positions 11, 14/15/16/18/20/24/35. Les six places de l'ancienne ABI couvrent ces projections ; les onze demandes individuelles 15 et les autres champs qui dépassent ce contrat restent intégralement disponibles via 010. Le champ 15 compact est le mot des demandes et non une preuve d'état physique. Aucun firmware exigé, aucune nouvelle commande.
- Contrôle statique : bornes indépendantes, conservation de l'ordre relatif des champs existants, IDs ajoutés sans collision, maximum six métriques sur 0C à 30 octets ; tests adaptés pour toutes longueurs, positions, nouveaux layouts et valeurs signées 3A, brut 32 bits maximal et état 18. Aucun test compilé ni exécuté, aucun run ni changement programme. Compatibilité des consommateurs avec nouveaux IDs et validation matérielle restent à vérifier lors de l'intégration distincte ; audit 002/003/004 ouvert.

### DLL-20261204-013 — débridage du décodeur DTC compact existant

- Base `42c5f662ae03abda791a966424b2fef2e23c1774`. Consignes et suivi relus. Reprise 009/004 : le décodeur existant `mems_manager_mems2j_decode_fault_states` exigeait encore `confirmed_mpi` pour remplir les 44 entrées, même pour les bits communs établis. La nouvelle API 009 ne corrigeait pas les consommateurs de cet export. Sources comparées : `mems2jprotocol.h` blob 124052842c830af6078e063bd1a6a2f2f66feff2, `SUIVI_MEMS2J/DTC_INTEGRES.md` et rapport 59 sur la branche programme. Le bit 12/04 liquide est établi dans les neuf ROM ; 23/02 et 25/02 restent d'attribution non certifiée ; trois candidats à 28 sont hors du layout documenté. La longueur commune est 28, non 29.
- Correction à la source, aucun nouvel export : même ordre des 44 positions, mêmes signatures et structures ; décodage commun et disponibilité des bits indépendants de confirmed_mpi, lequel reste un indicateur de confirmation fourni par le client et non une condition de lecture. 39 positions documentaires et cinq candidates ambiguës ; les cinq conservent leur offset/masque, présence, état brut et bit non attribué ; ne pas inventer d'attribution. 12/04 correspond au liquide. complete à partir de 28 octets, sans prétendre que le 29e est présent ni qu'un firmware inconnu a un layout garanti. L'ensemble des 81 libellés, dont les anciens libellés candidats, reste dans l'API 009. Aucun accès ECU, autre protocole ou changement de programme.
- Contrôle statique : 44 positions uniques, 39 non ambiguës, cinq ambiguës, masques calculés comparés aux tests ; tests préparés sur 254 longueurs, huit bits et les deux états de confirmation, comparaison de toutes les sorties hors indicateur de confirmation. Aucun test compilé ni exécuté. Changements de sémantique du champ complete et du nombre d'entrées avec profil inconnu documentés ; validation des consommateurs non faite. Aucun run ou workflow modifié. Audit global 002/003/004 ouvert ; ne pas refaire 013 sans preuve nouvelle.

### DLL-20261204-014 — DTC étendus 1.3/1.6 Turbo/1.9

- Base `9404e7d2004fa558327d77449ec309ad2d66e2a6`. Deux consignes et registre consultés. Vérification du lot 013 : branche, parent, quatre fichiers, 44 entrées et masques relus ; pas de run constaté. Écart de couverture : l'API cataloguée NA ne projetait pas les significations étendues des autres générations. Sources applicatives `memsextendeddtc.h` 88a72f9ed69e2a6cae1e090bcadeaff292548faf, `mems19_field_facts.h` c6381f9f483f6b13d75c8cc47c9730b502dc44a3, `memsextendeddtc_presentation.h` da57e5244648d1742e1add923996cfc6819c52f1, libellés FR étendus et session224.
- Ajout ordinal 258 `mems_manager_rosco_decode_extended_dtc` : mêmes structures de preuve brute ; DTC0 conduit pression, DTC2 alimentation papillon/entrée analogique et sorties BD/AD, DTC3 synchronisation, DTC4 circuits 34/29, DTC5 injection AA/AB, compartiment moteur, HDC et régulateur, constantes documentées. 14 nouveaux IDs de circuits, anciens inchangés. BD/AD restent des noms de sortie sans attribution physique inventée ; indicateurs techniques non confirmés restent bruts. Un FF contradictoire ne prouve pas tous les défauts. La référence optionnelle qualifie les significations seulement, jamais la réception ni la conservation ; trames indépendantes, courtes/longues. L'ancienne API NA et les règles exactes restent distinctes, intégration non autorisée.
- Contrôles statiques : masques et listes comparés aux sources, tests écrits de 256 octets par plusieurs variantes et 255 longueurs, contrôle ABI/DEF mis à jour. 255 exports dans les sources, non 255 fonctions validées. Aucun test compilé ni exécuté, aucun run ni modification programme. Audit exhaustif et validation matérielle restent ouverts.
