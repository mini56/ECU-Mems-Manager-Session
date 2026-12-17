# ISO0023 — fragment 8
Suite de INVENTAIRE_05.md. Source ISO0023/part-0008.bin, blob 0bf7b1247a2319fc8fda4f2e81ff4b3a3de71880, 20 000 000 octets décodés. Balayage ASCII ciblé complet (>=5 caractères), offsets relatifs au DAT. SHA-256 du manifeste non recalculé.
| Offset DAT | Intitulé / preuve |
|---|---|
| 103548652–103611224 | MEMS MPi, 12 occurrences |
| 106430105–106461001 | MEMS 1 : commandes système, initialisation, test contact d'allumage et EEPROM |
| 106474832, 106499123 | MEMS 1 Force Commands / Force & Measure Tactic |
| 106584059–106598905 | MEMS_GETECUTYPE, IDs/features/ECU test, Features Tactic |
| 106782910–106790103 | Initialisation/arrêt MEMS 1 |
| 107404918–107432310 | Initialisation/arrêt MEMS 2J |
| 107458059, 107486012 | MEMS 2J System Test |
| 107545858–107565029 | Test contact d'allumage MEMS incluant Dragonfly |
| 107592904, 107623339 | MEMS 2J Force & Drain / Force & Probe |
| 107635119, 107656561 | MEMS 2J Periodic Force |
| 107658901, 107682388 | MEMS 2J Stepper Motor Test |
| 107684785, 107712311 | MEMS 2J/Thunder Fault Reporting |
| 107822275 | MEMS2J Throttle Stop Screw Adjustment |
| 108008987, 108037308 | MEMS 3 System Test |
| 108071123, 108080258 | MEMS 1.6 Turbo Clear EEPROM Tactic |
| 108154890 | MEMS 1.6 / 1.9 / Dragonfly Map end abort |
| 108165078, 108171220 | MEMS 2J ECU DLL Support EXE et Map End/Abort |
| 111237532–111238477 | MEMS3, DAVP0078, A_MEMS3K C_MEMS3 dans texte de configuration |
| 108414505, 108435344 | 5AS Init/Shutdown et System Test |
| 108676351, 108701806 | 5AS Lucas mode System Test ; à distinguer du 10AS et du CCU |
| 109588822–109611289 | 5AS Map Abort/End, variantes RDS et Lucas |
| 105286900, 105305239 | TRW Airbag Comms Tactic |
| 105610060 | EC5 Air Bag System Test Tactic |
| 105744009, 105759257 | TRW single point system test |
| 105814884, 105838274 | Autoliv Airbag System Test |
| 105882956, 105906312 | TRW GEN4 Airbag System Test |
| 106179612, 106204518 | SRE Smart AC4 Airbag System Test |
| 106252581 | EC5 & RC5 AirBag Map Abort/End |
Comptage du filtre exclusif : 75 chaînes MEMS dont 8 faux positifs memset, 34 Lucas/5AS (inclut 14CUX, 27VT, suspension, Lucas EMS, 10AS, CCU), 61 SRS et 1295 références de fichiers. Doublons inclus ; ce ne sont pas des nombres de fonctions. La présence d'intitulés prouve des tactiques, non leur protocole exact, leur nouveauté par rapport au programme ni leur validation. Effacement EEPROM : fonction potentiellement destructive, ne pas assimiler à une réinitialisation d'adaptations sans preuve.
## Point de reprise
Plage DAT 102124288–122124287 inclusive. Cumul 122124288 / 125976472 octets (96,9 %). Fragment 9 : DAT 122124288–125976471 (3852184 octets). Puis recouper tactiques/routines avec registre existant et fonctions implémentées, sans recompter les doublons. Aucune modification programme/DLL/UI, aucun run demandé.
