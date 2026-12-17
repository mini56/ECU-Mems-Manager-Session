# ISO0023 — reprise après 65d515b
Source : ISO0023/part-0004.bin, décodage base64 après suppression des espaces et retours à la ligne, 20 000 000 octets. Balayage des chaînes ASCII sur le fragment entier ; pas de décodage complet des cartes. Offsets décimaux relatifs au début de LROVER.DAT (ISO 37875712).

| Offset DAT | Preuve / interprétation |
|---|---|
| 23141952, 23142446 | Diagnostic airbag conducteur, circuit ouvert / court-circuit, défaut intermittent possible |
| 23142851, 23143261 | Diagnostic airbag passager, circuit ouvert / court-circuit, défaut intermittent possible |
| 23986079 | Diagnostic connecteur SRS C2017 |
| 23987270, 24017480 | Diagnostic défaut de communication TestBook |
| 25123405–25124693 | Autres occurrences des diagnostics conducteur/passager ; ne pas compter comme nouvelles fonctions sans identifier les cartes |
| 30156761 | Mention MEMS Wegfahrsperre ; présence documentaire seulement |
| 33621543 | Variable @IAUTOLIVCODE ; signification et protocole non validés |
| 33890969 | Référence DDAF0001.SS ; rôle exact non validé |

## Point de reprise
Fragments 2 (portion DAT), 3 et 4 balayés pour chaînes ciblées. Prochaine plage non balayée : fragment 5, offsets DAT 42124288 à 62124287 inclus. Le DAT se termine à l'offset relatif 125976471. Ne pas refaire l'inventaire des DLL ni compter les doublons comme de nouvelles fonctions. Reprendre par les fragments non étudiés puis établir les associations cartes/routines et les protocoles diagnostiques. Aucune commande ECU nouvelle validée, aucune intégration, aucune modification DLL/UI, aucun run demandé.
