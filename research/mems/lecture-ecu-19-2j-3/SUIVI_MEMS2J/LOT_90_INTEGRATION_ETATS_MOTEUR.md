# Lot 90 — Exploitation des états moteur 61/14

04/12/2026, base b05239b27623c62f566249bf382009a17248378a. AGENTS.md et registre consultés. Priorité utilisateur : terminer les intégrations existantes, dépasser PSCAN. Reprise ciblée de la preuve du lot 62, pas de nouveau balayage général de firmware. Les masques de 61/14 ont été contrôlés dans les neuf ASM archivés (ef3a6a52844fa535f903e58dc3a177de55db6ac3) et les sept XF3 associés, par corrélation des BTST source avec les ORI.B de destination documentée au lot 83.

| Masque 61/14 offset 2 | Symbole XF3 (7/7) | Clé |
|---|---|---|
| 01 | id_control_status | idle_control_closed_loop |
| 08 | ms_engine_cranking | engine_cranking |
| 10 | ms_engine_started | engine_started |
| 20 | ms_engine_stopped | engine_stopped |
| 40 | orf_orfco_status | fuel_overrun_cutoff |
| 80 | sf_hispfco_status | fuel_high_speed_cutoff (lot 88, inchangé) |

Preuves : adresses BTST des cinq nouveaux états dans l'ordre 01/08/10/20/40, hex.

| ROM | Destination RAM | BTST |
|---|---|---|
| ADJMP002 | 0512 | 10D10C / 10D154 / 10D16C / 10D184 / 10D19C |
| ADJMP003 | 051C | 10D214 / 10D25C / 10D274 / 10D28C / 10D2A4 |
| KMJ7P003 | 05DC | 10E484 / 10E4CC / 10E4E4 / 10E4FC / 10E514 |
| KMJ7V001 | 05DE | 10D914 / 10D95C / 10D974 / 10D98C / 10D9A4 |
| KSJBI009 | 0576 | 10D2C6 / 10D30E / 10D326 / 10D33E / 10D356 |
| KSJBP005 | 0522 | 10D2A0 / 10D2E8 / 10D300 / 10D318 / 10D330 |
| KSJBP007 | 0522 | 10D2C6 / 10D30E / 10D326 / 10D33E / 10D356 |
| KSJ3P008 | 0536 | 10D68E / 10D6D6 / 10D6EE / 10D706 / 10D71E |
| KSJ3P010 | 0534 | 10D6C2 / 10D70A / 10D722 / 10D73A / 10D752 |

Les deux KSJ3 n'ont pas de XF3 : correspondances homologues des copies, pas de preuve symbolique indépendante. Le bit 04 recopie le papillon (déjà décodé par 61/0F); le bit 02 est NULL dans les sept XF3 aux positions sources vérifiées, ne pas l'attribuer au test de ralenti d'après la seule capture PSCAN. Conserver intégralement l'octet et le paquet. Les cinq états ne sont pas des DTC; ne pas assimiler le drapeau moteur arrêté à RPM=0, ni déduire un état de l'autre. Aucun nouveau polling : 21/14 est déjà planifié.

Intégration : mems2jprotocol.h ajoute cinq clés indépendantes dans le décodage commun; mems_structured_display.h les ajoute aux lignes complémentaires existantes. Les anciens champs, libellés, unités et géométrie restent inchangés. Le catalogue des lignes, du rapport DiagnosticPanel, des journaux CSV/JSON et de l'Analyse reprend les clés supplémentaires (voir lot 89 pour consommateurs). Aucun changement du voyant global ni de la page Erreurs DTC. Aucun nouveau bridage, aucune adresse RAM supplémentaire. Test source exhaustif des 256 octets possibles, indépendance de 61/13 et 61/0F, projection, troncature et zéro; non exécuté. 81 correspondances DTC standard inchangées. Aucun run manuel, compilation, DLL, Setup, publication ni validation matérielle. Traductions nouvelles et contrôle visuel restent à faire. Suite : intégrer les causes de secours MAP et sondes d'air des lots 76/77 après qualification du plan de lecture et de la fraîcheur; test de ralenti non démontré par 61/14 bit 02.
