# Lot 130 — qualification des défauts de cohérence des températures huile et liquide

05/12/2026. Base a06c3173b707f1a4da50392e489363b27bf8de95. AGENTS.md, registre, index, lots 39, 53, 55, 59, 60, 76, 87, 91 et 129 consultés. Question nouvelle : quelle est la cause exacte des deux défauts déjà décodés dans le second groupe 61/19 ? Les anciennes correspondances de bits ne sont pas recomptées. Neuf ASM et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 relus aux routines concernées et aux descripteurs 21/00.

## Deux critères diagnostiques distingués de la tension électrique

ADJMP002 sub_105CCC et sub_1060A8 : soustraction du mot de température acquise (ai_oil_temp / ai_coolant_temp) au mot utilisé (ms_oil_temp / ms_coolant_temp), valeur absolue signée puis CMPi.W #$32 ; BLE sur la branche de concordance. Sur le chemin qui dépasse 50 unités brutes, trois BSET successifs : drapeau moteur de sonde, registre capteurs détectés et registre capteurs mémorisés. La branche de concordance recopie la valeur acquise dans la valeur utilisée sans effacer ces bits. La comparaison est effectuée à une phase déterminée de l'automate, pas à tout instant. Le XF3 donne aux deux mots une échelle 0,1 °C et le même décalage -273,2 °C ; le décalage s'annule dans la différence. Seuil strict >5 °C dans cette routine, non un seuil universel permettant de déclarer une panne sur toute mesure instantanée. Une différence peut aussi correspondre à un fonctionnement transitoire normal ou à un remplacement déjà actif.

| ROM | Huile utilisée / acquise RAM | Liquide utilisé / acquis RAM | CMP huile / liquide | BSET détecté huile / liquide | Branche concordance huile / liquide | Table 21/00 |
|---|---|---|---|---|---|---|
| ADJMP002 | 02A2/0060 | 02B2/005C | 105CDC/1060B8 | 105CE8/1060C6 | 105CFA/1060D8 | 11177E |
| ADJMP003 | 02A2/0060 | 02B2/005C | 105CDC/1060B8 | 105CE8/1060C6 | 105CFA/1060D8 | 111870 |
| KMJ7P003 | 0342/0068 | 0350/0064 | 106C08/106FD2 | 106C14/106FE0 | 106C26/106FF2 | 112B9E |
| KMJ7V001 | 0346/0068 | 0354/0064 | 106CFC/1070AC | 106D08/1070BA | 106D1A/1070CC | 113540 |
| KSJ3P008 | 02BA/0060 | 02C8/005C | 105EEE/10629E | 105EFA/1062AC | 105F0C/1062BE | 11204C |
| KSJ3P010 | 02BA/0060 | 02C8/005C | 105EC2/106272 | 105ECE/106280 | 105EE0/106292 | 111F2E |
| KSJBI009 | 0302/00B4 | 0310/00B0 | 105EC2/106272 | 105ECE/106280 | 105EE0/106292 | 111B1C |
| KSJBP005 | 02AE/0060 | 02BC/005C | 105E9E/10624E | 105EAA/10625C | 105EBC/10626E | 111AD4 |
| KSJBP007 | 02AE/0060 | 02BC/005C | 105EC2/106272 | 105ECE/106280 | 105EE0/106292 | 111B32 |

Adresses hexadécimales. Facteurs XF3 vérifiés aux lignes (liquide acquis, huile acquise, liquide utilisé, huile utilisée) : ADJMP002 881/893/1047/1055 ; ADJMP003 886/898/1056/1064 ; KMJ7P003 924/936/1100/1108 ; KMJ7V001 912/924/1072/1080 ; KSJBI009 884/896/1053/1061 ; KSJBP005/007 892/904/1058/1066. KSJ3 : mêmes instructions de comparaison et descripteurs homologues, échelle corroborée par les autres variantes, pas de XF3 indépendant. Les neuf descripteurs 21/00 (dix champs de deux octets) confirment l'ordre liquide utilisé/acquis puis huile utilisée/acquise et les adresses exactes du tableau.

## Exploitation et limites de l'état du défaut

| Composant | Défaut électrique (61/19) | Défaut de cohérence (61/19) |
|---|---|---|
| Liquide | offsets 4/8/12 masque 04 | 23/25 masque 01 |
| Huile | offsets 4/8/12 masque 10 | 23/25 masque 04 |

La routine de concordance des deux températures n'efface pas les bits du second groupe dans les neuf ASM : une température redevenue cohérente ne garantit pas la disparition immédiate du défaut détecté. Le balayage direct a trouvé BCLR du bit 3 MAP dans les neuf variantes mais aucun BCLR des bits 0/2 de ce registre. Les initialisations et écritures indirectes n'ont pas été exhaustivement exclues. Ne pas qualifier les deux bits comme mesure instantanée ou comme court-circuit. Les libellés historiques sont conservés sans changement. La recherche d'un bit 1 propre à l'air admission n'a pas apporté de nouvelle attribution : les 7 XF3 désignent le bit de synchro dans le premier octet historique, pas le bit 1 du deuxième ; le chemin air admission déjà prouvé au lot 76 n'écrit pas directement le second groupe. Ne pas le recompter ni modifier un libellé ancien sans accord.

Le décodeur mems2jprotocol.h:1114–1123 projette déjà les quatre mesures de 61/00 aux offsets 2,4,6,8. Les champs utilisés peuvent aussi être rafraîchis par 61/01 et 61/02 : ne pas soustraire des valeurs d'âges différents. Pour un futur enrichissement de l'aide diagnostique, exploiter la paire issue d'une même réponse 61/00 complète et validée, en utilisant les mots bruts ou les facteurs documentés. Indiquer un écart observé, pas un nouveau DTC ni une certitude de panne fondée sur le seuil seul. Pour affirmer que le test interne était actif, qualifier la phase de son automate ou utiliser le bit de défaut effectivement reçu ; les conditions d'entrée exactes du test ne sont pas encore requalifiées. Aucun besoin de nouvelle requête ni d'adresse RAM extrapolée. Pas de restriction sur les firmwares inconnus.

Résultat : deux causes précises mieux qualifiées pour des DTC déjà présents, zéro nouveau DTC, quatre mesures déjà intégrées, aucun changement de production. Une future intégration de l'explication dans l'aide/rapport est à distinguer d'une modification des libellés ou de l'affichage, qui n'est pas effectuée ici. Pas de validation matérielle, compilation ou run. Les résultats restent documentaires.
