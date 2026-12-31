# Lot 05 — kernelcache K94 et préparation du premier Linux USB (31/12/2026)

Le fichier utilisateur kernelcache.release.k94 est complet : IMG3 de 9 455 500 octets, SHA-256 87ab21db743c7e8256429ee9f6bd2f80fa8a48e4b84e563cba1cb18f1092813a. La clé publique du build 12H321 permet de déchiffrer le DATA (arrondi de 11 octets pour AES), puis d'obtenir un Mach-O ARM à partir du conteneur complzss. La taille décompressée est de 16 572 416 octets, Adler-32 2f0d956b conforme. Noyau Darwin 14.0.0, xnu-2784.40.6~18, RELEASE_ARM_S5L8940X. 178 entrées d'extensions préliées. Ce contrôle d'intégrité ne constitue pas une vérification de signature Apple.

Sources externes :
- https://theapplewiki.com/wiki/Keys:Donner_12H321_(iPad2,2)
- https://github.com/OrchardLinux/linux/tree/2cb402570047acf3536cadc86d25cd5af167e783
- https://github.com/rzxvx/Project-Cascadia/blob/main/devices/a5/docs/research/p105-usb-host.md (P105 Lightning, non transposable pour l'alimentation K94 30 broches).

## Résultat matériel utile

L'inventaire structuré vérifie 14 extensions sélectionnées, les adresses de chargement, les correspondances IOKit et des références littérales aux propriétés ADT. Les pilotes AppleS5L8930XUSB/USBPhy/USBEHCI sont nommés d'après le S5L8930X, mais le K94 déclare aussi ces chaînes de compatibilité dans son ADT S5L8940X. Le gestionnaire AppleEmbeddedUSB établit l'arbitrage du rôle ; les pilotes AppleUSBEHCI et AppleUSBOHCI et leurs couches ARM sont présents.

IOAccessoryManager possède une personnalité dock,30pin et les références function-read_acc, function-acc_detect, function-acc_pwr, function-acc_sw_en et function-usb_dock_control. AppleD1946PMU contient les références vbus et vbus_b. AppleS5L8930XUSBPhy contient les quatre clés uotgtune1/2-host/device et usbhostset-en-incrx. Ces chaînes corroborent le lot 03 ; elles ne donnent pas à elles seules la séquence de commutation du PMU, la direction du VBUS ou la limite électrique effective sur le connecteur. Aucune valeur PMU n'est écrite.

## Code de préparation

- inspect_k94_kernel.py : déchiffre, décompresse, vérifie le Mach-O et les limites des segments ; résout les IDREF du plist IOKit, inventorie uniquement les extensions sélectionnées. Par défaut aucune image brute n'est écrite. JSON généré k94-kernel-usb-evidence.json. Ne pas publier de binaire Apple.
- test_inspect_k94_kernel.py : 9 tests réussis, dont test de bout en bout avec le vrai fichier K94.
- s5l8940x-k94-usbtest.dts : candidat de premier démarrage basé sur le DTS K93 épinglé (blob 9290090ad312cd7ada9576d98e35f2e0ac3bb7b9) et notre fragment USB K94 lot 03. Limite à un CPU, pas de cpufreq, Wi-Fi/Bluetooth, écran/tactile, capteurs, audio, PMU/charger et pas de stockage NAND dans cette base. On conserve les réservations DRAM du K93 par prudence ; l'affinité CPU, la fenêtre RAM et le scanout réel K94 doivent être vérifiés au premier démarrage. Aucun accès à l'écran présumé avant sa validation. Le contrôle batterie est désactivé : prévoir un premier essai court avec iPad chargé, pas d'essai prolongé ni de recharge forcée. Console gadget initiale via USB, pas de réseau radio.
- usb-host-trial.sh : source de test à embarquer dans la future racine RAM. Vérification du modèle K94, de la présence PHY/DWC2, refus d'une session USB/SSH, d'un gadget actif et des ttyGS ouverts, bascule manuelle via l'API du pilote et relecture. Aucune écriture brute PMU, ni activation automatique, ni trame ECU. Syntaxe sh vérifiée seulement. Activable uniquement une fois une console locale indépendante de l'USB fonctionnelle (le DTS initial désactive le framebuffer tant que non vérifié). Unbound DWC2 peut nécessiter redémarrage RAM si bascule échoue. Rôle hôte relu ne signifie pas énumération.
- L'adaptateur 30 broches de type Camera Connection Kit et, si nécessaire, un hub USB alimenté approprié sans retour d'alimentation restent à valider physiquement. Ne pas injecter du 5 V sur le dock ni relier deux alimentations USB.

## Préparation de compilation (sur accord)

1. Obtenir un environnement de build ARMv7, dtc, OpenSSL, outillage de bootchain A5 et arbre Linux épinglé ci-dessus. L'environnement présent a OpenSSL/Python mais ni dtc ni compilateur croisé ARMv7 détectés.
2. Installer le DTS du lot et le fragment lot 03 aux côtés de s5l8940x-k93.dts dans arch/arm/boot/dts/apple. Préparer cible DTB et fusionner les fragments de configuration USB des lots précédents à la config A5 de référence. Vérifier la configuration résultante, la compilation du DTB, les offsets mémoire et le bundle RAM ; aucune compilation lancée.
3. Premier démarrage RAM avec journal gadget, identification K94, contrôle mémoire et framebuffer. Puis seulement tester le rôle hôte via outil ci-dessus quand une console indépendante est prête, et usb-inventory.sh pour CH340G/FTDI.
4. Si périphériques détectés, effectuer le test série puis lecture d'identification ECU sur banc. Le démarrage autonome n'est pas encore résolu.

Les quatre fichiers Apple nécessaires à l'analyse initiale sont maintenant disponibles. Aucun autre fichier de l'IPSW n'est requis pour le moment. Aucun run CI, aucune modification de l'application ou du système de l'iPad.
