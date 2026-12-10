# Lot 23 — Comparaison moteur Mini / VVC / KV6
Source ZIPMM2.zip utilisateur, rouvert le 10/12/2026. Images standard, hors Lotus Kumschick. Offsets XF3 du lot 12, bases et identifiants du lot 22. Lecture mots BE ; échelles XF3.
| Calibration | cc | seuil seq rpm | hyst seq rpm | seuil groupé rpm | hyst groupé rpm | fin cycle degrés |
|---|---:|---:|---:|---:|---:|---:|
| adhme002 | 1275 | 10000 | 300 | 10000 | 0 | 200 |
| adhme005 | 1275 | 10000 | 300 | 10000 | 0 | 200 |
| ksh8e005 / kshbe005 | 1797 | 10000 | 0 | 10000 | 0 | 540 |
| ksh8e008 / kshbe008 | 1797 | 10000 | 0 | 10000 | 0 | 540 |
| knh7e012 / kph7e012 | 2497 | 10000 | 0 | 0 | 0 | 590 |
Mini et VVC KSJBP : angles cylindres 0/540/180/360 degrés ; corrections injection quatre fois 100%. KV6 quatre premiers angles 0/600/480/360 ; quatre premières corrections 100%. Les seuils ne suffisent pas à établir les comportements effectifs. KSJ3 exclus des extractions faute de XF3.
Comparaison code : référence ADJMP002, 2579 blocs non chevauchants de 32 octets (alignés dans la référence, au moins 5 valeurs d'octet distinctes). Recherche de chaque bloc exact n'importe où dans la zone code de chaque image, avant la frontière de calibration. Comptage par bloc de référence, doublons éventuels conservés.
| Firmware | taille code octets | blocs retrouvés / 2579 |
|---|---:|---:|
| ADJMP002 | 83456 | 2579 |
| ADJMP003 | 83712 | 847 |
| KSJ3P008 | 85248 | 320 |
| KSJ3P010 | 85504 | 326 |
| KSJBP005 | 84480 | 325 |
| KSJBP007 | 84480 | 327 |
| KMJ7P003 | 89088 | 251 |
Ce test mesure des chaînes binaires identiques, non une proportion de fonctions communes ; les déplacements d'adresses et réallocations peuvent modifier les octets sans changer la sémantique. Les zones code sont distinctes : le transfert brut d'une calibration entre familles n'est pas justifié. Prochaine cible : comparer les définitions de tables, puis les routines moteur homologues pour distinguer logique spécifique et simple changement de paramètres. Aucune commande ECU, écriture de calibration ou validation physique.
