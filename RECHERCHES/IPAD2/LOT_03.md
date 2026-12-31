# Lot 03 — DeviceTree réel K94AP, preuve USB hôte et fragment DTS (31/12/2026)

Fichier utilisateur : DeviceTree.k94ap.img3 (82 508 octets), extrait de l'archive de référence 12H321. SHA256 1501023f66d3404c4bf2b6a0c905cecb144b87629f6a449f0a0a41ceb42eb25d.
L'original et l'ADT intégral déchiffré ne sont pas ajoutés au dépôt.
Aucun accès à l'iPad, aucune écriture de stockage, aucune compilation du programme ni run CI.

## 1. Extraction validée sur le fichier réel

IMG3 : CHIP 0x8940, BORD 0x06, type DeviceTree. Le tag DATA déclare 82 120 octets mais stocke 82 128 octets chiffrés sur blocs AES ; première tentative de lot 02 échouait donc sur le dernier bloc. Correction : lire le dernier bloc dans la marge du tag, déchiffrer l'ensemble, tronquer strictement à la taille DATA déclarée. ADT intégralement consommé : 82 120 octets, 101 nœuds, SHA256 c74ddca70214c0497439834f113e3ceded265ad9470812cc266db20fa1629540.
Racine : model iPad2,2 et compatible K94AP, iPad2,2, AppleARM. Exactement la cible utilisateur.
Clé de référence 12H321 valide sur ce fichier (déchiffrement et identité prouvés). Aucun Flash nécessaire.

## 2. Paramètres USB hôte tirés de l'ADT réel

Translation : arm-io base 0x30000000, complexe USB à partir de 0x06100000 dans arm-io. Propriétés de registre et IRQ des nœuds :

| Contrôleur | Offset ADT | Adresse physique | IRQ |
|---|---:|---|---:|
| PHY OTG | 49304 | 0x36000000 | — |
| USB complex | 49980 | 0x3F108000 | — |
| DWC2 périphérique | 50560 | 0x36100000 | 11 |
| EHCI host | 51556 | 0x36400000 | 12 |
| OHCI0 host | 52464 | 0x36500000 | 13 |
| OHCI1 (non requis pour dock) | 53356 | 0x36600000 | 14 |

- OHCI0 et EHCI ont le même companion-id 0, chacun décrit le port 1 du dock (type 2, port-current-limit brut 0x32). Ne pas assimiler cette valeur à un courant mesuré.
- Réglages PHY **hôte 0x34F / 0xED3**, périphérique 0x349 / 0xF13. Différents du P105 pour le mode hôte.
- PMGR : UPERF +0x1080 ; USB-OTG +0x1084 ; USB-EHCI +0x1088 ; USB-OHCI0 +0x1090 ; USB-OHCI1 +0x1094 ; USBREG +0x1098. Déduits de la table ADT réelle (120 entrées de 44 octets) et conformes aux cinq constantes utilisées par le pilote S5L8940X existant, plus OHCI1 non utilisé. Les propriétés clock-gates et les IDs de la table concordent.
- DWC2 conservé comme périphérique ; EHCI/OHCI0 sont les contrôleurs hôtes externes. Le second reg EHCI est enregistré dans les preuves, non affecté au pilote générique qui utilise le premier.
- Source amont : OrchardLinux/linux, commit 2cb402570047acf3536cadc86d25cd5af167e783 ; drivers/phy/phy-apple-s5l-usb.c (constantes lignes 91–95 et sélection S5L8940X 137–145 ; rôle hôte 455–517 ; PHY OHCI0 763–783) ; arch/arm/boot/dts/apple/s5l8940x-k93.dts (labels soc, otgphy, dwc2, ehci). 
- Le vrai K94 confirme aussi AIC, WDT, UART0 et PMGR aux mêmes adresses/IRQ de base que K93. La mémoire et les timings d'affichage laissés par iBoot ne sont pas établis par l'ADT statique (reg mémoire rempli de zéros), donc ne pas annoncer un DTS de démarrage complet ou un boot validé.

## 3. Fichiers opérationnels

- inspect_adt.py : parseur corrigé sur le vrai IMG3.
- test_inspect_adt.py : 12 tests unitaires locaux réussis (dont padding AES, absence de bloc, rejet BORD).
- generate_k94_usb.py : vérifie identité stricte, traductions d'adresses, port/companion, correspondance PMGR, génère les deux fichiers ci-dessous.
- k94-usb-evidence.json : résultats dérivés vérifiables (pas d'ADT intégral).
- s5l8940x-k94-usb.dtsi : aucune valeur USB reprise à l'aveugle du P105. Fragment K94 basé sur les labels du DTS S5L8940X. Active EHCI/OHCI0, ajoute les réglages PHY propres aux deux rôles ; DWC2 conservé pour le boot RAM. Le fragment ne constitue pas un DTS complet ni un noyau compilé.
- test_real_k94.py : six groupes de contrôles passés sur le fichier utilisateur, dont reproduction exacte du fragment et rejet d'un BORD modifié.

    python3 generate_k94_usb.py DeviceTree.k94ap.img3 nouveau-dossier
    python3 test_real_k94.py DeviceTree.k94ap.img3 nouveau-dossier

## 4. Blocage restant : alimentation dock et démarrage

Le nœud /dock confirme dock,30pin et les références PMU function-read_acc/acc_detect/acc_pwr/acc_sw_en/acc_sleep_pwr. La référence function-usb_dock_control cible le nœud charger. Les arguments bruts sont conservés sans supposer la sémantique électrique des indicateurs de mode. Cette preuve ne confirme ni l'émission VBUS 5 V ni l'identification du véritable adaptateur Camera Connection Kit 30 broches. Le fragment ne modifie aucun registre d'alimentation du dock.
Prochaine étape : préparer les images de démarrage K94 à partir des fichiers iBSS.k94.RELEASE.dfu et iBEC.k94.RELEASE.dfu propres au 12H321 (dans Firmware/dfu de la même archive), puis étudier kernelcache.release.k94 pour le traitement de l'adaptateur et de son alimentation. Ce sont des sources locales à analyser, pas des fichiers à flasher à l'aveugle ni à publier. Vérifier également l'état et la version iOS de l'iPad. À ce stade le chargeur Linux n'est pas encore adapté/compilé pour K94. 
Seul un démarrage RAM réel puis une énumération et une boucle TX/RX de chaque câble suivie d'un échange ECU de lecture pourra valider l'USB.
