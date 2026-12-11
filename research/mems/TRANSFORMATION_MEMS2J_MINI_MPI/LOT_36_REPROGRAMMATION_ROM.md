# Lot 36 — Faisabilité de remplacement du firmware MEMS 2J
11/12/2026. Recentrage lot 35 : conversion MKC104001 donneur vers Mini MPI 1275. Recherche documentaire, aucun essai physique.

## Sources primaires et corroboration
- Andrew Revill, https://andrewrevill.co.uk/MEMSMapperEU2.htm , sections Architectural Changes, ECU Modifications, Using MEMS Mapper EU2, Boot Loader Technical Details. Consulté 11/12/2026.
- Andrew Revill, https://andrewrevill.co.uk/EcuModificationsmfRoverMems2J.htm , procédure matérielle et contrôle compatibilité. Consulté 11/12/2026.
- Fabricant Microchip https://www.microchip.com/en-us/product/AT27C1024 : mémoire OTP EPROM, 1 Mbit, 64K x16.
- https://www.digikey.at/en/products/detail/microchip-technology/AT29C1024-90JI/399163 : flash parallèle, PLCC44, obsolète.
- https://rovermems.com/mems-2j/index.html : remplacement mémoire et programmation externe ou adaptation pour programmation via diagnostic.
- https://rovermems.com/diagnostics/technical/ : fonctions de calibration mode 4, certaines réservées ECU de développement avec RAM supplémentaire. Ne pas interpréter ces commandes comme preuve de reprogrammation de la ROM OTP de série.

## Résultat matériel
AT27C1024 d'origine habituelle : 131072 octets, OTP, non effaçable. La ROM d'un ECU effectivement équipé de cette puce ne peut pas être réécrite en place après programmation usine. La présence d'un mode diagnostic programmation ou de commandes de calibration ne change pas cette propriété physique. Référence exacte de la puce du MKC104001 de l'utilisateur non vérifiée.
Revill documente deux obstacles sur ECU de série : ROM OTP et absence de chargeur autonome d'écriture. Son adaptation repose sur AT29C1024 flash 5V, chargeur autonome et adaptation du signal de commande mémoire. Compatibilité annoncée pour MEMS 2J dépourvus de contrôleur CAN Intel 82527 ; à vérifier physiquement sur donneur. Après transformation, MEMS Mapper EU2 sait écrire firmware et cartographies ensemble via K-Line, avec adaptation logicielle du firmware au chargeur. Il ne sait pas les écrire sur ECU de série non modifié selon son auteur.
La méthode externe avec remplacement de la mémoire, décrite par rovermems.com, constitue une alternative pour une conversion unique, sans besoin d'un chargeur K-Line si image originale complète compatible et programmateur adapté. Elle n'a pas été validée pour le couple précis donneur/Mini.

## Conséquences pour notre objectif
- Le lot 22 a établi des images Mini complètes de 128 Kio et leurs empreintes ; les MM2 eux-mêmes n'ont pas été importés dans GitHub. Ne pas confondre BIN tronqué de la bibliothèque ASM et image ROM complète.
- Sur donneur OTP, conversion permanente par K-Line seule écartée pour le remplacement de la ROM existante. Ne pas généraliser à une carte déjà modifiée ou à une variante mémoire non inspectée.
- Remplacement de la mémoire par une image Mini ou adaptation Revill : deux voies techniquement plausibles ; compatibilité physique des entrées/sorties reste un problème distinct. Aucun essai documenté de conversion MKC104001 -> MKC104290 retrouvé dans ces sources.
- Écriture de calibration en RAM de développement ne constitue pas un transfert permanent sur ECU standard. Aucune commande ECU envoyée.
- Les différences lambda des lots 29–30 et le câblage des sorties injection doivent être résolus avant de considérer le donneur équivalent. La possibilité de programmation ne démontre ni fonctionnement moteur ni sécurité des actionneurs.

## Suite lot 37
Priorité à une comparaison matérielle ciblée MKC104001 / MKC104290-292 : références et photos de cartes, mémoire réelle, implantation lambda, sorties injection/allumage et autres différences indispensables au fonctionnement du firmware Mini. Rechercher un retour de conversion réel si disponible. Distinguer une conversion unique par programmation externe et un ECU rendu reprogrammable. Ne pas reprendre les automates VVC.
Aucune modification de code, DLL, affichage, aucun essai matériel ou run déclenché manuellement.
