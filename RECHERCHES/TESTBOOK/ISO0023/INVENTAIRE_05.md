# ISO0023 — fragment 7
Suite de INVENTAIRE_04.md. Source ISO0023/part-0007.bin, blob fb7b9f6d5bd0c4f24d5f8eefe3bed01e38b099ce, 20 000 000 octets décodés. Balayage ASCII ciblé complet, chaînes >=5 caractères ; offsets relatifs au DAT. SHA-256 du manifeste non recalculé.
| Offset DAT | Preuve / interprétation |
|---|---|
| 82369484–82369866 | Défaut transmission signalé à GEMS, lancement diagnostic boîte automatique puis retour GEMS ; distinct de MEMS |
| 86510683 | Lecture VIN du calculateur airbag |
| 87741394 | Diagnostic SRS Discovery série II |
| 87752332, 87752376, 87752420, 87752464 | Variables IDRVRAIRBAG, IPASSAIRBAG, SDRVRAIRBAG, SPASSAIRBAG ; sémantique exacte à établir |
| 87756655 | Nouvelle interrogation du système airbag |
| 87777802–87794143 | Diagnostic circuit conducteur et contacteur tournant ; ne pas recompter comme fonction nouvelle |
| 92929958, 92930123 | Mentions MEMS dans textes allemands tronqués |
| 95666779 | Land Rover MEMS |
| 101245335, 101248937, 101249225 | Lucas, SETLUCAS (deux occurrences), système exact non identifié ; aucune mention littérale 5AS dans le filtre |

Références : DDQZ0010.SS (87747278, 18 occurrences), DDQZ0001.SS (88286460, 474), DDQZ0003.SS (88401097, 123), DDQR0130.SS (91309288, 763), DAVP0064.EXE (92659600, 48), DAVV0005.EXE (95876882, 35). Associations carte/routine à établir ; les proximités et occurrences ne sont pas des preuves de protocole. Comptage du filtre : SRS 1018 chaînes, MEMS 3, Lucas/5AS 3 (Lucas uniquement), autres systèmes 3529 ; doublons inclus.
## Point de reprise
Plage DAT 82124288–102124287 inclusive. Cumul des fragments 2 (portion DAT) à 7 : 102124288 / 125976472 octets (81,1 %). Prochaine plage : fragment 8, DAT 102124288–122124287, puis fragment 9 jusqu'à 125976471. Ne pas refaire les inventaires 01 à 05. Aucune commande nouvelle validée, aucun changement programme/DLL/UI, aucun run demandé.
