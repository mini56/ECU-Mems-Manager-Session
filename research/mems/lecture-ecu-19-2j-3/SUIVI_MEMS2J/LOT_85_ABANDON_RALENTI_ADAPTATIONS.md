# Lot 85 — Abandon de la régulation du ralenti et désactivation des adaptations

04/12/2026. Base 6d6ed9602189de7038bd9794d95d3a506645e715. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. AGENTS.md, README, registre et index relus. Contrôle d'antériorité ciblé : lots 35, 41, 53, 62 et DTC_INTEGRES.md. Le cliquetis analogique est déjà intégré (offsets 5/9/13, masque 08), le ralenti en boucle fermée déjà documenté au lot 62. Ces résultats ne sont pas recomptés. Question nouvelle : producteurs de l'abandon de la boucle ralenti et de la désactivation des adaptations due aux défauts. Contrôle d'antériorité non exhaustif.

## Sources et preuves

Sept XF3 lus intégralement, neuf ASM lus. Deux instructions BSET/BCLR pour l'abandon, deux BSET pour la désactivation des adaptations, dans chaque ASM (36 sites identifiés). Les deux KSJ3 sans XF3 sont attribués par la forme homologue des producteurs, non par symboles indépendants. Adresses et masques hexadécimaux; numéros de ligne ASM entre parenthèses. Les lignes XF3 désignent respectivement id_control_abort_status et mc_disable_adaption.

| ROM | XF3 lignes | RAM : masque abandon / adaptation | BCLR abandon | BSET abandon | BSET adaptation (deux sites) |
|---|---|---|---|---|---|
| ADJMP002 | 1913 / 1911 | 057E : 20 / 08 | 10A64A (19359) | 10A664 (19373) | 100F3C (2328), 100F4A (2333) |
| ADJMP003 | 1922 / 1920 | 0588 : 20 / 08 | 10A64A (19359) | 10A664 (19373) | 100F3C (2328), 100F4A (2333) |
| KMJ7P003 | 2071 / 2069 | 0653 : 20 / 08 | 10B9C2 (21581) | 10B9DC (21595) | 100F3E (2328), 100F4C (2333) |
| KMJ7V001 | 1940 / 1938 | 065B : 40 / 10 | 10BBA4 (21830) | 10BBBE (21844) | 100F18 (2308), 100F26 (2313) |
| KSJBI009 | 1927 / 1925 | 05E2 : 80 / 20 | 10A804 (19594) | 10A81E (19608) | 100F3E (2332), 100F4C (2337) |
| KSJBP005 | 1931 / 1929 | 058E : 80 / 20 | 10A7DE (19579) | 10A7F8 (19593) | 100F3E (2328), 100F4C (2333) |
| KSJBP007 | 1932 / 1930 | 058E : 80 / 20 | 10A804 (19590) | 10A81E (19604) | 100F3E (2328), 100F4C (2333) |
| KSJ3P008 | — | 05A2 : 80 / 20 | 10ABBE (20037) | 10ABD8 (20051) | 100F3E (2328), 100F4C (2333) |
| KSJ3P010 | — | 05A0 : 80 / 20 | 10AC00 (20061) | 10AC1A (20075) | 100F3E (2328), 100F4C (2333) |

## Abandon du ralenti : conditions sur ADJMP002

ASM 10A5E8–10A66A. Le papillon ouvert (056B bit 6) conduit à 10A652, qui charge le compteur RAM 016C depuis 0204(a5), initialise son état RAM 0202 et active le drapeau. XF3 1437–1438 : id_ctrl_thrt_dly_cn@ (en tdcs), état du compteur; 1878 : ms_throttle_status. Autres conditions conduisant au BSET : absence d'autorisation de déplacement du pas à pas (021D bit 3, XF3 1704), coupure en décélération (057B bit 3, XF3 1785), absence de stratégie allumage/carburant de ralenti (056C bit 7, XF3 1825), abandon du test de pas à pas (0578 bit 2, XF3 1865), combinaison des bits 0231/0235 bit 5 (non attribués ici), comparaison de pression d'admission RAM 02A0 (XF3 1052) avec 01F6(a5) (calibration id_ctest_pres_enbi, XF3 163), selon bit 057F/3 (id_fidl_complete, XF3 1794). Lorsque les conditions de branchement précédentes ne conduisent pas au BSET et que 016C <= 0, BCLR à 10A64A. Le seuil numérique effectif et le rythme du compteur ne sont pas établis. La forme compteur, test <=0 et mise à jour avant BSET a aussi été retrouvée dans les deux KSJ3 (10AB5C–10ABDE et 10AB9E–10AC20). Les sept autres adresses sont vérifiées par correspondance XF3 et sites directs; les conditions détaillées ne sont pas toutes comparées instruction par instruction.

Ce drapeau est une condition de stratégie active, pas une preuve de panne de moteur pas à pas ni un historique DTC. Ne pas confondre avec l'état id_control_status (lot 62), ni avec le résultat de test id_ctrl_test_range repéré mais non étudié.

## Désactivation des adaptations due aux défauts

ADJMP002 ASM 100F24–100F50 : masque le long RAM 0014 avec 0064(a5), identifié comme ai_adapt_mask dans la section calibration XF3 ligne 16. Le premier BSET est atteint si le mot RAM 036A est non nul ou si l'octet RAM 0509 est non nul. Le second si le résultat du masque sur le long est non nul. Les deux sources RAM additionnelles ne sont pas attribuées ici. Ne pas utiliser les symboles de calibration portant les mêmes adresses comme preuve d'identification RAM. Dans KSJ3P008 et KSJ3P010 le masque est immédiat 00001407, mot RAM 0382, octet RAM 052C/052A respectivement (ASM 100F24–100F52). Sept XF3 décrivent explicitement la désactivation due aux défauts. Deux BSET directs par ROM identifiés; aucun BCLR direct du bit dans les sept ASM avec XF3 lors du balayage ciblé. Les autres mécanismes d'effacement, les sources détaillées et la persistance restent à vérifier.

## Bilan et limites

Deux états distincts des DTC électriques existants; aucun nouveau DTC intégré. Le balayage de noms knock/misfire/combust et variantes misfir/knk/misf n'a pas établi de nouveau raté de combustion individualisé. Ne pas conclure à l'absence de détection de combustion. Inventaire antérieur de 81 correspondances inchangé, non recompilé. Pas de recherche d'export direct 21/61 ou de copies indirectes dans ce lot; pas de commande 23/63 envoyée. Suite prioritaire : établir voies de lecture, causes détaillées de désactivation des adaptations et conditions du test de régulation, puis distinguer défauts de richesse et modes de régulation déjà documentés aux lots 55, 62–64. Aucun changement de programme, DLL, affichage, test ou workflow; aucune compilation, commande ECU, run manuel ni validation matérielle.
