# Lot 33 — Stratégie VVC : code spécifique et conditions d'activation
11/12/2026. Suite lot 32. Sources : six ASM et XF3 disponibles, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J. Analyse statique uniquement.

## Appels du cycle moteur
| Firmware | Site appel | Fonction enveloppe | Automate électrovannes | Etat RAM |
|---|---|---|---|---|
| ADJMP002 | 104006 | nullsub_35 à 11177C (2 octets, IDA) | non établi dans Mini | — |
| ADJMP003 | 104006 | nullsub_35 à 11186E (2 octets, IDA) | non établi dans Mini | — |
| KSJBP005 | 103FDC | 111614 | 11161A | 0546 |
| KSJBP007 | 103FF4 | 111672 | 111678 | 0546 |
| KSJ3P008 | 104032 | 111B8C | 111B92 | 055A |
| KSJ3P010 | 103FF4 | 111A6E | 111A74 | 0558 |
L'appel homologue Mini est vide selon désassemblage IDA (fonction repliée de 2 octets, octets non relus dans BIN). Les deux KSJBP ont XF3 nommant vvt_sol_control_sv et les états 0 inactif, 1 une électrovanne on, 2 deux off, 3 impulsions, 4 maintien période minimale. Homologie KSJ3 par le branchement à cinq entrées, mêmes tests et transitions d'état. Attention : les appels ont été déplacés entre révisions, KSJBP005 à 103FDC (103FF4 est un autre appel vide, pas preuve d'absence VVC).

## Sélection dynamique versus configuration
KSJBP007 : entrée 111678 teste bit 3 RAM 057F (XF3 vvt_drive_to_min) et bit 2 RAM 022E (XF3 vvt_cam_status). Si aucun des deux, sortie vers 111828, effacement des deux drapeaux et état 0. Si l'un est présent, automate normal. Bits caméra modifiés par routine de mesure (105676, 10569A, 1056C8, 10572C, 105752, 1057AE, 10580A, 10587E, 1058E8, 105952 avec adresses exactes dans ASM). Bit demande minimum modifié par automate de synchronisation 1118F6, 111924, 111950, 111974. Ces bits sont états RAM de fonctionnement, pas un commutateur de calibration démontré.
KSJ3P010 : entrée homologue 111A74 teste bit 3 RAM 0591 et bit 2 RAM 0237 ; branche inactive 111C24–111C36. KSJ3P008 : 111B92 teste bit 3 RAM 0593 et bit 2 RAM 0237. Noms des bits déduits par homologie, XF3 KSJ3 absent.
KSJBP007 autre cycle : 10D998 appelle 111878, qui appelle 1119C2, 11188A, 1119DA, 111A9A sans test de calibration à cette entrée. Calcul de période demandée 1119C2–1119D8 via table (identificateur 1D8E), résultat RAM 045E ; 111A10 calcule erreur mesure moins demande. 111A2A lit constante vvt_db_wdw_inner A5+034C ; 111A5E/72/86 lisent tables temporelles et bande externe ; la calibration module la régulation, ne prouve pas sa suppression. KSJBP005 appel homologue 11181A (xref 10D912+60), KSJ3P010 111C74 (10DD34+60), KSJ3P008 111D92 (10DE8C+60).
Mini ADJMP002 XF3 contient seulement trois constantes VVT relatives à mesure de phase et un état de mesure ; ADJMP003 idem. Présence de noms VVT ne prouve pas mécanisme actif. Aucun paramètre explicite de présence VVC trouvé dans les définitions VVT ciblées des deux XF3 VVC. Cette recherche ciblée ne démontre pas l'absence absolue d'une autre condition de configuration ; ne pas assimiler zéro de temporisation ou état inactif à un mode permanent non-VVC.

## Conclusion et limites
Les quatre VVC ont un automate spécifique effectivement appelé. La comparaison des emplacements homologues Mini révèle au moins une différence de code au-delà de la cartographie. Les conditions immédiates de commande sont des états de fonctionnement. Désactivation durable par calibration seule non démontrée ; pas de conclusion universelle d'impossibilité. Valeurs MM2 toujours non extraites. Aucune commande ECU, aucun essai physique, aucun changement programme/DLL/affichage ni run.
## Suite lot 34
Examiner les conséquences de la stratégie VVC sur la gestion de charge, les diagnostics et le ralenti, notamment le coefficient de remplissage vvt_coeff_req et les conditions de défaut de phase ; distinguer ce qui subsiste lorsque la commande électrovannes est inactive. Rechercher une éventuelle sélection amont par calibration sans répéter la comparaison des automates.
