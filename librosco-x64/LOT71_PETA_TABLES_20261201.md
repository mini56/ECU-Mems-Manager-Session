# Lot 71 — tables XF1/XF3 hors ligne
Base ef8dd331384f012dc466ef5f2b199e4f1fc3237c. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Sources lues : OCLIP000.xf1 (1.6 NA), TBP7F015.xf3 (1.9), ksjbp005.xf3 (2J), dzrtp006.xf1 (3 EU3), kl43p001.xf3 (3 EU4). Le 2J peut omettre l'en-tête FLAG INDEX : les groupes flag_byte à deux champs terminent VOLATILE STORAGE. XF1 groupes en commentaires, emplacements %; XF3 groupes à deux champs, emplacements NULL. Les énumérations entre parenthèses peuvent contenir des virgules. Les champs sont des descriptions, non des commandes ou autorisations ECU.

5 exports @192–196 :
- mems_manager_peta_next_record
- mems_manager_peta_find_symbol
- mems_manager_peta_scalar_fields
- mems_manager_peta_map_fields
- mems_manager_peta_flag_fields

Parcours et recherche exacte des symboles; extraction des constantes et du stockage volatile, des cartes (tokens dans l'ordre original), et des descriptions d'états (position dans groupe, pas numéro de bit présumé). Les adresses, types, unités, coefficients sont conservés textuellement. Les lignes non reconnues ou non compatibles avec les limites des structures restent consultables dans le fichier original via les offsets des lignes reconnues. Pas de décodage numérique, pas de calcul de checksum constructeur. Les variables rom_chk_code_sum, rom_chk_tune_sum et états associés relevés dans dzrtp006.xf1 sont des pistes, pas des preuves d'algorithme.

Contrôle source : 188 anciens noms/ordinaux identiques, 193 noms uniques, déclarations/définitions et gardes correspondantes, CMake et test ajoutés. Tests C écrits mais non exécutés; couverture de toutes les variantes XF1/XF3 non démontrée. Pas de compilation Windows ni essai ECU. Aucun changement du logiciel principal, setup ou workflow. Commit [skip ci].
