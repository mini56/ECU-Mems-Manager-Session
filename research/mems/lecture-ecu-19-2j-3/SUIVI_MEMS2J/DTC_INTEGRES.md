# Inventaire statique des DTC intégrés

Source : [`mems2jprotocol.h`](../../../../mems2jprotocol.h), base `7742e75c5e59087fb7035b969be2c94f463c5ac0`. 81 couples offset/masque, 81 uniques, 78 dans les réponses documentées de 28 octets. Les trois entrées à 28 sont héritées et non établies sur les neuf firmwares. Les libellés ci-dessous sont ceux du code, pas une certification de chaque attribution. En particulier air admission second groupe reste non démontré. Les offsets comptent les deux octets 61 19.

| Offset | Masque | Libellé existant | Qualification |
|---:|---|---|---|
| 4 | 0x40 | Température extérieure : tension basse | Programmé |
| 4 | 0x20 | Alimentation : tension basse | Programmé |
| 4 | 0x10 | Température huile : tension basse | Programmé |
| 4 | 0x04 | Température liquide : tension basse | Programmé |
| 4 | 0x02 | Pression atmosphérique : tension basse | Programmé |
| 4 | 0x08 | Température carburant : tension basse | Programmé |
| 4 | 0x80 | Purge : tension basse | Programmé |
| 3 | 0x01 | VIS 1 : tension basse | Programmé |
| 4 | 0x01 | Système : tension basse | Programmé |
| 5 | 0x80 | Batterie : tension basse | Programmé |
| 5 | 0x10 | Lambda banc 1 : tension basse | Programmé |
| 5 | 0x08 | Cliquetis : tension basse | Programmé |
| 5 | 0x20 | Lambda banc 2 : tension basse | Programmé |
| 5 | 0x40 | Potentiomètre EGR : tension basse | Programmé |
| 5 | 0x04 | Papillon : tension basse | Programmé |
| 5 | 0x02 | Air admission : tension basse | Programmé |
| 5 | 0x01 | MAP : tension basse | Programmé |
| 8 | 0x40 | Température extérieure : tension haute | Programmé |
| 8 | 0x20 | Alimentation : tension haute | Programmé |
| 8 | 0x10 | Température huile : tension haute | Programmé |
| 8 | 0x04 | Température liquide : tension haute | Programmé |
| 8 | 0x02 | Pression atmosphérique : tension haute | Programmé |
| 8 | 0x08 | Température carburant : tension haute | Programmé |
| 8 | 0x80 | Purge : tension haute | Programmé |
| 7 | 0x01 | VIS 1 : tension haute | Programmé |
| 8 | 0x01 | Système : tension haute | Programmé |
| 9 | 0x80 | Batterie : tension haute | Programmé |
| 9 | 0x10 | Lambda banc 1 : tension haute | Programmé |
| 9 | 0x08 | Cliquetis : tension haute | Programmé |
| 9 | 0x20 | Lambda banc 2 : tension haute | Programmé |
| 9 | 0x40 | Potentiomètre EGR : tension haute | Programmé |
| 9 | 0x04 | Papillon : tension haute | Programmé |
| 9 | 0x02 | Air admission : tension haute | Programmé |
| 9 | 0x01 | MAP : tension haute | Programmé |
| 11 | 0x01 | VIS 1 : présent | Programmé |
| 12 | 0x80 | Purge : présent | Programmé |
| 12 | 0x40 | Température extérieure : présent | Programmé |
| 12 | 0x20 | Alimentation : présent | Programmé |
| 12 | 0x10 | Température huile : présent | Programmé |
| 12 | 0x08 | Température carburant : présent | Programmé |
| 12 | 0x04 | Température liquide : présent | Programmé |
| 12 | 0x02 | Pression atmosphérique : présent | Programmé |
| 12 | 0x01 | Système : présent | Programmé |
| 13 | 0x80 | Batterie : présent | Programmé |
| 13 | 0x40 | Potentiomètre EGR : présent | Programmé |
| 13 | 0x20 | Lambda banc 2 : présent | Programmé |
| 13 | 0x10 | Lambda banc 1 : présent | Programmé |
| 13 | 0x08 | Cliquetis : présent | Programmé |
| 13 | 0x04 | Papillon : présent | Programmé |
| 13 | 0x02 | Air admission : présent | Programmé |
| 13 | 0x01 | MAP : présent | Programmé |
| 15 | 0x01 | VIS/VVT : incohérence détectée | Programmé |
| 15 | 0x02 | Étage de commande : déclenchement détecté (bit 1) | Programmé |
| 15 | 0x04 | Étage de commande groupe A : déclenchement détecté | Programmé |
| 15 | 0x08 | Étage de commande groupe B : déclenchement détecté | Programmé |
| 15 | 0x10 | Étage de commande groupe C : déclenchement détecté | Programmé |
| 19 | 0x01 | VIS/VVT : historique (incohérence) | Programmé |
| 19 | 0x02 | Étage de commande : historique (bit 1) | Programmé |
| 19 | 0x04 | Étage de commande : historique (bit 2) | Programmé |
| 19 | 0x08 | Étage de commande : historique (bit 3) | Programmé |
| 19 | 0x10 | Étage de commande : historique (bit 4) | Programmé |
| 23 | 0x08 | MAP : présent (second groupe) | Programmé |
| 23 | 0x04 | Température huile : présent (second groupe) | Programmé |
| 23 | 0x02 | Air admission : présent (second groupe) | Attribution non certifiée |
| 23 | 0x01 | Température liquide : présent (second groupe) | Programmé |
| 25 | 0x08 | MAP : historique | Programmé |
| 25 | 0x04 | Température huile : historique | Programmé |
| 25 | 0x02 | Air admission : historique | Attribution non certifiée |
| 25 | 0x01 | Température liquide : historique | Programmé |
| 24 | 0x02 | Synchronisation moteur : historique | Programmé |
| 27 | 0x01 | Vitesse route : historique | Programmé |
| 27 | 0x02 | Communication boîte auto : historique | Programmé |
| 26 | 0x01 | Vitesse route : présent | Programmé |
| 26 | 0x02 | Communication boîte auto : présent | Programmé |
| 26 | 0x10 | Correction carburant banc 1 : présent | Programmé |
| 26 | 0x20 | Correction carburant banc 2 : présent | Programmé |
| 27 | 0x10 | Correction carburant banc 1 : historique | Programmé |
| 27 | 0x20 | Correction carburant banc 2 : historique | Programmé |
| 28 | 0x01 | Vitesse route : historique | Hérité, hors layout |
| 28 | 0x02 | Communication boîte auto : historique | Hérité, hors layout |
| 28 | 0x10 | Correction carburant : historique | Hérité, hors layout |
