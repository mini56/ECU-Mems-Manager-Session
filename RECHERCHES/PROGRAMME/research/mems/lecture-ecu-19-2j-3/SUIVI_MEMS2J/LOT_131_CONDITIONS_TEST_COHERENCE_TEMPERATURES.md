# Lot 131 — conditions de déclenchement des défauts de cohérence huile et liquide

05/12/2026. Base c266bfcc43521ca797fd28f8e0ed6f3f1514cf3e. AGENTS.md, REGISTRE, INDEX_PREUVES, DTC_INTEGRES et lots 90, 91, 130 relus. Nouvelle question limitée à la qualification d'une panne déjà exposée : quand la comparaison >5 °C du lot 130 est-elle effectivement exécutée ? Neuf ASM et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 consultés.

## Preuves nouvelles

Dans ADJMP002, les répartiteurs sub_105BA6 et sub_105F84 sélectionnent quatre phases (0–3). En phase 0, passage à 1 et copie de la mesure acquise. En phase 1, appel du comparateur d'écart uniquement si le drapeau moteur de défaut de la sonde est absent (sous réserve de sa stabilité durant les deux tests successifs). Si ce drapeau est présent, le bit ms_engine_started sélectionne la phase 2 (non démarré) ou la phase 3 (démarré). Les autres phases ne passent pas par ce comparateur. Les XF3 nomment la phase huile : 0 inactive, 1 sonde OK, 2 maintien température secours, 3 rampe de température secours. Pour le liquide, la qualification des phases est déduite des branches homologues, et non d'un libellé XF3 de l'état. Aucune durée universelle de rampe n'est déduite.

| ROM | Phase huile/liquide RAM | Drapeau sonde huile/liquide (bit) | Démarré RAM (bit) | Appel comparateur huile/liquide |
|---|---|---|---|---|
| ADJMP002 | 04CD/04CE | 0578(4)/057D(6) | 056F(0) | 105C20/106002 |
| ADJMP003 | 04D7/04D8 | 0582(4)/0587(6) | 0579(0) | 105C20/106002 |
| KMJ7P003 | 0593/0594 | 064D(4)/0652(6) | 0643(7) | 106B4C/106F1C |
| KMJ7V001 | 0599/059A | 0655(5)/065A(7) | 064B(7) | 106C40/106FF6 |
| KSJ3P008 | 04ED/04EE | 059C(6)/05A2(0) | 0593(1) | 105E32/1061E8 |
| KSJ3P010 | 04EB/04EC | 059A(6)/05A0(0) | 0591(1) | 105E06/1061BC |
| KSJBI009 | 0531/0532 | 05DC(6)/05E2(0) | 05D3(1) | 105E06/1061BC |
| KSJBP005 | 04DD/04DE | 0588(6)/058E(0) | 057F(1) | 105DE2/106198 |
| KSJBP007 | 04DD/04DE | 0588(6)/058E(0) | 057F(1) | 105E06/1061BC |

Adresses hex, indices de bit décimaux. Les sept XF3 confirment les symboles ms_oil_sensor_fault, ms_coolant_sensor_fail, ms_engine_started et bkp_oil_sv ; KSJ3 sans XF3 indépendant, homologues ASM uniquement.

## Utilité diagnostique

Ne pas assimiler un écart observé >5 °C à un nouveau défaut, en particulier après passage en secours. La comparaison ECU peut s'effectuer avant ou après démarrage si la phase 1 et l'absence de drapeau défaut sont réunies. Le démarrage détermine surtout le chemin de secours lorsque le défaut est déjà signalé. Le bit démarré est déjà disponible dans 61/14 offset 2 masque 10 (lot 90, mems2jprotocol.h). Le couple de températures par sonde est déjà disponible dans 61/00 et les indicateurs de cohérence 61/19 offsets 23 et 25 (masques huile 04, liquide 01) sont déjà décodés. Les deux états de phase ne sont pas assimilables à ces DTC ni au seul bit moteur démarré. Leur export direct 21/61 et leur couverture dans les fenêtres RAM n'ont pas été exhaustivement vérifiés ; pas de nouvelle requête proposée avant cette vérification.

Résultat : deux conditions de déclenchement qualifiées sur neuf ROM, zéro nouveau DTC. Aucun changement de production, présentation, DLL, commandes ou workflow. Aucune validation matérielle ni run.
