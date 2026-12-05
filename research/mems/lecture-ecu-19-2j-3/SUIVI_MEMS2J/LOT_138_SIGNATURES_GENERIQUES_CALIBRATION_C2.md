# Lot 138 — découverte structurelle de la calibration C2 sans identité firmware

05/12/2026. Base 631b7d261797affcae3c9b9e307b67fbe85b2562. AGENTS.md, registre et index relus. Suite ciblée du lot 137 : réponse à la question utilisateur sur un calculateur inconnu. Sources primaires : neuf BIN de ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Décodage base64 et recherche sur les fichiers binaires complets, non sur les noms ni sur les adresses prédéfinies. Aucune commande ECU envoyée.

## Recherche effective

Scanner tous les offsets pairs, base de chargement 100000 hex. Les motifs suivants utilisent ?? pour un octet variable, sans filtrer les valeurs d'offset extraites.

- A (corps C2, 36 octets) : `41 f8 ff 40 3c 07 e9 46 d0 c6 3c 3c 00 40 e8 46 dc 47 31 6d ?? ?? 00 02 7a 01 ed a5 ed a5 8b b8 fe 18 4e 75`. Mot big endian à +20 : déplacement relatif a5, écrit dans le bloc TPU. La routine commence 26 octets avant le motif dans les neuf BIN; lien avec le répartiteur établi aux lots 134–136.
- B (initialisation, 12 octets) : `2a 7c ?? ?? ?? ?? 21 cd ?? ?? 4e 75`. Base par défaut à +2 (4 octets), adresse du pointeur RAM à +8 (2 octets).
- C (sélection active, 8 octets) : `2a 40 21 c0 ?? ?? 60 06`. Adresse RAM à +4 (2 octets), doit correspondre à B. La sélection active est distincte de la base par défaut.

Chaque motif a exactement une occurrence paire dans chaque fichier entier. Résultats (hex, sauf taille en octets) :

| BIN | Taille | A | Offset C2 | B | Base indicative | RAM B | C | RAM C |
|---|---:|---|---|---|---|---|---|---|
| ADJMP002 | 83456 | 11216E | 0236 | 1017D8 | 116400 | 0028 | 10181E | 0028 |
| ADJMP003 | 83712 | 112260 | 023C | 1017D8 | 116600 | 0028 | 10181E | 0028 |
| KMJ7P003 | 89088 | 1136E8 | 025E | 101ED0 | 119900 | 0030 | 101F16 | 0030 |
| KMJ7V001 | 88064 | 10ED6A | 025E | 101E98 | 119500 | 0030 | 101EDE | 0030 |
| KSJ3P008 | 85248 | 11290C | 0248 | 1017C8 | 116B00 | 0028 | 10180E | 0028 |
| KSJ3P010 | 85504 | 112932 | 024C | 1017DA | 116C00 | 0028 | 101820 | 0028 |
| KSJBI009 | 86784 | 11251A | 0238 | 1017DA | 118F00 | 007C | 101820 | 007C |
| KSJBP005 | 84480 | 1124D2 | 0238 | 1017C8 | 118600 | 0028 | 10180E | 0028 |
| KSJBP007 | 84480 | 112530 | 0238 | 1017DA | 118600 | 0028 | 101820 | 0028 |

Les 27 occurrences uniques et les 18 extractions d'adresse/offset concordent avec les lots 134/137. Aucun nom firmware utilisé dans l'algorithme de correspondance. Les motifs ont été construits à partir de ces variantes : pas de validation sur un dixième firmware indépendant. Ne pas traiter la signature comme preuve universelle ni comme liste d'autorisation.

## Faisabilité et limites du diagnostic direct

Le lot 137 établit la plage 23/63 code/calibration 100000–11FFFF pour les neuf ROM. Cependant le lecteur KMJ7V001 à 10D79C–10D7C8 plafonne l'index d'écriture du tampon à 24 hex alors que la boucle et le compteur de longueur continuent : ne pas demander de grands blocs en supposant qu'un octet de longueur autorise 255 octets utiles. Une lecture de 32 octets est une taille candidate prudente sur ce chemin, pas un format générique validé ici. Les fenêtres habituelles et leur corrélation doivent rester inchangées.

La lecture d'un BIN entier de 83–89 ko représente déjà 2608–2784 requêtes de 32 octets (hors réponses, délais, refus et reprises), donc ne pas lancer automatiquement un tel balayage à chaque connexion. Une limite de code fiable, la validation de la taille et la corrélation du transport doivent être démontrées avant lecture étendue; une plage acceptée par le code ne prouve pas que chaque adresse est physiquement lisible. Un scanner de fenêtres doit conserver 35 octets de recouvrement logique ou équivalent entre blocs pour A, vérifier l'alignement global, éviter de compter deux fois une occurrence et ne jamais combler des trous par des zéros. Une analyse sur fichier BIN disponible est déjà possible indépendamment de son nom; la découverte en direct reste à qualifier. Aucune lecture arbitraire de RAM sur la base de valeurs ressemblantes.

## Raccordement

Séparer la fonction C2 (commande ponctuelle et sécurité) de l'information complémentaire durée. L'identité ne doit jamais autoriser/refuser la connexion, les lectures et commandes communes compatibles. Une absence de motif ou une ambiguïté indique seulement que cette méthode ne prouve pas l'adresse de calibration; ne pas inventer d'adresse, de durée ni déclencher un test dangereux pour découvrir un support. Pour une correspondance nouvelle, confirmer le lien au répartiteur C2, la concordance B/C, les plages physiques et la lecture réelle corrélée du pointeur actif et du mot. Aucune écriture de calibration.

Aucune durée physique ni échelle temporelle démontrée, aucune fin C2 confirmée, arrêt IAC individuel non traité dans ce lot. Aucun raccordement de production, modification DLL ou affichage, compilation, run ou test matériel. Résultat nouveau : méthode structurelle sur BIN, vérifiée 9/9, utilisabilité sur ECU inconnu en ligne non démontrée.
