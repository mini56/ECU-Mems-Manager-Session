# Lot 151 — IAC : réception série et effet du renouvellement d'une demande d'arrêt

05/12/2026. Base b67abfebc8ef5ab86bbe9774e9a32c6126a6adb2. AGENTS.md, registre, index, lots 50, 51, 126–128, 140 et 150 consultés. Périmètre : recherche de l'arrêt individuel résiduel, aucune intégration. Sources primaires : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, kmj7v001.asm blob 05a41053a58e30f97688b89819dbd7186d181080 et ksj3p008.asm blob d70d1b5a18810738ef3b16f248704b6e86b9530e.

## 1. Réception : le checksum ne fournit pas le sélecteur au registre d6

| Étape vérifiée | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Interruption série (appel de la sous-routine de réception) | 102046–10205A | 101826–10183A |
| Sauvegarde, appel récepteur, restauration | 1022C0/1022C4/1022CA | 101AA0/101AA4/101AAA |
| Récepteur | 10F246–10F470 | 10DB1A–10DD44 |
| Accumulation de la somme en RAM | 10F4DE (05E6) | 10DDB2 (0538) |
| Comparaison du checksum | 10F38C | 10DC60 |
| Signal de trame complète valide | 10F3AA (0648.7) | 10DC7E (0590.0) |

Sur le chemin de réception normal, MOVEM.L d0-a5,-(sp) inclut d6; MOVEM.L (sp)+,d0-a5 le restaure après l'appel. La routine d'accumulation utilise d1/d2, stocke les octets dans le tampon et additionne la somme dans un octet RAM. À la fin du message, le checksum reçu dans d1 est comparé à cette somme; aucun transfert vers d6. Le signal de trame complète est ensuite posé. Le contenu de la commande d'arrêt ne donne donc pas, par ce mécanisme, une valeur B2 au d6 hérité par le répartiteur. Le chemin RX normal ne permet pas de résoudre la lacune du lot 150. Cela n'est pas une analyse exhaustive de toutes les interruptions et de toutes les routines exécutées entre réception et dispatch. Aucune valeur finale de d6 n'est prédite.

## 2. Effet nouveau et directement pertinent : une demande d'arrêt peut repousser le nettoyage global

| Étape | KMJ7V001 | KSJ3P008 |
|---|---|---|
| Indicateur de réarmement posé avant traitement du paramètre | 10DD5A (0652.6) | 10C766 (0599.7) |
| Sélection de branche selon longueur | 10DD60–10DD6A | 10C76C–10C776 |
| Appel du traitement diagnostic puis du temporisateur | 10CAFA/10CB00 | 10BB42/10BB48 |
| Test puis effacement du signal en état 2 | 10E03C–10E044 | 10CA52–10CA5A |
| Rechargement depuis calibration, puis retour sans nettoyage | 10E04A–10E05C | 10CA60–10CA72 |
| Test expiration/cancellation, branche de nettoyage | 10E05E–10E082 | 10CA74–10CA98 |

Une fois le service et son sélecteur reconnus et les contrôles d'accès franchis, le répartiteur direct pose l'indicateur de réarmement AVANT la distinction de longueur et le traitement de la valeur. Cela inclut la libération B2 à mot et la libération B2 courte. Il n'y a pas de test préalable de la présence du bit B2 dans le masque. Même si la branche d'arrêt à mot ne déclenche pas le helper IAC parce que d6 ne vaut pas B2, le signal de réarmement est posé. Lorsque l'automate est déjà en état 2 et consomme ce signal, il recharge le compteur depuis la calibration active et saute, pour cette invocation, le test d'expiration/cancellation. Le traitement diagnostic précède le traitement de l'automate de forçage dans ces deux routines.

Conséquence : une répétition de demandes d'arrêt reconnues peut retarder le nettoyage global de secours, même si le masque B2 a déjà été effacé. Ne pas utiliser une boucle de répétition automatique d'arrêts pour tenter de pallier la dépendance à d6. Une réponse positive ne prouve toujours pas la disparition de la demande interne; une réponse négative n'exclut pas le réarmement si le sélecteur a été reconnu avant l'erreur. Ce résultat affine le lot 140 qui établissait le mécanisme de réarmement général, en démontrant le cas spécifique de la demande d'arrêt résiduelle. Les conditions exactes et le délai réel restent soumis à l'état de session, à l'ordonnancement et à la calibration. Aucun essai de répétition ou de commande incorrecte effectué.

## 3. Statut de recherche

Aucune nouvelle voie individuelle sûre démontrée pour les deux répartiteurs directs. Sept chemins individuels établis par les lots antérieurs; nettoyage global distinct sur neuf. La réception série n'apporte pas de solution à d6; ne pas relancer un forçage, modifier le checksum, écrire la RAM ou essayer de sélecteurs inconnus pour le contourner. Les valeurs actives de course/vitesse et du délai restent à lire sur ECU; aucune nouvelle récupération MM2 dans ce lot. Les limites mécaniques nécessitent une observation physique. La conclusion ne constitue ni une impossibilité absolue d'une autre commande ni une preuve de panne reproduite. Aucun blocage par identité firmware, aucune limite arbitraire ajoutée. Aucune modification du code, DLL, affichage, test ou workflow; aucun run, compilation ou échange ECU. Seul le suivi documentaire est enregistré.
