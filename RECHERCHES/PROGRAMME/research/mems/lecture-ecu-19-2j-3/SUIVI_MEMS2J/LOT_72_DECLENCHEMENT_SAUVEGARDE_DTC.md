# Lot 72 — déclenchement de la sauvegarde et validation des banques DTC MEMS 2J

04/12/2026. Base af1203bacbf517c2b857ab9e860824f90d2a282f. AGENTS.md et REGISTRE.md relus. Neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 et XF3 ADJMP002 consultés. Question nouvelle : conditions de la machine d'état et validation des banques, sans réexaminer les transferts du lot 71.

## 1. Conditions internes de sauvegarde
Ancrage par les trois appels de la routine de défauts ROM (lot 71), puis inspection des états 8, 9, A, B, C, D et des consommateurs du signal de sauvegarde. Adresses et bits hexadécimaux, sauf numéros de bits décimaux.

| ROM | État 8 : lecture de demande update (instruction) | État 9 : test contact / données prêtes | Demande interne RAM/bit | Signal stockage RAM/bit | Consommateur EEPROM |
|---|---|---|---|---|---|
| ADJMP002 | 104420 | 104478/10448A | 021D/1 | 0224/7 | 102F26 |
| ADJMP003 | 104420 | 104478/10448A | 021D/1 | 0224/7 | 102F26 |
| KMJ7P003 | 105932 | 10598A/10599C | 029A/1 | 02A3/4 | 10361E |
| KMJ7V001 | 105A26 | 105A7E/105A90 | 029D/1 | 02A6/4 | 10378C |
| KSJBI009 | 104606 | 10465E/104670 | 027A/1 | 0282/3 | 102F28 |
| KSJBP005 | 1045E2 | 10463A/10464C | 0228/1 | 0230/3 | 102F16 |
| KSJBP007 | 104606 | 10465E/104670 | 0228/1 | 0230/3 | 102F28 |
| KSJ3P008 | 104632 | 10468A/10469C | 0231/1 | 0239/3 | 102F6C |
| KSJ3P010 | 104606 | 10465E/104670 | 0231/1 | 0239/3 | 102F28 |

ADJMP002 XF3 nomme pd_ctrl_sv (01BC), pd_update_eeprom (0594), kp_update_nonvol_pages_sig (021D/1), di_ignition_sw_status (0224/2), pd_data_ready_status (0224/3), pd_store_ram_page_sig (0224/7), pd_page_stored_sig (021D/2). Dans ASM 104424–104450, si la taille de zone est acceptable et si demande interne ou octet update non nul, lancement de stockage et passage en état A. Sinon, contact coupé et taille acceptable permettent passage en état 9. En état 9, contact remis renvoie en 8; contact coupé et données prêtes déclenchent le stockage (10448A–1044A0). Les neuf ASM montrent les mêmes bifurcations et la consommation du signal par la machine EEPROM; le bit contact est effacé par le chemin de confirmation de coupure (ADJMP002 102756, ADJMP003 idem, KMJ7P003 102E4E, KMJ7V001 102F66, KSJBI009/KSJBP007/KSJ3P010 102758, KSJBP005/KSJ3P008 102746).

L'état A attend le signal page stockée (ADJMP002 1044BA), traite une éventuelle seconde demande (1044C4–1044F8) et peut passer à D pour écrire l'autre banque. Sinon passe à B (104526); états B/C marquent la page et reviennent à 8 après signal (104534–104574). Le signal page stockée est distinct du signal de marquage final. Aucune durée physique garantie.

Les producteurs directs BSET du bit de demande interne sont retrouvés sur huit ASM (ADJMP002 1124DC, ADJMP003 1125CE, KMJ7P003 113A56, KMJ7V001 10E0DC/10EDBA/10EDF0/10EFCE, KSJBI009 112888, KSJBP005 112840, KSJBP007 11289E, KSJ3P010 112CA0). Aucun BSET direct trouvé dans KSJ3P008; ne pas en conclure que la demande est impossible. Le consommateur existe sur neuf. Ne pas déduire une commande diagnostique universelle ou autoriser une écriture EEPROM additionnelle.

## 2. Sélection et contrôle d'intégrité des banques

| ROM | Première comparaison A | Comparaison somme | Sommes RAM banque 1/2 | RAM somme restaurée |
|---|---|---|---|---|
| ADJMP002 | 1046F6 | 1045C6 | 0034/0038 | 0030 |
| ADJMP003 | 1046F6 | 1045C6 | 0034/0038 | 0030 |
| KMJ7P003 | 105C08 | 105AD8 | 003C/0040 | 0038 |
| KMJ7V001 | 105CFC | 105BCC | 003C/0040 | 0038 |
| KSJBI009 | 1048DC | 1047AC | 0088/008C | 0084 |
| KSJBP005 | 1048B8 | 104788 | 0034/0038 | 0030 |
| KSJBP007 | 1048DC | 1047AC | 0034/0038 | 0030 |
| KSJ3P008 | 104908 | 1047D8 | 0034/0038 | 0030 |
| KSJ3P010 | 1048DC | 1047AC | 0034/0038 | 0030 |

Les neuf séquences de sélection examinent dans l'ordre banque 1 marque A, banque 2 marque A, banque 1 marque 5, banque 2 marque 5. Une marque 5 entraîne l'avertissement de données non les plus récentes; aucune des deux marques donne sélecteur 0. La vérification compare les 28 bits bas du statut de la banque sélectionnée (AND 0FFFFFFF) à la somme calculée des mots restaurés. En cas d'échec, le chemin ADJMP002 1045D4–1045FC efface le signal de validité et marque F en RAM pour la banque. La machine revient à la sélection en cas de non-validité (104390–1043A2). Les neuf ASM montrent masques, comparaison et marquage F homologues. Les routines de marquage A/5 sont séparées (ADJMP002 104618/104644). Ce mécanisme n'est pas le checksum des trames ni celui de la ROM. Ne pas confondre priorité de marque et preuve de validité : le contrôle de somme suit la sélection. Les deux banques ne sont pas nécessairement toutes deux valides.

## 3. Application et limites

Après 31 CB (lot 70), aucune demande de sauvegarde immédiate démontrée. La persistance dépend de la machine EEPROM et du cycle normal de mise hors tension. L'arrêt normal est distinct d'une coupure brute de l'alimentation; ne pas recommander cette dernière. Une réapparition peut provenir d'une restauration ancienne ou d'une nouvelle détection, à distinguer par lectures avant/après et défaut courant. Ne pas forcer une écriture supplémentaire. Pour Manager : conserver l'acquittement et la relecture comme faits distincts; étudier l'exploitation de signaux de stockage et avertissements comme informations complémentaires sans exiger d'identité catalogue pour les DTC communs. Les nouvelles adresses ne sont pas des autorisations de lecture pour un firmware inconnu.

81 correspondances offset/masque selon inventaire précédent, aucun nouveau DTC intégré. Neuf machines d'état comparées statiquement, pas de validation matérielle ou compilation, pas de changement programme, DLL, affichage, test, workflow; aucun run manuel. Suite : réactivation des historiques par défaut courant et exploitation des erreurs complémentaires. Ne pas refaire la sélection des banques ni les transferts sans élément nouveau. Le producteur direct manquant KSJ3P008 et la cartographie complète des commandes qui sollicitent la sauvegarde restent non résolus.
