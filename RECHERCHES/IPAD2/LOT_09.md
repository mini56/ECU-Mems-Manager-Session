# Lot 09 — correction PL310, run 003 (31/12/2026)

## Défaut établi sur le véritable run002

Run 53003819079, artifact 18345369384 : ZIP retéléchargé, SHA256 `5011ea524153f37795410c62eae1a74c2bf068718ce3b3acc12e54626d68e799` confirmé, 8 fichiers du manifeste vérifiés, loader ELF et binaire 416 octets identiques, contenu noyau/DTB identique au run001. Le chargeur 002 exécute bien `tst r1,#1` après l'opération clean+invalidate by way à 0x7fc. Contre-exemple concret : 0x80 reste occupé alors que le test du bit 0 autorise une sortie. Il écrit 0xffff sans lire l'associativité, et n'effectue pas le cache sync. Le run002 vert ne validait pas cette sémantique.

Source de référence : noyau OrchardLinux/linux `2cb402570047acf3536cadc86d25cd5af167e783`, `arch/arm/mm/cache-l2x0.c` (lignes 54–59, 85–89, 173–176, 224–232, 681–714, 811–838) et `arch/arm/include/asm/hardware/cache-l2x0.h`. L'ADT K94 reçu donne bien `pl310,s5l8940x` et `reg` traduit à 0x3e000000 ; la révision réelle et l'état d'activation ne sont pas prouvés par ces fichiers.

## Correction isolée

On conserve les fichiers run002 à l'identique. `prepare-k94-pl310.py` utilise le seul source amont correspondant au blob `df81ece2ad5d216a0d5d367d1cb300bbbdc711dd`, et remplace uniquement la dernière fonction `l2x0_flush_all` par `k94-pl310-flush.S`. Le préfixe du source est intact octet pour octet ; même point d'entrée, pile, DTB, noyau, routine L1, WDT et registres de passage. Aucune modification du kernel 001.

- Identifie le contrôleur PL310 attendu par le DT K94, ne fait aucune écriture de maintenance lorsque le cache est désactivé ; un identifiant incompatible empêche le passage à Linux.
- Lit le bit d'associativité et construit un masque 8/16 voies, attend toutes les voies actives avant et après clean+invalidate, puis effectue cache sync. Cas RTL r3p0 : registre dummy 0x740, comme le contournement Linux 753970.
- Sur occupation persistante, compteur borné en nombre de lectures (pas une durée réelle), puis arrêt du chargeur sans remise du contrôle à Linux. Aucun flash ou action sur le stockage.
- `test-k94-pl310-binary.py` modèle uniquement les instructions ARM utilisées dans cette routine et les séquences MMIO injectées. Sur le binaire 002, 7 tests sur 8 échouent comme attendu : la suite détecte notamment l'erreur de masque et l'absence de sync ; ne pas assimiler le test à une émulation du SoC. Le run003 doit exécuter les mêmes tests sur le binaire compilé, avec cas 8/16 voies, occupation de voies hautes, cache désactivé, mauvais contrôleur, r3p0, et les trois expirations. Les tests de timeout raccourcissent le compteur dans le modèle uniquement. Le code ARM garde 0x01000000 lectures maximum par attente.

## Limites matérielles

Le chemin standard PL310 a été corrigé, pas toutes les errata (notamment 727915 sur certaines révisions, nécessitant encore identification et qualification sur K94) ; aucune écriture du registre debug spéculative. La chaîne iBSS/iBEC demeure non amorçable à ce stade : une analyse LLVM locale du iBEC K94 a confirmé une routine de nettoyage L1 par set/way et changement SCTLR, sans prouver le passage complet par iBEC, la cohérence du L2 ni le transport de récupération. Ne pas transférer ni exécuter le paquet expérimental avant cette qualification. Aucun binaire Apple publié. Le test USB host et l'ECU restent postérieurs à l'amorçage Linux et à une console indépendante.
