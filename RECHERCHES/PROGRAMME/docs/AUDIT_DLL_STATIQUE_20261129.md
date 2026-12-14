# Audit statique DLL — 29 novembre 2026
Référence initiale d09459fce3aff2e1e74ec68d50f8a13bdae3a93a (253). Tête lors de l'enregistrement 686e92333a5439e015491b54b5897db4069e9edc. Une modification parallèle 254 (686e92333a5439e015491b54b5897db4069e9edc) a corrigé D03/D04 dans setup.c. Vérification directe du nouveau contenu et des six blobs. Aucun changement de DLL par cet audit, aucun run lancé.
## Résultat
615 lignes d'implémentation, 26 exports et quatre fonctions internes, headers, CMake, ABI selftest, validateur statique, cartographie, enregistreur de traces et appels principaux inspectés. Huit anomalies distinctes de code/contrat démontrées sur 253, plus une anomalie de validation. Six anomalies de code subsistent sur les sources 254, deux corrigées dans les sources mais non revalidées par cet audit. Neuf contrôles structuraux automatisés sur 253 ont confirmé les motifs ci-dessous ; pas de test d'exécution du binaire.
| ID | Source | Preuve et conséquence | État |
|---|---|---|---|
| D01 | protocol.c 114–147 | Lecture fixe 28/32 sans vérifier bytes_in_frame. Une réponse 7D de 14 octets (formats courts prévus par memsextendeddtc.h) est refusée si rien ne suit ; 33 laisse un octet ; 32 avec longueur annoncée différente peut passer. Cause unique. | Ouvert |
| D02 | protocol.c 325–369, 194–224 | K-Line accepte 15 octets, complète par zéro puis décode tous les champs. Une 7D de 15 octets ne contient pas l'octet 22 mais dtc5=0 est retourné. Pas de disponibilité dans mems_data. Relire la trace peut atténuer, pas corriger le contrat. | Ouvert |
| D03 | setup.c 133–136 | Sur 253, mems_is_connected accepte NULL différent de INVALID_HANDLE_VALUE. | Corrigé dans 254 : vérification NULL ajoutée |
| D04 | setup.c 74–131 | Sur 253, l'export mems_openserial écrase le handle précédent à l'appel direct répété. mems_connect évite normalement ce cas. | Corrigé dans 254 : refuse un port déjà ouvert |
| D05 | protocol.c 74–99, 309–323 | Initialisation historique lit le statut F4 mais n'en vérifie pas la valeur, contrairement à K-Line et à la cartographie qui documente 00. Statut non nul suivi d'un D0 valide peut donner true. Qualifier variantes avant correction. | Ouvert |
| D06 | protocol.c 284–307, 388–416 | Pas de validation de cible IAC contre IAC_MAXIMUM=180. Demande de 181 depuis 179 admise ; garde seulement initiale, jusqu'à 300 tentatives. Effet matériel non testé. | Ouvert |
| D07 | protocol.c 7–45 | Quantité uint16_t jusqu'à 65535, retour int16_t : succès de 32768 octets non représentable positivement. Appels usuels plus courts. | Ouvert |
| D08 | protocol.c 101–112, setup.c 42–71 | WAIT_ABANDONED signifie acquisition du mutex ; traité comme échec sans libération. Cas exceptionnel non testé sur matériel. | Ouvert |
| V01 | validate_protocol_guards.py 10–32, .def | Exige exactement 22 exports, alors que .def en a 26. Comparaison directe prouve l'échec du contrôle. README et marqueur historique obsolètes sur ce point. | Ouvert |
## Risques non comptés
Mutex initialement possédé et attente INFINITE, modèle worker unique mais risque autre thread ; absence de délai total par transaction et timeouts d'écriture explicites ; direction IAC fixée au départ sans contrôle de progression ; succès d'échange clear/reset/heartbeat non preuve de l'effet réel (statuts à qualifier par commande/firmware) ; queues K-Line hors structure consommées mais non exportées (trace peut les récupérer) ; dépendance à la trace et échecs d'écriture silencieux ; destructor MEMSInterface sans mems_cleanup (cycle de vie complet à contrôler) ; absence de 7D sur certains anciens modèles à qualifier. Aucun de ces risques n'est ajouté artificiellement au nombre d'erreurs.
## Contrôles positifs
Binaire historique versionné : lecture PE et table d'exports, 49 672 octets, machine 014C, PE32, 22 noms. Tous conservés au .def natif ; quatre ajouts K-Line. Déclarations mems_data, frame80, frame7d et version identiques entre headers ; mems_info Windows deux HANDLE. Vérification des échos ; refus de lectures incomplètes pour la taille demandée. ABI selftest vérifie tailles, offsets, version, quelques entrées invalides et constantes. Run 253 46247608307 vert, compilation x64 et tests intégrés, sans Setup. Le workflow 253 ne lance pas le validateur obsolète. 
## Limites
Binaire x64 installé non récupéré, pas de désassemblage ni de rapprochement hash. Pas de port COM ni d'ECU réel ; pas de test d'exécution sur trames simulées à travers le binaire natif dans cet audit. Binaire historique inspecté uniquement pour métadonnées/exports. Les 8 anomalies + 1 anomalie de validation sont un minimum statique, pas le total définitif des pannes. 2J/3 et 5AS hors DLL : audit séparé nécessaire. Ne pas extrapoler de firmware, ne pas modifier le protocole sur la seule base de ce rapport.
## Empreintes Git à la tête comparée
- librosco-x64/protocol.c : 55698c74389c7dc9af7ba00d41071c61d72e89bf
- librosco-x64/setup.c : 17a5b3a979cbb3711c0a23dd6dc00b0c17dddba4
- librosco-x64/rosco.h : de4904a4bdfbdbeddf588de3fbe91f24be8013ba
- rosco.h : dd8d88048ce4e879ef728b6bcd72837730bec654
- librosco-x64/validate_protocol_guards.py : 9c01935b11ffa5cd339e107fb073d7592d5e5257
- librosco-x64/mems_manager_x64.def : f5eb61b4caa453df6af5d4f32bcf6ff6465b11c8
Ancien setup.c audité 253 : 2508ec24c83ed051e0eb49dff0d3c4a6d4a92f50.
