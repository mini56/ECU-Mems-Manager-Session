# SRS-RC5 / EC5 — reprise TestBook et intégration (14 décembre 2026)
## Périmètre et base
- Branche programme `fix/session380-traductions-integrales`, base `af9c47f8f2ab8e8ba491b5b7709b0503053a7e30` (barre RC5 indépendante et journal déjà intégrés). Dernier run confirmé : SESSION 388, 13/12/2026, commit bfc8b8d039b508a512a819c55c6e532e2cb42092.
- Demande du responsable : intégrer les fonctions RC5 dans Autres calculateurs. Aucune modification DLL, MEMS, 5AS, 10AS, workflow, numéro de SESSION, déclencheur CI ou site. L'interface RC5 seule reçoit un bouton de lecture et une fenêtre d'identification. Les fonctions existantes et la barre indépendante sont préservées.
## Sources originales fournies et preuves
- Archive TestBook-RC5(1).zip SHA-256 fcf6d0bffb46e56030090d5f88df12883f6accf8398f2e2354df84f27af5f294.
- BIN/DAVI0021.DLL SHA-256 941904802ca7486bfdfa5c6ff32fca0470f6d861108ba98e6ff3a52e8fff35bf. NE 16 bits : segment code à 0x0A00, données à 0x4200. Désassemblage x86 16 bits par objdump, offsets ci-dessous relatifs aux segments.
- DIAGTEXT/DDJHCOMM.TSG SHA-256 7a248a1e8ed0c4fdd12be87c724a70205598cd3df8b7d71dc8eb29443d6d3329 ; DDJH1610.TSG SHA-256 cb7fcec31a7bf7c86bbea94a44dbc163a3777d431d9059df65df12c5c4fe74ef.
- TestBook-RC5-identification.bin SHA-256 97aae2203848bd6ea061534bb1e69d2b2e3eb2ea4da924fc0ae56b8cd535bf27 : DAVI0022.EXE, MZ à 0x653, NE à +0x400, code à +0x800, données à +0x4E00. Chaîne %02lX%02lX%02lX%02lX à 0x5CE4 de l'extrait. DAUU0027.EXE (traitement générique des défauts) MZ à 0x4065D.
- TestBook-RC5-maps-B10000.bin SHA-256 e8037d992971f7aee824b587cf8026390564b8d6f42ba0c29fd26215da8137b2 : DDJHCOMM, PROCESSIDENT à 0x2F50D, CHECKID0 à 0x2F82F, SETEC5 à 0x2F915, SETRC5 à 0x2F9EF, SETUNKNOWN à 0x2FAC9, table des noeuds à 0x313AB et variables à 0x31645.
## Identification
- DAVI0021 données 0x780 = 82 EE 8F. Code 0x119 compare l'octet de réponse 1 à EE ; 0x143–0x175 copie quinze octets à partir de la position de trame 2. Contrôle de transport RC5 historique conservé : en-tête, longueur réelle, somme des octets modulo 256 = FF, rejet de l'écho et corrélation du service.
- DAVI0022 code 0x17AE–0x1973 lit Ident10, 11, 12, 13 et formate les quatre valeurs dans cet ordre. Numérotation à partir de 1 dans la charge utile : code-barres = indices 9..12, hors en-tête, service et checksum. Les réponses partielles valides conservent leurs données; aucun champ absent n'est inventé.
- DDJHCOMM PROCESSIDENT sélectionne @IIDENT8 (variable 6), branches vers les noeuds CHECKID0 pour 00, SETEC5 pour 12, SETRC5 pour 13 ou 23, SETUNKNOWN sinon. CHECKID0 dépend de $ISRSVEHICLE (variable 52); ce contexte de véhicule n'est pas établi dans la session générique. 00 reste inconnu; aucune limitation de connexion ou de DTC par ce résultat.
- DAVI0022 code 0x1617–0x175D : Ident9, comparaison à E0, masques 01 conducteur, 02 passager 1, 04 passager 2, 08 prétensionneur droit, 10 gauche. En dessous de E0, le cas 01 est interprété par DDJH1610 CONFIGN0 comme conducteur + les deux prétensionneurs; les autres valeurs par CONFIGN1 comme tous les allumeurs. Le programme indique explicitement l'interprétation héritée, conserve l'octet original et ne prétend pas prouver la présence physique ou l'état des circuits.
## Défauts
- DAVI0021 données 0x7B0 = 82 33 4A. Code 0x35F–0x45A : paire d'octets; groupe = premier & 0F, état = (premier & 30) >> 4, sous-groupe = second >> 3, nature = second & 07. Table de 58 enregistrements à 0x490, pas 10 octets, comparaison à 0x40C–0x43F. Code 0x890–0x8DC : état 1 permanent, 2 intermittent, autres non confirmés. Table 0x250 enregistrements 15..57 et DDJHCOMM NLSPARM 21..63 dans le même ordre. Correspondance des 24 descriptions existantes conservée.
- 17 nouveaux types, chacun présent et historique, issus des enregistrements 31..34, 40..44 et 48..55. Deux types ont des libellés différents EC5/RC5, avec un libellé combiné quand le type est inconnu, conforme aux noeuds RF_EC5, RF_RC5, RF_UNKNOWN.
| Code présent | Historique | Enregistrement | NLSPARM | Description |
|---|---|---:|---:|---|
| 1D13 | 2D13 | 31 | 37 | Tension condensateur |
| 1D14 | 2D14 | 32 | 38 | Capacité condensateur |
| 1D09 | 2D09 | 33 | 39 | Commutateur réserve énergie |
| 1D1E | 2D1E | 34 | 40 | Coupure alimentation |
| 1109 | 2109 | 40 | 46 | Accéléromètre fonctionnement / écart selon type |
| 110A | 210A | 41 | 47 | Accélération hors plage |
| 110B | 210B | 42 | 48 | Écart accéléromètre ou configuration allumeurs |
| 1209 | 2209 | 43 | 49 | Capteur de contrôle |
| 130A | 230A | 44 | 50 | Capteur température |
| 1A0C | 2A0C | 48 | 54 | Tension analogique |
| 1A09 | 2A09 | 49 | 55 | Communication ASIC |
| 190A | 290A | 50 | 56 | EEPROM non programmée |
| 1909 | 2909 | 51 | 57 | Checksum EEPROM |
| 1A0A | 2A0A | 52 | 58 | Watchdog externe |
| 1A0B | 2A0B | 53 | 59 | Délai watchdog externe |
| 120A | 220A | 54 | 60 | Capteur contrôle non fermé |
| 190C | 290C | 55 | 61 | Contrôle RAM |
- Limite : NLSPARM 62 et 63 disent collision. Les enregistrements 56 et 57 ont le même triplet (groupe 0, sous-groupe 1, nature 0), également présent à l'enregistrement 1 (identification). Le premier match du parcours rend l'attribution non univoque; pas de nouveau libellé pour 1008/2008, pas de réinitialisation de collision.
- DAVI0021 données 0x798 = 82 3C 41. Code 0x1B1–0x277 lit des paires et les associe à des entrées de la table; 0x45A appelle cette lecture après 33. Lecture complémentaire raccordée après une lecture primaire complète non vide; trame valide conservée en affichage brut et journal, sans attribuer d'unité ou signification non prouvée. Un 3C absent ne transforme pas une lecture 33 réussie en échec ou absence de défauts.
## Intégration et contrôles
- rc5protocol.h : corrélation des réponses EE/33/3C, décodage identification, table DTC étendue, état historique, gestion indépendante de la session et lecture d'identification optionnelle après connexion confirmée. L'échange série reste séquentiel. Effacement C3 existant et relecture après acquittement inchangés.
- othercontrolunitstab.h : bouton Lire l'identification visible hors connexion, activable lorsque la session RC5 est connectée et libre; dialogue traduit type/code-barres/configuration et données brutes. Pas de popup automatique au démarrage; les autres blocs ne changent pas.
- rc5protocol_test.cpp et uishellsmoketest.cpp : cas nominaux, partiels, checksum, écho, types et configuration, nouveaux DTC et historiques, action et traduction UI, conservation des contrôles existants. Tests sources préparés, non exécutés (aucune compilation autorisée).
- Huit catalogues other_ecus : 42 nouvelles clés 297763001..021 et 297763100..116, 118..121. Contrôle programmatique : JSON valides, aucune clé ancienne modifiée dans les huit fichiers, même ensemble de clés et placeholders, 336 nouvelles chaînes.
- Contrôles effectués : désassemblage statique original, comparaison des tables, vérification des remplacements uniques des sources et des huit JSON. Contrôle de source/diff, pas de compilation ni validation matérielle. Aucune affirmation de fonctionnement réel avant essai. Reste à confirmer sur banc l'identification, la configuration, les défauts et 3C, et à qualifier les deux entrées collision et le sens des valeurs complémentaires si une preuve est disponible.
