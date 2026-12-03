# MEMS 2J — conditions de session et distinction des longueurs (lot 49)

Sources primaires : neuf désassemblages ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/, et sept XF3 consultés. Base applicative eadc9fd7693a5a5d73b35247e312707c53d6dd8a, AGENTS.md relu sur ce commit. Recherche statique uniquement, sans émission de commande.

## 1. Masque de session commun aux neuf firmwares

Les neuf tables ROM contiennent les couples de service/masque 30/04, 31/06 et 32/04. Le répartiteur prend le mot correspondant, extrait le masque et fait un AND avec le mot RAM de session ; si le résultat est zéro, il quitte avant le traitement actif. Une autre routine construit ce mot avec quatre valeurs exclusives : 1, 2, 4, 0, par trois tests successifs prioritaires (1 avant 2 avant 4). Six XF3 nomment kp_session_mask et les indicateurs kp_default_session_status, kp_partial_session_status, kp_total_session_status ; les deux KSJ3 sans XF3 et KMJ7V001 (symboles kp non retrouvés dans son XF3) ont les séquences homologues.

| ROM | Table services | AND session | RAM masque | Écritures 1 / 2 / 4 / 0 |
|---|---|---|---|---|
| ADJMP002 | 11195E | 10C1E6 | 0378 | 10C842 / 10C852 / 10C862 / 10C86A |
| ADJMP003 | 111A50 | 10C2EE | 0382 | 10C94A / 10C95A / 10C96A / 10C972 |
| KMJ7P003 | 112DA2 | 10D55E | 0420 | 10DBBA / 10DBCA / 10DBDA / 10DBE2 |
| KMJ7V001 | 113734 | 10DCC0 | 0428 | 10E5B4 / 10E5C4 / 10E5D4 / 10E5DC |
| KSJ3P008 | 112230 | 10C6CC | 0390 | 10CDDE / 10CDEE / 10CDFE / 10CE06 |
| KSJ3P010 | 112122 | 10C79C | 0390 | 10CDF8 / 10CE08 / 10CE18 / 10CE20 |
| KSJBI009 | 111D10 | 10C3A0 | 03D6 | 10C9FC / 10CA0C / 10CA1C / 10CA24 |
| KSJBP005 | 111CC8 | 10C37A | 0382 | 10C9D6 / 10C9E6 / 10C9F6 / 10C9FE |
| KSJBP007 | 111D26 | 10C3A0 | 0382 | 10C9FC / 10CA0C / 10CA1C / 10CA24 |

ADJMP002 : tests 10C83A, 10C84A, 10C85A, respectivement 0578 bit 3, 0575 bit 7, 056E bit 3. Les définitions de ces trois octets dans le XF3 relient ces bits aux états default, partial et total. Le masque 04 est donc associé à la session d'accès total et 06 à partial ou total, au niveau de ce répartiteur. Des contrôles supplémentaires par sous-identifiant existent pour 31 et, selon l'organisation, 32. Le masque général ne démontre ni les conditions d'accès à chaque session ni l'autorisation de chaque commande. Ne pas déduire une procédure de changement automatique de session, ne contourner aucun contrôle ECU. Ces contraintes sont celles du calculateur, pas une liste de firmwares autorisés dans le programme.

## 2. Longueur du contenu : deux architectures

Dans KMJ7V001, 10DD60 lit le premier octet du tampon 0623, 10DD66 compare à 3 et 10DD6A branche vers 10DE6C si différent. Dans KSJ3P008, 10C76C lit le premier octet du tampon 056A, 10C772 compare à 3 et 10C776 branche vers 10C878 si différent. La branche de longueur 3 traite les sélecteurs discrets ; l'autre branche traite notamment les paramètres B1/B2. Pour FF, le mot supplémentaire est lu à partir des octets d'indices 4 et 5 du tampon (10DE9C–10DEA4 / 10C8A8–10C8B0). Le contenu complet de cette demande comprend donc cinq octets, hors octet de longueur et checksum, si le transport est conforme. Le test local de longueur différente de 3 n'est pas une validation stricte de longueur 5. Il faut encore qualifier le récepteur amont et le cas de libération 00, dont le chemin n'assemble pas le mot supplémentaire. En particulier, ne pas déduire qu'une libération courte est universellement compatible.

Dans ADJMP002, la sélection entre traitement discret et demande à mot repose sur les tables d'identifiants (10C246–10C268 puis 10C26C–10C28E), et non sur la comparaison de longueur 3 des deux variantes directes. Les six autres firmwares à tables ont cette organisation documentée au lot 44 ; ce lot ne conclut pas sur leurs contrôles de longueur amont.

## 3. Conséquences et validation restante

Les retours positifs documentés au lot 46 ne prouvent ni la session effective ni le déplacement physique ou la libération de l'actionneur. Les adresses de ce rapport servent de preuves statiques, pas de paramètres de lecture génériques ni d'autorisation par firmware. La qualification de la réception des longueurs, du format de libération B1/B2 et de l'arrêt matériel reste nécessaire avant tout raccordement de commande active. Pas de limite mécanique inventée ; pas de modification des voies de lecture ou d'affichage.

Aucune modification de code de production, DLL, affichage, test ou workflow. Aucun nouveau bridage introduit. Aucun run demandé ou déclenché manuellement, commit de recherche [skip ci] ; le workflow 344 déclenche sur son propre fichier ou manuellement, non modifié ici. Aucun test matériel.