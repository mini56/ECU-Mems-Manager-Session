# Lot 02 — sélection du pilote hôte et outils de validation (31/12/2026)

Base applicative : port/apple, 99413ec7f03b9edea41fa31edf905c0c28d858ad.
Cible : A1396, iPad2,2, K94AP, CPID 0x8940 / BDID 0x06.
Sources du lot : branche ipad2-linux-usb uniquement. Aucun changement de programme Windows/Android, DLL, interface, workflows, ni effacement de l'iPad.

## 1. Résultat exploitable : architecture hôte réutilisable

Source primaire : https://github.com/OrchardLinux/linux/pull/571, merge 2cb402570047acf3536cadc86d25cd5af167e783.
La base 6.12 intègre le mécanisme Cascadia de transfert de la PHY de DWC2 périphérique vers EHCI (USB 2.0) et OHCI0 (compagnon pour périphériques full/low-speed).
- drivers/phy/phy-apple-s5l-usb.c, blob d60a56a039aa8cfc9f8c56e35c59ec70e1bb644b, lignes 137–155, 455–517, 628–784, 970–1026 : entrée S5L8940X, commutation par otg_role sur le périphérique platform, réglages propres au rôle, troisième sortie PHY OHCI0.
- arch/arm/boot/dts/apple/s5l8942x.dtsi, blob 0483131a2a9523a94c788e571409240a29bdec3f, lignes 310–368 : exemple EHCI/OHCI0 du S5L8942X. Ce n'est pas le device tree K94.
- arch/arm/boot/dts/apple/s5l8940x-k93.dts, blob 9290090ad312cd7ada9576d98e35f2e0ac3bb7b9, lignes 465–500 : sur K93, DWC2 périphérique décrit, EHCI désactivé, OHCI0 absent.
- https://github.com/rzxvx/Project-Cascadia/blob/main/devices/a5/docs/research/p105-usb-host.md (blob 54e9072842e4653ac1a40523a7a0b2f715dad55b) : hôte validé sur iPad mini P105, notamment USB série. DWC2 en mode hôte essayé puis écarté ; la console gadget doit être libérée avant commutation. Alimentation des périphériques et accessoires encore dépendantes du montage sur P105. Les réglages USB et l'alimentation du K94 restent à extraire, pas de transposition aveugle des réglages P105.
- Identité K94 : https://ipsw.me/iPad2%2C2/info/

Conclusion : conserver l'architecture DWC2-gadget pour démarrer en RAM, utiliser le pilote PHY Apple existant pour le rôle hôte, compléter le DTS K94 avec EHCI/OHCI et les valeurs K94 prouvées. Ne pas faire de lecture/écriture directe de registres physiques à l'aveugle. Le dossier contient host-kernel.config avec les options vérifiées dans le Kconfig du noyau de référence ; usb-kernel.config conserve les deux pilotes série.

Blocage réel : ADT K94 non disponible localement, pas de boot testé sur A1396. VBUS, détection de l'adaptateur 30 broches, routage et réglages PHY propres au K94 restent non prouvés. Ne pas injecter de tension dans le dock ni relier deux alimentations USB. Faire les premiers essais avec adaptateur compatible et, si nécessaire, hub USB alimenté approprié dont l'isolation d'alimentation a été contrôlée.

## 2. Extraction du matériel K94

inspect_adt.py : lecture locale, sans réseau, sans Flash, sans interaction avec l'iPad. Supporte ADT brut, DeviceTree.k94ap.img3 du firmware choisi, ou IPSW complet.
Source du firmware de référence : https://ipsw.me/download/iPad2%2C2/12H321/ (archive Apple iPad2,2_8.4.1_12H321_Restore.ipsw ; SHA256 cf35fb32d8a08e7794ced086bd7a899791372391ccea2d4b7888453e591636ef). Archive de référence pour analyse uniquement, non signée pour restauration normale. Ne pas l'installer pour extraire l'ADT.
Métadonnées publiques de déchiffrement du DeviceTree uniquement : https://theapplewiki.com/wiki/Keys:Donner_12H321_(iPad2,2)
Structure IMG3 : https://theapplewiki.com/wiki/IMG3_File_Format
Le script vérifie les bornes, le type IMG3 et l'identité de la racine ADT. Export JSON des nœuds USB/dock/PMGR et de leurs propriétés brutes ; interprétation des adresses et réglages après lecture réelle. OpenSSL nécessaire uniquement pour IMG3 chiffré.

    python3 inspect_adt.py --ipsw iPad2,2_8.4.1_12H321_Restore.ipsw --output k94-usb.json
    python3 inspect_adt.py --img3 DeviceTree.k94ap.img3 --output k94-usb.json

Les deux commandes sont alternatives. La seconde suppose que le fichier est extrait du 12H321. Aucun fichier Apple n'est enregistré dans GitHub. Valeurs synthétiques des tests non utilisables comme paramètres matériels.
Tests locaux du parseur : 9/9 réussis (bornes, identité, propriété flag, doublons, confidentialité, padding, IMG3). Aucun fichier K94 réel analysé à ce stade.

## 3. Préparation de la validation série (câbles seuls)

usb-inventory.sh : ajout de l'emplacement réel de otg_role dans sysfs et état des contrôleurs platform EHCI/OHCI/DWC2/PHY.
serial-probe.c : petit outil Linux C sans bibliothèque tierce. Configuration termios2 à vitesse exacte demandée, 8N1, sans handshake matériel ni logiciel, relecture des paramètres ; en mode boucle, trois blocs distincts de 256 octets contrôlés, timeout borné, erreur à la première divergence, restauration des paramètres du port.
Toute ouverture de port peut modifier les lignes de contrôle ; débrancher le calculateur. Uniquement boucle TX/RX de niveau électrique compatible, sans court-circuit de la K-Line 12 V. Un simple écho KKL n'est pas une réponse ECU.
Préparation de compilation (uniquement après accord de Claude) :

    cc -std=c11 -O2 -Wall -Wextra -Werror -o serial-probe serial-probe.c
    python3 test_serial_probe.py ./serial-probe
    arm-linux-gnueabihf-gcc -std=c11 -march=armv7-a -mfpu=vfpv3-d16 -mfloat-abi=hard -static -Os -Wall -Wextra -Werror -o serial-probe-armv7 serial-probe.c

Le compilateur ARMv7 n'a pas été trouvé dans l'environnement de travail. Aucune compilation de ces sources ni exécution des tests PTY préparés. Le binaire ARM devra être construit dans un environnement autorisé possédant le compilateur croisé et son sysroot.
Une fois le noyau K94 démarré et l'hôte effectivement opérationnel, exécuter sur l'iPad :

    sh usb-inventory.sh
    ./serial-probe-armv7 /dev/ttyUSB0 9600
    ./serial-probe-armv7 /dev/ttyUSB0 10400
    ./serial-probe-armv7 /dev/ttyUSB0 9600 --loopback

Le port est celui observé dans l'inventaire et non forcément ttyUSB0.
Tester CH340G puis FTDI indépendamment ; réessayer la boucle à 10400. La vitesse est relue côté pilote, pas mesurée à l'oscilloscope. La boucle ne valide que le trajet de test, pas le protocole MEMS. Prochaine validation : matériel USB réel puis communication de lecture d'identification ECU sur banc.

## État
- [x] Identification de l'architecture hôte candidate et des sources versionnées.
- [x] Configuration candidate PHY/EHCI/OHCI/CH341/FTDI.
- [x] Extraction ADT prévue ; tests synthétiques 9/9.
- [x] Source de test série et banc PTY préparés.
- [ ] ADT K94 réel récupéré et vérifié.
- [ ] DTS K94 et alimentation USB définis sur preuves.
- [ ] Compilation noyau et de l'outil série, uniquement sur autorisation.
- [ ] Démarrage Linux A1396 en RAM, hôte, énumération, TX/RX CH340G + FTDI.
- [ ] Échange identification MEMS réel.
- [ ] Autonomie, stockage définitif et tactile.

Aucun run CI ni publication demandé ou lancé.
