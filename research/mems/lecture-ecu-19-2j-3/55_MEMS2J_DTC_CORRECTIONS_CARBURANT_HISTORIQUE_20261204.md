# MEMS 2J — DTC : défauts de régulation lambda mémorisés (lot 55)

04/12/2026. Base e48b9e87cca1362feccd1a9a9ebbcf82a9d9bcac. AGENTS.md relu. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM et sept XF3 examinés. Aucun accès matériel.

## Deux nouvelles correspondances DTC démontrées
Les deux derniers octets de la réponse 61 19 sont les offsets 26 et 27 (lot 53). Les neuf ASM possèdent la même routine : numéro de banc 0 → BSET #4 dans les deux octets ; numéro de banc 1 → BSET #5 dans les deux octets. Les sept XF3 nomment la variable de sélection fb_bank_number (0..1).

| ROM | RAM banc | BSET 4 courant / historique | BSET 5 courant / historique |
|---|---|---|---|
| ADJMP002/003 | 02BC | 107400/107408 | 10741A/107422 |
| KMJ7P003 | 0364 | 108776/10877E | 108790/108798 |
| KMJ7V001 | 0368 | 108958/108960 | 108972/10897A |
| KSJBI009 | 031A | 1075BA/1075C2 | 1075D4/1075DC |
| KSJBP005 | 02C6 | 107594/10759C | 1075AE/1075B6 |
| KSJBP007 | 02C6 | 1075BA/1075C2 | 1075D4/1075DC |
| KSJ3P008 | 02D4 | 107982/10798A | 10799C/1079A4 |
| KSJ3P010 | 02D4 | 1079B6/1079BE | 1079D0/1079D8 |

ADJMP002 : sub_1073F8 appelée à 10733A et 1073D4 dans le diagnostic de limitation de correction ; à 107332/107336, positionnement du défaut lambda et de son journal (04E4/04E7), puis passage de l'automate à l'état 3. XF3 : fb_bank_number ligne 928, fb_clmp_fault_sv[1] ligne 1291 (attente limite haute/basse, confirmation puis défaut présent), fb_o2s_fault lignes 2015–2016, fb_o2s_fault_log lignes 2024–2025. Les autres XF3 donnent fb_bank_number aux lignes 933, 980, 968, 930, 938, 938 respectivement. Les bits 26/10 et 26/20 préexistants sont ainsi corroborés par les ASM, malgré NULL dans la table courte XF3. Le bit historique est indépendant de l'état courant. Aucun code P ni polarité riche/pauvre déduit de ces seuls bits.

Ajout de 27/10 et 27/20, avec la terminologie Correction carburant déjà employée pour les bits courants. Conservation intégrale des anciens libellés, notamment des entrées à l'offset 28 qui restent non démontrées pour les neuf trames de 28 octets. 73 correspondances, dont 70 dans ce layout.

## Second groupe de capteurs
Contrôle des neuf ASM : le bit 2 à 23/25 est positionné par la même routine que le drapeau ms_oil_sensor_fault ; bit 0 par celle du drapeau ms_coolant_sensor_fail ; bit 3 par la routine de secours pression qui positionne pbu_dif_fault_log. Exemple ADJMP002 : 105CE2/105CE8/105CF0, 1060BE/1060C6/1060CE, 10F024/10F030/10F038. XF3 lignes 1867, 1932, 1827. Ces correspondances étaient déjà programmées ; pas de doublons ajoutés. Le bit 24/02 de synchronisation historique a des BSET dans les neuf ASM (ADJMP002 1014B2/1014BE et homologues). Aucun BSET direct du bit 1 de 23/25 n'a été retrouvé dans cette recherche ciblée ; l'attribution air admission n'est donc pas certifiée et reste à approfondir. Ne pas supprimer un libellé existant sans autorisation. L'attribution précise des étages de commande et les autres bits non documentés restent ouverts.

## Périmètre et contrôles
Deux fichiers applicatif/test et ce rapport. Aucun filtrage d'identité ni lecture RAM ajoutés. Les deux nouvelles correspondances passent par decodeFaults et le flux de défauts existant. Tests préparés : historique seul, courant + historique, deux bancs, absence d'octet et bit voisin non attribué. Tests non exécutés. Aucun changement de DLL, workflow, disposition ou autre génération. Traductions, consommateurs des rapports, non-régression globale et validation matérielle non certifiés. Aucun run demandé.
