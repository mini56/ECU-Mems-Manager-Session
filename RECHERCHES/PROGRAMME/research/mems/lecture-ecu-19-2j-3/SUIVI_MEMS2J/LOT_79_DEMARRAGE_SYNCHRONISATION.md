# Lot 79 — Échec de validation de la dent manquante et échec du démarrage

04/12/2026. Base 7a6a184a2998c4c6f92ca80c653b03a6aa4834cf. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md et lot 78 consultés. Contrôle d'antériorité ciblé : lots 10,35,39,41,53,55,61,76,78 et DTC_INTEGRES.md. Les états de synchronisation 61/11 et l'historique 61/19 offset 24 masque 02 sont déjà documentés; ne pas les recompter. Les deux symboles étudiés sont des pistes du lot 76. Contrôle non exhaustif de tous les anciens fichiers du dépôt.

## Validation du signal vilebrequin

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 nomment cr_miss_tth_valid_failed_sig et cr_control_sync_sv. Les deux KSJ3 sans XF3 ont des routines homologues vérifiées. Adresses et instructions en hexadécimal.

| ROM | RAM échec/masque | RAM état | BCLR/BSET de validation | Deux sites BTST échec | Deux retours état 1 | Ligne ASM BSET |
|---|---|---|---|---|---|---|
| ADJMP002 | 021E/01 | 01A3 | 101758/101770 | 10140E/10145C | 101434/101482 | 3166 |
| ADJMP003 | 021E/01 | 01A3 | 101758/101770 | 10140E/10145C | 101434/101482 | 3166 |
| KMJ7P003 | 029B/02 | 01E2 | 101E50/101E68 | 101B06/101B54 | 101B2C/101B7A | 3972 |
| KMJ7V001 | 029E/02 | 01E4 | 101E18/101E30 | 101ACE/101B1C | 101AF4/101B42 | 3949 |
| KSJBI009 | 027B/01 | 01FB | 10175A/101772 | 101410/10145E | 101436/101484 | 3170 |
| KSJBP005 | 0229/01 | 01A9 | 101748/101760 | 1013FE/10144C | 101424/101472 | 3161 |
| KSJBP007 | 0229/01 | 01A9 | 10175A/101772 | 101410/10145E | 101436/101484 | 3166 |
| KSJ3P008 | 0232/01 | 01AF | 101748/101760 | 1013FE/10144C | 101424/101472 | 3163 |
| KSJ3P010 | 0232/01 | 01AF | 10175A/101772 | 101410/10145E | 101436/101484 | 3166 |

XF3 lignes échec (ordre des sept ROM avec XF3 ci-dessus) : 1611,1620,1869,1737,1614,1618,1619. Lignes automate : 781,786,820,804,770,778,778. États nommés : 0 inactif, 1 attente première dent manquante, 2 attente deuxième dent manquante, 3 synchronisation vilebrequin CPU, 4 attente dent pour synchro arbre à cames, 5 attente validation dent manquante, 6 attente synchro arbre à cames et validation dent manquante.

Les neuf routines effacent d'abord le bit, multiplient le mot d3 par un paramètre de calibration, divisent par une valeur RAM longue, puis comparent le mot obtenu au seuil RAM; BSET si la comparaison signée est strictement supérieure. Exemple ADJMP002 101758–101782, paramètre a5+00A2, diviseur RAM 0018, seuil RAM 008C. KMJ7P003 et KMJ7V001 : a5+00B4, RAM 0020 et 00A6; KSJBI009 : a5+00A4, RAM 006C et 00E0; autres KSJ : a5+00A4, RAM 0018 et 008C. Le mot seuil est ensuite recalculé par multiplication 1000 et division par le paramètre. Ne pas inventer seuil physique, cadence ni unité de ces opérandes non qualifiés. Dans chacun des deux chemins de validation par ROM, le bit actif conduit au retour à l'état 1; en l'absence de ce bit et d'une autre condition de rejet (bit 15 de d0, voir ADJMP002 101408), le code passe à l'état 3. 18 chemins confirmés. Un échec de validation n'est pas une preuve de capteur physiquement défectueux; le bit est recalculé à chaque passage de la routine, non démontré comme historique persistant.

## Échec de démarrage : quatre variantes prouvées

| ROM | RAM échec/masque | RAM signal vilebrequin/masque (1 = OK) | RAM arrêt timer (mot, ms) | RAM démarré cette fois/masque | BSET/BCLR échec (branche arrêt) |
|---|---|---|---|---|---|
| ADJMP002 | 0576/04 | 0222/01 | 0116 | 0577/08 | 10D960/10D968 |
| ADJMP003 | 0580/04 | 0222/01 | 0116 | 0581/08 | 10DA68/10DA70 |
| KMJ7P003 | 064B/04 | 02A0/02 | 013E | 064C/08 | 10ECD8/10ECE0 |
| KMJ7V001 | 0653/04 | 02A3/02 | 013E | 0654/10 | 10F79A/10F7A2 |

XF3 ms_failed_start lignes 1802,1811,1969,1846; cr_crank_signal_status 1692,1701,1815,1683; ms_eng_stop_timer@ 1481,1490,1595,1464; ms_eng_std_this_time 1839,1848,1997,1785. Le symbole ms_failed_start n'est pas nommé dans les trois XF3 KSJ disponibles; les deux KSJ3 n'ont pas de XF3. Aucun emplacement homologue de ce second indicateur n'est certifié pour ces cinq ROM, sans conclure que la fonction est absente.

Exemple ADJMP002 10D93A–10D97A : si timer <= 0 et signal vilebrequin perdu, le code teste le drapeau indiquant un démarrage réussi durant ce cycle. S'il est à zéro, positionne ms_failed_start; sinon l'efface. Efface ensuite le drapeau du cycle et repasse à l'état moteur 1. Les quatre chemins sont homologues. Deux autres BCLR directs de ms_failed_start existent dans chaque ROM (ADJMP002 10D8AC/10D8F0, ADJMP003 10D9B4/10D9F8, KMJ7P003 10EC24/10EC68, KMJ7V001 10F6E6/10F72A). Ce n'est donc pas un DTC permanent ni une preuve de panne d'allumage/injection; la persistance EEPROM n'est pas établie.

## Export diagnostique

Neuf BIN décodés depuis base64. Descripteur initial unique 00 06 00 0A suivi de dix longueurs 0002. Bases et nombre de champs directs par ROM : 11177E/66,111870/66,112B9E/70,113540/67,111B1C/70,111AD4/70,111B32/70,11204C/67,111F2E/70. 616 champs directs (longueur & C000 == 0), marqueur FF atteint dans neuf tables. Contrôle d'intersection limité aux neuf octets échec dent, neuf octets automate synchronisation et quatre octets échec démarrage : aucune intersection directe. Les autres variables auxiliaires du tableau ne font pas partie de ce contrôle. Lecture mémoire 23/63 candidate aux seules adresses établies; possibilité de copies indirectes non exclue. Ne pas empêcher le diagnostic ordinaire si ces adresses ne sont pas connues. Aucune nouvelle commande envoyée.

## Bilan et suite

Neuf ASM, neuf BIN, sept XF3 examinés. 22 zones vérifiées pour l'export; deux types d'indicateurs supplémentaires (9/9 et 4/9). Aucun nouveau couple DTC 61/19 intégré, compteur antérieur 81 inchangé, non recompilé. Suite : qualifier les cinq variantes non résolues du démarrage si preuve disponible, puis les indicateurs propres arbre à cames, injection et allumage sans répéter la synchro historique du lot 61. Aucun changement de programme, DLL, affichage, test ni workflow. Aucun run manuel, test compilé ou matériel.
