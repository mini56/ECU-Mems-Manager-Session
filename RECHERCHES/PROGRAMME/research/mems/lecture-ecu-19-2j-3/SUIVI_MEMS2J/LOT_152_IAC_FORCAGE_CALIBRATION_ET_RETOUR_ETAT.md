# Lot 152 — IAC : forçage indépendant par calibration

05/12/2026, base 62623c2d9b813018defda721135157225866eadc. AGENTS.md, registre et lots 51, 147–151 consultés. Sources : neuf ASM, sept XF3, deux BIN de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Recherche seule.

Le lot 51 avait repéré un producteur interne du type 2 sur les deux répartiteurs directs. Nouvelle vérification comparative : la séquence MOVE.W offset(a5),d0; CMPI.W #FFFF,d0; branche conditionnelle; écriture type 1, transfert de consigne, appel gestionnaire, BSET du drapeau propre; sinon test de ce drapeau puis type 2, appel gestionnaire et BCLR, a une occurrence par ASM. Les sept XF3 nomment frc_stepper_posn au même offset, facteur 0,5 pas/unité. Les deux KSJ3 sont identifiés par homologie ASM.

| ROM | Appel cyclique | Lecture calibration | Offset actif | Drapeau RAM | Appels type 1 / 2 |
|---|---|---|---|---|---|
| ADJMP002 | 103DB6 | 102BFC | 00D8 | 021E.4 | 102C10 / 102C2C |
| ADJMP003 | 103DB6 | 102BFC | 00D8 | 021E.4 | 102C10 / 102C2C |
| KMJ7P003 | 1050D8 | 1032F4 | 00F0 | 029B.6 | 103308 / 103324 |
| KMJ7V001 | 1051E4 | 103462 | 00F8 | 029E.6 | 103476 / 103492 |
| KSJBI009 | 103DA4 | 102BFE | 00DA | 027B.4 | 102C12 / 102C2E |
| KSJBP005 | 103D92 | 102BEC | 00DA | 0229.4 | 102C00 / 102C1C |
| KSJBP007 | 103DA4 | 102BFE | 00DA | 0229.4 | 102C12 / 102C2E |
| KSJ3P008 | 103DE8 | 102C42 | 00E0 | 0232.4 | 102C56 / 102C72 |
| KSJ3P010 | 103DA4 | 102BFE | 00DC | 0232.4 | 102C12 / 102C2E |

XF3 lignes 126 (ADJMP002/003), 134 (KMJ7P003), 137 (KMJ7V001), 125 (KSJBI009/KSJBP005/007). Ne pas confondre offset calibration et adresse RAM de même valeur.

Si le mot actif est différent de FFFF, le chemin transmet le type 1 et la consigne issue de la calibration, sans tester le masque diagnostic B2, puis pose le drapeau spécifique. Si FFFF et drapeau déjà posé, il appelle type 2 puis efface le drapeau. Si FFFF et drapeau déjà effacé, aucune libération. FFFF est une sentinelle d'inactivation de ce forçage, pas une position à commander.

Dans KMJ7V001 et KSJ3P008, les boucles 1051A6–105236 et 103DAA–103E3A montrent que ce chemin précède le traitement diagnostic (10522A / 103E2E) et revient au début de la boucle, même si l'acquisition analogique est sautée. Le gestionnaire type 1 peut réactiver la demande depuis l'état 1 (105FB4–105FCC / 104BC0–104BD8) ou la réactualiser en état 2 (105FD0–105FE2 / 104BDC–104BEE). Une libération peut donc être suivie d'un nouveau forçage si la calibration active n'est pas FFFF et si l'exécution cyclique se poursuit. Aucun constat matériel ni valeur active disponible.

Les neuf drapeaux spécifiques sont aux premières adresses des fenêtres du lot 147. Le décodeur existant mems2jprotocol.h (509–517, 577–585) ne les exploite pas. Le mot actif est distinct et accessible statiquement via le pointeur et la lecture 23/63 du lot 137, sous réserve de carte démontrée et réponse valide. Deux informations diagnostiques distinctes, aucune intégration.

Contrôle BIN supplémentaire sur les deux cas directs, offsets pairs : BCLR immédiat absolu court de 02A3.3/0236.5 : 105FA6,105FEC / 104BB2,104BF8; BSET : 105FC0 / 104BCC; aucun équivalent absolu long zéro-étendu trouvé. MOVE.B #1 dans état 020B/01CD : 105FAC,105FF2 / 104BB8,104BFE; aucun MOVE.B #0 ni CLR.B absolu court de ces états trouvé. Ce scan limité ne couvre pas les écritures indirectes ou effacements de plages; il ne démontre pas une impossibilité absolue d'une autre voie.

Statut : arrêt individuel toujours 7/9, nettoyage global distinct. Valeurs actives et mécanique non validées. Une observation réelle en lecture seule sur le véhicule serait utile, puis seulement un essai actif préparé et sécurisé. Le lecteur IAC à la demande existe dans les sources (1761), mais aucune transaction active B2 raccordée n'est établie; ne pas prétendre qu'un bouton existant exécute ce test. Une Mini MPI ne valide pas automatiquement les deux répartiteurs directs. Aucune modification du programme, DLL, affichage, test ou workflow. Aucun run ni commande ECU. Aucun plafond arbitraire ou bridage par firmware.
