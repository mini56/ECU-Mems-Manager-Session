# Lot 75 — interprétation des huit octets de pile d'exception CPU32

04/12/2026. Base 2bebfaf014dab8538bc00943b1924070964d9207. AGENTS.md, REGISTRE.md et lot 74 relus. Nouvelle question : sens des huit octets déjà identifiés aux lots 66–67. Pas de nouveau balayage des vecteurs ni des adresses RAM.

## Sources et preuve de structure

- Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/adjmp002.asm lignes 7806–7810 : RESET à 1040A4, copie de (SP) à 0040, de 4(SP) à 0044, puis RTE. Les deux MOVE.L ne déplacent pas SP.
- Même archive, kmj7v001.asm blob 05a41053a58e30f97688b89819dbd7186d181080, lignes 10013–10016 : BGND à 1054BA, MOVE.L (SP) à 0048, MOVE.L 4(SP) à 004C, RTE. BGND est documenté pour CPU32 (manuel CPU32, section 4 instruction BGND et 7.2.2.2). Si BDM désactivé, cette instruction déclenche une exception instruction illégale ; ne pas présumer que l'entrée préalable permet toujours de parvenir aux deux copies ni que le cadre original est préservé.
- Les sept autres paires de copie et les 49 entrées par ROM sont déjà consignées dans les lots 66–67 ; elles ne sont pas recalculées ici.
- Source externe nouvelle : Motorola CPU32 Reference Manual, sections 6.4.1–6.4.3, figures 6-3/6-4/6-6 à 6-8 et table des vecteurs 6.1 (https://www.manualzz.com/doc/55311559/motorola-cpu32-reference-manual). Recoupement des dessins du manuel Motorola M68000 Family Programmer's Reference Manual, NXP https://www.nxp.com/docs/en/reference-manual/M68000PRM.pdf pages imprimées B-3, B-4 et B-9, figures B-3, B-5, B-14/B-15 (pages PDF 630, 631, 636). Andrew Revill décrit du code CPU32 pour MEMS 2J dans https://andrewrevill.co.uk/MEMSMapperEU2.htm. La documentation processeur est nouvelle par rapport aux rapports précédents ; aucun contrôle de référence physique de puce effectué sur ECU.

## Décodage candidat

Pour un cadre CPU32 valide effectivement copié, les trois formats 0, 2 et C ont le même préfixe de huit octets big-endian.

| Position relative | Taille | Signification |
|---|---:|---|
| 0 | 2 | Registre d'état SR sauvegardé |
| 2 | 4 | Compteur programme PC sauvegardé (adresse de retour suivant type d'exception) |
| 6, bits 15–12 | 4 bits | Format du cadre |
| 6, bits 11–0 | 12 bits | Déplacement du vecteur dans la table |

En notant W0 et W1 les deux mots longs non signés : SR = W0 >> 16 ; PC = ((W0 & 0xFFFF) << 16) | (W1 >> 16) ; format = (W1 >> 12) & 0xF ; déplacement = W1 & 0xFFF. Le numéro de vecteur est déplacement / 4 seulement si déplacement multiple de 4 et inférieur ou égal à 0x3FC. Vérifier format CPU32 documenté et compatibilité du vecteur avec les chemins connus, sans supprimer les octets bruts si incohérents. Ne pas traiter PC comme adresse de l'accès mémoire fautif.

Exemples synthétiques (pas de captures) :
- 27 00 00 10 40 A6 00 10 : SR 2700, PC 001040A6, format 0, vecteur 4 (instruction illégale).
- 27 00 00 10 40 A6 C0 08 : format C, vecteur 2 (erreur de bus), adresse de l'accès fautif non disponible.
- 20 00 00 10 00 00 20 14 : format 2, vecteur 5 (division par zéro), PC fautif supplémentaire non disponible.
- Tout zéro : compatible avec la mise à zéro du lot 69 ; aucun événement démontré.
- Déplacement 009, déplacement 400 ou format non documenté : ne pas attribuer une cause sur cette seule base.

Pour le format 2, les quatre octets suivants du cadre contiennent une autre adresse d'instruction ; pour C, le cadre comporte douze mots dont l'adresse d'accès fautif et des informations internes. Ces données ne figurent pas dans les huit octets copiés. Ne pas étendre la fenêtre en supposant qu'elles suivent en RAM.

## Catégories exploitables pour Manager

Les vecteurs déjà reliés au gestionnaire permettent de distinguer, sous réserve d'un cadre valide : 2 erreur de bus, 3 erreur d'adresse, 4 instruction illégale, 5 division par zéro, 6 contrôle CHK/CHK2, 7 piège conditionnel, 8 violation de privilège, 9 trace, 10/11 émulation d'instructions, 12 point d'arrêt matériel CPU32, 14 erreur de format, 15 interruption non initialisée, 24 interruption parasite, 25–31 niveaux d'interruption, 32–47 pièges logiciels. Les vecteurs réservés (dont 13 et 48–58) ne doivent pas recevoir de libellé de panne FPU/MMU emprunté à d'autres processeurs. Les 49 entrées de vecteurs ne sont pas 49 défauts physiques certifiés.

Ce registre est une observation d'exception CPU, pas un DTC OBD, pas une preuve de panne d'un composant. Un cadre cohérent peut provenir d'un événement intentionnel (trace, piège ou interruption). La copie ne comporte aucun horodatage ni compteur d'événement établi ; la lecture de la RAM n'établit donc pas la date de survenue. Le cas BGND et l'éventuelle interruption entre les deux copies restent à qualifier. Préserver la copie brute, ne pas déclencher volontairement d'exception, ne pas ajouter de commande d'écriture. La lecture absolue reste conditionnée à une adresse prouvée, sans limiter les diagnostics communs.

## Décision

Le format du préfixe CPU32 est établi par la documentation et les deux copies vérifiées. Attribution de catégories possible si cadre valide ; aucune cause physique ni occurrence réelle prouvée. Préparer décodeur séparé et cas synthétiques pour le format, la cohérence du vecteur et la fraîcheur. Aucun test compilé ni matériel, aucune modification du programme/DLL/affichage. Compteur DTC 61/19 inchangé (81). Prochaine question : conservation des réponses 63 et preuve des conditions de validité de la copie ; puis défauts non attribués avec nouvelle preuve.
