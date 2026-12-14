# Registre unique des recherches
Date : 14 décembre 2026. Ce registre est désormais le point de reprise de toutes les recherches, toutes générations compatibles.
## Obligations
1. Avant tout lot, lire le registre et les rapports du domaine, rechercher si la fonction a déjà été étudiée, vérifier le code et les tests du dernier build autorisé.
2. Ne reprendre un résultat déjà étudié que pour une contradiction, une régression ou une preuve nouvelle explicitement identifiée. Aucun lot purement répétitif.
3. Distinguer documentation, preuve statique, intégration, test logiciel exécuté et essai réel. Conserver les conflits et limites, sans inventer de résultats.
4. Enregistrer toute recherche nouvelle et son état dans RECHERCHES/main ; relire le commit après enregistrement. Les anciennes archives ne sont pas des registres actifs.
5. Aucune modification du programme, de la DLL, des firmwares, de l'affichage ou du workflow, aucun run sans les autorisations existantes.
## État de reprise
| Domaine | Documents de référence | Travail restant |
|---|---|---|
| TestBook | [Lots 1–18](TESTBOOK/ISO0008/SUIVI_ANALYSE.md) | Lots 05,08,13–15 reconstitués, preuves originales incomplètes |
| MEMS 1.3,1.6,1.9 | [Registre](PROGRAMME/research/mems/ETAT_RECHERCHE.md), [preuves firmware](FIRMWARES/research/) | DTC : recherche terminée selon ordre utilisateur du 14/12 ; ne pas reprendre. Autres fonctions réellement manquantes uniquement |
| MEMS 2J | [Registre](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/REGISTRE.md), [index](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/INDEX_PREUVES.md) | C1/C2 déjà intégrés, C8 déjà étudié ; vérifier les écarts et les essais |
| MEMS 3 | [Dossier protocoles](PROGRAMME/research/mems/lecture-ecu-19-2j-3/) | Pilote déjà présent ; DTC hors nouvelle recherche sur ordre utilisateur |
| Lucas 5AS | [Suivi](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_LUCAS5AS_CONFIGURATION.md) | Lot 75 non retrouvé, preuves matérielles à distinguer |
| SRS RC5 | [Rapport](PROGRAMME/research/mems/lecture-ecu-19-2j-3/RC5_TESTBOOK_INTEGRATION_20261214.md) | Code-barres intégré ; ordre des octets confirmé statiquement au lot 19 ; essai matériel restant |
| DLL | [Suivi](DLL/librosco-x64/SUIVI_CORRECTIONS_DLL.md) | Comparer au binaire utilisé, sans modification |
| Bases | [Audits](PROGRAMME/database/reference/audits/) | Reconstruction actuelle non vérifiée |
## Dernier travail
Centralisation des documents existants sans nouveau décodage. Poursuivre par récupération des preuves manquantes, contrôle des branches historiques et vérification des résultats déjà intégrés. Aucun run lancé.

## Lot 19 — 14/12/2026
[Rapport et preuves](LOT_19_REPRISE_PREUVES_RC5.md) : conflit d'ordre du code-barres RC5 résolu par relecture originale de DAVI0021/DAVI0022 et convention de pile ; code 389 conforme. 24 documents historiques supplémentaires récupérés dans 14 branches ; ancien audit TestBook retrouvé. Lots manquants non reconstitués au-delà des preuves disponibles. Prochaine étape : DTC des générations historiques, confrontation aux preuves et décodeurs existants. Aucun run ni changement fonctionnel.

## Lot 20 — 14/12/2026 — audit DTC 1.3/1.6/1.9, premier sous-ensemble
Révision programme figée : 832ee17fe7b05500d062ba3167e739f08e7780e3 (session 389). Comparaison directe des documents centralisés et du code, sans nouveau décodage des ROM ni exécution des tests.
- Contrôle des 123 lignes de [AUDIT_AANMP002_DTC_LAMBDA_123.csv](PROGRAMME/docs/AUDIT_AANMP002_DTC_LAMBDA_123.csv) (blob 11356260727b68bf94f0c5975de2730aebaaf2f4) avec [mems16na_profiles.inc](https://github.com/mini56/ECU-Mems-Manager-Session/blob/832ee17fe7b05500d062ba3167e739f08e7780e3/mems16na_profiles.inc) : 123 noms distincts de chaque côté, aucun absent, aucune divergence du champ DTC2_bit04 (122 LambdaHeater, 1 CoolingFans). Exception OCLIP000 : CSV DTC1, masque transmis 04, masque sortie 02, table ROM 0x34B8, branche 0x5829. La comparaison concerne le champ de classification DTC2_bit04, pas une nouvelle validation de la transmission ou de tous les champs ROM.
- [Audit historique T2/T3](HISTORIQUE/RAPPORT/AUDIT_TESTBOOK_MEMS_CODES_PINOUTS.md) lignes 47–105 : codes 1,2,10,16 observés sur Mini SPi ; code 23/7D:05 bit 6 non documenté. [Audit final 1.6 NA V0.53](PROGRAMME/research/mems/lecture-ecu-19-2j-3/Suivi_MEMS16_NA_V0.53_Audit_Final.md) ligne 32 : 123 profils, bit 40 informatif. Code 389 mems16na_decoder.h 168–232 : DTC2 faultMask 0x14, stateMask 0x40, circuit ThrottleSwitch ; état, non défaut. memsextendeddtc.h 65–79 : KBHBG009/KBHBV002, masque défaut 0xB4, bit 0x40 non qualifié (indicateur), pas un défaut confirmé. Autres profils non qualifiés : indicateur brut. mainwindow.cpp 4791–4830 neutralise les libellés historiques ; ne pas réintroduire l'attribution universelle à l'antidémarrage. memsextendeddtc_test.cpp 106–110 contient le test bit 40 état et non défaut (lu, non exécuté).
- DTC0/1 : mems16na_decoder.h 179–206, masques communs 0x03 et 0xA2 ; mems_raw_decode.h 81–91 : quatre bits historiques 01,02 et 02,80. memsextendeddtc.h 29–33 : qualification du circuit de pression (bit DTC0/04) limitée à onze identifiants. MEMS1.3 ABEMR002/KBE6R003/MGE7R002 : DTC2 masque 0x03 dans memsextendeddtc.h 17,68 ; tests 62–90 présents. Ces preuves de code ne sont pas une qualification universelle du matériel.
- Point de cohérence à examiner : mainwindow.cpp 2611–2628 et 2671–2699 garde volontairement les bits bruts pour certains profils non qualifiés et les envoie aux voyants ; le chemin structuré mems_partial_state.h 55–79 n'attribue que les bits documentés, avec état inconnu sinon. Un bit brut signalé n'est pas forcément un défaut confirmé. Vérifier la distinction visuelle, le journal et l'alerte sonore avant de décider d'une correction ; aucune modification d'affichage dans ce lot.
- Suite DTC annulée sur ordre utilisateur : recherche déjà terminée. Ne pas refaire les DTC, les 123 correspondances ni le RC5. Les preuves originales manquantes des lots précédents restent ouvertes. Documentation uniquement ; aucun changement programme/DLL/firmware/UI/workflow, aucun run lancé.

## Lot 21 — changement de priorité imposé par l'utilisateur
DTC : arrêt immédiat des recherches répétitives, chantier déclaré terminé par l'utilisateur. Aucun changement fonctionnel. Reprise des fonctions réellement non raccordées et utiles au dépannage. Les rapports du 09/12 concernant la position de ralenti chaud 2J établissent que les deux boutons +/- restent sans commande prouvée ; ne pas reprendre le balayage des neuf ROM ni celui de MEMS Mapper déjà effectué. Prochaine source distincte : carte TestBook DDBR5203 (réglage de butée) et DDBR5202 (correction ralenti), pour rechercher un éventuel complément par rapport à la procédure mécanique B5 déjà documentée. Ne pas confondre cette procédure avec une écriture du mot appris. C1/C2 et RC5 déjà raccordés ; C8 non prioritaire selon ordre antérieur. Aucun run.
