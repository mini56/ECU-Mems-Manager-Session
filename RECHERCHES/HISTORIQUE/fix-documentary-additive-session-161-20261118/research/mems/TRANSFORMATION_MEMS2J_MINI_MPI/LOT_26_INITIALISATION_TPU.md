# Lot 26 — Initialisation des canaux et nature du masque
11/12/2026. Sources : quatre ASM, deux XF3 de ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire Rover MEMS 2J.
| Firmware | Initialisation | Angle cylindre relatif A5 | Fin cycle relatif A5 |
|---|---|---|---|
| ADJMP002 | 1039AE | 0564 | 02DE |
| ADJMP003 | 1039AE | 056A | 02E4 |
| KSJBP005 | 10399E | 0570 | 02DC |
| KSJBP007 | 1039B0 | 0570 | 02DC |
Les quatre routines initialisent d7=0..3, canaux TPU 4..7, effacent cinq mots de chaque bloc, calculent angle cylindre + fin de cycle avec repli à 7200 unités puis configurent le canal avec les mêmes arguments immédiats D2=13, D1=1, D4=3, D3=1, D5=1. Les XF3 ADJMP002 et KSJBP007 identifient les deux paramètres angulaires, facteur 0,1 degré. L'initialisation est appelée depuis le code de démarrage (voir XREF 103D56 Mini et 103D44 KSJBP007). Pas de condition sur le nombre de canaux dans cette boucle.
Masque candidat RAM 0530 Mini ADJMP002 et 053D KSJBP007 : références exhaustives textuelles relues dans ces deux ASM. XF3 les nomme sf_inj_firing_pos, bit 0..3 : sélection début/fin d'injection, PAS masque de présence des injecteurs. Écriture selon bits de sf_inj_force_soi (offset 0598/05A4), autre drapeau de stratégie RAM, réutilisation d'angle selon index de calibration (0574/0580). Sites 110308–110332 et 110248–110272. Aucun masque de peuplement physique démontré. Ne pas interpréter ce champ comme autorisation de sorties.
Conclusion : mêmes quatre canaux initialisés, les différences de calibration angulaire influencent la commande, mais la correspondance aux étages de puissance et au faisceau demeure inconnue. Prochaine cible : schémas de câblage et documentation matérielle des cartes Mini/VVC pour distinguer groupement externe et différences électroniques ; vérifier les autres chemins TPU si nécessaire. Aucune commande ECU, aucune modification du programme/DLL, aucun run.
