# Lot 71 — sauvegarde non volatile des historiques DTC MEMS 2J

04/12/2026. Base `39cc1cca3c53ae09544f4ce5d9bc294e732c2e01`. AGENTS.md et REGISTRE.md relus. Nouvelle question : les cinq historiques effacés en RAM par 31 CB appartiennent-ils à une zone sauvegardée en EEPROM ? Ne pas refaire le décodage 31 CB. Source : neuf ASM de l'archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, dossier firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Adresses hexadécimales.

## Preuves des transferts

Recherche des LEA de la base du registre historique haut (lot 70), puis inspection des routines et des appels bas niveau. Trois routines homologues dans chacun des neuf ASM. Les deux routines de lecture/écriture utilisent le même port (FFFFFD20), commandes 500 pour l'écriture et C00 pour la lecture, lancement et attente bit 7 aux adresses FFFFFC1A/FFFFFC1F ; lecture du résultat via FFFFFD00. Les sept XF3 ne sont pas nécessaires pour établir la couverture de RAM; dans adjmp002.xf3, ee_eeprom_address=00A6, ee_eeprom_data=00A8, ai_fault_high_log=0588, ai_fault_low_log=058C, kp_drive_fault_log=0590, kp_sensor_fault_log=05A8.

| ROM | Base RAM | Octets transférés | Sauvegarde (LEA) | Restauration (LEA) | Défauts ROM (LEA) | Écriture/lecture bas niveau |
|---|---|---:|---|---|---|---|
| ADJMP002 | 0588 | 44 | 10352C | 1035BA | 1046A4 | 103330/103234 |
| ADJMP003 | 0590 | 44 | 10352C | 1035BA | 1046A4 | 103330/103234 |
| KMJ7P003 | 065C | 46 | 103C24 | 103CB2 | 105BB6 | 103A28/10392C |
| KMJ7V001 | 0664 | 46 | 103D92 | 103E20 | 105CAA | 103B96/103A9A |
| KSJBI009 | 05EC | 44 | 10352E | 1035BC | 10488A | 103332/103236 |
| KSJBP005 | 0598 | 44 | 10351C | 1035AA | 104866 | 103320/103224 |
| KSJBP007 | 0598 | 44 | 10352E | 1035BC | 10488A | 103332/103236 |
| KSJ3P008 | 05AC | 44 | 103572 | 103600 | 1048B6 | 103376/10327A |
| KSJ3P010 | 05A8 | 44 | 10352E | 1035BC | 10488A | 103332/103236 |

Le transfert de restauration itère de deux en deux tant que l'offset est inférieur à 2B (7 ROM) ou 2D (2 KMJ), d'où 22 ou 23 mots, pas 43 ou 45 octets réellement copiés. La copie ROM de remplacement a la même borne. Les cinq plages historiques (4+4+4+2+1 octets, lot 70) sont toutes comprises dans ces intervalles, 45/45 inclusions; ne pas les compter comme nouveaux DTC. Les quatre blocs courants ne sont pas déduits de ce constat.

Exemple ADJMP002 : ASM lignes 6375–6395, 103538 lit le mot RAM indexé dans A8; 10354A/103550 additionnent le mot dans l'une des deux sommes 34/38 selon le sélecteur 1BB; 103554 appelle 103330, puis incréments de l'offset RAM et de l'adresse EEPROM. Les appels à 10352C sont à 102F4E et 103020. Lignes 6453–6476 : 1035BE charge 2B, 1035D0 appelle 103234, 1035D8 additionne le mot, 1035DC écrit en RAM, 1035E2 et 1035E8 incrémentent les index. Lignes 8489–8508 : 1046A8 source ROM 11450C, 1046BA copie, 1046C8/1046CE activent les avertissements de remplacement. Lignes 6145 et 6026 : fonctions bas niveau d'écriture/lecture. Les huit autres ROM présentent les mêmes chemins aux adresses du tableau; les conditions complètes de déclenchement de la sauvegarde et le choix final de banque ne sont pas encore vérifiés sur les neuf.

## Impact logiciel et limites

La commande 31 CB modifie directement la RAM, sans appel de sauvegarde (lot 70). Les historiques font partie des données transférables en EEPROM, mais l'acquittement ne prouve pas l'écriture non volatile. Ne pas annoncer un effacement permanent à partir de 71 CB ou imposer une coupure d'alimentation. Contrôler ultérieurement la machine d'état de sauvegarde, la sélection/validation des deux banques et les conditions de réapparition. Les valeurs par défaut ROM ne sont pas décodées ici. Aucun ordre supplémentaire d'écriture EEPROM ni modification de programme proposé. La liste de ROM n'est jamais une liste d'autorisation.

Compteur de correspondances du décodeur : 81 selon l'inventaire précédent, inchangé. 27 routines de transfert identifiées et 18 routines bas niveau consultées statiquement. Pas de nouvelle validation compilée ou matérielle. Aucun changement de programme, DLL, affichage, test ou workflow; aucun run manuel. Suite : déclenchement effectif de la sauvegarde et distinction entre restauration d'une ancienne banque et réactivation d'un défaut toujours présent. Ne pas refaire la recherche des bases de transfert.
