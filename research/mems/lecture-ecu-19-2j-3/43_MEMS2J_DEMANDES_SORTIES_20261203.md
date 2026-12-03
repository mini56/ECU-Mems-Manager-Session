# MEMS 2J — 61/15 et recherches sur les commandes actives

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Source applicative c2371d82ea2d3e1f241c6d25d68c24f3ede3e477. Inspection des neuf ASM et sept XF3, sans commande matérielle ni compilation.

## Mot de demandes de sorties

Les neuf tables 21/15 désignent un mot de deux octets. Chaque routine construit les onze mêmes masques par BTST du drapeau source, ORI du masque si actif, ANDI du complément sinon. Les sept XF3 donnent les mêmes noms aux onze drapeaux; les deux KSJ3 sans XF3 ont des chemins homologues (mêmes bits source, décalage d'adresses cohérent avec KSJBP). Les adresses suivantes sont des preuves de recherche et ne sont pas utilisées pour autoriser ou limiter le décodage 61/15.

| ROM | Adresse du mot | Première ORI | Dernière ORI |
|---|---|---|---|
| ADJMP002 | 037A | 10D1D6 | 10D2C6 |
| ADJMP003 | 0384 | 10D2DE | 10D3CE |
| KMJ7P003 | 0422 | 10E54E | 10E63E |
| KMJ7V001 | 0420 | 10D9DE | 10DACE |
| KSJBI009 | 03D8 | 10D390 | 10D480 |
| KSJBP005 | 0384 | 10D36A | 10D45A |
| KSJBP007 | 0384 | 10D390 | 10D480 |
| KSJ3P008 | 0392 | 10D758 | 10D848 |
| KSJ3P010 | 0392 | 10D78C | 10D87C |

| Masque | Symbole XF3 |
|---|---|
| 0001 | do_extended_pwdn_req |
| 0002 | do_fuel_pump_request |
| 0004 | do_mi_lamp_request |
| 0008 | do_air_con_req |
| 0010 | do_radiator_fan_req |
| 0020 | do_auxiliary_fan_req |
| 0040 | do_oxy_heater_1_req |
| 0080 | do_vis_valve_1_req |
| 0100 | do_vis_valve_2_req |
| 0200 | do_eng_bay_fan_req |
| 0400 | do_cruise_disable |

Décodage indépendant du firmware, y compris d'une réponse partielle dont seul l'octet fort est reçu. Les bits 11–15 restent bruts. Une demande de sortie n'est ni une mesure électrique ni une confirmation de test ou de forçage. Les 11 champs alimentent le catalogue partagé, les pages de données, l'analyse, le journal et les rapports; aucun protocole de commande n'est modifié.

## Commandes actives : première preuve de structure

ADJMP002 sub_10C1CC : dispatch des services 30 et 31, contrôle de masque de session 0378. Service 30 : table de six octets par entrée 1119D6 (B1/B2) et table secondaire 111976. Service 31 : table 1119FA avec sélection du sous-service et appel indirect (10C324–10C37A). Ce sont des preuves d'existence de chemins de commande, pas des preuves du périphérique, de l'effet, des paramètres ou de la procédure d'arrêt sûre. Ne pas les activer à partir de cette seule observation. Les anciennes commandes 1.x ne sont pas transposées.

Tests synthétiques ajoutés (mot complet, octet fort seul, zéro observé, lecture échouée). Non exécutés. Aucun run ni changement DLL.
