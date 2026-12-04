# Lot 81 — Intervalle dent manquante incompatible et signal AAC

04/12/2026. Base aaf176e50c0279aafb23459220e37b081262b422. AGENTS.md relu intégralement; registre, index, inventaire DTC et lot 80 consultés. Recherche ciblée : cr_bad_mt_int_det (distinct de cr_miss_tth_valid_failed_sig du lot 79), conditions du signal AAC dans les sept ROM hors KMJ. Les états de synchronisation 61/11 et historique 61/19 offset 24 masque 02 sont déjà documentés (lots 10/61 cités par les rapports précédents). Le lot 80 qualifie le signal AAC et la perte spécifique sur les deux KMJ. Contrôle d'antériorité non exhaustif.

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/.

## Intervalle de dent manquante incompatible avec la table

| ROM | RAM / masque | Début routine | BSET anomalie (ligne ASM) | Déplacement table a5 | RAM mot comparé avant -1 |
|---|---|---|---|---|---|
| ADJMP002 | 0226/10 | 1015CC | 10173A (3135) | 0534 | 008A |
| ADJMP003 | 0226/10 | 1015CC | 10173A (3135) | 053A | 008A |
| KMJ7P003 | 02A5/20 | 101CC4 | 101E32 (3941) | 056E | 00A4 |
| KMJ7V001 | 02A8/20 | 101C8C | 101DFA (3918) | 0570 | 00A4 |
| KSJBI009 | 0284/01 | 1015CE | 10173C (3139) | 0538 | 00DE |
| KSJBP005 | 0232/01 | 1015BC | 10172A (3130) | 0538 | 008A |
| KSJBP007 | 0232/01 | 1015CE | 10173C (3135) | 0538 | 008A |
| KSJ3P008 | 023B/01 | 1015BC | 10172A (3132) | 054E | 008A |
| KSJ3P010 | 023B/01 | 1015CE | 10173C (3135) | 054C | 008A |

Sept XF3 nomment cr_bad_mt_int_det : lignes 1561,1570,1855,1723,1695,1699,1700 dans l'ordre des sept ROM avec XF3 ci-dessus. Deux KSJ3 sans XF3 attribués par routines homologues. Exemples XF3 paramètre cr_missing_teeth[0] ADJMP002 ligne 627, ADJMP003 630, KSJBI009/KSJBP005/KSJBP007 626. C'est une table de calibration, pas une adresse RAM de mesure.

Exemple ADJMP002 1015CC–101612 : recherche en descendant depuis indice 5 une entrée <= 0x48; calcule l'intervalle de bouclage 0x24 + première entrée - dernière entrée retenue, puis compare au mot RAM 008A moins 1. Parcourt les différences entre entrées successives jusqu'à égalité ou dépassement de l'indice retenu. Si d7 > d0 (comparaison signée), branche 101612 vers 101734 : positionne le bit 2 de 021F et cr_bad_mt_int_det. En cas de correspondance, poursuit la reconfiguration interne et efface le bit 2 de 021F à 10172C, pas directement cr_bad_mt_int_det. Neuf chemins homologues. Le balayage des instructions BSET/BCLR/BTST directes du bit spécifique donne un BSET et aucun BCLR/BTST par ROM. Les écritures de mot/octet ou indirectes et l'effacement de ce bit restent à qualifier. Ne pas déduire une persistance EEPROM. Ne pas confondre avec la validation de dent manquante du lot 79, ni avec le journal de perte de synchronisation 61/19. Aucun diagnostic physique certain de capteur, cible ou calibration ne peut être tiré du bit seul.

## Signal AAC hors KMJ

| ROM | RAM signal OK/masque | RAM position (mot) | RAM automate VVT | Deux BSET signal OK | BCLR lors perte signal vilebrequin | Ligne ASM premier BSET |
|---|---|---|---|---|---|---|
| ADJMP002 | 0221/01 | 00EE | 0538 | 105566/1055C2 | 10561E | 10316 |
| ADJMP003 | 0221/01 | 00EE | 0542 | 105566/1055C2 | 10561E | 10316 |
| KSJBI009 | 027E/08 | 0140 | 0599 | 10574C/1057A8 | 105804 | 10566 |
| KSJBP005 | 022C/08 | 00EE | 0545 | 105728/105784 | 1057E0 | 10553 |
| KSJBP007 | 022C/08 | 00EE | 0545 | 10574C/1057A8 | 105804 | 10562 |
| KSJ3P008 | 0235/08 | 00EE | 0559 | 105778/1057D4 | 105830 | 10595 |
| KSJ3P010 | 0235/08 | 00EE | 0557 | 10574C/1057A8 | 105804 | 10562 |

XF3 cam_signal_status lignes 1683,1692,1689,1693,1694 pour ADJMP002/003, KSJBI009, KSJBP005/007; polarité 0 perdu, 1 OK. Deux voies par ROM : première, signal vilebrequin OK et position AAC signée >=0, passe état VVT 3; deuxième, signal vilebrequin OK et vvt_valid_tooth_sig actif. Ce dernier est 0227/02 pour ADJ, 0284/20 pour KSJBI, 0232/20 pour KSJBP, 023B/20 pour KSJ3 (homologie). XF3 ADJMP002 1639, ADJMP003 1648, KSJBI009 1700, KSJBP005 1704, KSJBP007 1705. Un chemin de perte signal vilebrequin efface signal AAC, réinitialise des variables de contrôle et repasse état 1. Sept BCLR directs et deux BSET directs du signal AAC observés par ROM; la totalité des autres conditions de BCLR n'est pas analysée. Les deux KMJ ont un mécanisme différent déjà établi au lot 80. La perte du signal AAC peut donc découler de la perte de signal vilebrequin, sans prouver une panne indépendante du capteur AAC. Les bits de synchronisation déjà décodés ne sont pas de nouveaux DTC.

## Export diagnostique

Neuf BIN décodés depuis base64. Descripteur initial unique 00 06 00 0A et dix longueurs 0002. Champs directs (longueur & C000 == 0) : 66,66,70,67,70,70,70,67,70, total 616; marqueur FF dans les neuf tables. Contrôle limité aux neuf octets cr_bad_mt_int_det et sept octets cam_signal_status hors KMJ; aucune intersection directe. Les deux octets signal AAC KMJ ont déjà été contrôlés au lot 80 et ne sont pas comptés. Les copies indirectes restent possibles, la lecture 23/63 candidate n'est pas testée. Les adresses connues ne sont jamais une liste d'autorisation du diagnostic commun.

Neuf ASM, neuf BIN et sept XF3 examinés. 16 nouvelles zones contrôlées, aucun nouveau couple DTC 61/19 intégré, inventaire 81 inchangé, non recompilé. Suite prioritaire : injection et allumage, en distinguant inhibition volontaire et panne; pistes sf_crkg_inhibit, sf_hispfco_status, sf_crkg_start_sv relevées dans XF3, non qualifiées par ASM dans ce lot. Ne pas refaire les neuf recherches BSET de cr_bad_mt_int_det; éventuel effacement indirect à traiter seulement sur preuve nouvelle. Aucun changement de programme, DLL, affichage, test ou workflow. Aucune commande ECU, aucun run manuel ni validation compilée ou matérielle.
