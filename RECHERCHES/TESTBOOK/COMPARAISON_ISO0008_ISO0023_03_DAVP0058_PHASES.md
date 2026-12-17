# DAVP0058 — phases et paramètres (17/12/2026)
Suite du rapport 02 (cf2b00e9), sans balayage global. Source relue ISO0023/part-0008.bin, blob 0bf7b1247a2319fc8fda4f2e81ff4b3a3de71880, MZ à +5533320 dans le fragment. Les segments sont identiques à ISO0008 selon rapport 02. Tous les offsets ci-dessous sont relatifs au MZ.
## Paramètres de la carte de stratégie
Les messages à +20541, +20577, +20617, +20652, +20689, +20734, +20769, +20812 ont des références PUSH directes dans le code à +2095, +2137, +2179, +2221, +2277, +2319, +2361, +2417. Huit paramètres, pas sept.
|Paramètre|Variable DS|Bornes de validation dans l'exécutable|
|---|---|---|
|Sample Rate|0C92|minimum 50 ; plafond encodé 65000 (comparaison avec extension de signe, ne pas interpréter comme plage 16 bits entière)|
|Nominal Sample Size|0C94|1–1000|
|Low Idle Speed|0C96|0–2000|
|Upper Idle Speed|0C98|0–2000|
|Step Change Interval|0C9A|minimum 50 ; plafond encodé 65000, même réserve|
|Step Count|0C9C|0–500|
|Engine Speed Delta|0C9E|0–2000|
|Wait For Idle Time|0CA0|minimum 0 ; plafond encodé 65000, même réserve|
Ces bornes contrôlent la validité des paramètres de carte, et ne sont ni les réglages véhicule ni les seuils de verdict. Unités et valeurs par configuration à retrouver dans la carte appelante.
## Phases
Table de dispatch CS:0AAD, à +4781, indices après décrément de la phase (1–7), cibles relatives MZ : 3657, 3971, 4086, 4274, 4351, 4406, 4739. Interprétation à partir des comparaisons, des affectations DS:0CA4 et des messages :
1. Acquisition du régime et calcul d'une moyenne, comparaison aux limites 0C96/0C98, affichage @iIdleAvgSpeed1 et @iIdleStpSpeed1.
2. Préparation de la sollicitation, enregistrement de valeurs de référence.
3. Vérification du gain de régime comparé à la moyenne initiale + 0C9E, puis comparaison d'un compteur avec 0C9A ; échec si variation insuffisante. Le sens exact des appels de commande reste à résoudre.
4. Transition après sollicitation.
5. Attente comparée à 0CA0 et remise à zéro des accumulateurs.
6. Nouvelle acquisition et comparaison aux limites basse/haute, affichage @iIdleAvgSpeed2 et @iIdleStpSpeed2 ; PASS si dans les limites.
7. Sortie terminale.
Références PUSH des erreurs de lecture/pilotage : +3193, +3281, +3377. Verdicts ralenti initial +3878/+3934, variation insuffisante +4238, ralenti final +4633/+4683, phase invalide +4743. Les branches de défaut ralenti initial et gain mettent la phase à 7. Le dispatcher contrôle la plage de phases. Les moyennes utilisent le nombre d'échantillons mesuré ; pas de preuve de seuil fixe ±50 rpm pour ce cycle.
## Suite et limites
Retrouver les paramètres effectifs des cartes de stratégie appelantes, résoudre les appels far via relocations NE et comparer au cycle runIdleStepperWorkshop déjà existant (DDBR5201, branche fix/session398-workshop-finish). Ne pas créer de doublon. Aucune nouvelle commande ECU, aucun essai physique, modification production/DLL/UI/firmware ou run. Les phases 2 et 4 restent partiellement interprétées.
