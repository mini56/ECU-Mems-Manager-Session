# MEMS 2J — DTC : quatrième entrée de commande électrique (lot 57)

04/12/2026. Base c40a420b417f9ebefe5aa306ff2f0c1ff04c7e6a, AGENTS.md relu sur cette base. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM relus directement pour cette entrée; aucun envoi ECU.

## Preuves

Les neuf ROM lisent FFFFFA11, inversent l'octet et l'accumulent par OR. La routine de défauts teste le bit 4 de cet accumulateur et positionne le bit 1 des registres interne et historique. Les bases des descripteurs 21/19 du lot 53 donnent exactement les offsets 15 et 19, masque 02.

| ROM | Lecture port | OR accumulateur | RAM accumulateur | BTST #4 | BSET interne/historique | RAM interne/historique |
|---|---|---|---|---|---|---|
| ADJMP002 | 101154 | 10115A | 01BA | 1040D8 | 1040E0/1040E8 | 0229/0591 |
| ADJMP003 | 101154 | 10115A | 01BA | 1040D8 | 1040E0/1040E8 | 0229/0599 |
| KMJ7P003 | 10184C | 101852 | 0203 | 1054CC | 1054D4/1054DC | 02A9/0665 |
| KMJ7V001 | 101814 | 10181A | 0205 | 1055C0 | 1055C8/1055D0 | 02B9/066D |
| KSJBI009 | 101156 | 10115C | 0213 | 1041A0 | 1041A8/1041B0 | 0289/05F5 |
| KSJBP005 | 101144 | 10114A | 01C1 | 10417C | 104184/10418C | 0235/05A1 |
| KSJBP007 | 101156 | 10115C | 01C1 | 1041A0 | 1041A8/1041B0 | 0235/05A1 |
| KSJ3P008 | 101144 | 10114A | 01C7 | 1041CC | 1041D4/1041DC | 0249/05B5 |
| KSJ3P010 | 101156 | 10115C | 01C7 | 1041A0 | 1041A8/1041B0 | 0241/05B1 |

La quatrième indication est donc exploitable comme événement détecté dans le registre de commande; elle n'est pas une preuve de défaut instantané. Le composant physique n'est pas établi, ni pour cette entrée ni pour les groupes A/B/C. Sur ADJMP002, la recherche des instructions directes BTST/BSET/BCLR pour les drapeaux A (0225:1), B (0227:2), C (0223:4) retrouve uniquement leur mise à 1/remise à zéro dans la routine 102482–1024DA; cela ne permet pas de déduire une attribution physique et ne constitue pas un examen exhaustif des accès indirects.

## Intégration et contrôles

Une nouvelle correspondance 15/02 dans decodeFaults : « Étage de commande : déclenchement détecté (bit 1) ». Le libellé historique 19/02 et tous les autres libellés existants sont conservés. 77 correspondances distinctes offset/masque (74 dans la trame 28 octets), et non 77 composants. Aucun test de firmware ni nouvelle condition d'accès. Les données inconnues restent conservées. Tests adaptés pour présence isolée, réponse partielle, historique simultané, et bit voisin inconnu. Contrôle statique des 77 couples distincts réalisé; tests compilés non exécutés. Aucun changement de DLL, disposition, workflow, commande active ou autre génération. Pas de compilation ni run demandé; [skip ci]. Traductions, validation visuelle/matérielle, non-régression globale et attribution physique restent à établir.
