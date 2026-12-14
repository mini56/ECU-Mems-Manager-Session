# MEMS 2J — DTC : diagnostic VIS/VVT et registre de commande mémorisé (lot 54)

04/12/2026. Base f4e514cf2099623d523d076c05ba09462b6565dc, AGENTS.md relu sur ce commit. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM lus ; cinq XF3 avec le drapeau ot_1st_trip_seen vérifiés. Aucun accès matériel ni commande envoyée.

## Preuves

Les offsets 15 et 19 de la réponse 61 19 sont les seconds octets des blocs 14 et 18 du lot 53. Le registre historique est kp_drive_fault_log dans les XF3 disponibles (voir lot 53). Les BSET suivants ont été retrouvés directement dans les neuf ASM :

| ROM | bit 1 interne/historique | bit 2 | bit 3 | bit 4 | bit 0 interne/historique |
|---|---|---|---|---|---|
| ADJMP002/003 | 1040E0/1040E8 | 1040F8/104100 | 104110/104118 | 104128/104130 | non relevé |
| KMJ7P003 | 1054D4/1054DC | 1054EC/1054F4 | 105504/10550C | 10551C/105524 | 105632/10563A |
| KMJ7V001 | 1055C8/1055D0 | 1055E0/1055E8 | 1055F8/105600 | 105610/105618 | 105726/10572E |
| KSJBI009/KSJBP007/KSJ3P010 | 1041A8/1041B0 | 1041C0/1041C8 | 1041D8/1041E0 | 1041F0/1041F8 | 104306/10430E |
| KSJBP005 | 104184/10418C | 10419C/1041A4 | 1041B4/1041BC | 1041CC/1041D4 | 1042E2/1042EA |
| KSJ3P008 | 1041D4/1041DC | 1041EC/1041F4 | 104204/10420C | 10421C/104224 | 104332/10433A |

Le bit 0 est positionné lorsque la condition de diagnostic est retrouvée avec le drapeau de premier passage déjà positionné. KSJBP005 sub_10425E, 1042DA–1042F4 : test du bit 0 de 022A, mise à 1 des bits 0 de 0235/05A1, ou mémorisation du premier passage. Les cinq XF3 nomment ce drapeau ot_1st_trip_seen, avec description VIS/VVT diags OK / VIS/VVT diags mismatch : KMJ7P003 ligne 1753 (029C bit 2), KMJ7V001 1621 (029F bit 2), KSJBI009 1623 (027C bit 0), KSJBP005 1627 et KSJBP007 1628 (022A bit 0). KSJ3P008/010 utilisent le chemin homologue (0233 bit 0). Pas de preuve d'une attribution à une électrovanne précise, ni d'une indication instantanée persistante ; libellé incohérence détectée et historique.

Les quatre autres bits du registre mémorisé sont des défauts d'étage de commande. L'attribution à une bobine, un injecteur ou une autre sortie n'est pas établie. On les expose par leur numéro de bit et non par un numéro de composant. Les bits 1–4 du registre interne restent bruts : le caractère instantané n'est pas démontré. Les positions non étudiées restent brutes. Aucune liste d'autorisation de firmware.

## Intégration

Six correspondances ajoutées, 71 au total (68 dans la réponse 28 octets). Aucun ancien libellé changé. Le flux Session::poll de mems2jprotocol.h transmet decodeFaults à la liste existante via memsinterface_dispatch.cpp et memsinterface.cpp. Tests ajoutés pour trame partielle, complète, bits inconnus, simultanéité. Tests non exécutés. Aucun changement de DLL, disposition, autre génération ou commande. Pas de compilation ni run demandé. Traductions et validation visuelle/matérielle non vérifiées. Attribution précise des quatre sorties, anciens libellés du second groupe de capteurs et autres bits à approfondir.
