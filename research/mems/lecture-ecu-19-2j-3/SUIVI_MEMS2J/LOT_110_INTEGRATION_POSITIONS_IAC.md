# Lot 110 — trois positions stockées du moteur pas à pas

04/12/2026. Base `e3dbfbefa1410e418c1e5e7b6615cccc7162b234`. AGENTS.md, registre, index, lots 48, 109 et rapports 36/38 consultés. Réutilisation des preuves XF3 et ASM du lot 48, vérification ciblée des voies de lecture : neuf BIN lus en base64, descripteurs 21 décodés depuis les adresses du rapport 36 (identifiant, permissions, nombre de segments puis adresse, espace, longueur). Aucun segment RAM direct ne recouvre les trois mots recherchés; 61/12 exporte uniquement la position courante. Aucun nouveau balayage de fonctionnement interne.

| ROM | Forcée / sélectionnée / commandée (RAM) | Courante 61/12 | Entrées 21 |
|---|---|---:|---|
| ADJMP002 | 00C6 / 00CC / 00D0 | 00DC | 32 |
| ADJMP003 | 00C6 / 00CC / 00D0 | 00DC | 32 |
| KMJ7P003 | 00E2 / 00E8 / 00EC | 00F8 | 34 |
| KMJ7V001 | 00E2 / 00E8 / 00EC | 00F8 | 33 |
| KSJBI009 | 0118 / 011E / 0122 | 012E | 33 |
| KSJBP005 | 00C6 / 00CC / 00D0 | 00DC | 33 |
| KSJBP007 | 00C6 / 00CC / 00D0 | 00DC | 33 |
| KSJ3P008 | 00C6 / 00CC / 00D0 | 00DC | 32 |
| KSJ3P010 | 00C6 / 00CC / 00D0 | 00DC | 33 |

Sources archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Les sept XF3 nomment stp_force_position, stp_sel_position, stp_cmd_position, SW facteur 0,5 pas. Les deux KSJ3 ont les copies homologues prouvées au lot 48, relues au lot 109 (104C0A/104D32 et 104BDE/104D06). La consigne commandée ou forcée peut rester stockée hors forçage : ne pas en déduire une action en cours. Aucun lien physique certifié entre position estimée et déplacement réel.

## Intégration
Trois champs indépendants ajoutés, nouvelle fenêtre finale 23/63 de 14 octets (12 utiles pour couvrir les trois mots, deux octets supplémentaires conservés bruts afin de maintenir des longueurs distinctes dans le plan). Adresse de départ égale au mot forcé; bornes RAM établies au rapport 38, aucune écriture. Toutes les fenêtres précédentes inchangées. 13 fenêtres au lieu de 12, 34 ID ordinaires, toujours au plus un 23 par cycle. Une rotation nominale complète coûte désormais 117 requêtes (104 ordinaires +13 RAM), contre 108 auparavant; aucune accélération revendiquée. Le choix de cette fenêtre supplémentaire préserve les anciens formats bruts et les mesures précédentes. Catalogue commun, rapport, journal et analyse via consommateurs existants, invalidation après refus ou effacement. Aucun DTC ajouté, aucune commande active, aucun remplacement de idle_steps. Anciens libellés, géométrie, DLL et autres familles inchangés. Les trois nouveaux libellés français restent à traduire.

## Vérification
Tests sources adaptés aux 13 fenêtres, boucles de retour sur une fenêtre précédente calculées d'après la taille du plan au lieu de 11 codé en dur. Vecteurs signés et demi-pas, réponse tronquée, indépendance de 61/12, preuves JSON, disponibilité et invalidation. Contrôle du diff uniquement, pas de compilation ni exécution, ni essai matériel. 81 correspondances DTC conservées. Pas de run, Setup ni publication. La récupération après absence définitive de réponse RAM, la libération active sûre et la remise à zéro des adaptations restent ouvertes.
