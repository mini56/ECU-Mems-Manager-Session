# Registre anti-répétition

| Sujet | État à la base 61 | Preuve | Condition de reprise |
|---|---|---|---|
| Mesures 21/61, unités, layouts | Décodage et raccordement documentés | 35–38,40–43 | Nouvelle donnée utile ou anomalie réelle; pas de reprise générale |
| Commandes actives IAC/purge | Recherche suspendue par priorité DTC; libération d6/calibration/banc non résolus | 44–52 | Reprise après décision de priorité; pas de raccordement non prouvé |
| 61/19 neuf blocs | 28 octets, longueurs 4,4,4,4,4,2,2,1,1; conservation des neuf blocs | 53,60 | Nouvelle variante ou perte de données démontrée |
| Masques analogiques | 17 voies nommées × 3 états | 53,58,59,60 | Nouvelle preuve de signification, pas de nouveau balayage identique |
| 15 indices analogiques restants | 45 positions possibles, pas 45 défauts certifiés; calibration effective absente | 60,61 | Image de calibration ou chaîne indirecte donnant une attribution |
| Multiplexeur | Compteur et non capteur supplémentaire | 61 | Ne pas relancer cette hypothèse sans élément nouveau |
| VIS/VVT | Incohérence et historique intégrés | 54 | Nouvelle preuve sur variantes ou capture |
| Étages de commande | Quatre entrées détectées et quatre historiques; A/B/C établis, quatrième entrée non nommée | 53–57 | Schéma des étages/liaison physique ou nouvelle preuve indirecte; pas de répétition BSET |
| Corrections carburant | Présent et historique pour deux bancs | 55 | Distinction avec défaut propre de sonde lambda |
| Second groupe capteurs | Bits 0,2,3 reliés à refroidissement, huile, secours pression; bit 1 air admission non certifié | 55,59,60 | Écriture indirecte ou preuve de calibration; pas de répétition BSET direct |
| Synchronisation | Historique 61/19 + deuxième voie 61/11 bit 2 | 53,55,61 | Nouvelle lecture indépendante, pas de nouveau DTC pour le même défaut |
| Offset 28 | Trois entrées héritées hors layout des neuf ROM | 39,55,60 | Capture plus longue ou descripteur supplémentaire; ne pas effacer l'existant |
| Défaut propre de sonde lambda | Deux registres identifiés; trois chemins de déclenchement; sélection de banc et fenêtre 23/63 de quatre octets établies statiquement | [62](LOT_62_RECHERCHE.md), [63](LOT_63_LAMBDA.md), [64](LOT_64_LAMBDA_DECLENCHEMENT.md) | Préparer décodage par masque et tests de fraîcheur/effacement, puis raccordement autorisé; ne pas refaire le balayage direct |
| Erreurs série internes | 4 indicateurs SCI qualifiés par neuf ASM; aucun export direct par table 21; fenêtre de cinq octets pour trois indicateurs | [65](LOT_65_ERREURS_SCI.md) | Qualifier conservation/effacement et lecture 23/63; pas de nouveau balayage direct 21 |
| Statut diagnostic 61/18 | 0 initial, 1 session par défaut, 2 partiel, 3 total; états de session, pas DTC | [65](LOT_65_ERREURS_SCI.md) | Préparer interprétation sans changer les anciens libellés ni créer de filtre |
| Autres erreurs internes | Tampon et deux avertissements 9/9; structure 9/9; pile liée à 49 vecteurs/ROM; 0 export direct sur 45 zones; masques directs préservant bit 2; initialisation complète remet tampon et pile à zéro 9/9 | [66](LOT_66_ERREURS_INTERNES.md), [67](LOT_67_EXPORT_ERREURS.md), [68](LOT_68_STRUCTURE_REPONSE_NEGATIVE.md), [69](LOT_69_INITIALISATION_RAM.md) | Structure : voie 7F SID 10 partagée; examiner éventuelles copies persistantes et format cadre (31 CB établi au lot 70); pas de nouveau balayage direct ni de la boucle d'initialisation |
| Effacement DTC 31 CB | 9/9 gestionnaires : cinq historiques, 15 octets AND ; quatre autres blocs non écrits directement | [70](LOT_70_EFFACEMENT_DTC_31_CB.md) | Déclenchement réel de sauvegarde (transferts établis au lot 71), chaîne acquittement et nouvelle lecture ; ne pas refaire le décodage du gestionnaire |
| Persistance DTC EEPROM | 9/9 chemins sauvegarde/restauration/défauts ROM, 45/45 inclusions des historiques | [71](LOT_71_PERSISTANCE_DTC_EEPROM.md) | Machine d'état et choix/validation établis au lot 72; réactivation et exploitation; ne pas refaire les recherches de bases de transfert |
| Déclenchement EEPROM | 9/9 conditions de stockage et sélection A/5, contrôle de somme sur 28 bits; producteur direct demande 8/9 | [72](LOT_72_DECLENCHEMENT_SAUVEGARDE_DTC.md) | Réactivation partiellement qualifiée au lot 73, exploitation complémentaire; ne pas refaire sélection et transferts |
| Réactivation après effacement | 9/9 comparateurs analogiques, 36 chemins commande bits 1–4, 18 contrôles température, 9/9 états 3 lambda sans réinscription | [73](LOT_73_REACTIVATION_HISTORIQUES_DTC.md) | Corrélation des lectures et exploitation complémentaire; cadence et autres producteurs seulement avec preuve nouvelle |
| Intégration erreurs RAM | Audit source : conversion signée sans masque, collision théorique de tailles, 63 sans attente non conservé dans le tracker, fraîcheur après effacement non qualifiée | [74](LOT_74_CORRELATION_ERREURS_COMPLEMENTAIRES.md) | Préparer corrélation et décodage; pas de nouveau balayage ROM |
| Cadre d'exception CPU32 | Préfixe de huit octets interprété (SR, PC, format, déplacement vecteur); format 0/2/C documenté; limites BGND et fraîcheur | [75](LOT_75_FORMAT_EXCEPTION_CPU32.md) | Vérifier validité de la copie et exploitation; pas de nouveau balayage des vecteurs |
| Sondes d'air et secours | 2 indicateurs, 9/9 ROM; sélection de remplacement, aucun export direct 21 | [76](LOT_76_DEFAUTS_SONDES_AIR_SECOURS.md) | Qualifier autres sondes et moteur; ne pas refaire les neuf adresses |
| MAP : causes et état du secours | 2 causes, 1 état actif, automate 0–3 sur neuf ROM; 36 adresses sans export direct 21 | [77](LOT_77_MAP_CAUSES_MODE_SECOURS.md) | Ne pas refaire lot 55 ni les transitions du lot 77; qualifier compteur/calibration seulement si utile, poursuivre papillon et démarrage |
| Papillon : état de stratégie | 9/9 ROM, défaut électrique déjà 61/19 offset 13/04; état 3, drapeau et seuil rapide bas non exportés directement | [78](LOT_78_PAPILLON_ETAT_DEFAUT.md) | Ne pas refaire les transitions ou recompter le DTC; poursuivre démarrage et synchronisation non documentée |
| Démarrage et validation dent manquante | Échec validation et retour état 1 sur 9 ROM; échec démarrage prouvé 4/9; 22 zones sans export direct | [79](LOT_79_DEMARRAGE_SYNCHRONISATION.md) | Ne pas refaire les 18 chemins ni le lot 61; cinq variantes démarrage non résolues, poursuivre arbre à cames et injection/allumage |
| Variantes démarrage et perte synchro AAC | Cinq KSJ : branche arrêt sans mémorisation spécifique échec; deux KMJ perte AAC et récupération; 23 zones sans export direct | [80](LOT_80_DEMARRAGE_KSJ_SYNCHRO_AAC.md) | Ne pas refaire les cinq chemins arrêt; ne pas inventer ms_failed_start sur KSJ; chercher autres défauts AAC puis injection/allumage |
| Intervalle dent manquante et signal AAC | 9/9 incompatibilité table cr_bad_mt_int_det, 7/7 conditions AAC hors KMJ; 16 zones sans export direct | [81](LOT_81_INTERVALLE_DENT_SIGNAL_AAC.md) | Ne pas refaire les BSET ni les deux voies AAC; effacement indirect et autres BCLR non qualifiés; priorité injection/allumage |
| Traductions, essais compilés, contrôle visuel/matériel | Non validés pour l'ensemble des lots récents | 53–61 | Regrouper et exécuter uniquement après autorisation |

## Ordre de reprise

**Priorité explicite du 04/12/2026 : sondes et moteur.** Poursuivre les défauts MAP, températures, papillon, lambda, synchronisation, démarrage, injection et allumage. Les exceptions CPU et communications internes passent au second plan. Les anciennes pistes ci-dessous restent consignées, sans priorité sur cette instruction.

1. Exploiter les fenêtres et masques du lot 64 : préparer le décodage binaire et le traitement de l'effacement/retard de réponse avant intégration. Conditions de déclenchement et sélection de banc déjà documentées; pas de nouveau balayage direct 21.
2. Poursuivre les pistes du lot 67 : autres copies indirectes, réactivation des historiques après 31 CB (transferts et conditions de stockage établis aux lots 71–72, chemins de réinscription et état 3 qualifiés au lot 73) et format du cadre d'exception (structure KMJ7V001 attribuée au lot 68, initialisation complète prouvée au lot 69); préparer corrélation et masques du plan complémentaire. Les quatre indicateurs SCI et le statut 61/18 sont déjà qualifiés statiquement.
3. Revenir aux voies et sorties non attribuées seulement avec un élément nouveau (calibration, schéma ou chaîne d'écriture indirecte).
4. Vérifier les consommateurs existants de chaque information nouvelle, sans supprimer les données inconnues ni introduire de filtre d'identité.

Le compteur 81 est un nombre de couples offset/masque programmés, pas de pannes physiques distinctes ni une certification complète. Les tests ajoutés après la compilation 344 ne sont pas déclarés exécutés ici.
