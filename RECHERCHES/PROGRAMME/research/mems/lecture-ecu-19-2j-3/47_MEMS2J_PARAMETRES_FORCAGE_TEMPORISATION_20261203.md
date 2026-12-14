# MEMS 2J — qualification statique des paramètres et temporisation (lot 47)

Sources : neuf ASM et sept XF3 de la branche archive au commit ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Base applicative 1e7f91d626a07b09c4617ae36a9975c389073fcc. AGENTS.md relu sur cette base. Aucune commande émise.

## Service 30 : deux domaines distincts de sélecteur

Les comparaisons du registre d3 distinguent les sélecteurs FF, F0, 00 pour la branche des sorties discrètes et FF, 00 pour la branche des demandes à mot. Les valeurs hors domaine positionnent un drapeau d'erreur. Ce constat porte sur ces branches, non sur la totalité des autres commandes du service.

| ROM | Comparaison discrète FF | Comparaison demande à mot FF |
|---|---|---|
| ADJMP002 | 10C29E | 10C2E8 |
| ADJMP003 | 10C3A6 | 10C3F0 |
| KMJ7P003 | 10D616 | 10D660 |
| KMJ7V001 | 10DD70 | 10DE72 |
| KSJ3P008 | 10C77C | 10C87E |
| KSJ3P010 | 10C854 | 10C89E |
| KSJBI009 | 10C458 | 10C4A2 |
| KSJBP005 | 10C432 | 10C47C |
| KSJBP007 | 10C458 | 10C4A2 |

ADJMP002, 11245A–112484 : FF positionne à la fois le bit de valeur et le bit de forçage; F0 efface le bit de valeur tout en positionnant le bit de forçage; 00 efface le bit de forçage (sélecteur 00 validé en amont à 10C2AA). La libération n'est donc pas équivalente à une sortie forcée à zéro. Les variantes à tables ont les mêmes comparaisons; KMJ7V001 et KSJ3P008 utilisent des chemins directs, dont le comportement complet reste à vérifier sortie par sortie.

B1/B2, ADJMP002 112500–11250E et 112530–112544 : deux octets de paramètre assemblés en mot big-endian uniquement dans la branche FF. La branche 00 efface le forçage; pour B2 elle demande en plus stp_cmd_type=2 à 11255A, indépendamment de la position. Dans les deux variantes à masques, construction du mot à 10DE9C–10DEA4 (KMJ7V001) et 10C8A8–10C8B0 (KSJ3P008). La présence de deux octets lus n'établit pas à elle seule les longueurs de trame acceptées par le récepteur, notamment pour la libération.

## Limites : distinction du format et des limites physiques

Les sept XF3 disponibles donnent stp_cmd_position en SW signé, 0,5 pas par unité, plage documentaire 0–999 pas. Les six XF3 nommant kp_purge_dr_req donnent W non signé, 0,01 % par unité. Les maxima documentaires divergent : 655,35 % (ADJMP002, ADJMP003, KMJ7P003), 10000 (KSJBI009, KSJBP005, KSJBP007). Ils ne sont ni une consigne physique de rapport cyclique ni une preuve de l'amplitude autorisée par le matériel. Aucune de ces plages documentaires n'est transformée en limite logicielle ou en liste de firmwares autorisés. Le traitement aval du mot par les gestionnaires IAC et purge doit encore être qualifié.

## Durée de forçage : emplacement de calibration et preuve de l'absence dans les images

Les six XF3 nomment kp_force_active_time (10 ms par unité). Les ASM montrent les deux chargements homologues (initialisation/rechargement), à partir de a5. L'adresse effective calculée est au-delà de la fin de l'image désassemblée.

| ROM | Base a5 | Décalage XF3 | Adresse calculée | Fin image exclusive | Initialisation / recharge |
|---|---|---|---|---|---|
| ADJMP002 | 116400 | 022E | 11662E | 114600 | 10C48A / 10C4D0 |
| ADJMP003 | 116600 | 0234 | 116834 | 114700 | 10C592 / 10C5D8 |
| KMJ7P003 | 119900 | 0256 | 119B56 | 115C00 | 10D802 / 10D848 |
| KSJBI009 | 118F00 | 0230 | 119130 | 115300 | 10C644 / 10C68A |
| KSJBP005 | 118600 | 0230 | 118830 | 114A00 | 10C61E / 10C664 |
| KSJBP007 | 118600 | 0230 | 118830 | 114A00 | 10C644 / 10C68A |

Pour les cinq premières variantes hors KMJ7P003, l'initialisation a5 se trouve à 1017D8, 1017DA ou 1017C8 selon la ROM; KMJ7P003 à 101ED0. La borne XF3 1000 ms ne fournit pas la valeur effective. La table démontre l'absence du mot à cet emplacement dans les six images disponibles, non l'impossibilité de retrouver cette valeur dans une autre source de calibration. Les trois autres ROM nécessitent encore la qualification de leurs paramètres de durée.

Le temporisateur ADJMP002 est rechargé par le signal de demande (10C4C2–10C4E2) et provoque la remise à zéro du forçage à expiration (10C4E4–10C4F2). Le logiciel ne doit pas assimiler une perte de communication à un arrêt confirmé, ni présumer un délai maximal universel; après rupture il ne peut pas vérifier l'état distant tant que la communication n'est pas rétablie. Aucun réenvoi automatique de forçage non acquitté n'est déduit de ces observations.

## État de validation

Recherche statique enregistrée, aucun changement de production, DLL, affichage, test ou workflow. Les neuf comparaisons de sélecteurs et six emplacements de temporisation sont relus; les longueurs exactes, contraintes aval, durée des trois autres variantes, et la vérification effective de libération sur banc restent ouvertes. Aucun test exécuté et aucune certification de non-régression globale.
