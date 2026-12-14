# MEMS 2J — réponses des commandes actives et distinction des arrêts (recherche 46)

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3 : neuf ASM et symboles XF3 disponibles. Base applicative 78bc5d629bdc47684dafe9ef9b3eb816d14f6b38. Lecture statique exclusivement.

## Acquittements et refus

Les neuf ASM ont un constructeur commun aux services 30, 31 et 32 : longueur du contenu fixée à 2, addition de 40 au service, conservation du sous-identifiant, checksum additif sur longueur et deux octets. Contenu positif : 70/ID, 71/ID, 72/ID respectivement. Le constructeur de refus commun forme un contenu de 3 octets avec 7F, service demandé et 10.

| ROM | Comparaison service 30 | Construction positive | Construction négative |
|---|---|---|---|
| ADJMP002 | 10BBEA | 10BDC6 | 10BD70 |
| ADJMP003 | 10BCF2 | 10BECE | 10BE78 |
| KMJ7P003 | 10CF62 | 10D13E | 10D0E8 |
| KMJ7V001 | 10D106 | 10D5C0 | 10D56A |
| KSJ3P008 | 10C162 | 10C33E | 10C2E8 |
| KSJ3P010 | 10C1A0 | 10C37C | 10C326 |
| KSJBI009 | 10BDA4 | 10BF80 | 10BF2A |
| KSJBP005 | 10BD7E | 10BF5A | 10BF04 |
| KSJBP007 | 10BDA4 | 10BF80 | 10BF2A |

Les constructeurs positifs ne renvoient ni le paramètre de forçage, ni une mesure physique, ni un numéro de transaction. Un acquittement retardé du même service et même ID ne permet donc pas de distinguer deux demandes successives. Ne jamais annoncer une libération effective sur la seule présence de ce préfixe ; prévoir une corrélation des transactions et une vérification d'état indépendante. Le refus 10 ne désigne pas à lui seul la cause du refus. Aucun changement de session ou répétition de commande ne doit être déduit automatiquement de ce seul code.

## Service 32 : deux arrêts spécifiques, pas un arrêt général

Les tables C3/C4 des sept variantes à tables ont des pointeurs distincts. ADJMP002 : 11244A efface bit 5 de 0570, 112452 efface bit 0 de 0572. KMJ7P003 : 1139C4 efface bit 4 de 0645, 1139CC efface bit 0 de 0647. Les XF3 nomment ces bits kp_disable_fuelling et kp_disable_ignition : retour à la gestion normale de l'injection et de l'allumage respectivement, pas une coupure universelle des actionneurs.

Les autres pointeurs se trouvent dans des blocs dc.l ; la suite d'opcodes 08B8 (BCLR immédiat, adresse absolue courte), numéro de bit, adresse, 4E75 (RTS) confirme les opérations homologues :

| ROM | Pointeur C3 | Pointeur C4 | Bit injection | Bit allumage |
|---|---|---|---|---|
| ADJMP003 | 11253C | 112544 | 057A.5 | 057C.0 |
| KSJ3P010 | 112C0E | 112C16 | 0592.6 | 0594.1 |
| KSJBI009 | 1127F6 | 1127FE | 05D4.6 | 05D6.1 |
| KSJBP005 | 1127AE | 1127B6 | 0580.6 | 0582.1 |
| KSJBP007 | 11280C | 112814 | 0580.6 | 0582.1 |

Quatre de ces cinq ROM ont des noms XF3 concordants ; KSJ3P010 est homologue sans XF3. Les chemins directs KMJ7V001 (10DF62/10DF74) et KSJ3P008 (10C978/10C98A) effacent également deux bits analogues, mais sans symboles XF3 indépendants pour ces drapeaux. Le service 32 ne doit pas être raccordé à un bouton d'arrêt général.

## Contrôle de lecture et suite

Ajout d'un test synthétique de non-régression : réponse 61/15 partielle reçue après un mot complet. Les anciens bits non reçus restent historiques et ne doivent pas apparaître comme nouveaux ; seuls les bits de l'octet haut réellement reçu sont courants. Le cas ne dépend pas du firmware. Aucun changement du code de production, de la DLL ou de l'affichage.

Les trois formats d'acquittement sont établis statiquement, pas encore validés sur banc. Restent la qualification des longueurs et paramètres des commandes selon les variantes, les conditions d'exploitation de l'IAC et la surveillance d'arrêt en cas de perte du lien. Aucune commande active ajoutée à ce stade. Tests non exécutés.
