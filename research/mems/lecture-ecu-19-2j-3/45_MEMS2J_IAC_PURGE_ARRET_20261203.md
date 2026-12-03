# MEMS 2J — IAC, purge et arrêt des forçages (recherche 45)

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, neuf ASM dans firmwares-extraits/Firmware Archive/Rover MEMS 2J/, sept XF3. Base applicative 427133bcfbe1dd20fa7eed06f0ca46e65be98245. Inspection statique, aucune commande envoyée.

## Identification B1/B2

Pour les sept variantes à tables, la première routine stocke un mot big-endian reçu ; la seconde commande le pas-à-pas et possède un chemin explicite de libération. Les deux autres variantes ont une organisation interne différente mais les mêmes opérations homologues.

| ROM | Routine B1 (ou sous-routine appelée) | Routine B2 (ou sous-routine appelée) | Libération IAC (instruction cmd=2) | RAM B1 |
|---|---|---|---|---|
| ADJMP002 | 1124F0 | 112520 | 11255A | 03CA |
| ADJMP003 | 1125E2 | 112612 | 11264C | 03D4 |
| KMJ7P003 | 113A6A | 113A9A | 113AD4 | 0472 |
| KMJ7V001 | 10F012 | 10F018 | 10F030 | 042A |
| KSJBI009 | 11289C | 1128CC | 112906 | 0426 |
| KSJBP005 | 112854 | 112884 | 1128BE | 03D2 |
| KSJBP007 | 1128B2 | 1128E2 | 11291C | 03D2 |
| KSJ3P008 | 10D8E6 | 10D8EC | 10D904 | 0394 |
| KSJ3P010 | 112CB4 | 112CE4 | 112D1E | 03E0 |

Les six XF3 des variantes à tables nomment la destination B1 kp_purge_dr_req, conversion 0,01 % par unité brute ; les trois autres destinations sont homologues et ne sont pas indépendamment nommées dans les XF3 disponibles. L'identification B1 = demande de rapport cyclique de purge est donc directement documentée pour six variantes. Le domaine de fonctionnement de la purge ne se déduit pas de la seule largeur du mot.

B2 : les sept XF3 nomment stp_cmd_type (1 = force, 2 = unforce) et stp_cmd_position (0,5 pas par unité). Les deux KSJ3 ont des chemins homologues. Le retour à la gestion normale du pas-à-pas est distinct d'une demande de position zéro. Pour KMJ7V001, 10F01C–10F028 et 10F030–10F036 ; pour KSJ3P008, 10D8F0–10D8FC et 10D904–10D90A. Dans les deux, l'annulation appelle le même gestionnaire de pas-à-pas que la mise en force.

## Extinction automatique interne

ADJMP002 : kp_do_force_sv 050C (états 0/1/2), kp_force_active_time 022E (constante de calibration, résolution 10 ms), kp_do_force_timer@ 0148 (résolution 10 ms) et état du timer 01F0 sont nommés dans le XF3.
10C48A–10C49C initialise le timer et passe en état 2 ; 10C4D0–10C4DC le recharge en présence d'un nouveau signal de demande. 10C4E4–10C4F2 provoque la libération lorsque le compteur atteint zéro ; 10C504–10C518 provoque une libération sur un autre signal de cancellation. 112498 efface le masque 0230 et appelle 10D364 (unforce IAC) puis 10D372. La valeur de calibration effective n'est pas établie par ces seules instructions ; la borne XF3 ne constitue pas un délai garanti.

Adresses des chemins de remise à zéro du masque relus dans les neuf ASM : ADJMP002 112498, ADJMP003 11258A, KMJ7P003 113A12, KSJBI009 112844, KSJBP005 1127FC, KSJBP007 11285A, KSJ3P010 112C5C, KSJ3P008 10CA08 et 10CA94, KMJ7V001 10DFF2 et 10E07E. Les sept chemins à tables appellent également une routine de libération ; les deux variantes à masques appellent la libération IAC à 10CA98 / 10E082 dans leur état d'arrêt global.
Les paramètres de temporisation XF3 existent dans six variantes à tables (pas dans KMJ7V001.xf3). Aucune durée universelle n'est affirmée.

## Non-régression et limites

Ajout de contrôles synthétiques du décodeur de lecture 61/15 pour chacun des 16 bits séparément, les cinq bits réservés, l'absence d'identité firmware et la transition à zéro. Les anciens tests sont conservés. Aucun changement de code de production, de protocole actif, d'affichage, de DLL ou de configuration. Tests non exécutés.

Reste à établir : format exact des acquittements et des refus, contraintes de session et longueur des messages pour toutes les variantes, limites opérationnelles des paramètres, surveillance de la libération et traitement d'une rupture de communication. Aucun branchement des boutons sur des commandes actives non validées. Les adresses de recherche ne doivent pas devenir une liste d'autorisation du fonctionnement.
