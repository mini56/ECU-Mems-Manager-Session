# Lot 67 — export des erreurs internes et origine de la pile d'exception

04/12/2026. Base `1a0df980419f2a023170c32f770cddf882497c85`. AGENTS.md et REGISTRE.md relus. Archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Neuf BIN et neuf ASM consultés. Nouveau périmètre : adresses du lot 66, non celles des lots 63 et 65.

## 1. Recherche de lecture directe 21/61

Décodage des neuf BIN depuis base64, lecture big-endian. Reprise des limites de tables établies au lot 63, pas de nouveau balayage des anciennes adresses. Pour chaque descripteur : identifiant, permissions, nombre de champs, puis couples adresse/longueur. Champs directs lorsque (longueur codée & C000) == 0. Contrôle de l'intersection des intervalles avec les quatre octets de drapeaux et la zone de huit octets de pile. Pour KMJ7V001, l'adresse du drapeau de structure est encore inconnue et n'est pas testée. Toutes les tables terminent exactement au marqueur FF attendu.

| ROM | Champs RAM directs parcourus | Tampon | Remplacement | Dernière sauvegarde | Structure | Pile (8 octets) |
|---|---:|---|---|---|---|---|
| ADJMP002 | 66 | 05B4 | 0221 | 0222 | 057C | 0040–0047 |
| ADJMP003 | 66 | 05BC | 0221 | 0222 | 0586 | 0040–0047 |
| KMJ7P003 | 70 | 068A | 029F | 02A0 | 0651 | 0048–004F |
| KMJ7V001 | 67 | 0692 | 02A2 | 02A3 | non attribué | 0048–004F |
| KSJBI009 | 70 | 0618 | 027E | 027F | 05E0 | 0094–009B |
| KSJBP005 | 70 | 05C4 | 022C | 022D | 058C | 0040–0047 |
| KSJBP007 | 70 | 05C4 | 022C | 022D | 058C | 0040–0047 |
| KSJ3P008 | 67 | 05D8 | 0235 | 0236 | 05A0 | 0040–0047 |
| KSJ3P010 | 70 | 05D4 | 0235 | 0236 | 059E | 0040–0047 |

**Résultat : 0 intersection directe sur 44 zones testées (616 champs parcourus, comptés par firmware).** Ceci ne démontre ni l'absence d'une copie indirecte ni l'impossibilité d'une lecture 23/63. Ne pas répéter le contrôle direct sans nouvelle adresse/table.

## 2. Débordement du tampon : contrôle des masques d'effacement

Dans les neuf ASM, extraction des instructions dont la destination absolue est l'octet de tampon et des instructions précédentes chargées de préparer le masque. 16 écritures AND.B/OR.B sur huit ROM, 18 sur KSJBI009, soit 146 écritures. Sur les huit ROM autres que KSJBI009 : AND BF, DF, FE, EF et F7. KSJBI009 : AND 7F, BF, FE, DF, EF et F7. Tous ces masques conservent le bit 2 (04); aucun AND FB ou autre masque effaçant ce bit n'a été retrouvé dans ce jeu d'écritures directes. Les OR activent des bits et ne peuvent pas effacer le bit 2.

| ROM | AND de retrait du bit tampon plein (FE) |
|---|---|
| ADJMP002 | 113758 |
| ADJMP003 | 11384C |
| KMJ7P003 | 114CD4 |
| KMJ7V001 | 114970 |
| KSJBI009 | 113F8C |
| KSJBP005 | 113ABC |
| KSJBP007 | 113B1C |
| KSJ3P008 | 113DD4 |
| KSJ3P010 | 113F1C |

La libération du tampon (bit 0) ne supprime donc pas le témoin de perte (bit 2) dans ces chemins. Ne pas le traiter comme un simple indicateur instantané de tampon plein. Un effacement par initialisation globale de RAM, par écriture indirecte ou autre service reste à examiner. Aucune affirmation de persistance après coupure ou effacement DTC.

## 3. Origine de la pile système : vérification des vecteurs BIN

Lecture des 256 mots longs alignés de la première zone de 400 hex octets de chaque BIN; recherche des destinations égales au début du gestionnaire d'exception et à son adresse +2 (premier MOVE.L du lot 66). Les neuf ROM donnent les mêmes groupes de numéros de vecteurs, non une simple comparaison des symboles.

| ROM | Première entrée | Entrée de copie directe |
|---|---|---|
| ADJMP002 / ADJMP003 | 1040A4 | 1040A6 |
| KMJ7P003 | 1053C6 | 1053C8 |
| KMJ7V001 | 1054BA | 1054BC |
| KSJBI009 / KSJBP007 / KSJ3P010 | 104092 | 104094 |
| KSJBP005 | 10406E | 104070 |
| KSJ3P008 | 1040BE | 1040C0 |

Dans chaque BIN :
- vecteurs 2–4, 9–15, 24 et 48–58 : première entrée (22);
- vecteurs 5–8 et 25–47 : entrée de copie directe (27).

Total 49 entrées de vecteurs par ROM, 441 correspondances sur les neuf ROM. Exemple ADJMP002 : offsets BIN 0008, 000C, 0010 donnent 001040A4, offsets 0014–0020 donnent 001040A6. Les deux mots longs sont partagés par de nombreuses causes d'exception; impossible d'attribuer une cause unique sur la seule présence d'une valeur non nulle. Il faut établir le format de cadre CPU, son éventuel numéro de vecteur et la validité/fraîcheur de la copie avant toute interprétation. Ne pas ajouter deux DTC pour ces deux valeurs.

## 4. Préparation de la lecture complémentaire pour le logiciel

Le fichier mems2jprotocol.h (base ci-dessus, lignes 110–140) confirme le format 23/63 sans adresse retournée, la longueur de 1 à 34 octets, le stockage brut et la conversion scalaire signée. Ram2JTracker (513–614) maintient une seule requête en attente, conserve la réponse tardive, l'identité de la requête et la séquence de réception, et ne projette pas une adresse absolue sur une identité contradictoire.

Plan statique candidat, non envoyé à un ECU :
- tampon : un octet à l'adresse du tableau, masque 04;
- deux avertissements : deux octets contigus dès l'adresse remplacement, masques du lot 66 (02/02 sur ADJ, 01/04 sur KMJ, 10/10 sur KSJ);
- structure : un octet, masque 08 sur ADJ et KMJ7P003, 20 sur les KSJ; KMJ7V001 non attribué;
- pile : huit octets, deux mots longs bruts big-endian, pas d'interprétation signée ni de défaut inventé.

Toutes ces plages sont contenues dans les limites RAM antérieurement documentées au lot 64. Ces longueurs respectent la limite logicielle 34; cela ne prouve pas l'acceptation réelle par chaque ECU. Plusieurs fenêtres peuvent avoir une longueur identique (1 ou 2 octets, dont une fenêtre existante de 2) : la taille seule ne peut jamais identifier l'adresse; conserver strictement la corrélation de la requête, vérifier également les doublons après réponse terminale avant raccordement. Prévoir cas zéro valide, autres bits seuls, deux avertissements indépendants, 7F 23, 7F 23 78, trame tronquée, réponse tardive, identité contradictoire, effacement DTC sans nouvelle lecture. Une lecture indisponible ne signifie pas absence d'erreur. L'absence de carte RAM n'interdit ni connexion, ni 21/61, ni DTC communs. Aucun changement de code dans ce lot.

## Suite

Recherche du chemin indirect d'export, initialisation/effacement du témoin de perte, format du cadre d'exception et attribution structure KMJ7V001. Priorité à l'exploitation des nouvelles informations dans les données existantes, en distinguant DTC, avertissements et valeurs internes. Le compteur 61/19 reste 81. Aucune validation sur ECU, compilation ou test automatisé; aucune modification de DLL, programme, affichage ou workflow. Aucun run manuel.
