# Lot 126 — libération IAC : écrasement du registre entre deux commandes

04/12/2026. Base 60fb172753f448af2b12028490ead9b8266c309e, branche fix-documentary-additive-session-161-20261118. AGENTS.md, registre, index, rapports 44–52, lots 109–110, 113, 125 consultés. Reprise ciblée de la question laissée ouverte au lot 51 : le registre d6 est-il conservé entre le forçage et sa libération ? Sources primaires : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, kmj7v001.asm blob 05a41053a58e30f97688b89819dbd7186d181080, ksj3p008.asm blob d70d1b5a18810738ef3b16f248704b6e86b9530e, kmj7v001.xf3 blob 427297dd799014197301152e2c59660d6a2070d8. Inspection statique seulement.

## Nouvel élément : d6 est réutilisé par l'acquisition analogique

| Élément | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Boucle principale (retour) | 1051A6–105236 | 103DAA–103E3A |
| Appel conditionnel acquisition | 1051D6 | 103DDA |
| Routine d'acquisition | 100AEE | 100AEE |
| Condition locale d'entrée | RAM 01E2 = 1 | RAM 01AE = 1 |
| Écrasement du mot de d6 | 100AFC : a5+03C2 | 100AFC : a5+03B6 |
| Boucle sur les canaux | 100B0A–100B92 | 100B0A–100B92 |
| Retour sans restauration du d6 entrant | 100B96 | 100B96 |
| Appel diagnostic ultérieur dans la même boucle | 10522A -> 102062 -> 10206C | 103E2E -> 101842 -> 10184C |
| Appel de l'automate diagnostic | 1021B2 -> 10CAFA | 101992 -> 10BB42 |

Dans les deux ROM, la routine 100AEE charge le nombre d'entrées analogiques depuis la calibration dans d6, boucle sur d7 et protège la valeur nouvellement chargée autour de ses appels internes (100B30/100B5A, 100B76/100B80). Elle ne sauvegarde pas le d6 entrant à l'entrée de la routine et ne le restaure pas avant RTS. Pour KMJ7V001, le XF3 ligne 611 nomme le paramètre de calibration ai_tdc_inputs[0] à 03C2, plage documentaire 0–31 (à distinguer de l'adresse RAM 03C2, ligne 1008). KSJ3P008 présente la même boucle et l'offset homologue 03B6. Ces valeurs ne sont pas un identifiant B2. Le chemin prouve une utilisation concurrente du registre et l'absence de garantie de conservation du sélecteur entre deux transactions. Il ne prouve pas sa valeur finale à chaque entrée du répartiteur : d'autres appels et interruptions restent intercalés, et la calibration active n'est pas mesurée. Ne pas présenter une panne physique comme certaine.

## Formats d'arrêt : la variante courte ne résout pas la lacune

Les deux tables directes (113756/112248) contiennent B111 et B212 : indice de masque 17 pour B1 et 18 pour B2. Dans le chemin discret de longueur 3, avec paramètre 00, la seule opération générique pour B2 est BCLR du bit 18 du masque de forçage (10DE50–10DE66, 10C85C–10C872). Les comparaisons des sous-routines spéciales B5, B6, AF, B0 ne sélectionnent pas B2. Aucun appel de la routine de libération du gestionnaire IAC sur ce chemin. Le chemin à mot, déjà étudié au lot 50, teste au contraire le d6 hérité (10DEC8/10C8D4) après effacement du masque. L'identifiant courant n'est pas rechargé pour 00. Il existe donc aussi un risque conditionnel d'appel du gestionnaire IAC lors d'une libération B1 si le d6 hérité vaut B2. Ne pas présenter ce risque comme un comportement reproduit sur banc.

Conclusion technique : une réponse positive 70 B2 et un masque général effacé ne suffisent pas. Ne pas considérer le format court comme solution de remplacement; ne pas relancer un forçage pour remettre d6 à B2. Les données passives iac_force_requested et iac_lock_requested déjà intégrées au lot 109 et les positions du lot 110 sont conservées. Pour vérifier une future libération, exiger un retour frais et interprétable du gestionnaire, sans assimiler absence de donnée, masque général, ou position nulle à un arrêt confirmé. Pas d'adresse extrapolée sur firmware inconnu, pas de liste d'autorisation par firmware.

## Calibrations et limites

L'arbre Git complet de l'archive et l'arbre de la branche applicative ont été consultés : les deux images de code et le XF3 KM sont disponibles, mais aucun fichier MM2 dans ces arbres. Le lot 87 identifie deux calibrations Mini MPI distinctes (ADJMP002/003) et ne fournit pas les calibrations KMJ7V001/KSJ3P008. Recherche des fichiers MM2 dans les fichiers accessibles du projet et de la bibliothèque : aucun résultat pour les noms recherchés. Ce résultat n'établit pas l'inexistence de ces fichiers ailleurs. La valeur de délai réellement chargée pour les deux variantes directes reste inconnue; le délai global ne remplace pas l'arrêt manuel.

Aucune modification de code, DLL, affichage, tests, workflows, commandes ECU ou autres familles. Aucun nouveau DTC. Aucun essai physique, compilation ou run demandé. Le raccordement actif complet et la persistance C9 restent ouverts. Enregistrement de cette nouvelle preuve et du registre uniquement, sans recompter les travaux antérieurs.
