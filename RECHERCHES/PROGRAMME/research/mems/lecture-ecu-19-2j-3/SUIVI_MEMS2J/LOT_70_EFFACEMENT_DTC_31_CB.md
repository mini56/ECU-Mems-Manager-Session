# Lot 70 — effacement sélectif des historiques DTC par 31 CB

04/12/2026. Base `aaf25d92f3405cedcc3cc329dcafe3399dd1d667`. AGENTS.md et REGISTRE.md relus. Archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Neuf BIN et neuf ASM examinés. Question nouvelle : effet réel de 31 CB, sans reprendre les tests d'initialisation ni les masques d'activation des lots précédents. Adresses et valeurs hexadécimales.

## 1. Résolution du gestionnaire
Sur huit ROM, le service 31 sélectionne une entrée de six octets (identifiant, masque de permission, pointeur long big-endian). L'entrée CB 06 a été trouvée une seule fois dans chaque BIN parmi les occurrences alignées du motif CB 06 00 11, et correspond exactement à la table de dispatch indiquée par l'ASM (base + 0x72). Le neuvième firmware KMJ7V001 emploie une table de pointeurs indexée par sous-service moins C0, et un contrôle de session qui laisse passer CB même lorsque le bit 2 de 064B est nul (10DF0C–10DF40). Son entrée CB est à 113500, index 11 de la table 1134D4.

| ROM | Table 31 | Entrée CB | Gestionnaire | Registres modifiés dans l'ordre |
|---|---|---|---|---|
| ADJMP002 | 1119FA | 111A6C | 112290 | 058C,0588,0590,05A8,05B0 |
| ADJMP003 | 111AEC | 111B5E | 112382 | 0594,0590,0598,05B0,05B8 |
| KMJ7P003 | 112E48 | 112EBA | 11380A | 0660,065C,0664,067C,0686 |
| KMJ7V001 | 1134D4 | 113500 | 10EE90 | 0668,0664,066C,0684,068E |
| KSJBI009 | 111DA6 | 111E18 | 11263C | 05F0,05EC,05F4,060C,0614 |
| KSJBP005 | 111D5E | 111DD0 | 1125F4 | 059C,0598,05A0,05B8,05C0 |
| KSJBP007 | 111DBC | 111E2E | 112652 | 059C,0598,05A0,05B8,05C0 |
| KSJ3P008 | 11226C | 1122DE | 112A28 | 05B0,05AC,05B4,05CC,05D4 |
| KSJ3P010 | 1121BE | 112230 | 112A54 | 05AC,05A8,05B0,05C8,05D0 |

## 2. Cinq masques d'effacement, 15 octets
Les neuf routines ont la même séquence machine jusqu'au RTS à gestionnaire + 68. Les instructions aux décalages +1C, +36, +50 sont C1B8 suivi de l'adresse RAM (AND.L D0,abs.w), +5E C178 (AND.W), +64 C138 (AND.B). L'ASM KMJ7V001 lignes 26925 et suivantes désassemble explicitement cette séquence : lecture séquentielle des octets depuis 0626, assemblage big-endian et AND aux adresses 10EEAC,10EEC6,10EEE0,10EEEE,10EEF4, RTS 10EEF8. Sur les huit autres, la séquence est vérifiée dans le BIN, même si certaines zones sont présentées comme données dans l'ASM.

Les cinq destinations correspondent exactement, sur les neuf ROM, aux cinq blocs historiques du rapport 53 (45 correspondances).

| Octets de données de la commande après 31 CB, index depuis 0 | Longueur | Bloc historique 61/19, offset incluant 61 19 |
|---|---:|---|
| 0–3 | 4 | 02 analogique bas mémorisé |
| 4–7 | 4 | 06 analogique haut mémorisé |
| 8–11 | 4 | 18 commande mémorisée |
| 12–13 | 2 | 24 capteurs mémorisés |
| 14 | 1 | 27 défaut déduit mémorisé |

Sémantique du gestionnaire : valeur après = valeur avant AND masque reçu. Un bit de masque nul efface le bit correspondant, un bit à 1 le conserve. Le programme existant (mems2jprotocol.h 999–1016, lot 69) fournit quinze octets nuls : il demande donc la remise à zéro de ces cinq registres, et non de tous les neuf blocs de 61/19. Aucun changement de commande proposé.

Les quatre autres blocs de 61/19 (10,14,22,26) ne sont pas écrits directement par ce gestionnaire. Les adresses tampon, pile d'exception, avertissements sauvegarde, structure et les deux registres lambda spécifiques des lots 63–68 sont distinctes de ses cinq plages d'écriture sur les neuf variantes. Aucun appel de sous-routine dans ce gestionnaire avant le RTS. Il ne faut donc pas déclarer ces autres indicateurs effacés par 31 CB. Cela ne démontre pas l'absence de réécriture ultérieure par d'autres tâches, ni les conditions de sauvegarde non volatile, ni que tout ECU accepte la commande.

## 3. Application et vérification future
Après 71 CB, distinguer l'acquittement de la nouvelle lecture 61/19. Le programme conserve déjà l'ancienne lecture en métadonnées (lot 69). La lecture suivante peut encore contenir des défauts présents ou des historiques réactivés. Préparer les contrôles : cinq historiques initialement non nuls, quatre blocs indépendants, masque partiel sur modèle hors matériel, défaut persistant et réapparition, refus, réponse tardive, nouvelle lecture tronquée, identité non cataloguée. Ne pas ajouter un effacement arbitraire des autres données ni transformer une absence de lecture en zéro. Ne pas utiliser les neuf références comme liste d'autorisation. Les conditions de persistance et la chaîne complète d'acquittement restent à qualifier.

Aucun nouveau DTC : 81 couples programmés inchangés. Aucun changement programme, DLL, affichage, test ni workflow. Aucun envoi ECU ou run manuel, aucune validation compilée ou matérielle. Prochaine recherche : persistance des historiques et exploitation des erreurs complémentaires ; ne pas refaire le décodage du gestionnaire 31 CB sans nouvelle variante ou anomalie.
