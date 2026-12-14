# Lot 69 — catalogue firmware hors ligne, 1 décembre 2026

Base DLL 8a3afce2f523ec4fb5c0bdbf61826f0547907ef0. Archive épinglée ef3a6a52844fa535f903e58dc3a177de55db6ac3, manifeste blob 94d82a0aa536ba105865b87da25a9969c9edb21d.

1322 entrées essence du manifeste recoupées avec les chemins et tailles de l'arbre Git; 4 ROM 1.6 Turbo présentes uniquement dans l'arbre ajoutées, 49152 octets chacune, SHA-256 calculé sur contenu base64 décodé (vecteur abc vérifié). Les 1322 empreintes historiques sont reprises du manifeste, non recalculées. 1326 entrées = 177 XF1, 251 XF3, 7 ROM, 104 BIN, 338 HEX, 449 ASM. Exclusion Td5 et L-Series diesel. Les fichiers restent externes; pas de duplication des binaires dans la DLL.

10 nouveaux exports @176–185 :
- mems_manager_injection_profile_count
- mems_manager_injection_profile_at
- mems_manager_dtc_profile_count
- mems_manager_dtc_profile_at
- mems_manager_dtc_find_identity
- mems_manager_firmware_documented_capabilities
- mems_manager_firmware_file_count
- mems_manager_firmware_file_at
- mems_manager_firmware_find_reference
- mems_manager_firmware_find_sha256

296 profils injection, 123 profils DTC NA; 107 identités DTC distinctes, 12 identités ambiguës, jusqu'à 4 correspondances. Recherche exhaustive avec curseur, pas de sélection implicite. Les tables utilisent les mêmes fichiers .inc de référence que les décodeurs existants; les flags décrivent les preuves documentaires, pas une autorisation ECU. T07 reste partiel quant aux capacités matérielles réelles. Les opérations ROM Q04/Q08–Q11 restent ouvertes; aucun checksum constructeur simulé.

Contrôles effectués avant enregistrement : 1326 chemins et tailles concordants, noms et SHA-256 syntaxiquement valides, 172 anciens noms/ordinaux identiques, 182 noms uniques, déclarations et définitions des 10 nouveautés présentes. Contrôles ABI/DEF/PE et CTest actualisés; test C ajouté mais non exécuté dans cette session. Pas de compilation Windows, pas de preuve banc. 182 exports source, 151 dernier binaire compilé historique. Aucun changement Manager, setup, workflow. Commit avec [skip ci].
