# Lot 06 — première recette de compilation RAM USB (31/12/2026)

Le jailbreak / Cydia est nécessaire pour un chemin de démarrage matériel, pas pour compiler Linux. Ce lot prépare une compilation ARMv7 indépendante, sans accès à l'iPad.

## Livrables

- build-k94-ram.sh : build hors ligne à partir de deux checkouts Git propres et épinglés, et d'un BusyBox statique ARMv7 fourni et vérifié ELF. Génère dans un nouveau dossier, sans modifier ni les arbres amont ni le dépôt existant, un initramfs minimal intégré, zImage, DTB K94 compilé et validé, zImage-dtb, serial-probe ARM statique, configuration finale et SHA256SUMS. Refus des configurations manquantes ou de stockage/radio indésirable. Il ne contient pas les images DFU Apple et ne prétend pas produire un paquet directement amorçable sur l'iPad.
- k94-minimal.config : désactive les radios, stockage, GPU accéléré, audio, caméra, tactile et autres fonctions hors périmètre, conserve USB gadget initial, PHY, EHCI/OHCI, CH341/FTDI embarqués.
- k94-ram-init.sh : racine RAM minimale et journal en /run, shell de diagnostic accessible exclusivement via le gadget USB physique. Pas de service réseau IP, pas de montage de stockage ni de bascule USB automatique ; root shell sur liaison physique pour l'essai. Le test USB hôte nécessite encore une console indépendante (le framebuffer K94 est désactivé tant que non validé).
- Sources amont : OrchardLinux/linux 2cb402570047acf3536cadc86d25cd5af167e783 ; Project-Cascadia b2f8658411c838b1bffae8cd6cda1a2609add269.

## Première compilation réellement exécutée

Compilation native du programme serial-probe.c :
`cc -std=c11 -O2 -Wall -Wextra -Werror -o serial-probe-x86_64 serial-probe.c`
`python3 test_serial_probe.py ./serial-probe-x86_64`

8/8 tests PTY réussis : configuration, écho, erreur de données, timeout, chacun à 9600 et 10400 bauds. Il s'agit de tests logiciels x86-64, ni du binaire iPad/ARM ni de transactions sur un câble USB physique.

Syntaxe bash et sh de build/init validée. La compilation complète sur ARM n'a pas été exécutée : cet environnement ne dispose ni du compilateur croisé ARM ni de dtc ; les checkouts complets ne sont pas présents. L'environnement de build cible (Ubuntu ou autre Linux disposant des dépendances) doit encore être choisi et le BusyBox statique fourni. L'empreinte du BusyBox est enregistrée, mais sa provenance doit être vérifiée par l'opérateur. Aucun binaire utilisateur Apple publié.

## Exécution prévue

Prérequis de compilation : gcc-arm-linux-gnueabihf, binutils-arm-linux-gnueabihf, make, bc, bison, flex, libssl-dev, libelf-dev, device-tree-compiler, Git, Python 3, outils de base. Préparer les deux checkouts aux commits ci-dessus et un BusyBox issu d'une source de confiance ; pas de téléchargement automatique dans le script.

`bash build-k94-ram.sh /chemin/linux /chemin/Project-Cascadia /chemin/busybox-armv7 /chemin/nouveau-build`

Aucun workflow existant modifié, aucun run GitHub déclenché. Pour la compilation distante, prévoir un run dédié à la branche iPad uniquement sur demande. La chaîne de démarrage RAM K94 (incluant le staging loader et iBSS/iBEC propres au matériel) reste à intégrer après génération et validation du noyau ; les écritures framebuffer et l'alimentation du dock restent non prouvées. Cydia peut être vérifié indépendamment.
