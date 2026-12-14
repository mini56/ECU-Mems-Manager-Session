# Lot 69 — remise à zéro du tampon et de la pile d'exception

04/12/2026. Base `113b289837b39c89a11bb997aa39fcf75cc4c82b`. AGENTS.md, README et REGISTRE.md relus. Archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Neuf ASM examinés pour une question nouvelle : effacement par initialisation globale de RAM, non les masques directs déjà contrôlés au lot 67. Adresses hexadécimales.

## 1. Initialisation globale : preuve sur neuf firmwares
Sur chaque ASM, les octets du vecteur initial PC (000004–000007 du fichier) valent 00 00 04 1C ; l'ASM affiche le code correspondant à 10041C. Le chemin de démarrage effectue les tests de registres puis une initialisation de RAM. La séquence suivante, retrouvée aux mêmes adresses dans les neuf listings, fixe d0 à zéro (1007E6), d1 à une borne exclusive propre à la variante (1007EC), et a0 à d0 (1007F2). Boucle : écriture 55 (1007F8), lecture de 55 puis écriture AA (10080A), lecture de AA puis écriture 00 (100828). Chaque boucle incrémente a0 et compare à d1. La dernière vérification d'égalité est à 10082E–100830 ; échec vers 10094A, réussite vers 100838. Le résultat concerne le chemin qui termine normalement le test, pas tous les resets ni tous les chemins de démarrage possibles.

| ROM | Borne RAM exclusive | Octet tampon (bit 2) | Pile (8 octets) | Ligne ASM de mise à zéro | Couverture |
|---|---|---|---|---:|---|
| ADJMP002 | 071A | 05B4 | 0040–0047 | 1454 | oui |
| ADJMP003 | 0722 | 05BC | 0040–0047 | 1454 | oui |
| KMJ7P003 | 07F0 | 068A | 0048–004F | 1454 | oui |
| KMJ7V001 | 07F8 | 0692 | 0048–004F | 1454 | oui |
| KSJBI009 | 0958 | 0618 | 0094–009B | 1448 | oui |
| KSJBP005 | 072A | 05C4 | 0040–0047 | 1454 | oui |
| KSJBP007 | 072A | 05C4 | 0040–0047 | 1454 | oui |
| KSJ3P008 | 073E | 05D8 | 0040–0047 | 1454 | oui |
| KSJ3P010 | 073A | 05D4 | 0040–0047 | 1454 | oui |

Contrôle d'intervalles effectué pour les neuf variantes : octet tampon < borne, adresse pile + 8 <= borne. Neuf intersections complètes pour le tampon et neuf pour la pile. L'initialisation complète remet donc à zéro ces zones. Ceci ne prouve pas l'absence de réécriture après la boucle, ni que tout redémarrage emprunte ce chemin, ni que les données ne soient pas conservées ou copiées ailleurs. Aucune affirmation sur la persistance après toutes formes de coupure ou de reset. Ne pas refaire ce contrôle sans variante nouvelle.

## 2. Conséquence diagnostique et contrôle du code existant
Dans mems2jprotocol.h à la base de ce lot :
- lignes 332–348 : retainReadRefusal conserve les réponses négatives correspondant à la requête, horodatage et séquence de réception, indépendamment des mesures. Le motif 78 (attente) est exclu de ce traitement terminal. La voie de signalement indirect du lot 68 possède donc déjà une conservation brute dans ce chemin ; son exploitation par tous les consommateurs n'est pas vérifiée ici.
- lignes 469–492 : archiveFaultReadBeforeClear archive la dernière lecture de défaut et retire les métadonnées de lecture courante ; ce n'est pas une nouvelle lecture à zéro.
- lignes 999–1016 : clearFaults envoie 31 CB avec 15 octets nuls, attend 71 CB, puis efface la liste applicative m_faults et archive la lecture précédente. Il ne faut pas assimiler cet accusé à la boucle 100828 du firmware. Le chemin firmware du service 31 CB et son effet sur les indicateurs internes n'ont pas été établis dans ce lot.

Décision documentaire : conserver la distinction entre perte d'émission pendant une session, initialisation complète, acquittement d'effacement DTC et nouvelle lecture effectivement reçue. Aucune commande de remise à zéro supplémentaire proposée. Zéro lu dans la pile ne prouve pas à lui seul l'absence d'exception passée. Les erreurs internes RAM ne doivent pas être déclarées effacées sur le seul acquittement 71 CB. Prévoir des contrôles de fraîcheur pour les valeurs complémentaires et de conservation des preuves, sans condition d'identité sur le diagnostic commun.

## 3. Suite et limites
Rechercher le chemin d'effacement firmware 31 CB et l'éventuelle copie persistante de la pile/du tampon, puis vérifier les consommateurs des refus déjà conservés. Le format du cadre d'exception reste à établir. Aucune nouvelle correspondance DTC 61/19 : 81 inchangées. Aucun changement de programme, DLL, affichage, test ou workflow. Aucune commande ECU, compilation ou validation matérielle. Les contrôles exécutés sont des lectures de sources et comparaisons d'intervalles, pas des tests compilés. Pas de nouveau balayage des tables 21 ni des masques directs.
