# Lot 101 — Observations du test automatique de régulation du ralenti

04/12/2026. Base `761e0532e882bec3e8fe60e8c1c44cf75072bff2`. AGENTS.md et REGISTRE.md consultés. Reprise ciblée du lot 85, distinction des états déjà intégrés aux lots 90/93. Archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Ne pas confondre ce test interne automatique avec le forçage actif du moteur pas à pas des lots 44–52, ni avec un DTC. Aucun nouvel envoi de commande active.

## Preuves

Les sept XF3 donnent les noms et la polarité : id_ctest_conditions (conditions réunies), id_ctrl_test_pass_sig (signal de réussite actif), id_ctrl_test_range (écart maximal dans les limites). Le bit à zéro n'établit pas à lui seul un échec. La comparaison de l'écart maximal aux deux seuils de calibration est inclusive sur ADJMP002, KSJBP005 et les deux KSJ3 (comparaisons signées). Pas de seuil fixe inventé. Les deux KSJ3 sans XF3 présentent les routines homologues (conditions et plage contrôlées dans le contexte). Adresses et masques hexadécimaux.

| ROM | Conditions RAM/masque | Signal RAM/masque | Plage RAM/masque | BCLR/BSET conditions | BCLR/BSET signal (premiers) | BSET/BCLR plage |
|---|---|---|---|---|---|---|
| ADJMP002 | 0570/01 | 057B/80 | 057F/80 | 10A424/10A460 | 108840/108906 | 108A30/108A38 |
| ADJMP003 | 057A/01 | 0585/80 | 0589/80 | 10A424/10A460 | 108840/108906 | 108A30/108A38 |
| KMJ7P003 | 0644/80 | 0650/80 | 0654/80 | 10B79C/10B7D8 | 109BB8/109C7E | 109DA8/109DB0 |
| KMJ7V001 | 064C/80 | 0659/01 | 065D/01 | 10B97E/10B9BA | 109D9A/109E60 | 109F8A/109F92 |
| KSJBI009 | 05D4/02 | 05E0/02 | 05E4/02 | 10A5DE/10A61A | 1089FA/108AC0 | 108BEA/108BF2 |
| KSJBP005 | 0580/02 | 058C/02 | 0590/02 | 10A5B8/10A5F4 | 1089D4/108A9A | 108BC4/108BCC |
| KSJBP007 | 0580/02 | 058C/02 | 0590/02 | 10A5DE/10A61A | 1089FA/108AC0 | 108BEA/108BF2 |
| KSJ3P008 | 0594/02 | 05A0/02 | 05A4/02 | 10A998/10A9D4 | 108DC2/108E88 | 108FB2/108FBA |
| KSJ3P010 | 0592/02 | 059E/02 | 05A2/02 | 10A9DA/10AA16 | 108DF6/108EBC | 108FE6/108FEE |

Chaque ASM contient 2 écritures directes des conditions, 4 du signal, 2 de la plage (72 sites). Sept XF3 : lignes respectivement conditions/signal/plage : ADJMP002 1899/1789/1798, ADJMP003 1908/1798/1807, KMJ7P003 1929/1956/1965, KMJ7V001 1806/1709/1943, KSJBI009 1912/1678/1930, KSJBP005 1916/1682/1934, KSJBP007 1917/1683/1935. Les 295 entrées de tables 21 (32+32+34+33+33+33+33+32+33, bases du rapport 36) ont été parcourues : aucune copie directe des 27 adresses RAM sous forme de segments source RAM directs (indicateur d'espace 0). Ne pas exclure une copie indirecte.

## Intégration

La fenêtre complémentaire existante passe de 19 à 21 octets ; les conditions et le signal sont déjà à l'intérieur, la plage est à +19 ou +20. Onze fenêtres, mêmes adresses de départ et cadence de requêtes ; deux octets supplémentaires par rotation RAM. Longueur 21 distincte des dix autres longueurs (1, 2, 4, 8, 10, 12, 13, 16 ou 32, 28, 30) et sous la limite 34 du constructeur de requête. Pas d'adresses extrapolées à une ROM inconnue, lectures 21 communes intactes. Trois champs au catalogue existant, preuves brutes, invalidation après effacement et refus. Le signal est affiché comme signal, pas verdict de panne ; aucun nouveau DTC. Pas de changement des anciens libellés, géométrie, DLL ou autres familles. Tests sources pour les neuf cartes, masques sur 256 valeurs, conservation des preuves, affichage, effacement et réponse tardive, non compilés et non exécutés.

## Limites

Pas de validation matérielle de la fenêtre élargie, pas de test actif ni de commande de déclenchement prouvée, pas de verdict d'échec à partir d'un zéro. Les symboles id_ctrl_test_sv (phase 0–5), id_ctrl_test_err_spd et id_ctrl_test_max_dif sont repérés dans sept XF3 mais leurs voies de lecture et les variantes KSJ3 ne sont pas raccordées dans ce lot. Comparaison PSCAN, audit global des lots 88–100, cadence mesurée et traductions restent à finaliser. Aucun run manuel, Setup ni publication.
