# SESSION 258 — fonctions manquantes ROSCO
Référence réelle : mini56/ROSCO c7f5285060c68f9bd9b5d86f9b0b6136a6627b13, src/librosco.dll 63161 octets, SHA256 8c3087e2ce0c453eb250caff6a2ace1928563d593584dabb255a107bf8195911, 45 exports. Copie d'audit identique (blob 2b334adfd63d3eb606195ad2ac806ffe6fbd4748) dans tools/dll_audit_20261129/reference, non livrée. Le contrat 43 noms provient du .def ROSCO 3 et non d'un autre PE vérifié. Run 257 46251011567 job 141309015323 terminé succès. Commandes extraites automatiquement du désassemblage de chaque fonction puis comparées aux valeurs implémentées.
| Fonction | Commande confirmée |
|---|---|
| mems_Boost_Valve_Off | 0xB |
| mems_Boost_Valve_On | 0x1B |
| mems_CloseIAC | 0xFE |
| mems_Fan1_Off | 0xD |
| mems_Fan1_On | 0x1D |
| mems_Fan2_Off | 0xE |
| mems_Fan2_On | 0x1E |
| mems_O2Heater_Off | 0x9 |
| mems_O2Heater_On | 0x19 |
| mems_OpenIAC | 0xFD |
| mems_Purge_Valve_Off | 0x8 |
| mems_Purge_Valve_On | 0x18 |
| mems_fuel_trim_minus | 0x7A |
| mems_fuel_trim_plus | 0x79 |
| mems_idle_decay_minus | 0x8A |
| mems_idle_decay_plus | 0x89 |
| mems_idle_speed_minus | 0x92 |
| mems_idle_speed_plus | 0x91 |
| mems_ignition_advance_minus | 0x94 |
| mems_ignition_advance_plus | 0x93 |
| mems_Save | 0x81 |
| mems_reset_ADJ | 0xFA |
| mems_reset_EMI | 0xF |
| mems_reset_ECU_rosco45 | 0xAF |
temperature_value_to_degrees_f : x86 soustrait 55, tronque à uint8, multiplie par double 1.8 (adresse 6EC872D0) et ajoute float 32 (6EC872D8), tronque vers zéro. La nouvelle implémentation ne reproduit pas le débordement sous 55, retourne int16 signé. 
Les 20 fonctions avec réponse nommée en x86 lisent l'octet dans une variable locale ; les headers documentent un pointeur résultat. La nouvelle version renseigne le pointeur facultatif, uniquement si échange réussi, sans changer les octets sur le fil. Les fonctions save/reset de l'ancien binaire peuvent retourner un succès malgré un échec : non reproduit. Pas de preuve universelle des statuts ni effets selon firmware.
Conflit critique : mems_reset_ECU du binaire 45 envoie AF, celui du binaire historique 22 envoie FA. Ne pas écraser le comportement existant ; mems_reset_ECU_rosco45 est l'entrée explicite AF, aucune activation applicative. mems_reset_ADJ du 45 = FA, mems_reset_EMI = 0F. Les alias mems_save et mems_reset_emi portent les comportements respectifs 81 et 0F. Le contrat 43 expose aussi reset_adjustments : le nom historique 0F reste conservé, il ne faut pas prétendre que son effet est universel. 
54 exports attendus, conservation des 27 et de leurs ordinaux, couverture nominale 45/45 et 43/43, plus test fonctionnel simulé individuel. Pas de déplacement physique, pas de nouvelle intégration automatique dans l'interface. La lecture des trames courtes et sa consommation par l'application restent non résolues à ce stade. Le comportement de toutes les fonctions communes du 45 (mapping, timing, init, reset) n'est pas encore démontré intégralement. Aucun Setup ou publication.
