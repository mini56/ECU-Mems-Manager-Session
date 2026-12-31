# Prototype iPad 2 Linux / USB — lot 01 (31/12/2026)

Cible : A1396 / iPad2,2 (GSM), Apple A5 S5L8940, K94AP, RAM 512 Mo, stockage 64 Go.
Priorité absolue : USB hôte et échanges série CH340G/FTDI. Ni interface graphique ni nouvelles fonctions ECU à ce stade. Prototype sacrifiable, sauvegarde des données abandonnée sur demande. Préférer un premier démarrage RAM pour isoler les défauts de portage.
Branche dédiée : ipad2-linux-usb (aucune modification de main, des versions Windows/Android, de la DLL ou des workflows).

## Sources et limites
- Identification A1396 : https://support.apple.com/fr-fr/108043
- Cascadia : https://github.com/rzxvx/Project-Cascadia ; Linux A5 testé sur iPad2,1 (K93AP, A1395), pas preuve de démarrage sur K94AP. USB hôte indiqué non testé/non opérationnel sur K93 : https://github.com/rzxvx/Project-Cascadia/blob/main/devices/a5/docs/k93-bringup.md
- Orchard K93 : https://github.com/OrchardLinux/orchard/blob/main/docs/devices/k93.md ; USB gadget confirmé, USB hôte non confirmé.
- Kconfig série : https://github.com/torvalds/linux/blob/master/drivers/usb/serial/Kconfig (ch341, ftdi_sio).
- Ne pas réutiliser un DTB K93 comme s'il était validé sur K94. Identifier contrôleur hôte, PHY et gestion VBUS à partir des données K94 avant portage.

## Fichiers
- usb-kernel.config : fragment de configuration, compilation noyau encore nécessaire.
- usb-inventory.sh : diagnostic passif USB, recherche des périphériques, pilotes et /dev/ttyUSB* ; ne transmet aucune trame et ne change aucun rôle.
- Exécuter depuis le Linux en RAM : sh usb-inventory.sh (aucun accès Internet requis). Prévoir commande sur écran ou journal en RAM, car le passage hôte peut couper la console USB.

## Critères de passage
1. Démarrage Linux K94 confirmé par journal et modèle exact.
2. Contrôleur en rôle hôte, hub racine et un périphérique USB physiquement branché énumérés.
3. Détection indépendante du CH340G et du FTDI avec pilote correspondant et port série présent.
4. Ouverture/configuration du port, vérification TX/RX sur montage de test approprié, ECU débranché.
5. Échange d'identification ECU réel sur banc 1.9 puis 2J, en réutilisant les séquences du programme existant ; aucune écriture ni commande d'actionneur.
6. Seulement après validation matérielle : stockage/autonomie au démarrage puis application tactile.

Statut : étude et préparation initiale. Aucun démarrage ni échange réel confirmé sur l'A1396. Aucun run CI demandé ou lancé.

## Lot 02 — 31/12/2026
Voir [LOT_02.md](LOT_02.md) : pilote PHY Apple et architecture EHCI/OHCI confirmes sur base amont, extraction ADT K94 preparee et tests synthetiques 9/9, sources de validation serie et tests PTY prepares. K94 reel, portage DTS, compilation autorisee et essais physiques restent ouverts.

## Lot 03 — 31/12/2026
[LOT_03.md](LOT_03.md) : ADT K94 utilisateur dechiffre et analyse (101 noeuds), ports hote et reglages PHY exacts, gates PMGR compatibles, fragment DTS genere et verifie. 12 tests parseur et six groupes de verifications sur le fichier reel reussis. Démarrage RAM, VBUS/detection dock et communication physique non valides. Firmware Apple original non publie.

## Lot 04 — 31/12/2026
[LOT_04.md](LOT_04.md) : iBSS/iBEC K94 reçus et déchiffrés en mémoire, iBoot-2261.30.37 confirmé. Compatibilité statique partielle du chemin RAM K93 (sections, terminaison USB, branche de continuation et padding). Sept tests passés, dont les deux images réelles. Démarrage matériel et USB hôte toujours non validés ; kernelcache K94 attendu. Aucun firmware propriétaire publié.

## Lot 05 — 31/12/2026
[LOT_05.md](LOT_05.md) : kernelcache K94 déchiffré/décompressé, Adler-32 conforme, 178 extensions préliées, 14 pilotes USB/dock/PMU sélectionnés, neuf tests réussis. DTS RAM USB minimal candidat et script de bascule contrôlée préparés. Tous les fichiers IPSW nécessaires à l'analyse initiale sont disponibles. Compilation, premier démarrage K94, alimentation dock et USB hôte réel toujours à valider.

## Lot 06 — 31/12/2026
[LOT_06.md](LOT_06.md) : recette de compilation ARMv7, configuration minimale et initramfs USB gadget préparés. Compilation de l'outil série native x86-64 réussie, 8/8 tests PTY aux deux vitesses. Compilation complète K94 à lancer dans un environnement ARM adapté ; aucun run, aucun firmware envoyé à l'iPad.
