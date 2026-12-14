# Lot 111 — état de mouvement IAC et qualification des commandes actives

04/12/2026. Base `e6d392d85c6515e6c9883914ab9f0e684bdd5158`. AGENTS.md, registre, index, lots 49–52, 85, 109 et 110 consultés. Réutilisation des recherches de commandes existantes, vérification ciblée du retour d'état indispensable à leur future validation. Pas de nouvelle commande ECU.

## Mouvement du moteur pas à pas
Les sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 nomment stp_moving et distinguent mouvement/non-mouvement. Les deux KSJ3 sans XF3 ont des producteurs homologues. Le bit est distinct du forçage, du verrouillage et de la position courante estimée.

| ROM | RAM/masque | Ligne XF3 ou preuve ASM |
|---|---|---|
| ADJMP002 | 021E/08 | 1614 ; 104DFA BSET / 104E94 BCLR |
| ADJMP003 | 021E/08 | 1623 |
| KMJ7P003 | 029B/20 | 1873 |
| KMJ7V001 | 029E/20 | 1741 |
| KSJBI009 | 027B/08 | 1617 |
| KSJBP005 | 0229/08 | 1621 |
| KSJBP007 | 0229/08 | 1622 |
| KSJ3P008 | 0232/08 | 10500C BSET / 1050A6 BCLR |
| KSJ3P010 | 0232/08 | 104FE0 BSET / 10507A BCLR |

Comparaison ADJMP002 104DE2–104E06, KSJ3P008 104FF4–105018, KSJ3P010 104FC8–104FEC : comparaison avec la position courante, armement d'un compteur de déplacement, positionnement du bit et changement d'état. Les chemins d'arrêt effacent le compteur et le bit. Ce drapeau provient du gestionnaire logiciel, pas d'un capteur indépendant de déplacement. Un zéro n'établit ni la libération d'un forçage ni l'arrêt physique ; mouvement normal et absence de forçage peuvent coexister. Les neuf BIN relus selon les descripteurs du rapport 36 (295 entrées, sentinelles FF FF) ne contiennent aucun segment RAM direct couvrant cet octet. Ne pas exclure une copie indirecte non identifiée.

Intégration iac_moving dans la fenêtre existante 13 octets (index 8), même adresse que la validation vilebrequin, masque indépendant. Pas de nouvelle requête ni changement des anciens formats. 13 fenêtres, 34 ID, 117 requêtes nominales par rotation, 81 correspondances DTC inchangés. Champ raccordé au catalogue commun et à la garde de preuves complémentaires, sans l'ajouter aux DTC ou aux anomalies moteur. Tests sources : 9 x 256 vecteurs, indépendance de la validation, du forçage et du verrouillage, journal JSON, refus, invalidation et réponse tardive avant effacement. Non compilés, non exécutés.

## Remise à zéro des adaptations : élimination ciblée de fausses équivalences
ADJMP002 : service 31 sélectionne son pointeur dans table 1119FA (ASM 10C324–10C37A). BIN relu sur le même commit d'archive, pointeurs et octets contrôlés. Le sous-identifiant C9 pointe vers 111DF4 (08F8 0005 021E / 08F8 0001 021D / 4E75), efface deux bits ; le premier est kp_reset_ram_page_sig. Le consommateur 1043F0–10441E est un chemin de traitement de page RAM, pas une preuve de remise à zéro des adaptations. Le sélecteur DB pointe vers 1124A6 : lecture d'un mot, comparaisons aux bornes de calibration +00F8/+00FA, boucle d'écriture du mot à 05AE (fa_adapt_offset[1], XF3) puis signal interne. Il s'agit d'une demande de valeur d'adaptation carburant, pas d'une réinitialisation générale démontrée. C7 (11220E) manipule des mots de la table 0482 avec bornes de calibration ; sa sémantique complète n'est pas établie ici. Ne pas raccorder ces commandes à un bouton de remise à zéro ni réutiliser une commande d'une autre famille. Pas de généralisation de ces observations à toutes les variantes. Aucune commande de remise à zéro globale qualifiée dans ce contrôle.

## Limites
Les recherches 49–52 montrent encore une incertitude sur la libération individuelle dans deux architectures et sur la durée de calibration. Le retour passif enrichi ne rend pas à lui seul une commande active sûre. Aucune commande active intégrée, aucun contournement de session, pas de test sur ECU. Aucun nouveau DTC. Aucun changement de DLL, anciens libellés, géométrie, autres familles, workflow, Setup, publication ou déclenchement de run. Nouveau libellé à traduire. La reprise RAM après disparition définitive d'une réponse reste ouverte.
