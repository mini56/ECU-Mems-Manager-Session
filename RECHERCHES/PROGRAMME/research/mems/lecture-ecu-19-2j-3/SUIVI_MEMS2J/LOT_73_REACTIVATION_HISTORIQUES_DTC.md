# Lot 73 — réactivation des historiques après effacement DTC MEMS 2J

04/12/2026. Base c5d2fd8870be0dbd68a3fb710a7cf2cc5edeebe7. AGENTS.md et REGISTRE.md relus. Neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Question nouvelle : réécriture des historiques après effacement 31 CB en RAM, sans recommencer l'attribution physique des bits, les recherches EEPROM ou le balayage direct 21. Les adresses sont hexadécimales.

## 1. Réinscription par comparaison ou signal actif

| ROM | Historique analogique haut/bas (MOVE.L) | Historique commandes bits 1–4 (premier BSET) | Historique capteurs huile/refroidissement (BSET) | Historique capteur mot haut bit 1 (premier BSET) |
|---|---|---|---|---|
| ADJMP002 | 100E40/100E5A | 1040E8 | 105CF0/1060CE | 1014B2 |
| ADJMP003 | 100E40/100E5A | 1040E8 | 105CF0/1060CE | 1014B2 |
| KMJ7P003 | 100E40/100E5A | 1054DC | 106C1C/106FE8 | 101BAA |
| KMJ7V001 | 100E1A/100E34 | 1055D0 | 106D10/1070C2 | 101B72 |
| KSJBI009 | 100E40/100E5A | 1041B0 | 105ED6/106288 | 1014B4 |
| KSJBP005 | 100E40/100E5A | 10418C | 105EB2/106264 | 1014A2 |
| KSJBP007 | 100E40/100E5A | 1041B0 | 105ED6/106288 | 1014B4 |
| KSJ3P008 | 100E40/100E5A | 1041DC | 105F02/1062B4 | 1014A2 |
| KSJ3P010 | 100E40/100E5A | 1041B0 | 105ED6/106288 | 1014B4 |

ADJMP002 ASM 2199–2231 : comparaison signée des données à deux seuils indexés de calibration, BSET d3 dans historique haut/bas puis MOVE.L en RAM, indépendamment de l'état précédent de ce bit historique. Six sites BSR par ROM vers le comparateur (100ACE,100B78,100BC8,100C2A,100CCA,100E0A; dernier 100DE4 sur KMJ7V001); 54 sites au total. Ce n'est pas 54 nouveaux DTC ni une mesure de fréquence. La voie réinscrit le bit après effacement si elle est de nouveau exécutée avec la condition vraie. Le bit courant est traité séparément. La calibration effective n'est pas fournie; ne pas inventer les seuils physiques ou délais.

Les quatre commandes bits 1–4 de l'octet historique +1 (36 chemins) sont écrites après BTST des quatre bits source et BSET du bit courant correspondant. Exemple ADJMP002 1040D8–104138, lignes 7836–7864. Aucune condition de changement d'état de l'historique dans ces branches. Le bit 0 supplémentaire est écrit sur sept ROM et non retrouvé dans ces écritures directes des deux ADJ. Ne pas extrapoler une absence totale de fonction. Le mécanisme de production des signaux source et leur cadence restent à qualifier.

Les deux contrôles de température (18 chemins) calculent la différence absolue entre deux mots et testent une limite brute 32 hex (50 décimal). Exemple ADJMP002 105CCC–105D00 et 1060A8–1060DE. Au-delà, BSET du bit courant et historique; sinon mise à jour de la référence. Ne pas traduire 50 en degrés ou en durée sans preuve de l'échelle et du contexte. Réinscription conditionnée par exécution de ces contrôles, non par simple présence d'un ancien historique. Le bit 1 du premier octet capteurs est soumis à des conditions spécifiques (ADJMP002 10148A–1014C6, bit 0 de 0222, seuils et bit 15 de D0); ce n'est pas un défaut d'air d'admission nouvellement attribué.

## 2. Cas différent : transition de la machine d'état du diagnostic lambda

| ROM | Table à six états | Appels mémorisation états 2/5 | Retour direct état 3 | Routine mémorisation |
|---|---|---|---|---|
| ADJMP002 | 1072A2 | 10733A/1073D4 | 10735A | 1073F8 |
| ADJMP003 | 1072A2 | 10733A/1073D4 | 10735A | 1073F8 |
| KMJ7P003 | 108618 | 1086B0/10874A | 1086D0 | 10876E |
| KMJ7V001 | 1087FA | 108892/10892C | 1088B2 | 108950 |
| KSJBI009 | 10745C | 1074F4/10758E | 107514 | 1075B2 |
| KSJBP005 | 107436 | 1074CE/107568 | 1074EE | 10758C |
| KSJBP007 | 10745C | 1074F4/10758E | 107514 | 1075B2 |
| KSJ3P008 | 107824 | 1078BC/107956 | 1078DC | 10797A |
| KSJ3P010 | 107858 | 1078F0/10798A | 107910 | 1079AE |

Sur les neuf tables, état 3 pointe directement sur RTS. Les deux appels de mémorisation précèdent le passage à l'état 3. Exemple ADJMP002 ASM 13391–13582 : état 2 attend l'expiration du compteur avec maintien de la condition ou revient en état 1 si condition levée; état 4 peut lancer une seconde temporisation (état 5), qui déclenche l'autre chemin de mémorisation. Les appels posent les bits de défaut lambda propres (RAM 04E4/04E7, hors cinq blocs effacés) puis sélectionnent le banc pour poser bits 4 ou 5 du défaut dérivé courant et historique (0509/05B0). Les neuf états 3 retournent sans nouvelle inscription par cette routine. Ainsi un historique dérivé effacé peut rester nul alors que la machine est encore à l'état confirmé; ne pas présumer que tous les défauts persistants réapparaissent immédiatement. Cette preuve concerne ce chemin et ne démontre ni l'absence de réinitialisation de la machine par une autre tâche ni l'ensemble des autres producteurs de ces bits. Les durées et conditions physiques ne sont pas certifiées.

## 3. Exploitation et contrôles à préparer

Utiliser la lecture 61/19 avant/après et les blocs courants distincts des historiques (lot 70). Cas à distinguer : historique effacé et courant toujours actif; historique réinscrit lors d'un contrôle; historique non réinscrit tant que la machine reste à l'état confirmé; historique ancien restauré après redémarrage (lots 71–72); relecture manquante ou invalide. Ne jamais présenter l'absence d'historique comme preuve de réparation, ni une réponse 71 CB comme une relecture. Ne pas forcer de redémarrage ni inventer d'écriture RAM/EEPROM. Préserver les données décodables sur identité non cataloguée. Les cas de test proposés ne sont pas exécutés.

81 couples offset/masque selon inventaire précédent, aucun nouveau DTC intégré. Neuf ASM comparés; aucun changement programme, DLL, affichage, test ou workflow; aucun run manuel, aucune validation matérielle. Suite prioritaire : qualification des lectures complémentaires, corrélation des réponses et intégration des erreurs exploitables, puis interprétation du cadre d'exception. Ne pas répéter ces recherches de producteurs sans nouvelle question de déclenchement ou preuve. Le producteur indirect des autres bits et la réactivation complète de toutes les machines d'état restent non exhaustifs.
