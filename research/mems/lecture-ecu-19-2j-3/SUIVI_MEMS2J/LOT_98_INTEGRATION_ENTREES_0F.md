# Lot 98 — Entrées 61/0F : complément des lectures PSCAN

04/12/2026. Base d2a1087707746279f2bc3f92d1c7223cdafc7db5. AGENTS.md, registre, lots 62/86, rapports 35/37/43 et décodeur de référence consultés. Vérification ciblée de quatre champs manquants de la comparaison PSCAN, sans refaire les recherches DTC ni les fenêtres RAM. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 : mêmes noms/polarités aux bits source. Neuf BIN : descripteur unique 0F 06 00 01 [adresse RAM] 00 01. Neuf ASM : BTST puis ORI.B du masque de destination. Deux KSJ3 sans XF3 attribués par copies homologues, non par décalage d'adresse seul.

| ROM | RAM | Descripteur | BTST source pour masques 04 / 10 / 20 / 40 |
|---|---|---|---|
| ADJMP002 | 0510 | 111896 | 10D020 / 10D050 / 10D068 / 10D080 |
| ADJMP003 | 051A | 111988 | 10D128 / 10D158 / 10D170 / 10D188 |
| KMJ7P003 | 05DA | 112CCE | 10E398 / 10E3C8 / 10E3E0 / 10E3F8 |
| KMJ7V001 | 05DC | 113610 | 10D82A / 10D85A / 10D872 / 10D88A |
| KSJBI009 | 0574 | 111C34 | 10D1DA / 10D20A / 10D222 / 10D23A |
| KSJBP005 | 0520 | 111BEC | 10D1B4 / 10D1E4 / 10D1FC / 10D214 |
| KSJBP007 | 0520 | 111C4A | 10D1DA / 10D20A / 10D222 / 10D23A |
| KSJ3P008 | 0534 | 112164 | 10D5A2 / 10D5D2 / 10D5EA / 10D602 |
| KSJ3P010 | 0532 | 112046 | 10D5D6 / 10D606 / 10D61E / 10D636 |

| Masque hex | Symbole XF3 | Clé nouvelle |
|---|---|---|
| 04 | di_fan_request_sw_status | fan_request_input |
| 10 | di_drive_neutral_status | drive_neutral_input |
| 20 | di_security_status | security_input_high |
| 40 | al_kick_down_request | kick_down_request |

1 indique respectivement demande ventilateur, entrée Drive, niveau haut de sécurité, demande rétrogradage; 0 indique le bit inactif et non la présence physique d'une boîte automatique ni un état antivol autorisé. L'entrée ventilateur n'est pas le retour du relais ni la demande de sortie 61/15. Le bit 08 est déjà décodé ac_requested, confirmation di_ac_request_sw_status dans les sept XF3. Le bit 80 reste brut. Les anciennes lectures et leurs libellés restent inchangés.

Intégration : quatre clés décodées par 61/0F sans condition d'identité, catalogue complémentaire existant, graphiques et rapports/journaux via ce catalogue. Aucun changement de polling ou de fenêtre RAM, aucun nouveau DTC. Tests sources : 256 valeurs, conservation brute, indépendance des bits historiques, catalogue/JSON, troncature et zéro réellement reçu. Non compilés, non exécutés. Aucun changement DLL, géométrie, autres familles, workflow, Setup, publication ni run manuel. Les 81 correspondances DTC restent inchangées. Traductions et validation matérielle restent nécessaires. Reste notamment la distinction des champs lambda par variante, la vitesse, les unités de position et le test de ralenti; ne pas extrapoler à partir des captures.
