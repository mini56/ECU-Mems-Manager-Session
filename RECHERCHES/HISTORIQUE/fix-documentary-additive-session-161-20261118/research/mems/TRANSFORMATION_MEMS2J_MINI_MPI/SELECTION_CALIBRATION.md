# Routines de sélection — lots 16 à 18
ADJMP002 : sub_110F2C lit $318(a5), divs.w #4. sub_1017D8 initialise A5 et ($28).w à 0x116400. sub_1017E4 lit ($8E).w, utilise le premier mot à 0x114600 comme diviseur, contrôle le reste et les limites, puis affecte le pointeur A5 et ($28).w. Appel au démarrage 0x103D3E–0x103D4A ; boucle 0x103D84 recharge A5. A5 référence la calibration active. La persistance du sélecteur n'est pas démontrée.
| Firmware | Début zone | Adresse initiale A5 | Intervalle octets | Initialisation / sélection |
|---|---|---|---:|---|
| ADJMP002 | 114600 | 116400 | 7680 | 1017D8 / 1017E4 |
| ADJMP003 | 114700 | 116600 | 7936 | 1017D8 / 1017E4 |
| KMJ7P003 | 115C00 | 119900 | 15616 | 101ED0 / 101EDC |
| KMJ7V001 | 115800 | 119500 | 15616 | 101E98 / 101EA4 |
| KSJ3P008 | 114D00 | 116B00 | 7680 | 1017C8 / 1017D4 |
| KSJ3P010 | 114E00 | 116C00 | 7680 | 1017DA / 1017E6 |
| KSJBI009 | 115300 | 118F00 | 15360 | 1017DA / 1017E6 |
| KSJBP005 | 114A00 | 118600 | 15360 | 1017C8 / 1017D4 |
| KSJBP007 | 114A00 | 118600 | 15360 | 1017DA / 1017E6 |
Les entrées sélection sont déduites des séquences homologues, à vérifier si utilisées opérationnellement. Pointeur RAM 0x28 / sélecteur 0x8E pour ADJ et KSJ sauf KSJBI009 (0x7C / 0xE2) ; KMJ 0x30 / 0xA8.
Les neuf BIN ont exactement la longueur du code jusqu'au début de zone ci-dessus (base ROM 0x100000). Aucun ne contient les octets de cette zone ou de l'adresse initiale. Les cinq intervalles doubles suggèrent des emplacements supplémentaires ; nombre et contenu effectifs inconnus. Ne pas confondre réservation et présence d'une calibration.
