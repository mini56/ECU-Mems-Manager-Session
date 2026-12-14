# Lot 65 — erreurs de communication SCI et statut de session 61/18

04/12/2026. Base 25672ead16e786f645442a4988a9e302312c7ab2; AGENTS.md et REGISTRE.md relus. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Ce lot ouvre une nouvelle piste; ne reprend pas les recherches lambda ni les masques 61/19.

## Quatre indicateurs d'erreur interne confirmés dans les neuf ASM

Dans les sept XF3, ma_serial_port_data_lost, ma_serial_port_noisy_error, ma_serial_port_frame_error et ma_interrupt_error désignent respectivement perte de données, bruit de réception, erreur de trame et interruption SCI inattendue. Dans les neuf ASM, même routine : test du bit 6 du registre matériel FFFFFC0D; si positionné, tests des bits 3, 2 et 1 de ce registre, suivis du BSET dans les drapeaux RAM correspondants. Si le bit 6 est absent, branche vers le BSET du drapeau d'interruption inattendue. Les deux KSJ3 sans XF3 ont des instructions homologues et non des adresses déduites par simple décalage. Chaque cellule RAM/bit utilise une numérotation des bits depuis zéro.

| ROM | Perte de données | Bruit | Trame | Interruption inattendue | Adresses BSET dans le même ordre |
|---|---|---|---|---|---|
| ADJMP002 | 0574/5 | 0573/5 | 0577/0 | 0224/0 | 102366,102374,102382,10239A |
| ADJMP003 | 057E/5 | 057D/5 | 0581/0 | 0224/0 | 102366,102374,102382,10239A |
| KMJ7P003 | 0649/5 | 0648/5 | 064C/0 | 02A2/5 | 102A5E,102A6C,102A7A,102A92 |
| KMJ7V001 | 0651/5 | 0650/5 | 0654/0 | 02A5/5 | 102B76,102B84,102B92,102BAA |
| KSJBI009 | 05D8/6 | 05D7/6 | 05DB/2 | 0281/4 | 102368,102376,102384,10239C |
| KSJBP005 | 0584/6 | 0583/6 | 0587/2 | 022F/4 | 102356,102364,102372,10238A |
| KSJBP007 | 0584/6 | 0583/6 | 0587/2 | 022F/4 | 102368,102376,102384,10239C |
| KSJ3P008 | 0598/6 | 0597/6 | 059B/2 | 0238/4 | 102356,102364,102372,10238A |
| KSJ3P010 | 0596/6 | 0595/6 | 0599/2 | 0238/4 | 102368,102376,102384,10239C |

Références symboliques : XF3 ADJMP002 lignes 1769,1895,1836,1728; KMJ7P003 1936,2053,1994,1828; KSJBP007 1778,1913,1819,1740. Ce sont des événements détectés par l'ECU et non des défauts de capteur; durée de mémorisation, effacement et association à un port physique précis non établis. Ne pas les confondre avec les erreurs détectées sur le PC.

## Recherche d'export et lecture complémentaire

Les neuf BIN ont été parcourus dans les limites des tables 21 documentées au lot 63, jusqu'au marqueur FF FF. Cette fois la recherche d'intersection concerne les quatre adresses SCI de chaque ROM, non les adresses lambda. Aucun intervalle de lecture directe RAM (indicateurs hauts 0xC000 nuls) ne couvre l'une de ces quatre adresses. Résultat 0 intersection sur 9 ROM. Cela n'exclut pas une copie indirecte ni une autre table. Ne pas refaire ce contrôle sans nouvel élément.

Le bruit, la perte et la trame se trouvent dans une fenêtre de cinq octets (adresse bruit à adresse trame inclusive), avec positions relatives 0,1,4. L'interruption inattendue est à une adresse distincte. Les plages sont dans les limites RAM démontrées au rapport 38; cinq octets est une longueur différente des cinq fenêtres applicatives existantes et de la fenêtre lambda de quatre octets proposée au lot 64. La lecture 23/63 n'a pas été essayée sur ces drapeaux. Le choix d'une fenêtre distincte pour l'interruption et la fraîcheur des bits doivent être qualifiés avant raccordement; ne pas lancer de requête à adresse inconnue. La lecture commune 21/61 ne doit dépendre ni de ce plan ni de la présence d'une identité.

## Service 61/18 : état de session, pas erreur interne

Le même parcours des neuf BIN confirme que 21/18 copie un octet RAM. Les neuf ASM montrent l'initialisation à zéro, et l'écriture de 1, 2, 3 lors de transitions des drapeaux de session. Dans six XF3, les trois drapeaux sont nommés kp_default_session_status, kp_partial_session_status, kp_total_session_status (ADJMP002 lignes 1866,1852,1740). KMJ7V001 et les deux KSJ3 : mêmes séquences de mise à jour, pas de symboles de session exploités pour ces trois variantes dans ce contrôle.

| ROM | Adresse RAM | Écriture 0 | Première écriture 1 | Première écriture 2 | Première écriture 3 |
|---|---|---|---|---|---|
| ADJMP002 | 050D | 10C596 | 10C696 | 10C64C | 10C626 |
| ADJMP003 | 0517 | 10C69E | 10C79E | 10C754 | 10C72E |
| KMJ7P003 | 05D7 | 10D90E | 10DA0E | 10D9C4 | 10D99E |
| KMJ7V001 | 05E3 | 10E320 | 10E420 | 10E3D6 | 10E3B0 |
| KSJBI009 | 0571 | 10C750 | 10C850 | 10C806 | 10C7E0 |
| KSJBP005 | 051D | 10C72A | 10C82A | 10C7E0 | 10C7BA |
| KSJBP007 | 051D | 10C750 | 10C850 | 10C806 | 10C7E0 |
| KSJ3P008 | 0531 | 10CB32 | 10CC32 | 10CBE8 | 10CBC2 |
| KSJ3P010 | 052F | 10CB4C | 10CC4C | 10CC02 | 10CBDC |

Correspondance documentée : 0 = état initial sans session active dans cette routine, 1 = session par défaut, 2 = accès partiel, 3 = accès total. Ce statut ne prouve pas à lui seul la réussite d'une commande; aucune restriction supplémentaire ne doit en résulter. Les valeurs autres que 0..3 restent à interpréter si reçues. Le code actuel conserve 61/18 sous diagnostic_status_raw; ne pas modifier le libellé existant sans autorisation. La qualification permet de préparer une information lisible sans transformer un niveau d'accès en DTC.

## Autres pistes distinctes recensées, non qualifiées par ASM dans ce lot

Sept XF3 identifient ma_output_buffer_too_small, bit 2 à 05B4,05BC,068A,0692,0618,05C4,05C4 (ordre ADJMP002, ADJMP003, KMJ7P003, KMJ7V001, KSJBI009, KSJBP005, KSJBP007). Ils identifient aussi pd_data_default_warning (données de remplacement au démarrage) et deux mots longs mc_sys_fault_stack. Six XF3 nomment kp_message_contents_error, erreur de structure du message. Les écritures et les conditions réelles d'activation doivent être vérifiées séparément. La recherche directe BSET du bit de tampon dans trois ASM n'a pas trouvé d'écriture; cela ne suffit pas à conclure qu'il est inutilisé.

## Périmètre et suite

Quatre nouveaux indicateurs SCI qualifiés statiquement sur neuf ROM, non intégrés. Une information 61/18 déjà acquise a reçu une interprétation statique, non raccordée. Le compteur 61/19 reste 81; aucune inflation par comptage des événements internes. Suite : examiner les écritures des drapeaux de tampon, de structure et de données par défaut, puis les deux mots de pile de défaut interne, en enregistrant les résultats négatifs. Aucun changement de programme, DLL, affichage, test ou workflow. Aucun envoi ECU, test compilé ni run manuel.
