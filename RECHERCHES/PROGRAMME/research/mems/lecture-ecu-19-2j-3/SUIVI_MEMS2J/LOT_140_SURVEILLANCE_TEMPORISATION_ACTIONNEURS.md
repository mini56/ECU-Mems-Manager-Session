# Lot 140 — surveillance du délai ECU de libération des actionneurs

05/12/2026. Base eec20a883fbe705ace6bd64cd618ca5b96a98028. AGENTS.md (blob e7bfa318492ca93786de93d1eac0b6771d53d31a, déjà relu intégralement sur le même blob), registre et index consultés. Lots 46–48, 50–52, 126–128, 132, 139 consultés pour éviter les répétitions. Sources : neuf BIN et neuf ASM du commit ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Lecture statique uniquement.

## Nouvelle voie de diagnostic : compteur restant, état du temporisateur et valeur de calibration

Les lots 47 et 52 avaient localisé le délai de calibration sur huit variantes (six symboliques, deux par analyse). La découverte structurelle ci-dessous retrouve aussi KSJ3P010, et extrait sur les neuf images les adresses du compteur restant, de son octet de commande et de l'état de l'automate. La lecture active du délai nominal et du compteur réel constitue une possibilité de surveillance distincte de l'envoi d'une demande de libération. Ne pas compter les résultats précédents comme nouveaux.

Scan des neuf BIN entiers à tous les offsets pairs, motif de chargement (?? = variable) :
`30 2d ?? ?? 42 38 ?? ?? 31 c0 ?? ?? 11 fc 00 01 ?? ??`.
Exiger l'égalité des deux destinations d'octet à +6/+16, BTST/BCLR absolus courts à -14/-6, l'écriture d'état 2 à +18 (+22 = destination). Rechercher la même séquence de 18 octets à +3C ou +46 hex ; après elle, vérifier le CMPi.W #0 du même compteur (+20, +22, +24 du deuxième motif). Un seul couple correspond par BIN. Ce scan ne sélectionne aucun nom de firmware ni adresse de calibration prédéfinie. Les neuf désassemblages ont également été relus aux comparaisons du compteur et aux contrôles de plage du service 23.

| ROM | Chargement / réarmement (ROM) | Offset calibration | Compteur RAM (2 octets) | Octet de commande | État automate | Plafond RAM 23 inclusif |
|---|---|---|---|---|---|---|
| ADJMP002 | 10C48A / 10C4D0 | 022E | 0148 | 01F0 | 050C | 071A |
| ADJMP003 | 10C592 / 10C5D8 | 0234 | 0148 | 01F0 | 0516 | 0722 |
| KMJ7P003 | 10D802 / 10D848 | 0256 | 017A | 0267 | 05D6 | 07F0 |
| KMJ7V001 | 10E00E / 10E04A | 025C | 017A | 0269 | 05E2 | 07F8 |
| KSJ3P008 | 10CA24 / 10CA60 | 0246 | 014A | 01FF | 0530 | 073E |
| KSJ3P010 | 10CA40 / 10CA86 | 0244 | 014A | 01FF | 052E | 073A |
| KSJBI009 | 10C644 / 10C68A | 0230 | 019C | 024B | 0570 | 0958 |
| KSJBP005 | 10C61E / 10C664 | 0230 | 014A | 01F9 | 051C | 072A |
| KSJBP007 | 10C644 / 10C68A | 0230 | 014A | 01F9 | 051C | 072A |

La comparaison signée du compteur à zéro et la remise de l'état à 1 après le chemin de nettoyage sont visibles sur les neuf ASM : 10C4E4/10C4F2, 10C5EC/10C5FA, 10D85C/10D86A, 10E05E/10E09A, 10CA74/10CAB0, 10CA9A/10CAA8, 10C69E/10C6AC, 10C678/10C686, 10C69E/10C6AC dans l'ordre du tableau. La signification exacte de toutes les étapes de nettoyage reste celle des lots 126–128 : aucune preuve de l'immobilité du pas-à-pas ni de la disparition du verrou indépendant.

KSJ3P010 : nouvel offset 0244, base indicative 116C00 (lot 137), soit 116E44 par défaut, hors image BIN de code (85504 octets, fin exclusive 114E00). Le mot actif reste à lire à partir du pointeur actif. Tous les compteurs, octets de commande et variables d'état sont dans les bornes du service 23/63; vérification des deux extrémités de chaque lecture requise. La plage code/calibration 100000–11FFFF a été démontrée au lot 137. Le facteur nominal de 10 ms/unité est établi par six XF3 et le groupe de temporisateurs des deux variantes directes (lots 47/52) ; KSJ3P010 est homologue dans les chargements et comparaisons, mais son groupe temporel n'a pas été vérifié séparément ici. Ne pas convertir son compteur en temps physique garanti.

## Conséquence pratique pour l'arrêt et l'intégration

Le compteur, l'état et l'octet de commande ne sont pas un acquittement ni une confirmation du retour des sorties. La lecture de la calibration seule ne mesure pas un délai restant : le compteur actif peut être réarmé par d'autres commandes reconnues. Le compteur peut être positif sans mouvement et nul avant que le nettoyage soit exécuté. Exiger une lecture fraîche de l'état après expiration et, si disponibles et interprétables, des retours de forçage, du verrou IAC et du masque. Ne jamais assimiler une absence de réponse ou une déconnexion à un arrêt confirmé. Ne pas prolonger artificiellement la temporisation. La sortie de session est un repli global, pas un arrêt individuel ; elle ne doit pas être présentée comme tel.

Le contrôle du catalogue RAM dans mems2jprotocol.h (recherche force timer/time/mask et IAC) retrouve les retours passifs iac_force_requested et iac_lock_requested (293–315), sans clé spécifique identifiée pour le compteur de forçage. mems2jtesttab.h est une page de test de connexion passive, et non le raccordement des actionneurs. Les nouvelles lectures sont à intégrer au chemin de transaction existant sans créer un second propriétaire du port série, sans intercaler une lecture dans un échange actif, et sans extrapoler des adresses à un ECU inconnu. Les signatures sont une méthode de découverte sur fichier, non une condition de fonctionnement; aucune acquisition de code automatique au démarrage proposée. Le délai et l'état de ce mécanisme peuvent être exploités sans connaître le nom de firmware si les adresses sont réellement établies; lecture en ligne non validée. La confirmation d'arrêt manuel B2 demeure le chantier ouvert, particulièrement sur les deux répartiteurs directs. L'absence de preuve de ce retour complémentaire ne doit pas brider les fonctions communes compatibles.

Résultat nouveau : trois observables (compteur, commande du compteur, état automate) localisées et lisibles statiquement via 23 sur neuf variantes ; délai de calibration découvert sur la variante restante et signatures de découverte structurelle. Pas de nouvelle commande d'arrêt prouvée, pas de durée active mesurée, pas de raccordement de production, pas de modification DLL, affichage, test ou workflow. Aucun run ou test matériel.
