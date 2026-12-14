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
| MEMS 1.3,1.6,1.9 | [Registre](PROGRAMME/research/mems/ETAT_RECHERCHE.md), [preuves firmware](FIRMWARES/research/) | Audit fonction par fonction |
| MEMS 2J | [Registre](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/REGISTRE.md), [index](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_MEMS2J/INDEX_PREUVES.md) | C1/C2 déjà intégrés, C8 déjà étudié ; vérifier les écarts et les essais |
| MEMS 3 | [Dossier protocoles](PROGRAMME/research/mems/lecture-ecu-19-2j-3/) | Pilote déjà présent, audit DTC et intégration à poursuivre |
| Lucas 5AS | [Suivi](PROGRAMME/research/mems/lecture-ecu-19-2j-3/SUIVI_LUCAS5AS_CONFIGURATION.md) | Lot 75 non retrouvé, preuves matérielles à distinguer |
| SRS RC5 | [Rapport](PROGRAMME/research/mems/lecture-ecu-19-2j-3/RC5_TESTBOOK_INTEGRATION_20261214.md) | Code-barres intégré ; ordre des octets confirmé statiquement au lot 19 ; essai matériel restant |
| DLL | [Suivi](DLL/librosco-x64/SUIVI_CORRECTIONS_DLL.md) | Comparer au binaire utilisé, sans modification |
| Bases | [Audits](PROGRAMME/database/reference/audits/) | Reconstruction actuelle non vérifiée |
## Dernier travail
Centralisation des documents existants sans nouveau décodage. Poursuivre par récupération des preuves manquantes, contrôle des branches historiques et vérification des résultats déjà intégrés. Aucun run lancé.

## Lot 19 — 14/12/2026
[Rapport et preuves](LOT_19_REPRISE_PREUVES_RC5.md) : conflit d'ordre du code-barres RC5 résolu par relecture originale de DAVI0021/DAVI0022 et convention de pile ; code 389 conforme. 24 documents historiques supplémentaires récupérés dans 14 branches ; ancien audit TestBook retrouvé. Lots manquants non reconstitués au-delà des preuves disponibles. Prochaine étape : DTC des générations historiques, confrontation aux preuves et décodeurs existants. Aucun run ni changement fonctionnel.
