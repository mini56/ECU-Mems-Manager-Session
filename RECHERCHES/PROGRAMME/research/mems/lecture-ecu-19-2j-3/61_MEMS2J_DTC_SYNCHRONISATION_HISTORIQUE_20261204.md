# MEMS 2J — lot 61 : historique de perte de synchronisation dans 61/11

04/12/2026. Base c89cc1203b43382ef2b2cca79d530ce2df51e68d. AGENTS.md relu sur cette base. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Analyse de neuf BIN et neuf ASM, sans communication ECU.

## Correspondance supplémentaire, distincte du service DTC

Le descripteur unique 11 06 00 03 [adresse] 00 01 [adresse] 00 02 [adresse] 00 02 a été recherché dans les neuf BIN, en décodant le contenu base64 et en comptant les adresses depuis 100000. Le premier octet de données de 61/11 reprend le registre kp_cam_crank_status. Dans les neuf ASM, le bit 1 du premier octet du journal capteurs (offset 24 de 61/19, masque 02) est testé puis copié dans le bit 2 (masque 04) de ce registre.

| ROM | Descripteur 21/11 | RAM statut | RAM historique | BTST / ORI / ANDI |
|---|---|---|---|---|
| ADJMP002 | 11189E | 0513 | 05A8 | 10D0C8 / 10D0D2 / 10D0DA |
| ADJMP003 | 111990 | 051D | 05B0 | 10D1D0 / 10D1DA / 10D1E2 |
| KMJ7P003 | 112CD6 | 05DD | 067C | 10E440 / 10E44A / 10E452 |
| KMJ7V001 | 113618 | 05DF | 0684 | 10D8D2 / 10D8DA / 10D8E2 |
| KSJBI009 | 111C3C | 0577 | 060C | 10D282 / 10D28C / 10D294 |
| KSJBP005 | 111BF4 | 0523 | 05B8 | 10D25C / 10D266 / 10D26E |
| KSJBP007 | 111C52 | 0523 | 05B8 | 10D282 / 10D28C / 10D294 |
| KSJ3P008 | 11216C | 0537 | 05CC | 10D64A / 10D654 / 10D65C |
| KSJ3P010 | 11204E | 0535 | 05C8 | 10D67E / 10D688 / 10D690 |

ADJMP002 XF3, drapeau cr_sync_loss_log, ligne 1711 : Engine sync fault has occurred. La source est le même registre que le DTC déjà nommé Synchronisation moteur : historique (rapport 53). Il ne s'agit pas d'un nouveau défaut physique ni d'une preuve de panne instantanée. Le compteur de correspondances 61/19 reste 81.

Ajout de sync_loss_logged au décodeur 61/11, sans condition d'identité ni de longueur totale, seulement présence de l'octet 2. Le bit reçu à zéro est conservé comme zéro, indépendamment des deux états de synchronisation existants. La capture déjà utilisée dans le test (611103FFFFFFFA) comporte 03 : historique non signalé à cette réception, deux bits de synchronisation à 1 (états inversés). Ne pas assimiler absence de défaut mémorisé et moteur synchronisé. La lecture 61/11 ne valide ni ne rafraîchit 61/19. Pas de modification de la liste de DTC, de son voyant existant ou des deux états de synchronisation.

Le champ supplémentaire est ajouté à la fin de additional2JFields : il rejoint les lignes décodées existantes, le rapport de diagnostic (diagnosticpanel.cpp), le CSV structuré (logger.cpp) et les horodatages/sources existants. Le libellé français est nouveau ; traduction complète et contrôle visuel non effectués. Tests préparés : huit combinaisons de bits, trame sans octet, refus, capture réelle, vérification de la ligne affichable, indépendance du statut DTC.

## Voies analogiques supplémentaires : limite confirmée

Dans les neuf ASM, l'adresse base analogique + 34 est le compteur de sélection multiplexeur (6A, 72 ou BE selon ROM). Le code l'incrémente à 100A70 et l'utilise dans le calcul d'index à 100ABC et 100CB6. Les sept XF3 l'identifient ai_current_mux_chnl. Les adresses suivantes correspondent aussi à des variables de pression ou de synchronisation, pas à une suite démontrée de 15 acquisitions physiques. Les masques 32 bits et les tables de 32 seuils établissent une capacité de représentation, pas l'existence de 32 capteurs. Les 45 positions non nommées du lot 60 restent donc des possibilités non attribuées, non des DTC certifiés. Les configurations de calibration effectivement installées restent nécessaires pour établir la sélection des voies non nommées.

## Contrôle

Trois fichiers code/métadonnées/tests et ce rapport. Aucun nouveau filtrage, nouvelle requête ou écriture ECU ; DLL, commandes, autres générations, anciens libellés, workflows et disposition inchangés. Tests C++ non exécutés et non-régression globale non certifiée ; aucun run demandé. Recherche des autres défauts et de l'attribution physique des étages toujours ouverte.
