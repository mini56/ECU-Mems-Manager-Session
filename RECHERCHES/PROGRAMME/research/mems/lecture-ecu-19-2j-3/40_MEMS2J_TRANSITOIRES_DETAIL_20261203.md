# MEMS 2J — corrections transitoires détaillées et défaut liquide
03/12/2026. Suite des rapports 38/39, base 1b1854a458c3f02f1ec70abbc5255c39c807b9f8. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

Six mots signés contigus vérifiés dans les sept XF3 VOLATILE STORAGE et les neuf ASM : papillon rapide, pression rapide, moyenne, lente, angle papillon filtré pour l'asynchrone, compteur asynchrone. Les quatre premiers ×0,01 %, cinquième ×0,01 degré, dernier ×1 (signé). Pour les deux KSJ3 sans XF3, mêmes écritures homologues des quatre corrections et même utilisation du filtre; unités reprises des sept variantes documentées, à vérifier sur véhicule.

| ROM | Fenêtre RAM (12 octets) | Écriture papillon / pression rapide / moyenne / lente | Soustraction angle filtré |
|---|---|---|---|
| ADJMP002 | 0414–041F | 1112A0 / 1111E0 / 111222 / 111264 | 111396 |
| ADJMP003 | 041E–0429 | 111392 / 1112D2 / 111314 / 111356 | 111488 |
| KMJ7P003 | 04BC–04C7 | 1126C4 / 112604 / 112646 / 112688 | 1127BA |
| KMJ7V001 | 04C2–04CD | 11301C / 112FB0 / 112FD6 / 112FFC | 113106 |
| KSJBI009 | 046E–0479 | 11118E / 111122 / 111148 / 11116E | 111284 |
| KSJBP005 | 041A–0425 | 111168 / 1110FC / 111122 / 111148 | 111252 |
| KSJBP007 | 041A–0425 | 1111A4 / 111138 / 11115E / 111184 | 11129A |
| KSJ3P008 | 042A–0435 | 1116E0 / 111674 / 11169A / 1116C0 | 1117CA |
| KSJ3P010 | 0428–0433 | 1115A0 / 111534 / 11155A / 111580 | 111696 |

Remplacement de la dernière fenêtre 23 de 2 octets (compteur seul) par 12 octets (six mots). Cinq fenêtres conservées, longueurs distinctes 16/32,8,10,1,12. Pas de nouvelle requête par cycle, 10 octets utiles supplémentaires sur cette fenêtre, pas de changement de la voie 21, pas de lecture absolue devinée pour un firmware inconnu. Les données sont projetées par le registre partagé additional2JFields : received2JDisplayRows, Analyse (analysistab_impl_part3.inc), CSV (logger.cpp), conservation JSON existante. Les nouveaux champs suivent les anciens pour conserver les colonnes existantes. Aucune substitution aux deux cadrans transitoires historiques; aucune modification de leur comportement, de leur échelle ou de la géométrie des pages.

DTC 61/19 offset 12 masque 04 : remplacement du libellé ambigu par « Température liquide : présent », preuve rapport 39. Pas de restriction sur identité ou longueur minimale au-delà des octets nécessaires à ce bit. Masque 02 toujours brut. Les autres interprétations discutables du rapport 39 ne sont pas modifiées à ce stade : absence de preuve exhaustive, notamment pour d'autres variantes et longueurs.

Tests sources : plan 9 ROM, adresses et tailles, 6 mots signés, facteur, zéro, compteur signé, réponse courte refusée, bit liquide isolé sans identité, bit voisin non attribué. Contrôles statiques seulement. Aucun run ni compilation ni test matériel, DLL et version 341 inchangées.
