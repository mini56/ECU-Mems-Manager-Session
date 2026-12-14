# Lot 113 — retour de commande de purge et regroupement des lectures

04/12/2026. Base `1a64827f43ee6ad4412bcf31bde0a1dbe3f882f3`. AGENTS.md, registre, index, lots 45/48/110–112 consultés. Réutilisation des preuves du lot 48, vérification ciblée de la possibilité de lire les informations de purge déjà documentées. Aucune commande active.

| ROM | Rapport sélectionné SW / sortie bit 1 | Durées ouverture / fermeture SW | Écriture rapport / BSET sortie / stockage fermeture |
|---|---|---|---|
| ADJMP002 | 00BC / 00C0 | 03C6 / 03C8 | 10414E / 1041A4 / 10420C |
| ADJMP003 | 00BC / 00C0 | 03D0 / 03D2 | 10414E / 1041A4 / 10420C |
| KMJ7P003 | 00DA / 00DC | 046E / 0470 | 105660 / 1056B6 / 10571E |
| KMJ7V001 | 00DA / 00DC | 0476 / 0478 | 105754 / 1057AA / 105812 |
| KSJBI009 | 0110 / 0112 | 0422 / 0424 | 104334 / 10438A / 1043F2 |
| KSJBP005 | 00BC / 00C0 | 03CE / 03D0 | 104310 / 104366 / 1043CE |
| KSJBP007 | 00BC / 00C0 | 03CE / 03D0 | 104334 / 10438A / 1043F2 |
| KSJ3P008 | 00BC / 00C0 | 03E0 / 03E2 | 104360 / 1043B6 / 10441E |
| KSJ3P010 | 00BC / 00C0 | 03DC / 03DE | 104334 / 10438A / 1043F2 |

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, neuf ASM relus dans les séquences du lot 48, sept XF3 pg_act_duty_ratio et pg_ctrl_on_time/pg_ctrl_off_time. Facteur 0,01 % et 1 ms; les deux KSJ3 homologues utilisent la même multiplication/division et stockage. Bit 1 : demande logicielle de sortie, non tension mesurée ni preuve d'ouverture physique. Le rapport sélectionné tient compte du forçage si actif, mais ne prouve pas à lui seul un forçage. Les intervalles sont calculés, les valeurs signées anormales restent telles que reçues. Aucun nouveau DTC. Ne pas remplacer purge_requested_percent de 61/16. Les neuf tables 21 (295 descripteurs, sentinelles FF FF) ne donnent pas de segment RAM direct des deux octets du rapport sélectionné ou du bit de sortie; aucun export direct du byte d'état PWM testé. La vérification ne couvre pas les copies indirectes. Les durées sont documentées comme lecture RAM, leur présence indirecte ailleurs n'est pas exclue.

## Intégration et cadence
Quatre nouvelles observations : rapport sélectionné, commande logique, durée calculée d'ouverture, durée calculée de fermeture. Les deux premières partagent la fenêtre des positions IAC étendue de 14 à 24 octets, depuis le rapport de purge; les positions d'origine gardent leur adresse, facteur et libellé. Les 14 octets d'origine sont inclus (écart 8 ou 10), les anciens journaux restent lisibles. Le paquet brut porte désormais une nouvelle adresse/longueur; aucun ancien libellé ou disposition de page modifié. Les deux durées ont une nouvelle fenêtre 4 octets en fin de rotation. Les longueurs 24 et 4 sont distinctes des 12 autres fenêtres et restent dans la limite 34 du rapport 38. 14 fenêtres, 34 ID, 126 requêtes nominales au lieu de 117. Deux fenêtres supplémentaires séparées auraient donné 135 requêtes; le regroupement en évite une. Aucune mesure de vitesse réelle. Aucun changement de rythme des lectures ordinaires ni de corrélation des réponses.

Catalogue commun, garde des preuves complémentaires, journal/rapport/Analyse via chemins existants. Tests sources des neuf adresses, valeurs signées, réponses tronquées, coexistence des positions IAC et de la consigne normale 61/16, journalisation et invalidation après effacement. Aucun test compilé ni exécuté. 81 DTC conservés. Pas de modification DLL, autres familles, workflow, Setup, publication ni run. Les quatre nouveaux libellés restent à traduire.

## Commandes actives
Le contrôle des producteurs du signal de cancellation confirme, dans sept ROM à tables et KSJ3P008, des changements liés à l'état de session (par exemple ADJMP002 10CD66/10CDE6/10CE12 ; KSJ3P008 10D2F0/10D370/10D39C). Les producteurs au même bit dans KMJ7V001 ne sont pas homologues (10E130,10E172,10E1CE etc.) : ne pas extrapoler une commande universelle. Aucune libération individuelle supplémentaire établie; aucune commande active ajoutée. Pas de validation matérielle. Les limites des lots 49–52, 108 et 112 restent ouvertes.

**Erratum du lot 127 :** la conclusion sur KMJ7V001 ci-dessus provenait du contrôle du mauvais bit de 065A. La cancellation utilise le bit 5, non le bit 4. Les producteurs 10EAC6/10EB46/10EB72 sont homologues et le consommateur 10E068–10E09A appelle la libération IAC indépendamment de d6. Voir [lot 127](LOT_127_LIBERATION_GLOBALE_SESSION.md). Ce mécanisme est global et ne prouve pas l'arrêt individuel.
