# Lot 148 — recalage du pas-à-pas et limites du mouvement forcé

05/12/2026. Base 55334a818bf8b38dac68e7fde885df08189ab1cb. AGENTS.md relu intégralement, registre/index et lot 147 consultés. Sources primaires : neuf ASM et sept XF3 de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Nouveau critère indépendant de reprise normale

Les neuf ASM contiennent la même routine : effacement du bit d'autorisation, test successif de la demande de forçage, du verrou et du recalage, puis positionnement du bit d'autorisation uniquement si aucun des trois n'est actif. Le troisième test est nommé stp_referencing dans les sept XF3. Les deux KSJ3 n'ont pas de XF3 archivé ; leur troisième test est homologue dans la séquence complète.

| ROM | Routine | Test recalage | RAM / masque | Ligne XF3 |
|---|---|---|---|---|
| ADJMP002 | 104CA6 | 104CC0 | 0223 / 04 | 1631 |
| ADJMP003 | 104CA6 | 104CC0 | 0223 / 04 | 1640 |
| KMJ7P003 | 1061B8 | 1061D2 | 02A1 / 40 | 1775 |
| KMJ7V001 | 1062AC | 1062C6 | 02A4 / 40 | 1643 |
| KSJBI009 | 104E8C | 104EA6 | 0280 / 40 | 1638 |
| KSJBP005 | 104E68 | 104E82 | 022E / 40 | 1642 |
| KSJBP007 | 104E8C | 104EA6 | 022E / 40 | 1643 |
| KSJ3P008 | 104EB8 | 104ED2 | 0237 / 40 | homologie ASM |
| KSJ3P010 | 104E8C | 104EA6 | 0237 / 40 | homologie ASM |

Le bit d'autorisation est distinct du mouvement physique. La disparition du forçage ne garantit pas la disponibilité de la régulation normale si recalage/verrou actifs. Pas de nouvelle commande ni de DTC déduit. Les cinq états sont réunis dans les mêmes neuf fenêtres du lot 147 (aucun octet supplémentaire). Le champ _iac_referencing reste interne à la lecture à la demande ; aucune modification d'affichage, de catalogue ou de rotation des lectures. Le décodeur distingue libération du forçage et conditions logiques de reprise normale. Tests sources : 9 x 32 combinaisons (288, soit 144 supplémentaires), neuf adresses/masques explicites, longueur et exclusivité conservées.

## Limites de course : ne pas confondre régulation et mécanique

ADJMP002 XF3 lignes 993–994 et KMJ7V001 lignes 1033–1034 : id_stp_down_limit / id_stp_up_limit (RAM 02FA/0302 et 03A6/03AE), 0,5 pas par unité. Dans ADJMP002 10A56C–10A584 et KMJ7V001 10BAC6–10BADE, ces bornes limitent la consigne calculée par la régulation de ralenti (0328 / 03D4). Elles ne sont pas une preuve de butée mécanique ni d'une saturation de B2. Le chemin de sélection forcée copie directement la position (ADJMP002 104B20, KMJ7V001 106126, KSJ3P008 104D32), et le mouvement compare une consigne interne à la position estimée (104B7A, 106180, 104D8C). Les routines de déplacement copient la demande de position et de vitesse sans appliquer ces deux limites (104C62–104C6E, 106268–106274, 104E74–104E80). Audit ciblé sur ces trois ASM, pas une preuve exhaustive d'absence de toute autre protection. Les plafonds documentaires 999 pas ou 180 pas dans les XF3 ne fournissent pas une course universelle. Aucun plafond arbitraire ajouté au logiciel.

## Limites restantes

Aucun nouvel arrêt individuel B2 garanti sur les deux répartiteurs directs. Le recalage est une condition supplémentaire à observer, non une nouvelle méthode d'arrêt. Le contrôle n'est pas encore raccordé à une transaction active. Il manque la qualification de la course réelle et de la libération individuelle ; aucune substitution silencieuse par l'arrêt global. Aucun run, compilation, essai matériel ni modification DLL, affichage ou autres familles.
