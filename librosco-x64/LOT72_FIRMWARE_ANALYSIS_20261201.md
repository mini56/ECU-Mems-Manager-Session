# Lot 72 — analyse hors ligne
Base 1094d6cdcb30fb5777b8639f82126be1943f3b26.

Sept exports @197–203 :
- mems_manager_decode_unsigned
- mems_manager_decode_signed
- mems_manager_scale_value
- mems_manager_intel_hex_decode
- mems_manager_firmware_tune_range
- mems_manager_firmware_next_difference
- mems_manager_firmware_verify_reference

Décodage signé/non signé 1–8 octets, endian explicite; conversion affine explicite; Intel HEX textuel avec validation checksum de ligne, EOF, plages, chevauchements et masque de présence; plage tune documentée; intervalles de différences; vérification taille/SHA256 contre catalogue. Aucun de ces traitements ne démontre une commande ECU ni un checksum constructeur. Les HEX binaires de l'archive restent traités comme octets bruts.

Contrôle statique : 193 noms/ordinaux antérieurs conservés, 200 noms uniques. CMake, garde, ABI et PE adaptés. Tests C ajoutés mais non exécutés. Aucun run CI demandé, aucun changement logiciel principal. Objectif numérique atteint en sources seulement; les six développements partiels et cinq opérations ROM non qualifiées restent ouverts. Aucune affirmation de 200 fonctions validées ou compilées.
