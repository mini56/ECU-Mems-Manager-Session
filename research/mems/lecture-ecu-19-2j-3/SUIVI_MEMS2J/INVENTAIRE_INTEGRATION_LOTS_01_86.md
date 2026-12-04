# Inventaire des recherches 01 à 86 — intégration dans Manager

**ORDRE DU 04/12/2026 APRÈS LE LOT 86 : RECHERCHE DES PANNES EXCLUSIVEMENT. ARRÊT DES RECHERCHES SUR LE FONCTIONNEMENT INTERNE DU CALCULATEUR ET SUSPENSION DE L'INTÉGRATION DES RÉSULTATS ACTUELS JUSQU'À NOUVEL ORDRE EXPLICITE.** Priorité aux sondes et capteurs, puis aux autres organes et pannes moteur de toutes les générations compatibles. Voir AGENTS.md et [nouvel ordre de reprise](REGISTRE.md#ordre-de-reprise). Les anciennes orientations et propositions d'intégration sont historiques.

Date : 04/12/2026. Base applicative contrôlée : `d157dc7016c08950acd8837401d76a50fd59713d`. Branche de travail : `fix-documentary-additive-session-161-20261118`. AGENTS.md et registre de suivi consultés. Cet inventaire couvre les 86 rapports numérotés de la campagne lecture ECU 1.9/2J/3 et ses extensions. Les lots 1–9 sont conservés sur la branche historique research-mems2j-rovermems-protocol-20261117; les lots 10–86 sont sur la branche de travail. Rapport 15 au format JSON. Les autres campagnes non numérotées ainsi (DLL, MEMS16 NA, autres audits et versions) ne sont pas incluses dans ce décompte. Les synthèses et rapports ont été récupérés; le rapprochement des sources est ciblé, pas un audit exhaustif des 86 rapports ligne à ligne contre tous les consommateurs de toutes les générations. Ne pas prendre un statut documentaire comme une certification de fonctionnement.

## 1. Constats vérifiés dans la base actuelle

- mems2jprotocol.h:197–295 : 81 couples offset/masque DTC distincts par extraction de la table, dont 78 à l'intérieur du payload 61/19 de 28 octets, trois hérités à l'offset 28 (01,02,10), hors du layout documenté. Ce n'est pas 81 pannes distinctes. Les lots 53–59 ont ajouté 21 couples à la base historique de 60; ne pas recompter.
- mems2jprotocol.h:67–108, 121–140, 523–614, 937–995 : cinq fenêtres 23/63 en production, conversion scalaire signée, contexte unique, attente tardive; pas de fenêtre lambda ou décodage de masques de défaut RAM. Le service ordinaire 21 continue indépendamment.
- mems2jprotocol.h:752–768 : synchronisation historique déjà décodée; 61/13 ne projette que bit 0; 61/14 et 61/18 uniquement octet brut. 61/15, onze demandes de sortie distinctes (771–786), est déjà décodé.
- mems2jprotocol.h:296–304, 964–969, 1000–1016 : liste de défauts 61/19, effacement 31 CB déjà présent, invalidation de l'ancien DTC à l'acquittement; pas de gestion de génération post-effacement des futurs défauts RAM.
- mems_structured_sample_qt.h:136–144, 200–205, 238–278, diagnosticpanel.cpp:773 et logger.cpp:117 : chemins des données structurées, rapport et CSV présents. Les réponses RAM utilisent le contexte de requête, l'identité, les séquences et disponibilité. Tout nouveau champ doit être raccordé explicitement et contrôlé; présence d'un consommateur partagé ne prouve pas affichage final.
- memsinterface_dispatch.cpp:645, 700, 734 : réveil K-Line 1.9 puis liaison, sessions 2J et 3 présents. mems3protocol.h:47–140 et 182–238 : cinq IDs de mesures, lecture/effacement DTC présents; reste audit des codes et conversions par rapport aux lots 7/14/15. rc5protocol.h:86–135 et lucas5asreader.h:23–169 : sessions séparées présentes; couverture matérielle non certifiée. Ne pas recréer des pilotes sur la foi des rapports historiques qui les disaient absents.

## 2. File de travail d'intégration (proposition, pas code modifié)

| ID | Priorité | Travail distinct | Lots | Niveau de preuve / blocage |
|---|---|---|---|---|
| A01 | 1 | Régulation lambda banc 2 : 61/13 octet 2 masque 02; conserver bit 0 existant et bits inconnus | 62,86 | Direct, sens explicite sur deux KMJ; preuve statique, pas nouvelle panne |
| A02 | 1 | Coupure carburant : 61/14 octet 2 masque 80, sf_hispfco_status; conserver brut et distinguer stratégie de panne | 82,83 | Direct, neuf ROM, projection manquante |
| A03 | 2 | Niveau session : 61/18 octet 2, valeurs 0 initial, 1 défaut (session par défaut), 2 partiel, 3 total; conserver inconnus | 65 | Direct, statut pas DTC; priorité après moteur |
| R01 | 1 | Décodage RAM par masques unsigned sans modifier l'ancien scalaire signé; réponses non attribuées conservées, contexte et génération fraîcheur après effacement | 64,67,70,74,86 | Prérequis transversal; réponse 63 n'écho pas adresse; pas de délai arbitraire |
| R02 | 1 | Fenêtre lambda 4 octets : défaut actuel offset 0, historique offset 3, présence offset 2; bits 0/1 selon preuve; préserver offset 1 et bits réservés | 62–64,86 | Défaut/historique neuf ROM statiquement; présence sept XF3, deux KSJ3 à confirmer; banc 2 explicite deux KMJ; aucune capture 63 correspondante |
| R03 | 1 | Effacement : relecture nouvelle 61/19 et fenêtres complémentaires, distinguer avant/après acquittement, historique réapparu, état présent et persistance | 70–74 | Commande existante; aucun effacement EEPROM ou reset supplémentaire à inventer |
| R04 | 1 | Deux indicateurs de secours températures | 76 | Lecture courte 23/63 candidate, adresse prouvée; tests et capture à faire |
| R05 | 1 | MAP : causes distinctes, secours actif, automate | 77 | Lecture 23/63 candidate; ne pas recompter DTC existants |
| R06 | 1 | Papillon : état de défaut et stratégie | 78 | Lecture complémentaire à qualifier; défaut électrique déjà décodé |
| R07 | 1 | Démarrage, signal vilebrequin/dent manquante et AAC | 79–81 | Lecture sûre à qualifier; variantes et preuves à respecter |
| R08 | 2 | Inhibition injection au démarrage, demande d'arrêt bobines, automate allumage si utile | 82–84 | État stratégie; pas de retour électrique; lecture à qualifier |
| R09 | 2 | Abandon boucle ralenti et désactivation adaptations | 85 | Lecture non établie; pas de nouveau DTC sans preuve |
| R10 | 3 | Bruit/perte/trame/interruption SCI, tampon, deux avertissements de sauvegarde, structure | 65–69 | Fenêtres candidates du lot 67; corrélation et masques; secondaire moteur |
| R11 | 3 | Cadre exception CPU32 et validité de sa copie | 66–69,75 | Huit octets, pas des P-codes; contrôle fraîcheur et capture |
| B01 | 2 | Actionneurs MEMS 2J, IAC/purge, arrêt manuel et temporisé | 44–52 | Pas de forçage sans preuve de libération, calibration effective et sécurité |
| B02 | 2 | Attribution physique quatre groupes électriques et bits inconnus du second groupe; 15 indices analogiques non attribués, trois bits hérités hors layout | 39,53–61,83–84 | Nouvelle preuve requise, pas 45 DTC ni attribution arbitraire |
| C01 | 2 | Audit des lacunes de décodage/défauts MEMS 1.3,1.6,1.9,3 à partir des inventaires 1–15 | 1–15 | Pilotes déjà présents, comparaison exhaustive restant à faire, ne pas importer hypothèses anciennes |
| C02 | 3 | Vérification fonctions RC5 et 5AS existantes, variantes et captures; Pektron/8AS/10AS séparés | 16–33 | Hors priorité erreurs moteur; pas de transposition ni programmation non autorisée |
| V01 | 1 | Contrôles de non-régression globaux des intégrations historiques et nouvelles, réception partielle, valeur zéro, refus, identité inconnue, rapport/journal, affichage existant | 1–86 | Essais compilés/matériels à faire uniquement après autorisation |

A01/A02/A03 sont trois projections manquantes établies par inspection du code, non trois nouveaux DTC. R02 donne jusqu'à quatre états de défaut/historique indépendants sur deux bancs, plus deux états de présence; tous ne sont pas forcément des pannes physiques distinctes et certaines causes se recoupent avec les DTC carburant. Le compteur ne doit augmenter que pour des correspondances réellement ajoutées et démontrées. R04–R09 ne sont pas déclarés intégrables sans contrôle de la voie de lecture. Les résultats secondaires sont conservés, pas abandonnés.

## 3. Liste des 86 lots et décision

I = intégration déjà présente/documentée (contrôle matériel distinct); A = projection d'une donnée reçue à intégrer après autorisation; R = raccordement complémentaire ou correction technique à préparer/valider; B = preuve manquante, ne pas intégrer telle quelle; C = comparaison détaillée restant à faire; D = documentation de référence; V = validation. Un lot peut contenir plusieurs états; la colonne décision précise la suite. Les anciens états de développement ne sont pas traités comme état actuel.

| Lot et preuve | Sujet | État | Décision |
|---|---|---|---|
| [1](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/01_COMPATIBILITE_KKL_WINDOWS.md) | Compatibilité KKL/Windows | C | Pilotes moteur 1.9, 2J et 3 présents depuis les versions ultérieures; vérifier les câbles physiques. |
| [2](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/02_PLAN_VALIDATION_CABLE.md) | Plan de validation câble | V | Appliquer sur banc; aucune intégration d'un nouveau défaut. |
| [3](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/03_JOURNAL_ET_ETAPES.md) | Journal de chantier | D | État historique dépassé; ne pas recréer les pilotes. |
| [4](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/04_AUDIT_SOURCES_GO_20261117.md) | Audit Go et transports | C | Comparer les fonctions réellement manquantes aux pilotes actuels; ne pas recopier le code tiers aveuglément. |
| [5](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/05_INVENTAIRE_DIAGNOSTIC_ET_ANTIDEMARRAGE_20261117.md) | Inventaire fonctions moteur et antidémarrage | C | Audit détaillé des fonctions par génération, séparer moteurs et boîtiers. |
| [6](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/06_RECOUPEMENT_5AS_16_19_2J_3_20261117.md) | Recoupement 5AS et familles moteur | C | Compléter les éléments manquants de lecture, sans transposer les protocoles. |
| [7](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/07_INVENTAIRE_TRAMES_16_19_2J_3_20261117.md) | Inventaire trames 1.6/1.9/2J/3 | C | Comparer tous les offsets aux décodeurs actuels; 2J largement repris aux lots 35–43; 3 à auditer. |
| [8](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/08_LEOPOLDG_MEMS_ROSCO3_20261117.md) | LeopoldG MEMS-ROSCO3 | B | Aucune preuve suffisante de protocole ou compatibilité; pas d'import. |
| [9](https://github.com/mini56/ECU-Mems-Manager-Session/blob/research-mems2j-rovermems-protocol-20261117/research/mems/lecture-ecu-19-2j-3/09_DECISIONS_CABLES_USB_CONNEXION_19_2J_20261119.md) | Choix câble et ordre de connexion | C | Chemins K-Line présents; vérifier l'ordre et les cas réels sans liste fermée. |
| [10](../10_AUDIT_2J_VARIANTES_MESURES_DEFAUTS_20261119.md) | Variantes mesures et DTC 2J | C | Les preuves récentes 35–61 remplacent les hypothèses initiales; ne pas réimporter les anciens facteurs. |
| [11](../11_TRAMES_CALCULS_ET_PREVALIDATION_19_2J_20261119.md) | Trames et calculs 1.9/2J | C | Vérifier transport et conversions résiduelles; essais matériels. |
| [12](../12_BILAN_RECHERCHE_ET_DECODAGE_19_2J_AVANT_INTEGRATION_20261119.md) | Bilan avant intégration 1.9/2J | C | Comparer le GO/NO-GO historique au code actuel; pilotes déjà présents. |
| [13](../13_JOURNAL_DEVELOPPEMENT_MEMS19_PUIS_2J_20261120.md) | Journal intégration 1.9/2J | I | Pilotes présents; non-régression et matériel à vérifier, pas de réécriture. |
| [14](../14_RAPPORT_DETAILLE_ROVERMEMS_I386_TOUTES_SEQUENCES_20261120.md) | Catalogue séquences RoverMEMS toutes familles | C | Pilotes 1.x/1.9/2J/3 et RC5 présents; audit exhaustif des fonctions, codes et conversions encore à réaliser. |
| [15](../15_CATALOGUE_MACHINE_PROTOCOLS_ROVERMEMS_I386_20261120.json) | Catalogue machine JSON | D | Référence documentaire; comparer chaque entrée aux consommateurs, ne pas importer automatiquement. |
| [16](../16_ETUDE_PREPARATOIRE_RC5_5AS_ANTIDEMARRAGE_CLES_20261121.md) | RC5, 5AS et clés | C | RC5/5AS présents dans les sources; contrôler variantes, captures et couverture réelle séparément des DTC moteur. |
| [17](../17_COMPLEMENTS_RC5_CABLAGE_VEHICULES_ET_VERIFICATIONS_SESSION187_20261121.md) | RC5 câblage, défauts et contrôles | C | Lectures/effacement présents dans rc5protocol.h; vérifier formats, couverture DTC et banc, sans commande non prouvée. |
| [18](../18_ETUDE_PLIP_433MHZ_COPIE_ET_APPRENTISSAGE_5AS_20261121.md) | Télécommandes 433 MHz | D | Documentation de compatibilité; pas de fonction moteur; pas d'assimilation fréquence seule. |
| [19](../19_ETUDE_LUCAS_5AS_PEKTRON_10AS_COMPATIBILITE_ET_LECTURE_20261121.md) | Lucas 5AS/Pektron/10AS | C | 5AS présent; comparer couverture; ne pas étendre le protocole aux autres boîtiers sans preuve. |
| [20](../20_DIAGNOSTIC_5AS_MODE_NORMAL_CABLE_ET_VARIANTES_10AS_20261121.md) | 5AS normal et variantes 10AS | C | Lecture 5AS présente; réception réelle à valider; 10AS distinct. |
| [21](../21_AUDIT_CABLES_LUCAS_5AS_KKL_FTDI_CH340_PLIP_PEKTRON_20261121.md) | Audit câbles 5AS/KKL/Pektron | D | Documentation et validation physique; aucun changement d'aide sans accord. |
| [22](../22_GUIDE_FABRICATION_CABLES_RC5_5AS_PLIP_20261121.md) | Guide de fabrication câbles | D | Référence atelier et essais; pas une fonctionnalité moteur. |
| [23](../23_LUCAS_5AS_PREPARATION_LECTURE_WIN32_SERIE_ET_TESTS_20261121.md) | Préparation décodeur 5AS | I | lucas5asprotocol.h et tests présents; étape dépassée par lot 28. |
| [24](../24_ORIENTATION_RECHERCHE_DIALOGUE_COMPLET_LUCAS_5AS_20261121.md) | Dialogue complet 5AS | B | Captures de confirmation nécessaires; vérifier les implémentations ultérieures, pas de séquence inventée. |
| [25](../25_JOURNAL_ANDREW_REVILL_5AS_AUDIT_ET_TRACE_A_RECHERCHER_20261121.md) | Journal Revill 5AS | D | Référence pour comparaison de traces; pas de nouveau décodeur en l'état. |
| [26](../26_REVILL_LOG_5AS_ROSCO_MODIFIE_VERIFICATION_20261121.md) | Vérification log 5AS | D | Référence de transport; ne pas assimiler à ROSCO moteur. |
| [27](../27_BINAIRE_LUCAS5ASOUTILS_ARCHIVE_20261121.md) | Archive outil 5AS, lecture 83 | I | Implémentation de lecture présente depuis lot 28; contrôler sur matériel. |
| [28](../28_SESSION_189_IMPLEMENTATION_LECTURE_LUCAS_5AS_20261121.md) | Lecture 5AS session 189 | I | Session de lecture présente dans lucas5asreader.h; validation physique non établie ici. |
| [29](../29_ARCHIVE_FIRMWARE_ANDREW_REVILL_REFERENCE_20261121.md) | Bibliothèque firmwares | D | Source documentaire; ne pas dupliquer automatiquement l'archive dans le Setup ou la DLL. |
| [30](../30_LUCAS5AS_PLIP_APPRENTISSAGE_SESSION192_20261121.md) | Apprentissage PLIP 5AS | I | Machine d'état présente dans lucas5asprotocol.h; validation et autorisation spécifiques nécessaires pour toute action réelle. |
| [31](../31_ARCHIVE_LUCAS5AS_EEPROM_ANDREW_REVILL_20261121.md) | Archive EEPROM 5AS | D | Référence distincte du diagnostic courant; pas de lecture/écriture mémoire ajoutée par cet inventaire. |
| [32](../32_ARCHIVE_LUCAS10AS_EEPROM_ANDREW_REVILL_20261121.md) | Archive EEPROM 10AS | B | Format/protocole à établir; aucune intégration automatique. |
| [33](../33_ARCHIVE_LUCAS8AS_ANDREW_REVILL_20261121.md) | Archive EEPROM 8AS | B | Protocole distinct à établir; aucune intégration automatique. |
| [34](../34_BANCS_ESSAI_MEMS_ANDREW_REVILL_REFERENCES_20261123.md) | Bancs MEMS Revill | D | Références de validation matérielle; ne pas transposer les brochages. |
| [35](../35_MEMS2J_PROJECTION_TRAMES_XF3_20261203.md) | Projection mesures 21/61 | I/C | Projections présentes dans decodeMeasurement; contrôler unités, champs ambigus, variantes, sans refaire les acquis. |
| [36](../36_MEMS2J_LECTURES_LAYOUTS_20261203.md) | Lectures et layouts 2J | I | Plan de polling présent; confirmer la couverture des IDs et réception partielle sur matériel. |
| [37](../37_MEMS2J_CAPTURE_340_20261203.md) | Capture 340 | I/V | Raccordement des champs et page Erreurs documenté; vérifier la page et non-régression avec captures réelles. |
| [38](../38_MEMS2J_EXPLOITATION_PAGES_20261203.md) | Lectures RAM et exploitation pages | I | Cinq fenêtres actuelles et consommateurs de données présents; préserver les raccordements. |
| [39](../39_MEMS2J_DTC_CORRELATION_20261203.md) | DTC et corrélation | I/B | Vitesse/boîte et liquide déjà traités; trois couples hérités offset 28 non prouvés pour le layout de 28 octets. |
| [40](../40_MEMS2J_TRANSITOIRES_DETAIL_20261203.md) | Transitoires et défaut liquide | I | Champs détaillés présents dans documentedRam2JReads; vérifier tests et projection réelle. |
| [41](../41_MEMS2J_DEMARRAGE_AVANCE_20261203.md) | Minimum injection/démarrage/avance | I/B | Champs actuels présents; avance intermédiaire non prouvée à ne pas inventer. |
| [42](../42_MEMS2J_GAINS_DUREE_RESTANTE_20261203.md) | Gains transitoires et durée restante | I | Fenêtres 28/30 et champs documentés présents; vérifier consommation et essais. |
| [43](../43_MEMS2J_DEMANDES_SORTIES_20261203.md) | Onze demandes de sorties | I | Décodage des onze bits 61/15 présent; ne pas confondre avec retour électrique. |
| [44](../44_MEMS2J_COMMANDES_ACTIVES_20261203.md) | Services actifs 30/31/32 | B | Structures établies mais pas de raccordement de forçage autorisé et validé; grouper avec 45–52. |
| [45](../45_MEMS2J_IAC_PURGE_ARRET_20261203.md) | IAC/purge et arrêt | B | Raccorder seulement après preuve de libération, paramètres, sécurité et banc. |
| [46](../46_MEMS2J_ACQUITTEMENTS_ARRETS_20261203.md) | Acquittements actifs et arrêts | B | Ne pas déduire déplacement physique de l'acquittement; qualifier l'arrêt. |
| [47](../47_MEMS2J_PARAMETRES_FORCAGE_TEMPORISATION_20261203.md) | Paramètres et temporisation | B | Calibration effective, limites et réarmement à établir. |
| [48](../48_MEMS2J_CHAINES_PURGE_IAC_20261203.md) | Chaînes aval purge/IAC | B | Bornes physiques et retour d'état à établir. |
| [49](../49_MEMS2J_SESSIONS_LONGUEURS_COMMANDES_20261203.md) | Sessions et longueurs commandes | B | Respecter les deux architectures; ne pas assimiler les formats. |
| [50](../50_MEMS2J_RECEPTION_LIBERATION_IAC_20261203.md) | Réception et libération IAC | B | Provenance d6 et voie d'arrêt non résolues; aucune commande active à ajouter en l'état. |
| [51](../51_MEMS2J_LIBERATION_IAC_APPELANTS_TEMPORISATION_20261204.md) | Libération temporisée IAC | B | Appelants connus; libération manuelle et durée effective à prouver. |
| [52](../52_MEMS2J_TEMPORISATION_ACTIONNEURS_REARMEMENT_20261204.md) | Réarmement et temporisation | B | Compteur documenté, valeur active et sécurité d'arrêt à qualifier. |
| [53](../53_MEMS2J_DTC_MASQUES_ANALOGIQUES_COMMANDES_20261204.md) | Cinq DTC capteurs/actionneurs | I | Intégrés au tableau 61/19; non-régression à vérifier. |
| [54](../54_MEMS2J_DTC_VIS_VVT_ETAGES_COMMANDE_20261204.md) | VIS/VVT et historiques de commande | I | Six couples intégrés; ne pas recompter. |
| [55](../55_MEMS2J_DTC_CORRECTIONS_CARBURANT_HISTORIQUE_20261204.md) | Correction carburant et second groupe capteurs | I/B | Deux historiques intégrés; bit air admission non attribué reste brut. |
| [56](../56_MEMS2J_DTC_GROUPES_COMMANDE_ABC_20261204.md) | Groupes de commande A/B/C | I/B | Trois couples intégrés; attribution physique des composants encore non démontrée. |
| [57](../57_MEMS2J_DTC_QUATRIEME_ENTREE_COMMANDE_20261204.md) | Quatrième groupe de commande | I/B | Un couple intégré; attribution physique inconnue. |
| [58](../58_MEMS2J_DTC_PRESSION_ATMOSPHERIQUE_20261204.md) | Pression atmosphérique | I | Trois couples intégrés; deux bits de capture anciennement non attribués. |
| [59](../59_MEMS2J_DTC_SYSTEME_REFERENCE_BATTERIE_20261204.md) | Défaut système | I | Un couple courant ajouté; total 81. |
| [60](../60_MEMS2J_DTC_NEUF_REGISTRES_20261204.md) | Neuf blocs DTC | I/B | Conservation documentée; 45 positions analogiques possibles non attribuées; pas 45 nouveaux DTC. |
| [61](../61_MEMS2J_DTC_SYNCHRONISATION_HISTORIQUE_20261204.md) | Synchronisation historique 61/11 | I | sync_loss_logged présent dans decodeMeasurement; ne pas recompter un défaut déjà connu. |
| [62](LOT_62_RECHERCHE.md) | Régulation lambda et défaut propre | A/R | 61/13 bit 1 non projeté; défaut propre par fenêtre 23/63 à intégrer avec lots 63/64/86. |
| [63](LOT_63_LAMBDA.md) | Adresses défaut et historique lambda | R | Deux états par banc dans 23/63; pas d'export direct 21 trouvé; utiliser preuves du lot 64. |
| [64](LOT_64_LAMBDA_DECLENCHEMENT.md) | Fenêtre lambda et masques | R | Préparer une sixième fenêtre de 4 octets, traitement des bits et fraîcheur; pas de nouvelle recherche d'adresse. |
| [65](LOT_65_ERREURS_SCI.md) | 61/18 et erreurs série SCI | A/R | 61/18 déjà reçu brut; interpréter niveaux 0–3. Quatre drapeaux SCI: fenêtre complémentaire candidate, priorité secondaire. |
| [66](LOT_66_ERREURS_INTERNES.md) | Tampon, sauvegarde, structure, pile | R | Distinguer erreurs/avertissements/cadre; préparer lectures sûres et masques, pas de faux DTC. |
| [67](LOT_67_EXPORT_ERREURS.md) | Plan lecture 23/63 interne | R/B | Fenêtres candidates, contrôler doublons et tailles, validation physique requise. |
| [68](LOT_68_STRUCTURE_REPONSE_NEGATIVE.md) | Structure et réponse négative | R/B | Corrélation 7F SID 10 non univoque; conserver preuve, ne pas attribuer automatiquement un défaut. |
| [69](LOT_69_INITIALISATION_RAM.md) | Initialisation RAM | R | Distinguer reset complet et effacement DTC; exploiter la fraîcheur, pas de nouvelle commande de reset. |
| [70](LOT_70_EFFACEMENT_DTC_31_CB.md) | Effacement 31 CB | I/R | Commande et acquittement présents; vérifier relecture nouvelle et historiques complémentaires. |
| [71](LOT_71_PERSISTANCE_DTC_EEPROM.md) | Persistance historiques | R | Exploiter pour qualification avant/après effacement et redémarrage; pas de lecture EEPROM requise pour le diagnostic courant. |
| [72](LOT_72_DECLENCHEMENT_SAUVEGARDE_DTC.md) | Conditions de sauvegarde | R | Ne pas affirmer que le défaut est persisté d'après l'acquittement; protocole de contrôle. |
| [73](LOT_73_REACTIVATION_HISTORIQUES_DTC.md) | Réapparition historiques | R | Distinguer réapparition, anciens échantillons, absence de réinscription lambda; contrôles à préparer. |
| [74](LOT_74_CORRELATION_ERREURS_COMPLEMENTAIRES.md) | Corrélation et fraîcheur RAM | R | Masques, conservation des 63 non attribués, génération après effacement; préalable au raccordement lambda et autres fenêtres. |
| [75](LOT_75_FORMAT_EXCEPTION_CPU32.md) | Cadre exception CPU32 | R/B | Décodage candidat SR/PC/format/vecteur, pas DTC moteur; validation copie/fraîcheur avant exploitation. |
| [76](LOT_76_DEFAUTS_SONDES_AIR_SECOURS.md) | Deux indicateurs secours températures | R | Lecture 23/63 candidate à partir d'adresses prouvées; distinguer mode secours de panne physique. |
| [77](LOT_77_MAP_CAUSES_MODE_SECOURS.md) | MAP causes et mode secours | R | Deux causes, état actif et automate; lecture complémentaire candidate, à valider. |
| [78](LOT_78_PAPILLON_ETAT_DEFAUT.md) | Papillon état et stratégie | R | Défaut électrique déjà intégré; états complémentaires non exportés directement, qualifier lecture sûre. |
| [79](LOT_79_DEMARRAGE_SYNCHRONISATION.md) | Échec démarrage et dent manquante | R/B | Lecture complémentaire à qualifier; échec démarrage spécifique prouvé sur quatre ROM seulement. |
| [80](LOT_80_DEMARRAGE_KSJ_SYNCHRO_AAC.md) | Variantes KSJ et perte AAC KMJ | R/B | Ne pas inventer le drapeau démarrage KSJ; exploiter perte AAC si voie sûre démontrée. |
| [81](LOT_81_INTERVALLE_DENT_SIGNAL_AAC.md) | Intervalle dent et signal AAC | R | Défauts distincts; adresses documentées, voie de lecture complémentaire à qualifier. |
| [82](LOT_82_INHIBITION_INJECTION_ALLUMAGE.md) | Inhibition injection et arrêt bobines | R | États de stratégie, pas pannes; préparer lecture sûre des deux états non directement exportés. |
| [83](LOT_83_EXPORT_COUPURE_INJECTION_DEFAUTS_ELECTRIQUES.md) | Coupure carburant et groupes électriques | A/B | 61/14 offset 2 masque 80 reçu brut, projection manquante; attribution physique des groupes bloquée. |
| [84](LOT_84_CONSOMMATEURS_INJECTION_ALLUMAGE_PORT_E.md) | Effets aval et port E | R/B | Exploiter seulement si une lecture sûre prouvée apporte un diagnostic utile; ne pas déduire retour électrique des commandes. |
| [85](LOT_85_ABANDON_RALENTI_ADAPTATIONS.md) | Abandon ralenti et désactivation adaptations | R | Deux indicateurs internes, voie de lecture non établie; qualifier avant intégration; ne pas classer automatiquement comme pannes. |
| [86](LOT_86_EXPLOITATION_LAMBDA.md) | Exploitation lambda | A/R | Présence à +2 de la fenêtre sur sept XF3, deux KMJ banc 2; 61/13 bit 1 manque; vecteurs prêts, raccordement et essais à faire. |

## 4. Règles d'exécution et limites

Priorité sondes/moteur, puis autres diagnostics. Chaque travail devra préciser commande, réponse, décodeur, consommateurs, preuve et contrôle de non-régression. Ne pas limiter connexion, réception, affichage ou diagnostic commun aux ROM examinées; les adresses absolues exigent une preuve de validité. Toutes les données inconnues sont conservées sans inventer leur sens. Ne pas confondre DTC, historique, avertissement, mode secours et état normal. Toute modification d'affichage, de DLL ou de fonction non autorisée nécessite l'accord prévu par AGENTS.md. Aucun run, Setup, publication, commande ECU ni compilation dans cet inventaire. Aucun nouveau DTC intégré. Seul ce fichier de suivi est ajouté. Contrôle statique ciblé, pas de certification de couverture exhaustive ou de validation matérielle.
