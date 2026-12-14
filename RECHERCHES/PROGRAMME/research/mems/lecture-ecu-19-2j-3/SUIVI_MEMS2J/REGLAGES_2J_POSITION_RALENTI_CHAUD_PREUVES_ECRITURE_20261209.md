# MEMS 2J — position de base de ralenti chaud : recherche des producteurs d'écriture (09/12/2026)

Base `75e5a8d3d49d1fb5b811f546ea1fed6290f87ebb`. Ordre utilisateur : terminer les deux boutons +/− de la page Réglages, rechercher la commande manquante. AGENTS.md, plan P01–P12, REGISTRE.md, INDEX_PREUVES.md et acquis T01, T03-B, T06-A–E, lots 132 et 152 consultés. Nouveau périmètre : écritures du mot id_dbpos et appels aux helpers situés après le corps principal T06-E, non nouvel inventaire des services ni nouveau balayage des seuls octets d'état. Sources primaires : neuf ASM et neuf BIN archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## 1. Toutes les écritures absolues explicites du mot appris dans les listings

Recherche insensible à la casse des opérandes ($adresse).w/.l, avec ou sans zéros initiaux, destination explicite ou CLR. Chaque ASM contient 13 instructions d'accès, dont six MOVE.W vers le mot appris. Les six écritures sont dans trois helpers, avec deux écritures alternatives par helper. Adresses RAM et ROM hexadécimales ; ces cartes sont des preuves locales, pas des listes d'autorisation.

| ROM | RAM id_dbpos | Initialisation depuis calibration (2 sites) | Imposition de la valeur par calibration (2 sites) | Apprentissage filtré et borne zéro (2 sites) |
|---|---|---|---|---|
| ADJMP002 | 059A | 108702 / 108708 | 1087C2 / 1087C8 | 108810 / 108816 |
| ADJMP003 | 05A2 | 108702 / 108708 | 1087C2 / 1087C8 | 108810 / 108816 |
| KMJ7P003 | 066E | 109A7A / 109A80 | 109B3A / 109B40 | 109B88 / 109B8E |
| KMJ7V001 | 0676 | 109C5C / 109C62 | 109D1C / 109D22 | 109D6A / 109D70 |
| KSJ3P008 | 05BE | 108C84 / 108C8A | 108D44 / 108D4A | 108D92 / 108D98 |
| KSJ3P010 | 05BA | 108CB8 / 108CBE | 108D78 / 108D7E | 108DC6 / 108DCC |
| KSJBI009 | 05FE | 1088BC / 1088C2 | 10897C / 108982 | 1089CA / 1089D0 |
| KSJBP005 | 05AA | 108896 / 10889C | 108956 / 10895C | 1089A4 / 1089AA |
| KSJBP007 | 05AA | 1088BC / 1088C2 | 10897C / 108982 | 1089CA / 1089D0 |

117 accès textuels, 54 écritures explicites, aucun site d'écriture directe dans un gestionnaire diagnostic identifié. Les trois rôles sont ceux établis par T06-A/C : défaut calibré borné, imposition de la valeur par calibration, apprentissage filtré. Ne pas confondre id_last_idle_posn ni le compteur IAC instantané avec id_dbpos. Le mot de calibration frc_id_dbpos (ADJMP002 A5+016E) est un indicateur de forçage de la valeur de base par calibration, distinct de la consigne frc_stepper_posn et de la valeur apprise. Il ne démontre pas une écriture disponible par diagnostic. Pas d'accès RAM arbitraire.

## 2. Contrôle nouveau des appels aux helpers

Neuf BIN décodés depuis base64, origine 100000 hex, parcours par mots alignés. Formes BRA/BSR courtes, mots et longues CPU32, JMP/JSR absolus longs et PC relatifs d16. Recherche vers n'importe quelle adresse paire dans l'intervalle helper initialisation à RTS du helper apprentissage inclus. Sources dans cet intervalle exclues. Quatre correspondances par image, toutes dans le corps d'apprentissage parent : appel calcul des conditions, imposition de valeur calibrée, initialisation, apprentissage filtré. Aucune correspondance externe à la chaîne d'apprentissage dans les formes contrôlées. Confirmation par les BSR.W et XREF des ASM.

| ROM | Intervalle helpers | Appels internes (conditions / imposition / initialisation / filtrage) |
|---|---|---|
| ADJMP002/003 | 1086EC–10881C | 108584 / 108588 / 1085C6 / 10869C |
| KMJ7P003 | 109A64–109B94 | 1098FC / 109900 / 10993E / 109A14 |
| KMJ7V001 | 109C46–109D76 | 109ADE / 109AE2 / 109B20 / 109BF6 |
| KSJ3P008 | 108C6E–108D9E | 108B06 / 108B0A / 108B48 / 108C1E |
| KSJ3P010 | 108CA2–108DD2 | 108B3A / 108B3E / 108B7C / 108C52 |
| KSJBI009/KSJBP007 | 1088A6–1089D6 | 10873E / 108742 / 108780 / 108856 |
| KSJBP005 | 108880–1089B0 | 108718 / 10871C / 10875A / 108830 |

36 appels internes et zéro appel extérieur détecté vers cet intervalle, selon les formes indiquées. Limites : transferts calculés, écritures indirectes, copie/initialisation d'une page RAM et effet indirect d'une commande sur les conditions de régulation non exclus. Ne pas déclarer impossible tout mécanisme de diagnostic.

## 3. Comparaison documentaire indépendante, sans assimiler les opérations

- [MEMSFCR — Adjustments](https://github.com/andrewdjackson/memsfcr) : l'ancienne fonction Idle Hot (Decay) Position peut forcer la valeur pour une courte durée ; pas de garantie de réglage permanent. Les boutons hérités du ROSCO ne prouvent donc pas que le 2J expose les mêmes ordres.
- [Lotus Service Notes EMN.11](https://manualzz.com/doc/6280119/lotus-2004-elise-service-notes) : le scanner distingue IDLE HOTDBPOS (valeur apprise à chaud) et STEPS (position instantanée estimée). Un reset de l'IAC n'est pas nécessairement un ajustement manuel de la valeur apprise.
- [PSCAN MEMS2J](https://pscan.uk/features/mems2j.html) et [description par son développeur du mode T4/PSCAN](https://www.the-t-bar.com/forum/pscan-uk-diagnostic-tool-forum/97008-pscan-to-adjust-idle-speed-and-reset-learnt-values?start=24) : procédure guidée avec température et régime, réglage par vis et sauvegarde à la sortie ; le développeur signale des échanges supplémentaires, sans publier les octets. Ce n'est pas une preuve d'une commande +/− du mot appris.
- [Rover MEMS](https://rovermems.com/diagnostics/web-app/) : les deux ordres d'incrément/décrément idle decay sont listés pour MEMS 1.x, pas MEMS 2J.
- [Simulateur ACR4](https://github.com/kangaroomadman/mems2jsimulator/blob/master/src/CommandHandler.cpp), blob 726d4d394fb04532a7e99cbaef4da4c172b3b7cc, et [documentation zone11/MEMS2J](https://github.com/zone11/MEMS2J/blob/main/docs/protocol_and_data_formats.md), blob 9ba67eca6d058ed4a917dc478730e4782a8e5f63 : lecture 21/12 documentée, aucune commande de réglage de la position de base retrouvée dans ces fichiers. Aucun code tiers copié.

## 4. Résultat et suite

Aucune commande de modification du mot appris n'est établie par ce lot. La fonction héritée de forçage temporaire et la procédure atelier de calibration doivent être distinguées d'une modification persistante. B2 est un déplacement forcé, pas une preuve de modification de id_dbpos ; son test existant exige moteur arrêté. Ne pas le réutiliser silencieusement pour le réglage de ralenti chaud. Le prochain élément réellement discriminant est une trace K-Line de la procédure atelier T4/PSCAN/ACR4 (entrée, réglage, sortie) ou un chemin diagnostique indirect démontré qui atteint la valeur de base, pas un nouveau balayage des mêmes écritures directes. Recherche de traces dans les fichiers accessibles non concluante.

Aucune modification de code, DLL, affichage, protocole, firmware, commande réelle, compilation ou run. Les deux boutons restent à raccorder ; aucune nouvelle restriction de firmware. Les neuf cartes sont des preuves, pas des permissions. Sauvegarde et remise à zéro des corrections précédemment raccordées restent à valider matériellement. P01/P04/P08/P10/P12 restent ouvertes suivant les cases du plan courant.
