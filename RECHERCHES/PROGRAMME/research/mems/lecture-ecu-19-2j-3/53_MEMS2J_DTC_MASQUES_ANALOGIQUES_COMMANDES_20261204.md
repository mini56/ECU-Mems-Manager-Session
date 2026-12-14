# MEMS 2J — DTC : masques analogiques et étages de commande (lot 53)

04/12/2026. Priorité utilisateur : toutes les erreurs effectivement affichables, avant la commande des actionneurs. AGENTS.md relu sur la base d5a074bec028af3bcbd1f6bfc33bd7801652b0a3. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, neuf ASM et sept XF3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Aucun envoi ECU.

## Neuf descripteurs du service 21/19
Offsets dans la réponse 61 19, en comptant les deux octets de service. Les neuf blocs ont les longueurs 4,4,4,4,4,2,2,1,1. Les adresses suivantes sont des bases RAM spécifiques aux ROM étudiées, non des conditions d'autorisation.

| ROM | 02 bas mémorisé | 06 haut mémorisé | 10 analogique courant | 14 commande interne | 18 commande mémorisée | 22 capteurs 2 | 24 capteurs mémorisés | 26 déduit courant | 27 déduit mémorisé |
|---|---|---|---|---|---|---|---|---|---|
| ADJMP002 | 058C | 0588 | 0014 | 0228 | 0590 | 036A | 05A8 | 0509 | 05B0 |
| ADJMP003 | 0594 | 0590 | 0014 | 0228 | 0598 | 0374 | 05B0 | 0513 | 05B8 |
| KMJ7P003 | 0660 | 065C | 0014 | 02A8 | 0664 | 0412 | 067C | 05D3 | 0686 |
| KMJ7V001 | 0668 | 0664 | 0014 | 02B8 | 066C | 0422 | 0684 | 05E0 | 068E |
| KSJBI009 | 05F0 | 05EC | 0068 | 0288 | 05F4 | 03C8 | 060C | 056D | 0614 |
| KSJBP005 | 059C | 0598 | 0014 | 0234 | 05A0 | 0374 | 05B8 | 0519 | 05C0 |
| KSJBP007 | 059C | 0598 | 0014 | 0234 | 05A0 | 0374 | 05B8 | 0519 | 05C0 |
| KSJ3P008 | 05B0 | 05AC | 0014 | 0248 | 05B4 | 0382 | 05CC | 052C | 05D4 |
| KSJ3P010 | 05AC | 05A8 | 0014 | 0240 | 05B0 | 0382 | 05C8 | 052A | 05D0 |

## Cinq nouveaux défauts présents intégrés
Les neuf ASM ont la même routine de comparaison des seuils analogiques : index d3 = d4-1, un même bit d3 dans le registre courant et dans le registre haut ou bas mémorisé. Le bit courant est remis à zéro si la condition haute n'est plus présente puis repositionné si la condition basse est présente. Plage 100E26–100E62 pour huit ROM ; 100E00–100E3C pour KMJ7V001. Les bases RAM des trois masques correspondent exactement aux descripteurs ci-dessus. Les sept XF3 nomment les mêmes bits dans les octets historiques.

| Défaut | Offset courant / masque | Offset bas / haut | Lignes XF3 de référence ADJMP002 |
|---|---|---|---|
| VIS 1 | 11 / 01 | 3 / 7 | 1655–1656, 1646–1647 |
| Purge | 12 / 80 | 4 / 8 | 1574–1582, 1565–1573 |
| Cliquetis | 13 / 08 | 5 / 9 | 1601–1609, 1592–1600 |
| Lambda banc 2 | 13 / 20 | 5 / 9 | idem |
| Potentiomètre EGR | 13 / 40 | 5 / 9 | idem |

Même position de canal, différence de 8 octets entre le registre bas et le courant. L'absence de nom de certains bits dans la table courte des indicateurs XF3 ne contredit pas leur position dans la routine analogique commune. Ces cinq correspondances sont ajoutées au décodeur commun sans profil ni restriction de longueur totale, uniquement si l'octet concerné est reçu. Aucun libellé préexistant, cadran, voyant ou disposition modifié. Tests ciblés ajoutés, non exécutés. 65 correspondances programmées, dont 62 dans le layout 28 octets ; nombre de correspondances et non nombre de défauts distincts certifiés.

## Registres de commande encore non décodés : preuves
Le second octet des blocs 14 et 18 reçoit les mêmes bits 1 à 4 ; le bit 0 est également écrit dans sept ROM. Le bloc 18 est nommé kp_drive_fault_log dans le XF3 ADJMP002 (ligne 748). La routine ADJMP002 1040D8–104138 copie les bits 4,3,2,1 de RAM 01BA vers les bits 1,2,3,4 de 0229 et 0591. RAM 01BA = sim_porte_copy (XF3 ligne 1288), alimentée par lecture, inversion et OR du port FFFFFA11 à 101154–10115A. On démontre des indications d'étage de commande mais pas leur affectation précise aux composants ni que le bloc 14 représente un défaut instantané (la source est accumulée par OR).

| ROM | Première paire d'écritures bit 1 | Dernière paire bit 4 | Paire bit 0 observée |
|---|---|---|---|
| ADJMP002/003 | 1040E0/1040E8 | 104128/104130 | non relevée |
| KMJ7P003 | 1054D4/1054DC | 10551C/105524 | 105632/10563A |
| KMJ7V001 | 1055C8/1055D0 | 105610/105618 | 105726/10572E |
| KSJBI009/KSJBP007/KSJ3P010 | 1041A8/1041B0 | 1041F0/1041F8 | 104306/10430E |
| KSJBP005 | 104184/10418C | 1041CC/1041D4 | 1042E2/1042EA |
| KSJ3P008 | 1041D4/1041DC | 10421C/104224 | 104332/10433A |

Ne pas inventer d'attribution pompe, injecteur ou bobine. Les bits restent conservés dans la trame brute. Le registre 22 (capteurs) et son historique 24 montrent des écritures homologues des bits 0,2,3 du deuxième octet sur neuf ROM ; lot suivant : identifier la cause exacte et vérifier les libellés historiques existants. Les bits non nommés ne sont pas automatiquement inutilisés. Les anciennes attributions discutables du lot 39 ne sont pas supprimées dans ce lot. La validation exhaustive et la validation matérielle restent ouvertes.

## Périmètre
Deux fichiers applicatifs/test et ce rapport. Aucun changement de DLL, workflow, interface graphique ou commandes actives ; aucun run, [skip ci]. Les autres générations ne sont pas modifiées. Les champs sont utilisés par decodeFaults et le flux de défauts existant (mems2jprotocol.h, memsinterface_dispatch.cpp), sans changement de leur présentation. Les traductions et tous les consommateurs de rapports n'ont pas fait l'objet d'un contrôle exhaustif.
