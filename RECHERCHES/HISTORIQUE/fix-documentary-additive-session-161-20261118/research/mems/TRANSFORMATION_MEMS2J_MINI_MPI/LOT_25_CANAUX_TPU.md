# Lot 25 — Canaux internes d'injection TPU
11/12/2026. Sources : quatre ASM et XF3 de ef3a6a52844fa535f903e58dc3a177de55db6ac3. 
ADJMP002 sub_103A20 et KSJBP007 sub_103A22 : boucle d7=0..3, base paramètres TPU FFFFFF40, pas 16 octets, numéro canal 4+d7. Calculs homologues, masques et offsets RAM différents. ADJMP003 sub_103A20 et KSJBP005 sub_103A10 : corps homologue également observé. La boucle traite quatre canaux internes, ne prouve ni présence de quatre étages de puissance ni leur câblage. Dans cette routine, d5=1 est imposé par instruction immédiate avant comparaison à 2 ; la branche alternative indexant d7&1 est donc inaccessible sur ce chemin dans les quatre versions. Aucun paramètre de calibration de nombre de canaux identifié ici. 
| Firmware | Variable intervalle RAM | Paramètre sf_inj_force_soi relatif A5 |
|---|---|---|
| ADJMP002 | 03E2 | 0598 |
| ADJMP003 | 03EC | 059E |
| KSJBP005 | 03EA | 05A4 |
| KSJBP007 | 03EA | 05A4 |
Les quatre XF3 définissent sf_inj_firing_int, SW, facteur 0,1, degrés : les valeurs brutes du lot 24 correspondent donc à 180/360/720 degrés. Le paramètre sf_inj_force_soi est lu dans le traitement TPU. 
Conclusion : forte communauté des routines de commande ; différence de câblage externe deux/quatre injecteurs non expliquée à ce stade. Prochaine recherche : initialisation des canaux et masques d'activation, identification des éventuelles différences de matériel ou de configuration. Ne pas répéter la comparaison des intervalles. Aucun test matériel, aucune modification du programme/DLL, aucun run.
