# ISO0008 — inventaire ASCII systématique de ROVER.DAT — 17/12/2026

## Source et méthode
Révision ISO 99d8c8c9a7fca3b716afbee5e9ea71e94da57cb0, ISO0008/part-0002.bin à part-0010.bin, lecture base64 et décodage. ROVER.DAT : ISO [38471680,186138980[, longueur 147667300 octets. Offsets ci-dessous relatifs au DAT, base zéro. Filtre insensible à la casse sur suites ASCII imprimables >=5, catégories exclusives dans l'ordre 5AS/Lucas, MEMS hors memset, SRS/AIRBAG/AUTOLIV/TRW, TACTIC/SYSTEM TEST/INIT-SHUTDOWN (chaîne INIT/SHUTDOWN). Exemples retenus, non liste exhaustive de toutes les occurrences. Chaînes coupées aux frontières de fragments non raccordées ; SHA256 global non recalculé. Compteurs d'occurrences et non de fonctions.

| Fragment | Octets examinés | MEMS | 5AS/Lucas | SRS | Tactic |
|---|---:|---:|---:|---:|---:|
| 2 | 1528320 | 0 | 0 | 0 | 0 |
| 3 | 20000000 | 341 | 182 | 234 | 942 |
| 4 | 20000000 | 931 | 102 | 11 | 2063 |
| 5 | 20000000 | 11400 | 773 | 1331 | 0 |
| 6 | 20000000 | 2389 | 73 | 694 | 1370 |
| 7 | 20000000 | 0 | 0 | 0 | 0 |
| 8 | 20000000 | 0 | 2 | 34 | 0 |
| 9 | 20000000 | 0 | 0 | 11 | 0 |
| 10 | 6138980 | 0 | 0 | 0 | 0 |

Couverture des octets : 147667300/147667300. Les exemples des fragments 8–9 sont des faux positifs de données graphiques/binaires probables, aucune tactique nouvelle établie. Les fragments 3–4 contiennent notamment les cartes SML, 5 des textes (notamment allemands), 6 les intitulés d'exécutables et listes de cartes. 

## 5AS
- 11976999 LUCAS5AS.SS ; 12052405 ROSCO5AS.SS ; 33391765 ROSCO5AS.SS ; 33407233 LUCAS5AS.SS.
- 46310505 LUCAS5AS.NSG ; 46768311 ROSCO5AS.NSG.
- 67281269 5AS - System Test Tactic ; 67547731 5AS (Lucas Mode) System Test tactic.
- 68502147 et 72736744 Rosco comms initialise/shutdown ; 68502772 et 72736673 Lucas comms initialise/shutdown.
- Recouper lots 209–210 et ISO0023 INVENTAIRE_06. Les références Lucas EMS, 10AS et CCU ne sont pas des 5AS. Aucun protocole exact déduit.

## SRS
- 65620376 TRW Airbag Comms Tactic ; 66006926 TRW Airbag (Single Point System) - System Test tactic ; 66085943 Autoliv Airbag - System Test Tactic ; 66111258 TRW GEN4 Airbag - System Test Tactic ; 66343986 SRE Smart AC4 Airbag - System Test Tactic.
- 65911071 EC5 & RC5 - System Test tactic, famille exacte à recouper.
- 12803670 JEWEL SRS ECU comms fail ; 12826657 JEWEL SRS Comms fail handler ; recouper lots 209–215.
- Aucun test matériel ni commande de déclenchement.

## MEMS
- 64654641 MEMS2J/Thunder Map End/Abort ; 66790841 MEMS 2J Init/Shutdown ; 67025332 MEMS 3 System Test ; 67068282 MEMS 1.6 Turbo Clear EEPROM (distinct d'une remise à zéro adaptations ; ne pas assimiler).
- 70307282 MEMS 1 Force & Measure ; 70407064 MEMS Features ; 70598262 MEMS 1 Init/Shutdown ; 70879799 MEMS 2J System Test.
- 70939645 MEMS (Inc Dragonfly) Switch Test ; 70958816 Generic MEMS Ignition Switch Test ; 70986691 MEMS 2J Force & Drain ; 71017126 MEMS 2J Force & Probe ; 71019463 MEMS2J Period Forcing ; 71040905 MEMS 2J Periodic Force ; 71096655 MEMS2J/Thunder Fault Reporting.
- Liste de cartes à 73137290 (System Test), 73137432 (Force and Measure), 73137504 (Force and Probe), 73137646 (Stepper Motor Test), 73137717 (MEMS2J/JATCO fault code read/clear). Cette liste ne prouve pas l'implémentation autonome de chaque fonction.
- Autres familles repérées : Wabco ABS, suspension, EPAS, 14CUX, Lucas EMS ; hors priorité MEMS. Honda III reste écarté.

## Reprise
Ne pas refaire le balayage global. Comparer les intitulés avec ISO0023, puis avec les fonctions existantes et les preuves déjà consignées. Utiliser ROVER.IDX pour localiser les objets correspondants ; identifier le module et la fonction avant intégration. Le balayage ASCII est clos, mais pas le décodage exhaustif ni l'inventaire de toutes les ressources compressées. Aucun changement de programme, DLL, UI, firmware, aucun run ni validation matérielle.
