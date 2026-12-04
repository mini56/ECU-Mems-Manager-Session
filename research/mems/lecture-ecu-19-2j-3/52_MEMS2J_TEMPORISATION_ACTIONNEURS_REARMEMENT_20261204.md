# MEMS 2J — base de temps et réarmement du forçage (lot 52)

Base bf40cd2ae57e775b4ab3aa6ebcf8b9609b21587b, AGENTS.md relu sur la branche existante. Sources ASM intégrales du commit archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 : kmj7v001.asm blob 05a41053a58e30f97688b89819dbd7186d181080, ksj3p008.asm blob d70d1b5a18810738ef3b16f248704b6e86b9530e ; kmj7v001.xf3 blob 427297dd799014197301152e2c59660d6a2070d8. Analyse statique uniquement.

## Réarmement du délai de commande
| Élément | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Reconnaissance du sélecteur / branche sentinelle | 10DD42–10DD54 | 10C74E–10C760 |
| Positionnement du drapeau de réarmement | 10DD5A, bit 6 RAM 0652 | 10C766, bit 7 RAM 0599 |
| Contrôle ultérieur de la longueur et de la valeur | 10DD60–10DD82, 10DE6C–10DE78 | 10C76C–10C78E, 10C878–10C884 |
| Réarmement dans l'état 1 | 10E000–10E020 | 10CA16–10CA36 |
| Réarmement dans l'état 2 | 10E03C–10E056 | 10CA52–10CA6C |

Le service 30 positionne le drapeau dès qu'un sélecteur de la table est reconnu, avant les contrôles ultérieurs de longueur et de valeur. Une sentinelle de sélecteur inconnu emprunte le chemin d'erreur sans positionner ce drapeau. Un arrêt individuel reconnu peut donc également réarmer le délai global. Ne pas considérer le réarmement comme preuve d'exécution ou d'acquittement positif de l'action. Le délai n'est pas propre au moteur pas à pas : les commandes reconnues d'autres actionneurs peuvent le prolonger. Aucun envoi périodique artificiel de commande ne doit être déduit de cette observation.

## Décrément indirect du compteur : preuve
| Élément | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Compteur signé 16 bits | RAM 017A | RAM 014A |
| Octet de commande du compteur | RAM 0269 | RAM 01FF |
| Groupe de temporisateurs : a0 initial / a1 / nombre | 0271 / 0150 / 29 | 0208 / 012A / 25 |
| Appel du groupe | 106A1E–106A2A | 105C10–105C1C |
| Routine générique | 106A9C–106ACE | 105C8E–105CC0 |
| Décrément, saturation, désarmement | 106AC0–106ACA | 105CB2–105CBC |
| Diviseur du groupe | 106A12–106A18, RAM 010A | 105C04–105C0A, RAM 00F2 |
| Appel depuis interruption | 105416 | 10401A |

Calcul d'association : groupe KM base compteur 0150 + 2*21 = 017A ; base drapeaux 0271 - 29 = 0254 ; 0254 + 21 = 0269. Groupe KS base compteur 012A + 2*16 = 014A ; base drapeaux 0208 - 25 = 01EF ; 01EF + 16 = 01FF. Le parcours du groupe descend simultanément l'index et le pointeur a0. Le bit 0 autorise le traitement ; le bit 1 choisit l'incrément plutôt que le décrément. Le chargement de l'octet à 1 sélectionne donc un compteur décroissant. Si le résultat du décrément devient négatif, la routine remet le compteur à zéro et désarme son octet. L'automate de forçage teste indépendamment le compteur signé <=0, sans attendre ce désarmement.

Le diviseur est rechargé à 10 ; le groupe est traité toutes les dix entrées dans la routine d'interruption en régime établi. Le paramétrage du temporisateur d'interruption est homologue dans les deux ROM : 1053FA–105404 / 103FFE–104008 (écriture 0552 à FFFFFA22, OR 8 à FFFFFA24). Les routines d'interruption se terminent par RTE à 105474 / 104078.

Le XF3 KMJ7V001 corrobore l'échelle nominale de 10 ms par unité du groupe : lignes 1386–1387, dg_timer_idle à 0150/0254, 0,01 seconde ; lignes 1426–1429, temporisateurs à 0176/0267 et 0174/0266, 0,01 seconde ; lignes 1452–1453, jl_link_timer à 0178/0268, 10 ms. L'échelle nominale du compteur 017A est donc déduite du groupe partagé ; celle du compteur 014A est déduite de l'architecture homologue. Fréquence physique exacte, source d'horloge et latence de l'automate non mesurées. Ne pas présenter cette échelle comme une mesure de temps réel.

## Durée effective : calibration distincte du code
KM : lecture du mot signé depuis a5+025C aux adresses 10E00E / 10E04A ; base de calibration 119500 par défaut (101E98) ou banque 115800+offset validé (101EA4–101EF4). KS : a5+0246 à 10CA24 / 10CA60 ; base par défaut 116B00 (1017C8) ou 114D00+offset validé (1017D4–101824). Les en-têtes ASM donnent les fins des images de code 115800 et 114D00 respectivement. Les mots de calibration ainsi désignés sont hors des deux images ASM/BIN de code archivées. Le XF3 KM est un index de définitions, non un relevé de valeur de calibration active ; aucun descripteur constant 025C ni descripteur de compteur 017A/0269 identifié dans ce fichier. Attention : 017A existe comme adresse dans l'index des constantes, avec une autre signification ; ne pas confondre espace de calibration et RAM. Aucun XF3 KSJ3P008 dans le répertoire archive consulté au lot 50.

Durée nominale déduite pour une valeur positive N : N × 10 ms, sous réserve de phase du groupe, réarmement, exécution de l'automate et calibration effective. N inconnu : pas de durée fixe annoncée. La libération automatique globale du lot 51 ne remplace pas l'arrêt manuel immédiat et ne garantit pas l'immobilité du moteur pas à pas.

## Service 31 : architecture comparée (recherche complémentaire)
KM 10DEE2–10DF42 : soustraction C0 du sélecteur, borne supérieure signée 1A, condition de mode ou sélecteur CB, appel indirect via table 1134D4. Cette comparaison seule ne démontre pas une borne inférieure. KS 10C8EE–10C958 : recherche du sélecteur dans des entrées de 6 octets, sentinelle FF, masque de mode et pointeur de routine, table 11226C. Ces chemins ne prouvent pas une commande générique de retour d'état ni une solution alternative à l'arrêt IAC. Sémantique des sous-routines à poursuivre.

## Limites
Pas de valeur de calibration active, pas de test sur ECU, pas de preuve définitive de la provenance transitive de d6 ni de la libération individuelle immédiate. Pas d'adresse RAM extrapolée à un firmware inconnu, pas de liste d'autorisation par firmware. Seul ce document de recherche est ajouté, aucune modification du programme, DLL, affichage, tests ou workflow. Aucun run manuel ; [skip ci].
