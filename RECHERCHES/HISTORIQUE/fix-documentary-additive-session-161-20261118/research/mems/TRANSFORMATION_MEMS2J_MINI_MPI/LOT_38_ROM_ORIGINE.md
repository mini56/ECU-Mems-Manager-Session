# Lot 38 — Remplacement strict à l'emplacement ROM d'origine
11/12/2026. Rectification impérative utilisateur : remplacer le firmware à son emplacement d'origine, sans modification physique. Exclure RAM de substitution, redirection, changement mémoire, cartographies seules et toute autre solution. Aucun essai ECU.

## Comparaison binaire directe
Source : six BIN archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J. Fichiers décodés depuis base64, tailles 83456/83712/85504/85248/84480/84480 selon ordre ADJMP002/003 KSJ3P010/008 KSJBP005/007. BIN code uniquement, base ROM 100000 ; comparer min(longueurs), sans recalage. Compter les octets distincts et les octets ayant au moins un bit 0->1 ((~donneur)&cible&255 non nul) et 1->0 (donneur&~cible&255 non nul). Colonnes non exclusives.
| Donneur | Cible | Octets comparés | Différents | 0->1 | 1->0 |
|---|---|---:|---:|---:|---:|
| KSJ3P010 | ADJMP002 | 83456 | 75372 | 55987 | 55699 |
| KSJ3P010 | ADJMP003 | 83712 | 75690 | 56273 | 56135 |
| KSJ3P008 | ADJMP002 | 83456 | 74900 | 55569 | 55503 |
| KSJ3P008 | ADJMP003 | 83712 | 75051 | 55772 | 55600 |
| KSJBP005 | ADJMP002 | 83456 | 74416 | 55208 | 55268 |
| KSJBP005 | ADJMP003 | 83712 | 74536 | 55419 | 55485 |
| KSJBP007 | ADJMP002 | 83456 | 74895 | 55572 | 55347 |
| KSJBP007 | ADJMP003 | 83712 | 74987 | 55701 | 55479 |
Exemple MKC104001 KSJ3P010 vers deux Mini : ROM 10000B, 92 -> A4, masque de bits remontant à 1 = 24. Un seul tel octet suffit à exclure une réécriture exacte par programmation additionnelle d'une OTP ; les huit paires en contiennent des dizaines de milliers. Pas de comparaison des zones de calibration absentes des BIN. Les images du donneur réel n'ont pas été lues dans ce lot.

## Sources physiques
- Microchip https://www.microchip.com/en-us/product/AT27C1024 : OTP EPROM 1 Mbit.
- Revill https://andrewrevill.co.uk/EcuModificationsmfRoverMems2J.htm : mémoire de série habituellement AT27C1024 ; qualification « usually » ne démontre pas exhaustivité. Broche OE câblée à la masse sur les cartes décrites.
- Revill https://andrewrevill.co.uk/MEMSMapperEU2.htm : absence de chargeur distinct sur série EU2, mémoire OTP.
- Portman https://rovermems.com/mems-2j/index.html : reprogrammation décrite avec remplacement mémoire, hors périmètre.
- Source indépendante COWA/SAWS https://www.cowacarparts.com/product/mg-f-mk1-vvc-145-pk-saws-remapping-motorola-ecu-e350-zonder-borg/ : décrit PROM non réinscriptible sur MGF VVC mk1, Rover 200/BRM/Vi. Terminologie flash/PROM imprécise, pas référence puce exacte, corroboration seulement.
- Blackbox Solutions https://www.blackbox-solutions.com/site/product?sku=SM072 : diagnostic et paramètres, pas de fonction de remplacement firmware documentée.
Recherche ciblée MEMS 2J + références mémoire flash/EPROM d'origine, MKC104001 et programmation TestBook : aucune variante d'origine réinscriptible identifiée dans les sources examinées. Pas de preuve universelle d'absence.

## Conclusion et suite exclusive
Si le donneur possède une AT27C1024 déjà programmée, le remplacement exact à la même adresse par les firmwares Mini comparés est physiquement incompatible avec cette technologie : preuve de transitions 0->1 requises. La référence réelle du donneur et l'exhaustivité des variantes de production ne sont pas démontrées. Rechercher exclusivement des preuves de montages usine différents (références, photos identifiées, nomenclatures) et, si mémoire réinscriptible d'origine établie, la voie native d'effacement/écriture de cette même mémoire. Ne pas reprendre les pistes RAM, redirection, calibration seule, adaptation matérielle. Aucun changement de programme/DLL/affichage ni run.
