# MEMS 2J — qualification aval de la purge et du pas-à-pas (lot 48)

Périmètre : poursuite autorisée de la recherche, AGENTS.md relu sur la base a894f0f8c3eb8cc356646aa3b18f98dffcb5217f. Sources primaires : neuf désassemblages et sept fichiers XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Inspection statique exclusivement. Aucun envoi à un ECU.

## 1. Purge : sélection, conversion et cycle interne

Dans les neuf ROM, le bit 1 de l'octet de forçage sélectionne la consigne B1 à la place de la demande normale. Le mot sélectionné est conservé dans la variable de rapport cyclique appliqué par le logiciel ECU. Le calcul suivant est signé : MULS.W #100 puis DIVS.W #10000, suivi d'un stockage du quotient sur 16 bits. Une autre routine calcule le complément 100 moins ce quotient, également sur 16 bits.

| ROM | Sélection de la consigne forcée (lecture RAM) | Multiplication / division | Calcul du complément (soustraction) |
|---|---|---|---|
| ADJMP002 | 104144 | 104152 / 104156 | 104208 |
| ADJMP003 | 104144 | 104152 / 104156 | 104208 |
| KMJ7P003 | 105656 | 105664 / 105668 | 10571A |
| KMJ7V001 | 10574A | 105758 / 10575C | 10580E |
| KSJ3P008 | 104356 | 104364 / 104368 | 10441A |
| KSJ3P010 | 10432A | 104338 / 10433C | 1043EE |
| KSJBI009 | 10432A | 104338 / 10433C | 1043EE |
| KSJBP005 | 104306 | 104314 / 104318 | 1043CA |
| KSJBP007 | 10432A | 104338 / 10433C | 1043EE |

ADJMP002 XF3 : pg_req_duty_ratio 00BA, pg_act_duty_ratio 00BC (SW, 0,01 %, plage 0–100 %), pg_ctrl_on_time 03C6 et pg_ctrl_off_time 03C8 (SW, ms), pg_output_tmr 011A (ms). Les instructions 10418E–104200 sélectionnent les temporisations d'ouverture et de fermeture et pilotent le bit 1 de 00C0 ; 104204–104210 calcule la durée complémentaire. Le cycle de calcul est donc de 100 ms pour les consignes nominales, soit 10 Hz ; les conditions d'exécution de la tâche et les délais physiques de la vanne ne sont pas mesurés. Le quotient entier tronque la fraction de milliseconde.

La plage physique nominale de rapport cyclique est 0–100 %. Le mot de commande est transmis sur 16 bits, mais le calcul aval est signé et aucune saturation à 0 ou 100 n'apparaît dans les séquences comparées. Au-delà de 10000 unités brutes, le complément peut devenir négatif ; à partir de 8000 hex, le mot est interprété négativement. Ne pas prendre la plage maximale du symbole de transport pour une consigne physique autorisée. Cette conclusion est fondée sur le calcul, pas sur l'identité d'un firmware, et ne doit pas servir à restreindre le diagnostic passif.

## 2. IAC : position commandée, forcée, sélectionnée et vitesse

Les neuf ROM présentent trois opérations distinctes : copie du mot de position commandé vers la variable de position forcée ; retrait du drapeau de forçage lorsque stp_cmd_type=2 ; sélection de la position forcée vers la consigne du gestionnaire de déplacement. Dans les deux variantes sans XF3, l'homologie porte sur les mêmes instructions.

| ROM | Copie position forcée | Effacement du bit de forçage | Copie vers position sélectionnée |
|---|---|---|---|
| ADJMP002 | 1049F8 | 1049E6 | 104B20 |
| ADJMP003 | 1049F8 | 1049E6 | 104B20 |
| KMJ7P003 | 105F0A | 105EF8 | 106032 |
| KMJ7V001 | 105FFE | 105FEC | 106126 |
| KSJ3P008 | 104C0A | 104BF8 | 104D32 |
| KSJ3P010 | 104BDE | 104BCC | 104D06 |
| KSJBI009 | 104BDE | 104BCC | 104D06 |
| KSJBP005 | 104BBA | 104BA8 | 104CE2 |
| KSJBP007 | 104BDE | 104BCC | 104D06 |

ADJMP002 XF3 : stp_cmd_position 00D0, stp_force_position 00C6, stp_sel_position 00CC, stp_current_position 00DC ; quatre variables différentes, résolution 0,5 pas. stp_force_status_sv 01BF décrit l'état de la demande. stp_move_select_sv 01C0 distingue les mouvements normal, forcé et verrouillé. Les instructions 104A9C–104B0E montrent la priorité du verrouillage sur le forçage puis du forçage sur la consigne normale. La vitesse sélectionnée en mode forcé est lue à 104B26 depuis 18(a5) et stockée en 00CE ; elle n'est pas le paramètre de position de B2. Le contenu de cette calibration n'est pas établi par le désassemblage disponible.

Le mot de position est copié directement sans comparaison de borne dans les trois opérations homologues relevées. Cette observation ne démontre ni l'absence de butées ailleurs dans le gestionnaire ni une course physique universelle. La position courante est une estimation interne du pas-à-pas, pas une mesure indépendante de déplacement mécanique. Le retour à la gestion normale doit être distingué de l'arrêt de mouvement, et une réponse positive ne suffit pas à démontrer l'un ou l'autre.

## 3. Suite de qualification

Les deux chaînes aval sont maintenant reliées aux commandes B1/B2 étudiées dans les lots 45–47. Restent notamment les longueurs exactes des requêtes, les états de session permis, la course mécanique applicable aux variantes, les conditions de réinitialisation du pas-à-pas, et la confirmation de libération sur banc. Le cycle PWM de purge n'est pas le délai d'expiration du forçage étudié au lot 47. Ne pas confondre les deux temporisations.

Aucune modification de code, test, affichage, DLL, configuration ou workflow ; aucun nouveau bridage ; aucune commande active raccordée. Recherche seule. Aucun test matériel ni compilation déclenchés par ce lot. La compilation 344 reste attachée à son propre commit.
