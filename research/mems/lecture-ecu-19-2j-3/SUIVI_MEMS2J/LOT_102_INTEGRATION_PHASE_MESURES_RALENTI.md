# Lot 102 — Phase et mesures du test automatique de ralenti

04/12/2026. Base 97390c04967275eac0cb9aea5b6ef997a09a7785. AGENTS.md, REGISTRE.md et lot 101 relus. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Reprise ciblée, sans refaire les trois indicateurs du lot 101.

| ROM | Phase RAM | Écart / maximum / référence RAM | Lecture phase (ROM) | Producteur maximum (ROM) | Initialisation référence positive (ROM) |
|---|---|---|---|---|---|
| ADJMP002 | 04ED | 02C0/02C2/02C4 | 108848 | 108A18 | 108A4A |
| ADJMP003 | 04F7 | 02C0/02C2/02C4 | 108848 | 108A18 | 108A4A |
| KMJ7P003 | 05B6 | 0368/036A/036C | 109BC0 | 109D90 | 109DC2 |
| KMJ7V001 | 05BC | 036C/036E/0370 | 109DA2 | 109F72 | 109FA4 |
| KSJBI009 | 0551 | 031E/0320/0322 | 108A02 | 108BD2 | 108C04 |
| KSJBP005 | 04FD | 02CA/02CC/02CE | 1089DC | 108BAC | 108BDE |
| KSJBP007 | 04FD | 02CA/02CC/02CE | 108A02 | 108BD2 | 108C04 |
| KSJ3P008 | 0510 | 02D8/02DA/02DC | 108DCA | 108F9A | 108FCC |
| KSJ3P010 | 050E | 02D8/02DA/02DC | 108DFE | 108FCE | 109000 |

Sept XF3 repérés au lot 101 : id_ctrl_test_sv (SB, code 0–5, 0 inactif, 1 régime de base sans offset allumage, 2 différence sans offset, 3 régime de base avec offset, 4 différence avec offset, 5 en contrôle), id_ctrl_test_spd_dif, id_ctrl_test_max_dif et id_ctrl_test_err_spd (SW, facteur 1 tr/min). Les deux KSJ3 sont attribués par routines homologues de dispatch (lecture octet puis comparaison à 6), maximum signé, comparaison et initialisation. Pas de XF3 indépendant pour ces deux cartes. La phase est projetée en code numérique, y compris valeurs hors 0–5, sans verdict automatique. L'étiquette de référence interne est volontairement distincte du régime instantané et de l'erreur générale 61/21.

ADJMP002 1089E8–108A0C sélectionne une référence minimale/maximale de 0304 selon le signe de l'offset de calibration 017A(a5). 108A40–108A60 initialise la référence à 2EE0 ou D120 (12000 ou -12000) et les deux différences à zéro. 108A62–108AA0 calcule l'écart de direction attendue, sinon zéro. Tous les neuf ASM ont les écritures homologues de référence et initialisation signée. Ne pas traiter une valeur d'initialisation comme une mesure de régime moteur ou comme un défaut. Valeurs brutes conservées.

Les 295 entrées 21 des neuf BIN, bases et nombres du rapport 36, ont été contrôlées seulement pour les quatre nouvelles cibles (octet phase et six octets de régime). Aucun segment direct RAM (espace 0) ne couvre ces cibles. Ne pas exclure des copies indirectes. Lecture complémentaire 23/63 existante : phase à +9 de la base lambda pour les neuf cartes, fenêtre 4→11 octets (10 aurait la même longueur que la fenêtre avance). Les trois mots ont une nouvelle fenêtre de 6 octets, en fin de rotation; les anciennes positions sont conservées. Douze fenêtres au lieu de onze, longueurs distinctes; une requête RAM au maximum par cycle, fréquence de rafraîchissement RAM complète potentiellement plus faible (12 cycles au lieu de 11 si toutes les réponses arrivent). Sept octets de plus dans la fenêtre lambda, six dans la nouvelle. Pas de nouvelle requête 21 et pas de commande active. Aucune adresse absolue inventée pour un firmware inconnu.

Quatre champs intégrés au catalogue existant, preuves reçues et invalidation commune après effacement. Tests sources : phase exhaustive 256 valeurs sur neuf cartes, mots signés, zéro, sentinelles, troncature, rotation, journal et effacement. Anciens vecteurs lambda allongés et boucles de rotation adaptées sans supprimer leurs assertions. Pas de compilation ni exécution de ces tests. Pas de nouveau DTC. Aucun ancien libellé, disposition, DLL ou autre famille modifié. Pas de run manuel, Setup ni publication. Limites : lecture élargie et nouvelle fenêtre non validées sur ECU, interprétation physique et cadence non mesurées; déclenchement actif du test non établi. Comparaison PSCAN, audit global et traductions restent à finaliser.
