# Lot 62 — traces des recherches précédentes non enregistrées

Archive de preuve ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Base applicative 7742e75c5e59087fb7035b969be2c94f463c5ac0. Les neuf BIN et ASM ont été consultés lors de la séance précédente; sept XF3 sont disponibles. Ce document consigne ces constatations, sans prétendre à un nouveau décodage DTC.

## Service 21/13 : régulation de carburant, pas défaut de sonde
Dans les neuf BIN, le descripteur 13 06 00 01 [adresse] 00 01 suit le descripteur 11. Le bit 0 et le bit 1 de l'octet de statut copient les mêmes bits du registre fb_fbk_status. Les deux KMJ disposent explicitement de deux libellés banc 1 et 2 dans le XF3; les cinq autres XF3 n'en nomment qu'un. Ne pas assimiler zéro à panne ou absence physique de sonde.

| ROM | Descripteur 21/13 | RAM statut | RAM source | BTST bit 0 / bit 1 |
|---|---|---|---|---|
| ADJMP002 | 1118AE | 0511 | 04DC | 10D0E0 / 10D0F6 |
| ADJMP003 | 1119A0 | 051B | 04E6 | 10D1E8 / 10D1FE |
| KMJ7P003 | 112CE6 | 05DB | 05A5 | 10E458 / 10E46E |
| KMJ7V001 | 113628 | 05DD | 05AB | 10D8E8 / 10D8FE |
| KSJBI009 | 111C4C | 0575 | 0540 | 10D29A / 10D2B0 |
| KSJBP005 | 111C04 | 0521 | 04EC | 10D274 / 10D28A |
| KSJBP007 | 111C62 | 0521 | 04EC | 10D29A / 10D2B0 |
| KSJ3P008 | 11217C | 0535 | 04FF | 10D662 / 10D678 |
| KSJ3P010 | 11205E | 0533 | 04FD | 10D696 / 10D6AC |

## Défauts propres aux sondes lambda : symboles identifiés
| ROM | fb_o2s_fault | fb_o2s_fault_log |
|---|---|---|
| ADJMP002 | 04E4 | 04E7 |
| ADJMP003 | 04EE | 04F1 |
| KMJ7P003 | 05AD | 05B0 |
| KMJ7V001 | 05B3 | 05B6 |
| KSJBI009 | 0548 | 054B |
| KSJBP005 | 04F4 | 04F7 |
| KSJBP007 | 04F4 | 04F7 |

Ces symboles sont dans les sections de drapeaux XF3 (ADJMP002 lignes 2015 et 2024), pas dans une preuve de réponse diagnostique. Les deux KSJ3 sans XF3 restent à attribuer par homologie ASM, pas par adresse extrapolée. Les adresses ne sont jamais une autorisation de fonctionnement.

## Communication série et états moteur
ADJMP002 XF3: 0573 bit 5 bruit série (ligne 1895), 0574 bit 5 perte de données (ligne 1769), 0577 bit 0 erreur de trame (ligne 1836). Ce sont des indicateurs internes, pas des DTC certifiés ni des données exportées prouvées. Le statut moteur 61/14 copie notamment des états de ralenti en boucle fermée, papillon, démarrage et coupure carburant (ASM ADJMP002 10D10C–10D1C6); ne pas les compter comme erreurs.

## Décision
Aucune modification applicative, nouveau DTC, test compilé ni commande ECU dans ce lot. Priorité : établir la voie de lecture réellement disponible des défauts lambda internes. Le compteur demeure 81.
