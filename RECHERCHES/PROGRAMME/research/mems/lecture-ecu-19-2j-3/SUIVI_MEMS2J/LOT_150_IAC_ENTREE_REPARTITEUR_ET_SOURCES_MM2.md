# Lot 150 — IAC : entrée du répartiteur et localisation des calibrations complètes

05/12/2026. Base e66940e08d9eab033caac07fe2d3688716c69806. AGENTS.md relu sur fix-documentary-additive-session-161-20261118, registre, index, lots 87, 126, 147 et 149 consultés. Recherche exclusivement documentaire sur les deux cas résiduels. Sources originales : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, kmj7v001.asm blob 05a41053a58e30f97688b89819dbd7186d181080, ksj3p008.asm blob d70d1b5a18810738ef3b16f248704b6e86b9530e.

## 1. Nouvelle vérification : classification et deux chemins d'entrée du service 30

Question précise : le traitement de la demande d'arrêt actuelle recharge-t-il d6 avant d'entrer dans le répartiteur direct, contrairement à ce que suggère le seul examen de la branche B2 ?

| Étape | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Classification du service | 10E548–10E772 | 10CD72–10CF9C |
| Sélection de l'état du traitement | 10E774–10E7AC | 10CF9E–10CFD6 |
| Appel du répartiteur, réponse différée | 10EAEA | 10D314 |
| Appel du répartiteur avant réponse ordinaire | 10EB08 | 10D332 |
| Entrée et recherche du sélecteur | 10DCA6–10DD6A | 10C6B2–10C776 |
| Branche d'arrêt à mot | 10DE6C–10DED8 | 10C878–10C8E4 |

Inspection des ASM complets dans ces fenêtres : aucune référence explicite à d6 dans la classification, la sélection d'état ou les branches conduisant aux deux appels. Les appels de construction de réponse sur les autres branches ne sont pas exécutés avant le répartiteur sur ces chemins. Dans le répartiteur, la recherche du service et du sélecteur utilise d0–d3; pour B2 à mot, le test de paramètre 00 emprunte directement la branche BCLR puis CMPi.B #B2,d6, sans passer par le rechargement du sélecteur réservé au paramètre FF. Aucune sous-routine appelée sur ce chemin avant la comparaison. Les deux modalités de réponse ne corrigent donc pas l'héritage du registre au niveau du traitement de la commande courante.

Autre observation ciblée : la branche à mot compare seulement d3 à 00 puis FF; pour les autres valeurs, elle pose un bit d'erreur (10DE78 / 10C884) mais poursuit jusqu'à la branche BCLR et au test de d6. Une réponse négative ne constitue donc pas une preuve d'absence d'effet interne sur ce chemin. Ne pas essayer des paramètres hors format pour contourner l'arrêt. Ce constat est statique; aucune commande émise.

Cette preuve est distincte du lot 126 (écrasement par l'acquisition analogique entre transactions). Elle ne donne pas une valeur déterministe de d6 au début de la transaction; les étapes de réception, interruptions, appels de boucle et chemins non désassemblés ne sont pas tous couverts. Aucun autre arrêt individuel n'est déclaré démontré. Le nettoyage global reste distinct.

## 2. Source publique des MM2 retrouvée

Index consulté le 05/12/2026 : https://andrewrevill.co.uk/MapFirmwareLibrary/Rover%20MEMS%202J/

L'index propose notamment les fichiers d'origine suivants, taille affichée 131744 octets chacun :
- Rover_Mini_MPI - MG_Rover - MKC104290 - NO_CODING - adjmp002 - adhme002.mm2
- Rover_Mini_MPI - MG_Rover - MKC104291 - NO_CODING - adjmp002 - adhme002.mm2
- Rover_Mini_MPI - MG_Rover - MKC104292 - NO_CODING - adjmp003 - adhme005.mm2
- MG_F_1800_VVC - Cream - MG_Rover - MKC103720 - NO_CODING - ksj3p008 - ksh3e005.mm2
- Rover_825_KV6 - MG_Rover - MKC103990 - NO_CODING - kmj7p003 - knh7e012_kph7e012.mm2

Des fichiers ksj3p010, ksjbp005 et ksjbp007 sont également proposés. Aucun fichier kmj7v001 n'apparaît dans cet index. La page https://andrewrevill.co.uk/MEMSMapperEU2.htm précise que firmware et calibration peuvent partager un secteur ROM. Les noms et tailles du répertoire constituent une localisation, pas une identification par hachage des binaires. Les téléchargements ciblés MKC104290 et MKC103720 sont refusés par l'accès web; téléchargement binaire MKC103720 échoué, résolution DNS indisponible dans le conteneur. Aucun octet de ces fichiers n'a été lu lors de ce lot. Ne pas prétendre avoir retrouvé les valeurs actives ni assimilé les fichiers en ligne à ceux du lot 87 sans contrôle SHA-256. Même un fichier complet d'origine ne prouverait pas la calibration active du calculateur réellement connecté.

## 3. Statut

Arrêt individuel : sept chemins établis par les lots antérieurs, deux non garantis; aucun gain de couverture d'arrêt individuel dans ce lot. Course/vitesse calibrées : mécanisme statique 9/9 au lot 149, valeurs actives et course mécanique non mesurées. Aucun plafond arbitraire, aucune restriction par nom de firmware, aucune assimilation de la libération globale à une libération individuelle. La recherche ne peut pas être déclarée terminée sur ces points. Aucun changement de programme, DLL, affichage, test ou workflow; aucun run, compilation ou échange ECU. Seul le suivi documentaire est enregistré.
