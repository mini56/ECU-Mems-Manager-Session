# Lot 100 — vitesse véhicule et quatre mesures VVC

04/12/2026. Base 7d2b3f8480e403ea585b3c721c6b34fd7451ba7c. AGENTS.md, registre et rapport 35 consultés. Vérification ciblée des descripteurs BIN et XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Aucun nouveau balayage général de ROM.

## Vitesse et positions 61/11

| ROM | Descripteur 0D (premier) | Octet RAM | Descripteur 11 | Mots AAC/vilebrequin |
|---|---|---|---|---|
| ADJMP002 | 1117FE | 00A5 | 11189E | 00EE / 008A |
| ADJMP003 | 1118F0 | 00A5 | 111990 | 00EE / 008A |
| KMJ7P003 | 112C1E | 00BF | 112CD6 | 0088 / 00A4 |
| KMJ7V001 | 1135C0 | 00BF | 113618 | 0088 / 00A4 |
| KSJBI009 | 111B9C | 00F9 | 111C3C | 0140 / 00DE |
| KSJBP005 | 111B54 | 00A5 | 111BF4 | 00EE / 008A |
| KSJBP007 | 111BB2 | 00A5 | 111C52 | 00EE / 008A |
| KSJ3P008 | 1120CC | 00A5 | 11216C | 00EE / 008A |
| KSJ3P010 | 111FAE | 00A5 | 11204E | 00EE / 008A |

Sept XF3 : mc_vehicle_speed SW, facteur 1, plage 0–255 kmh, adresse du mot = octet exporté moins un. Les deux KMJ répètent le descripteur 0D, même adresse (112C5E / 113600). Les deux KSJ3 sans XF3 ont des producteurs homologues du mot à A4 (10287C / 10288E), comparés à ADJMP002 10288C, KMJ7P003 102F84 et KSJBI009 10288E : division et constante 22882620 identiques. Nouveau champ vitesse en km/h de l'octet transmis, sans reconstruction du poids fort. Le dépassement éventuel de 255 ne peut être distingué par cet octet; pas de garantie de saturation du mot. speed_raw conservé.

Positions 61/11 : les sept XF3 donnent cam_position SW facteur 1, plage -1..10, unité NULL; cr_crank_position SW facteur 10, plage déclarée -100..710 degrés. Les neuf descripteurs concordent. Les deux champs sont déjà décodés : pas de doublon et pas de modification de facteur. Une position fractionnaire affichée par PSCAN ne suffit pas à remplacer l'échelle documentée; le sens physique de cam_position reste à vérifier.

## VVC 61/25

| ROM | Descripteur | 4 adresses dans l'ordre |
|---|---|---|
| KSJBI009 | 111CF8 | 04B2 / 04A4 / 04A2 / 04A0 |
| KSJBP005 | 111CB0 | 045E / 0450 / 044E / 044C |
| KSJBP007 | 111D0E | 045E / 0450 / 044E / 044C |
| KSJ3P008 | 112218 | 046E / 0460 / 045E / 045C |
| KSJ3P010 | 11210A | 046C / 045E / 045C / 045A |

Les trois XF3 disponibles identifient ces mots VOLATILE STORAGE : vvt_reqd_period, vvt_meas_period, vvt_start_angle, vvt_end_angle; SW facteur 0,1 degrés, plage documentaire 0–720. Exclure les symboles de calibration portant les mêmes adresses. Deux KSJ3 sans XF3 : producteurs homologues de KSJBP005 aux adresses 111976/105B06/105798/1057AE, KSJ3P008 111EEE/105B56/1057E8/1057FE, KSJ3P010 111DD0/105B2A/1057BC/1057D2. Même ordre des quatre mots, même addition 1C20 (7200) dans le calcul de période. Quatre nouveaux champs sur réponse positive de longueur 10 (61+25+8), pas de liste d'autorisation par identité. Aucune attribution des angles à un PMH ou à un événement soupape physique non vérifié. Les quatre autres ROM examinées n'ont pas de descripteur 25 dans cette table. Toute autre réponse positive garde ses octets et le champ cam_raw historique si le premier mot est reçu. Aucun zéro fabriqué après refus.

## Intégration et limites

Cinq nouvelles projections par requêtes déjà prévues. Catalogue complémentaire existant, journal, rapport et Analyse via le catalogue. Pas de modification des anciens libellés, géométrie, DLL, autres familles, workflow, Setup, publication ni run manuel. Onze fenêtres RAM inchangées. Aucun DTC nouveau, 81 correspondances conservées. Tests sources : 256 valeurs vitesse, absence de byte, quatre mots VVC, conservation JSON et affichage, réponse courte et refus, zéro et mots signés atypiques. Non compilés, non exécutés. Valeurs physiques, unités de position AAC, mesure réelle en mouvement, traduction des libellés et validation matérielle restent nécessaires. Test de régulation ralenti non attribué. Prochaine priorité : contrôle global des raccordements et cadence d'acquisition, puis qualification ciblée des lacunes restantes.
