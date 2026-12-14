# MEMS 2J — appelants et libération IAC temporisée (lot 51)

Base fbde1268c779c2abe2dc816145c6680080688192, AGENTS.md relu sur cette base. Sources ASM intégrales kmj7v001.asm (blob 05a41053a58e30f97688b89819dbd7186d181080) et ksj3p008.asm dans firmwares-extraits/Firmware Archive/Rover MEMS 2J/ au commit archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Analyse statique, aucune commande envoyée.

## Provenance de d6
| Élément | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Répartiteur de commande | 10DCA6 | 10C6B2 |
| Deux appels directs | 10EAEA, 10EB08 | 10D314, 10D332 |
| Dispatch d'état précédent | 10E774–10E7AC | 10CF9E–10CFD6 |
| Appels du dispatch précédent | 10E3E4, 10E42E, 10E47C | 10CBF6, 10CC40, 10CC8E |
| Classificateur | 10E548–10E772 | 10CD72–10CF9C |
| Sélecteur B2 / indice de masque | B212 dans table 113756 | B212 dans table 112248 |

Les deux appels directs par firmware sont les seuls appels explicites bsr/jsr au répartiteur dans les ASM. Aucun ne charge d6 dans la branche d'état correspondante (états classifiés 3/4). Le dispatch précédent charge d1 et a0, pas d6. Recherche textuelle de d6 négative dans les plages 10E2AE–10E47F et 10E548–10E773 / 10CAC0–10CC91 et 10CD72–10CF9D. Ce contrôle ne couvre pas tous les effets transitifs des appels ni les registres hérités d'un ordonnanceur ou d'une interruption. Le chemin FF charge d6, le chemin 00 ne le charge pas avant la comparaison B2 (10DEC8 / 10C8D4). L'appel de libération individuel reste donc conditionnel, non garanti par la seule inspection de ces chemins. Aucune affirmation de défaut matériel.

## Deuxième chemin de libération : automate interne temporisé
| Élément | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Automate à 3 états | 10DFD0 | 10C9E6 |
| Variable d'état | RAM 05E2 | RAM 0530 |
| Chargement du compteur depuis calibration | 10E00E–10E020, 10E04A–10E056 | 10CA24–10CA36, 10CA60–10CA6C |
| Comparaison compteur signé à zéro | 10E05E–10E066, RAM 017A | 10CA74–10CA7C, RAM 014A |
| Effacement intégral du masque | 10E07E, RAM 02AC | 10CA94, RAM 0240 |
| Appel direct de libération IAC | 10E082 → 10F030 | 10CA98 → 10D904 |
| Autres actions de nettoyage | 10E088–10E09A | 10CA9E–10CAB0 |
| Appels de l'automate | 10CB00, 10CB30 | 10BB48, 10BB78 |

Dans l'état 2, en l'absence de réarmement, un compteur <=0 conduit au nettoyage global. Le masque entier est mis à zéro, le gestionnaire IAC appelé sans comparaison de d6, deux autres bits effacés, une routine supplémentaire appelée puis retour à l'état 1. Le chemin n'est donc pas équivalent à un arrêt individuel : il libère l'ensemble du masque, et affecte d'autres états. Ni durée effective ni unité du compteur ni mécanisme exact de réarmement ne sont établis ; ne pas supposer que le délai est court, fixe ou garanti en toutes circonstances. Ne pas substituer cette temporisation à l'arrêt manuel.

## Effet interne de la libération IAC
Le forçage B2 appelle 10F018 / 10D8EC, stocke la consigne (RAM 042C / 0396), écrit le type 1 (RAM 00F0 / 00D4) et transfère la consigne vers RAM 00EC / 00D0 avant appel du gestionnaire 105EE8 / 104AF4. Le gestionnaire distribue six sous-routines. La libération 10F030 / 10D904 écrit le type 2 et appelle le même gestionnaire. Dans la sous-machine IAC, la branche d'état 2 (105FE4–105FF8 / 104BF0–104C04) traite le type 2 en effaçant le bit de forçage (bit 3 RAM 02A3 / bit 5 RAM 0236), puis écrit l'état 1 dans RAM 020B / 01CD. Cela distingue le masque général de commande du drapeau interne IAC et fournit des cibles de recherche pour une lecture de retour d'état, sans autoriser une adresse RAM sur un firmware inconnu.

Un autre chemin interne de type 2 (10348C–103498 / 102C6C–102C78) dépend d'une valeur de calibration égale à FFFF et d'un indicateur préalablement armé. Il appelle aussi le gestionnaire et efface son indicateur propre. Ce n'est pas une preuve de commande diagnostique indépendante ni une solution de repli universelle.

## Limites et suite
Rechercher les écritures indirectes du compteur, les valeurs de calibration et les retours d'état effectivement lisibles ; établir la provenance transitive de d6 et la sémantique du service 31. Le retour à la régulation normale ne démontre pas l'immobilité mécanique. Aucune liste d'autorisation par firmware, aucun changement de code, DLL, affichage, tests ou workflow. Aucune validation matérielle. Recherche seule, aucun run manuel, [skip ci].
