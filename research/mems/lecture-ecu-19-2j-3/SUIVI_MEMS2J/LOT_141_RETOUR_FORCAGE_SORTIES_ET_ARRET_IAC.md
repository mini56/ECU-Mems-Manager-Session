# Lot 141 — retour de forçage des sorties, distinction marche/arrêt/libération et audit IAC

05/12/2026. Base ac981fcabfb871d0e87d8410f9b673a726d2cc34. AGENTS.md inchangé (blob e7bfa318492ca93786de93d1eac0b6771d53d31a, relu intégralement précédemment), registre, index, lots 43–49, 50–52, 126–128, 132, 140 consultés. Sources primaires : neuf BIN et ASM KMJ7V001/KSJ3P008 de ef3a6a52844fa535f903e58dc3a177de55db6ac3. Aucun échange ECU.

## Retour de commande indépendant des demandes normales 61/15

Les bases de masque du lot 132 et les deux mots du lot 44 sont complétés par la recherche des deux adresses sur chaque BIN sans sélection par identité. Recherche à tous les offsets pairs. Sept BIN présentent exactement une occurrence de la routine discrète :
`2c 38 ?? ?? 2e 38 ?? ?? 0c 03 00 ff 66 06 0b c6 0b c7 60 0e 0c 03 00 f0 66 06 0b 86 0b c7 60 02 0b 87 21 c6 ?? ?? 21 c7 ?? ?? 4e 75`.
Les mots à +2/+36 (valeur) et +6/+40 (masque) concordent, valeur = masque +4. Les deux autres BIN présentent chacun deux occurrences de `28 38 ?? ?? 2a 38 ?? ?? 0c 03 00 ff`, qui chargent les mêmes mots dans d4/d5 dans les deux branches discrète et paramétrée. Le lien aux écritures discrètes FF/F0/00 est confirmé par les ASM directs 10DDEE–10DE62 et 10C7FA–10C86E. La signature courte seule n'est pas une preuve suffisante sur une ROM nouvelle; confirmer le répartiteur et ses consommateurs.

| ROM | Routine ou chargements | Masque RAM | Valeur RAM |
|---|---|---|---|
| ADJMP002 | 11245A | 0230 | 0234 |
| ADJMP003 | 11254C | 0230 | 0234 |
| KMJ7P003 | 1139D4 | 02B0 | 02B4 |
| KMJ7V001 | 10DDB4 / 10DE86 | 02AC | 02B0 |
| KSJ3P008 | 10C7C0 / 10C892 | 0240 | 0244 |
| KSJ3P010 | 112C1E | 0248 | 024C |
| KSJBI009 | 112806 | 0290 | 0294 |
| KSJBP005 | 1127BE | 023C | 0240 |
| KSJBP007 | 11281C | 023C | 0240 |

Les huit octets consécutifs (masque big endian puis valeur big endian) sont à l'intérieur des neuf fenêtres autorisées par 23, dont les plafonds ont été relus au lot 140. Une lecture corrélée suffit pour récupérer les deux mots. Les réponses 63 ne transportent pas l'adresse : ne jamais attribuer une ancienne réponse à une nouvelle opération. Cette lecture n'est pas encore implémentée pour ces mots et aucune réponse réelle n'a été recueillie.

Pour les sorties discrètes usuelles du lot 132, définir pour le bit n : M = (masque >> n) & 1, V = (valeur >> n) & 1. M=0 : non forcé, V indifférent (même si V=1). M=1,V=0 : demande forcée OFF. M=1,V=1 : demande forcée ON. Ne pas appliquer V aux consignes à mot B1/B2, ni assimiler un bit de demande à un niveau électrique. B1 : bit 17; B2 : bit 18. Le retour B2 doit inclure, en plus de M=0, le drapeau interne de demande forcée effectivement effacé (lot 109), et distinguer le verrou indépendant. Une lecture du mot 61/15 reste une demande normale, non le retour du forçage. Ne pas bloquer les fonctions communes faute de carte RAM; ne pas prétendre avoir vérifié un retour absent.

## Arrêt IAC : contrôle ciblé des voies alternatives

Les deux ASM directs comportent chacun dix appels explicites au gestionnaire IAC (KM 105EE8, KS 104AF4).
KMJ7V001 : 103476 (type 1, condition calibration), 103492 (type 2, condition calibration), 10BF22 (type 0), 10BF36 (type 3), 10BF54 (type 5), 10BFE6 (type 0), 10BFF4 (type 4), 10C000 (type 6), 10F028 (type 1, diagnostic), 10F036 (type 2, diagnostic).
KSJ3P008 : appels homologues 102C56, 102C72, 10AF3C, 10AF50, 10AF6E, 10B000, 10B00E, 10B01A, 10D8FC, 10D90A ; liste des appels explicites vérifiée, types homologues à requalifier individuellement si nécessaire. Sur KM, aucun autre appel explicite du type 2 indépendant de la voie calibration ou du helper partagé B2/nettoyage global n'a été trouvé. Ce contrôle des appels directs ne démontre pas l'absence de tout appel indirect, ni une solution alternative par le service 31. Ne pas envoyer un type interne comme commande ECU. Les sept autres BIN ne sont pas inclus dans cet audit des appels.

Le raccordement des huit sorties discrètes usuelles n'a pas à attendre la preuve de B2 : leurs chemins génériques de libération effacent le bit sans dépendre de d6. Prévoir transaction exclusive, accès effectivement accordé, ACK corrélé, arrêt manuel et temporisé, retour logique distinct du résultat physique, aucun réarmement automatique après incertitude. Ne pas transposer ce résultat à A0/AA/B9, B5/B6, AF/B0, C1/C2 ou aux variantes de jauge/MIL sans leurs preuves propres. L'arrêt individuel IAC demeure non garanti sur deux répartiteurs; un arrêt global ne doit pas être présenté comme individuel.

Nouveau résultat : une méthode de lecture groupée des deux mots de commande, vérifiée statiquement sur neuf BIN, et critères de confirmation logique indépendants de 61/15. Les adresses de masque déjà connues ne sont pas recomptées comme découvertes. Pas de nouvelle commande IAC prouvée, pas de raccordement de production, pas de modification DLL, affichage, tests ou workflow, aucun run ni essai matériel.
