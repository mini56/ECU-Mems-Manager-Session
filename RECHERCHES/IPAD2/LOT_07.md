# Lot 07 — préparation du chargeur Linux RAM K94 (31/12/2026)

Périmètre : iPad2,2 (K94AP, Apple A5 S5L8940X), iOS 9.3.5. Le 31/12, Cydia puis OpenSSH ont été installés, et la connexion root via le pont USB Windows 002 sur localhost:2222 a été confirmée par la sortie `uname -a` de l'iPad (Darwin 15.6.0, iPad2,2, K94AP). `dpkg` et `scp` sont présents ; `kloader` n'a pas été trouvé. Ce n'est pas encore une session Linux ni une preuve de rôle USB hôte. Aucun changement de mot de passe demandé, effectué ou nécessaire pour contrôler le build ; le mot de passe SSH par défaut présente un risque si le service est accessible sur un réseau, donc pas de Wi-Fi/Bluetooth/réseau public ou redirection du port hors de la boucle locale pendant l'essai. Réactiver Defender s'il était encore désactivé.

## Run 001 : vérification réelle du fichier téléchargé

Run GitHub Actions 52988041999, artifact 18339098434, commit d1ba4da4a7449255a608624ccfbd1d7010101b0d. Archive ZIP téléchargée dans cet environnement (28 435 435 octets), SHA256 `f6741ae30618fa5d95725ac280f2a37bc0c5e2a33dec2d3d17aa248a2145f9d5` : correspond exactement au digest GitHub. Les 11 fichiers (y compris les deux qui ne figurent pas dans le manifeste interne) sont vérifiés par des empreintes indépendamment épinglées, le manifeste interne par comparaison et les deux sources Git par contrôle strict. `zImage` : 14 127 616 octets, en-tête ARM correct, `k94-usbtest.dtb` : 12 157 octets, racine Apple iPad2,2 K94 et concaténation exacte confirmées.

## Disposition RAM du candidat (pas un paquet DFU)

| Élément | Valeur |
|---|---|
| Chargeur ARMv7 | 0x80000000 ; maximum 0x6000 octets |
| Pile (descendante) | 0x80007f00 ; espace séparé du noyau |
| zImage | 0x80008000 |
| DTB | 0x80d81200 |
| Bundle avec remplissage | 14 172 541 octets |

Le calcul utilise les octets réels du run001, pas la taille arrondie affichée par l'Explorateur. La fenêtre mémoire et l'état processeur restent à confirmer sur matériel ; l'ADT fourni ne contient pas une taille DRAM déjà renseignée par le bootloader. Le chargeur d'amorçage ARM amont est dérivé de la pile Project-Cascadia à la révision épinglée b2f8658411c838b1bffae8cd6cda1a2609add269 (`devices/a5/pongo/linux_boot_start.S`, blob df81ece2ad5d216a0d5d367d1cb300bbbdc711dd). Les adresses watchdog et PL310 ont été relues directement dans l'ADT K94 reçu : `arm-io/ranges = 0, 0x30000000, 0x10000000` ; `wdt/reg = 0x0f103020, 0x10`, `pl310/reg = 0x0e000000, 0x1000, 0x0fd00000, 0x2000`. Cela confirme la traduction des adresses, mais pas les effets matériels du code de maintenance de cache. On conserve les registres contrôlés par la routine amont, ne programme pas de recharge batterie et n'utilise pas ses écritures framebuffer ni son overlay.

- `prepare-k94-staging.py` : contrôle l'archive originale ou les fichiers extraits, construit l'adresse DTB et le layout, refuse un mauvais K93/une altération/de fausses tailles. Ne contacte aucun appareil.
- `k94-loader-main.S` : entrée minimale renvoyant l'adresse DTB, sans écran, overlay ni stockage.
- `k94-staging.ld` : lien en un segment exécutable ARM, taille maximale du chargeur et absence de données/BSS imposées.
- `build-k94-staging.sh` : assemble et lie uniquement lors d'un build explicite, avec source et empreinte amont exactes, contrôle ELF32 ARM, point d'entrée et bornes. Produit un paquet nommé EXPERIMENTAL, pas un paquet amorçable sur iPad. Aucun téléchargement, commande DFU, exécution sur iPad ou écriture NAND intégré.
- `test_prepare_k94_staging.py` : 9/9 réussis sur le vrai ZIP. Vérification du ZIP, extraction, modification détectée, erreur modèle, en-tête, concaténation, placement mémoire avec chargeur fictif, longueur et mauvais DTB ; le test de placement utilise quatre octets fictifs et ne prouve pas l'assemblage ARM ni un démarrage.

Commande de vérification : `python3 prepare-k94-staging.py /chemin/IPAD2-LINUX-USB-001.zip`. Test : `K94_RUN001_ZIP=/chemin/IPAD2-LINUX-USB-001.zip python3 test_prepare_k94_staging.py -v`. Compilation future (après accord) : `bash build-k94-staging.sh /chemin/IPAD2-LINUX-USB-001.zip /chemin/checkout-cascadia /chemin/nouveau-build`. Dépendances : Python, Git, GCC et binutils croisés ARMv7 ; compilation non lancée, script bash vérifié syntaxiquement, aucune validation de l'éditeur de liens réel ici. Sources Apple reçues conservées uniquement localement, jamais publiées.

## Étapes restant à valider avant le premier essai

1. Compilation du chargeur candidat uniquement : nouveau lot de build, sans recompiler le noyau 001, avec autorisation. Vérifier ELF, taille, disposition et empreinte.
2. Chaîne iBSS/iBEC : rerun local du lot04 sur les deux fichiers réels réussi, résultat identique au JSON de référence. Le pont SSH fonctionne mais kloader n'est pas présent, les capacités nécessaires au démarrage hors iOS ne sont pas prouvées. La routine de maintenance cache du iBEC K94 n'est pas indépendamment qualifiée. Pas de patch iBEC prêt ni de binaire Apple publié ; pas de transfert ou amorçage automatique. Nécessite qualification spécifique K94. Ne pas utiliser un paquet K93 comme s'il était K94.
3. Après qualification de la chaîne, vérifier transport USB de récupération séparément du pont OpenSSH. Ce dernier ne fonctionne que sous iOS. Le transfert SCP éventuel est une étape distincte : fermer la session SSH active avant d'employer le pont USB (une connexion à la fois). Ne pas modifier le pilote Windows ou le stockage iPad sans accord et sauvegarde appropriée.
4. Premier essai RAM court, batterie suffisamment chargée (cible 50 % ou davantage), sans ECU relié, sans flash. Valider apparition de la console gadget USB, `uname` Linux et journal de démarrage. Aucun kernel Linux ni pilote USB n'a encore tourné sur cet iPad.
5. Préparer une console indépendante pour l'essai de rôle maître : le framebuffer K94 est désactivé dans run001, et la bascule hôte est incompatible avec la console gadget active. Tant que ce point n'est pas résolu, le test matériel CH340/FTDI ne peut pas être validé. Après console indépendante : vérifier alimentation/adapter dock, énumération, test série, puis ECU sur banc. Pas de réseau comme liaison diagnostic finale.

Aucun nouveau run, aucune modification du workflow, de Windows/Android, DLL, interface ni du stockage de l'iPad. Ce lot n'annonce pas un démarrage Linux opérationnel.
