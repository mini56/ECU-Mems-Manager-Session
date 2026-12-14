# Lot 83 — Export de la coupure de carburant et recherche des défauts électriques injecteurs/bobines

04/12/2026. Base 2080a448d3f8b521f2c54f1a264eee68696c7193. AGENTS.md, registre, index, inventaire DTC, lots 35,43,56,57,62,82 consultés. Question nouvelle : retrouver la copie diagnostique des états du lot 82 et rechercher une attribution électrique indépendante. Le lot 62 mentionne déjà la coupure dans 61/14; la preuve nouvelle porte sur le masque exact, son origine sf_hispfco_status, les neuf variantes et le consommateur applicatif. Ne pas recompter la connaissance antérieure comme un DTC. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Export direct des trois octets sources du lot 82

Neuf BIN décodés depuis base64. Parcours des tables à leurs bases établies au lot 35, entête id/session/nombre 16 bits, puis couples adresse/longueur 16 bits big endian, arrêt au premier identifiant FF. 66,66,70,67,70,70,70,67,70 champs directs (longueur & C000 == 0) : 616 au total, 21 champs non directs par ROM. Aucune intersection entre les intervalles RAM directs et les trois octets sources du lot 82, soit 27 couples ROM/adresse examinés. Les champs non directs ne sont pas interprétés comme RAM directe. Ce résultat n'exclut pas les copies, dont une est précisément confirmée ci-dessous.

## Copie diagnostique de la coupure de carburant : 61 14, offset 2, masque 80 hex

| ROM | Source RAM/masque | BTST (ligne ASM) | ORI/ANDI de copie | Destination RAM | Descripteur 21/14 |
|---|---|---|---|---|---|
| ADJMP002 | 0577/20 | 10D1B4 (23614) | 10D1BE/10D1C6 | 0512 | 1118B6 |
| ADJMP003 | 0581/20 | 10D2BC (23703) | 10D2C6/10D2CE | 051C | 1119A8 |
| KMJ7P003 | 064C/20 | 10E52C (25856) | 10E536/10E53E | 05DC | 112CEE |
| KMJ7V001 | 0654/40 | 10D9BC (25039) | 10D9C6/10D9CE | 05DE | 113630 |
| KSJBI009 | 05DB/80 | 10D36E (23892) | 10D378/10D380 | 0576 | 111C54 |
| KSJBP005 | 0587/80 | 10D348 (23836) | 10D352/10D35A | 0522 | 111C0C |
| KSJBP007 | 0587/80 | 10D36E (23832) | 10D378/10D380 | 0522 | 111C6A |
| KSJ3P008 | 059B/80 | 10D736 (24369) | 10D740/10D748 | 0536 | 112184 |
| KSJ3P010 | 0599/80 | 10D76A (24357) | 10D774/10D77C | 0534 | 112066 |

Dans les neuf ROM, BTST du bit source, branche si zéro vers ANDI.B #7F, sinon ORI.B #80 de l'octet destination. Les neuf BIN contiennent exactement 14 06 00 01 [destination sur 2 octets] 00 01 aux adresses indiquées. Donc 61 14 80 indique une coupure de carburant active au sens de cet automate, 61 14 00 une coupure inactive pour ce bit (les autres bits peuvent être présents). L'absence de réponse ou d'octet ne vaut pas zéro. La copie ne prouve pas une panne électrique ni l'absence de toute autre inhibition. La voie commune 21/14 permet d'exploiter l'état sans identification du firmware et sans requête RAM supplémentaire. Les deux autres états du lot 82 n'ont pas de voie de copie qualifiée ici; ne pas affirmer leur absence.

Dans mems2jprotocol.h de la base, ligne 370 inclut 0x14 parmi les lectures, lignes 765–766 enregistrent engine_status_raw si p.size() >= 3. Le décodeur de cette branche ne sépare pas le bit 80 dans ce cas. Proposition non intégrée : dériver l'état à partir de la réponse déjà acquise, préserver le brut et la distinction donnée absente/bit inactif. Les autres consommateurs et libellés historiques n'ont pas été audités exhaustivement. Aucun changement de programme sans autorisation.

## Recherche ciblée des défauts électriques

Sept XF3 parcourus par noms et descriptions associant inj, ignition/ign, coil, spark, drive, misfire à fault, fail, trip, short, open circuit, error, diagnostic, current, feedback, monitor, detect, overload. Les seuls symboles explicitement associés à un déclenchement électrique retrouvés par ce contrôle sont les groupes A/B/C et kp_drive_fault_log, déjà traités aux lots 56/57 (ce dernier n'est pas nommé dans le XF3 KMJ7V001). Les autres résultats comprennent des paramètres de calcul et états de commande, et non une attribution électrique par cylindre. Aucun symbole explicite de raté, circuit ouvert ou court-circuit d'un injecteur ou d'une bobine individualisés trouvé par ces motifs. Ce résultat textuel n'est pas une preuve d'absence dans le firmware, ni une recherche exhaustive de tous les accès matériels. Les deux KSJ3 n'ont pas de XF3. Aucun nouveau balayage des BSET historiques des groupes A/B/C ni nouvelle attribution physique arbitraire.

## Bilan
Neuf BIN et neuf ASM examinés pour l'export, sept XF3 pour la recherche de symboles. 27 couples ROM/adresse sans export direct, neuf copies 61/14/80 prouvées. Inventaire 81 correspondances DTC inchangé. Suite : chercher la liaison matérielle des groupes et les accès de retour électrique indépendants (sans répéter les BSET des lots 56/57); qualifier les éventuelles copies des deux autres états. Contrôle d'antériorité ciblé, pas exhaustif. Aucun changement de programme, DLL, affichage, test ou workflow; aucune commande ECU, compilation ou run manuel; aucune validation matérielle.
