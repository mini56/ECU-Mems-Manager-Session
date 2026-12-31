# Lot 04 — qualification du démarrage RAM K94 (31/12/2026)

Les deux fichiers DFU reçus sont authentifiés ici par leurs empreintes exactes, leurs tags IMG3 et leurs identifiants internes (pas par vérification cryptographique de signature Apple). Déchiffrage des DATA en mémoire, sans modifier les originaux. Résultat : iBSS et iBEC pour **k94**, iBoot-2261.30.37, CHIP 0x8940, BORD 0x06 et 0x07, build attendu 12H321. Les images binaires et le firmware utilisateur ne sont pas publiés.

## Référence de démarrage Linux

Project-Cascadia, cible K93 : https://github.com/rzxvx/Project-Cascadia/tree/main/devices/a5
- `devices/a5/tools/k93-build-bootchain.py` (blob b19bd76c41a048c25cd64a12b9dc0f5002950a86)
- `devices/a5/scripts/patch-ibec-autogo.py` (blob d548c9d27eb788409dd0869fcb0424e93ca47884)
- Métadonnées publiques de déchiffrement : https://theapplewiki.com/wiki/Keys:Donner_12H321_(iPad2,2)

Le rapprochement n'est pas fondé sur la seule version d'iBoot : on a comparé le contenu K94. La table des sections iBEC, la terminaison de traitement USB, son unicité, la branche Thumb-2 vers la continuation, la variable en BSS, le remplissage et l'absence de pointeur aligné direct vers le padding coïncident. Le modèle copie/effacement BSS conserve ce padding. C'est une preuve de compatibilité **statique partielle** avec la voie K93, pas de fonctionnement en DFU ni de démarrage K94. La sémantique de la fonction de maintenance de cache n'est pas indépendamment vérifiée, et l'absence de pointeurs alignés ne prouve pas l'absence de toutes les références possibles.

## Reproduction hors ligne

`python3 inspect_k94_boot.py /chemin/vers/Firmware/dfu` (Python 3 + OpenSSL).
Seules les empreintes exactes des deux fichiers reçus sont acceptées ; aucune écriture du firmware, aucun accès USB, aucune commande envoyée à l'iPad.
`K94_FIRMWARE_DIR=/chemin/vers/Firmware/dfu python3 test_inspect_k94_boot.py -v`
Résultats : sept tests réussis, dont comparaison avec les deux images réelles.

## Prochain verrou

1. Obtenir le kernelcache.release.k94 du même IPSW (compléter la caractérisation des pilotes K94 et VBUS).
2. Préparer l'arbre K94 de démarrage Linux en RAM, dérivé de la base K93 réellement testée en amont et des constantes K94 du lot 03.
3. Vérifier les dépendances de la chaîne de démarrage K94, puis obtenir accord de compilation. Prévoir un hôte externe pour le premier démarrage DFU, la méthode A5 n'étant pas un démarrage autonome prouvé.
4. Essai matériel : journal Linux, rôle USB hôte et alimentation VBUS, détection CH340G puis FTDI, test série et ensuite dialogue ECU sur banc. Le rôle USB DFU (iPad périphérique) ne valide pas le rôle USB hôte (iPad maître).
5. Aucun changement de NAND nécessaire pour le premier essai. Aucun périphérique ECU, noyau, démarrage Linux ou démarrage autonome n'est encore validé physiquement.

Aucune modification de l'application, de la DLL ni des workflows ; aucune compilation ni CI.
