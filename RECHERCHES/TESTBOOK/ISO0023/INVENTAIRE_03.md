# ISO0023 — fragment 5
Suite de INVENTAIRE_02.md. Source ISO0023/part-0005.bin, blob 9be4ef0bae4aa59a0e6fc1248bd6a4aeb0d6e7de, 20 000 000 octets après décodage base64. Balayage ASCII ciblé complet du fragment, puis examen des chaînes dans la zone SRS. Offsets décimaux relatifs au DAT.
| Offset DAT | Preuve | Interprétation |
|---|---|---|
| 44760813 | Airbag Diagnose | Parcours diagnostic airbag Range Rover (texte voisin) |
| 44763169 | V.I.N., Rover ID-Nummer, Herstellungsdatum, Seriennummer, Hardware Version, Softwareversion, Kalibrationsnummer | Écran identification SRS à sept catégories de données, protocole non établi |
| 44765480 | Crashsensors gauche/droit | Mention diagnostic capteurs de choc |
| 44770719, 44770949, 44771131 | CHECKCRASHED, GETCRASHRECORDS, SHOWCRASHED | Parcours lecture/affichage historique identifié |
| 44771513, 44771891, 44772269 | SHOW01CRASHRECO, SHOW02CRASHRECO, SHOW03CRASHRECO | Trois groupes d'affichage |
| 44779725–44780759 | $I01_01_CRASHRE à $I03_16_CRASHRE | 48 variables nommées (3 x 16), sens individuel inconnu |
| 44779527, 44780781 | $SVINTRW4, $IBLANKVINTRW4 | Variables VIN TRW4 |
| 44795819, 44796049 | SRSLAMPSC, SRSLAMPOC | Diagnostic du voyant, signification des suffixes à confirmer |
| 45535896 | SRS communicatons failure. | Défaut de communication |
| 45541818, 45567658 | SRSRESULT | Variable/référence résultat |
## Point de reprise
Fragments 2 (portion DAT), 3, 4 et 5 balayés pour chaînes ciblées : 62 124 288 / 125 976 472 octets (49,3 %). Prochaine plage non balayée : fragment 6, offsets DAT 62 124 288 à 82 124 287 inclus. Ne pas recompter les traductions ni refaire l'inventaire des DLL. Les libellés, variables et noms de routines ne prouvent pas les requêtes ECU ni leur implémentation. Aucune commande nouvelle validée, aucun changement logiciel, DLL ou UI, aucun run.
