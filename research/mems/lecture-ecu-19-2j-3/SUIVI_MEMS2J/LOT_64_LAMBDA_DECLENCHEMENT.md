# Lot 64 — diagnostic lambda : déclenchements, bancs, fenêtre de lecture

04/12/2026. Base 2315e6b2d8462bee820b5d37f0c72dbb693ff193; AGENTS.md et REGISTRE.md relus. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Ce lot ne refait pas le balayage direct 21 du lot 63. Analyse statique des neuf ASM et sept XF3.

## Trois chemins de déclenchement distincts
Les neuf ASM ont deux branches de l'automate de correction carburant (état 3 après déclenchement), plus une branche de l'automate de détection de sonde (état 4 après déclenchement). Chacune positionne le même bit d0 dans fb_o2s_fault et fb_o2s_fault_log. La première et la deuxième branches déclenchent sur expiration du compteur des états d'attente de limite haute et basse; la troisième après le délai de détection. Les XF3 ADJMP002 nomment ces automates fb_clmp_fault_sv[1] (ligne 1291), fb_o2s_fitted_sv[1] (1297) et le drapeau de délai fb_o2s_det_timeout (1779). KMJ7P003 : lignes 1374–1375, 1386–1387, 1946.

| ROM | BSET défaut, limite haute | BSET défaut, limite basse | BSET défaut, détection | BCLR historique lors de l'état initial de détection |
|---|---|---|---|---|
| ADJMP002 | 107332 | 1073CC | 1080AC | 10805E |
| ADJMP003 | 107332 | 1073CC | 1080AC | 10805E |
| KMJ7P003 | 1086A8 | 108742 | 109424 | 1093D6 |
| KMJ7V001 | 10888A | 108924 | 109606 | 1095B8 |
| KSJBI009 | 1074EC | 107586 | 108266 | 108218 |
| KSJBP005 | 1074C6 | 107560 | 108240 | 1081F2 |
| KSJBP007 | 1074EC | 107586 | 108266 | 108218 |
| KSJ3P008 | 1078B4 | 10794E | 10862E | 1085E0 |
| KSJ3P010 | 1078E8 | 107982 | 108662 | 108614 |

Chaque BSET historique suit à +4 octets. ADJMP002 10731C teste le compteur 015C(d0.w*2), 1073AE teste 0132(d0.w*2); les deux branches vérifient le retour dans la plage de correction tant que le compteur n'a pas expiré. 108084 teste le bit 6 de 057A (délai de détection), 10808E branche vers le défaut; 108090–1080A6 compare la tension traitée à deux seuils de calibration. Les seuils et délais actifs ne sont pas établis. Le défaut interne n'est pas une preuve de sonde physiquement HS : la régulation, l'alimentation ou les conditions de détection peuvent être impliquées. Il n'est pas possible de déduire lequel des trois chemins a déclenché à partir du seul bit de défaut.

## Sélection par banc
Dans les deux automates, d0 est chargé depuis le même mot de sélection de banc, confirmé par les sept XF3 sous fb_bank_number. Les deux KSJ3 ont les mêmes instructions d'indexation. 

| ROM | RAM sélecteur | Instruction chargement d0 correction | Instruction chargement d0 détection |
|---|---|---|---|
| ADJMP002/003 | 02BC | 107280 | 108024 |
| KMJ7P003 | 0364 | 1085F6 | 10939C |
| KMJ7V001 | 0368 | 1087D8 | 10957E |
| KSJBI009 | 031A | 10743A | 1081DE |
| KSJBP005 | 02C6 | 107414 | 1081B8 |
| KSJBP007 | 02C6 | 10743A | 1081DE |
| KSJ3P008 | 02D4 | 107802 | 1085A6 |
| KSJ3P010 | 02D4 | 107836 | 1085DA |

Dans les sept XF3, bit 0 = sonde du banc 1; seuls les deux KMJ nomment explicitement le bit 1 comme banc 2 (KMJ7P003 lignes 2201–2202 et 2210–2211; KMJ7V001 lignes 2096–2097 et 2105–2106). Les cinq autres XF3 ne décrivent pas le bit 1; ne pas en conclure que toute variante non étudiée n'a qu'une sonde. Ne pas supposer que le banc 2 est la sonde aval du catalyseur. Les bits non interprétés restent bruts.

## Fenêtre de lecture complémentaire déterminée
Les adresses des deux drapeaux sont séparées de trois octets. Une lecture 23/63 de quatre octets couvre les deux, sans nouvelle commande d'écriture. Comparaison aux limites RAM déjà établies au rapport 38, sans refaire ce désassemblage : chacune est à l'intérieur de la plage mémoire documentée; quatre octets sont inférieurs à la limite courte de 34. Dans le code actuel, les cinq fenêtres ont des longueurs 16 ou 32, 28, 10, 2 et 30, donc quatre octets est une longueur distincte.

| ROM | Début RAM | Dernier octet | Fin RAM (rapport 38) |
|---|---|---|---|
| ADJMP002 | 04E4 | 04E7 | 071A |
| ADJMP003 | 04EE | 04F1 | 0722 |
| KMJ7P003 | 05AD | 05B0 | 07F0 |
| KMJ7V001 | 05B3 | 05B6 | 07F8 |
| KSJBI009 | 0548 | 054B | 0958 |
| KSJBP005/007 | 04F4 | 04F7 | 072A |
| KSJ3P008 | 0507 | 050A | 073E |
| KSJ3P010 | 0505 | 0508 | 073A |

Réponse attendue (structure théorique, pas une capture) : 63 suivi de quatre octets, le premier pour le défaut, le quatrième pour l'historique. Conserver intégralement les octets intermédiaires. Le décodeur RAM actuel (mems2jprotocol.h, lignes 123–140) est signé et scalaire; il faut lui ajouter un traitement explicite de masques avant de présenter ces valeurs comme états binaires. Une valeur brute 80 ne signifie pas un défaut banc 1. Le suivi Ram2JTracker (lignes 519–610) doit conserver la corrélation des réponses tardives; l'acquisition 21/61 et les DTC communs doivent rester indépendants de la disponibilité de ces adresses. L'effacement DTC actuel (1000–1016) ne doit jamais être interprété comme une nouvelle lecture des registres lambda. Le fait que l'automate interne efface parfois les deux bits ne prouve pas l'effet exact du service d'effacement 31 CB sur ces drapeaux.

## Décision de reprise
Le plan de lecture et les masques sont suffisamment documentés pour préparer une intégration spécifique aux adresses prouvées, sans restreindre le diagnostic commun. Avant le raccordement des nouveaux états, traiter la fraîcheur après effacement et les réponses en attente, préparer les tests zéro, bits réservés, bancs indépendants, trame refusée/tronquée, identité absente ou contradictoire. N'ajouter aucun P-code non démontré. Les nouvelles lignes ne sont pas encore raccordées à la page Erreurs; aucun contrôle matériel du service 23 sur ces adresses n'a eu lieu. Le compteur 61/19 reste 81. Aucune modification du programme, des anciens libellés, de la DLL ou des workflows, aucun run manuel ni test compilé.
