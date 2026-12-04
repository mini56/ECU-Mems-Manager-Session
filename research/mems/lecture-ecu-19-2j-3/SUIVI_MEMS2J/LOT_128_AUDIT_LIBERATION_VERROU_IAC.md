# Lot 128 — audit de la portée de la libération IAC par changement de session

04/12/2026. Base et tête de branche vérifiées : 15e9284ed255169c10b20b6ffcced8d7047c3091. AGENTS.md, registre, README, index, lots 45, 46, 48, 50, 51, 52, 109, 126 et diff du lot 127 consultés. Sources primaires : ASM KMJ7V001 (blob 05a41053a58e30f97688b89819dbd7186d181080) et KSJ3P008 (blob d70d1b5a18810738ef3b16f248704b6e86b9530e). Audit statique ciblé, pas de nouveau décompte des résultats des lots antérieurs.

## Vérification et correction de portée

Les deux variantes directes confirment les producteurs et consommateurs du signal du lot 127 (KM 10EB46/10E068 ; KS 10D370/10CA7E). Le nettoyage efface le masque de forçage, appelle la routine qui écrit le type 2 du gestionnaire IAC, efface les inhibitions et appelle une autre routine. Le type 2 efface le drapeau de demande forcée dans la sous-machine correspondante en état 2 (déjà établi au lot 51, non compté comme découverte). En revanche, ce chemin ne constitue pas un déverrouillage universel : le verrou IAC est traité dans une sous-machine indépendante, par type 6 en état 2.

| Preuve | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Type 2 dans la libération globale | 10F030 | 10D904 |
| Drapeau de demande forcée effacé | 105FEC : 02A3.3 | 104BF8 : 0236.5 |
| Test du type 6 pour déverrouiller | 105F62–105F68 | 104B6E–104B74 |
| Effacement du verrou et retour état 1 | 105F6A–105F70 : 02A8.2 | 104B76–104B7C : 023A.6 |
| Producteur explicite du type 6, après type 4 | 10BFEE–10C006 | 10B008–10B020 |
| Sélection du verrou avant le forçage | 1060A2–1060C2 | 104CAE–104CCE |

Les deux producteurs explicites du type 6 sont des routines internes ; aucune voie de commande diagnostique du type 6 n'est établie par cet audit. Les branches de type 2 et 6 sont distinctes. Il ne faut ni envoyer un type interne comme service diagnostique ni écrire directement ces adresses RAM. Cette preuve ne démontre pas qu'un verrou est effectivement actif après la sortie de session : d'autres transitions normales peuvent le libérer. Elle démontre que l'appel IAC de libération type 2, pris isolément, ne garantit pas la disparition d'un verrou préexistant.

## Conséquence pour le raccordement

Les deux champs passifs existants du lot 109 (iac_force_requested et iac_lock_requested, mems2jprotocol.h 293–315) permettent de distinguer demande de forçage et verrou si la carte RAM est démontrée et la lecture fraîche. Distinguer strictement : acquittement 60, changement de niveau de session, disparition du forçage, état indépendant du verrou, mouvement physique. Ne pas annoncer un retour mécanique à la normale sur la seule base du type 2, d'un ACK ou d'une lecture absente. La lecture commune doit rester disponible même sans identité firmware. Ne pas transformer une liste de cartes RAM connues en liste d'autorisation. Le lot 127 n'a pas raccordé de commande au programme ; Session::close() (1623–1630) ferme le port et vide les caches, sans demande de sortie de session. Ne pas ajouter de commande à cette fermeture sans traitement explicite de la sécurité et du transport. Aucun journal PC ne doit être effacé.

## Limites

Deux ASM relus directement, sept autres non requalifiés dans ce lot. Pas de preuve nouvelle de libération individuelle B2, de délai effectif, de déverrouillage diagnostique ni de validation matérielle. Aucune modification du code, de la DLL, de l'affichage, des autres familles ou des tests. Aucune commande envoyée, aucun run ni compilation déclenché. Résultat documentaire : correction du périmètre de la libération générale ; aucun nouveau DTC ni gain fonctionnel intégré.
