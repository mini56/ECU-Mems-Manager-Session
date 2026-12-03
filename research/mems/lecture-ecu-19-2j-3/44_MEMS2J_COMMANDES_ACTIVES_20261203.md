# MEMS 2J — comparaison des commandes actives 30/31/32 (recherche 44)

Sources : archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Neuf ASM effectivement relus dans les répartiteurs. Base applicative 8125b669abfbe68f2ea2c91c6e3d9fd175023182.

## Deux architectures, trois services

Adresses ROM des comparaisons du numéro de service (hexadécimal), non utilisables comme adresses RAM :

| Firmware | 30 | 31 | 32 | Organisation |
|---|---|---|---|---|
| ADJMP002 | 10C234 | 10C31A | 10C390 | tables |
| ADJMP003 | 10C33C | 10C422 | 10C498 | tables |
| KMJ7P003 | 10D5AC | 10D692 | 10D708 | tables |
| KMJ7V001 | 10DD0E | 10DEE2 | 10DF4E | masques et dispatch direct |
| KSJ3P008 | 10C71A | 10C8EE | 10C964 | masques et dispatch mixte |
| KSJ3P010 | 10C7EA | 10C8D0 | 10C946 | tables |
| KSJBI009 | 10C3EE | 10C4D4 | 10C54A | tables |
| KSJBP005 | 10C3C8 | 10C4AE | 10C524 | tables |
| KSJBP007 | 10C3EE | 10C4D4 | 10C54A | tables |

Sur les sept répartiteurs à tables, service 30 : entrées de six octets, sélection sur un identifiant suivi d'un indice et d'un pointeur ROM. Les entrées B1/B2 utilisent une table distincte et ne suivent pas le même traitement que la table secondaire. Les branches de validation distinguent 00/FF et 00/F0/FF. Ceci ne suffit pas à identifier tous les périphériques ni à déduire une temporisation.

Les tables secondaires diffèrent selon les variantes : par exemple ADJMP002 inclut BA, KMJ7P003 inclut AF/B0, KSJ3P010 inclut A2. Ne pas convertir l'union ou l'intersection des tables étudiées en liste d'autorisation d'un ECU. Aucun envoi de commande n'est introduit par ce lot.

## Preuve du sens de trois opérations internes pour deux variantes

KMJ7V001 : table de mots 113756 ; après validation de longueur à 10DD60–10DD6A, le chemin générique (hors traitements spéciaux) charge deux mots longs RAM 02B0 et 02AC. FF pose les deux bits (10DDEE–10DDF0), F0 efface le bit du premier mot et pose le second (10DE2E–10DE30), 00 efface le bit du second (10DE5C). Écriture des deux mots à 10DE5E/10DE62. Les branches AF/B0 ont des sous-routines distinctes. La branche alternative B1/B2 reçoit un paramètre supplémentaire sur deux octets (10DE96–10DEA4). L'effacement global du second mot apparaît aussi à 10DFF2 et 10E07E, dont les circonstances précises restent à établir.

KSJ3P008 : même organisation à partir de la table 112248, mots longs RAM 0244 et 0240 ; opérations homologues 10C7FA–10C7FC, 10C83A–10C83C, 10C868 ; stockage à 10C86A/10C86E. La ressemblance démontre une logique interne de forçage, mais pas le niveau électrique d'une sortie ni la confirmation physique du test. Les adresses varient et ne doivent pas être extrapolées.

Service 31 : dans les sept variantes à tables, sélection d'une routine avec masque de session. KMJ7V001 utilise une table de pointeurs indexée par l'identifiant ; KSJ3P008 conserve une table de six octets (11226C). Service 32 : sept variantes utilisent la table C3/C4 ; KMJ7V001 efface deux bits distincts à 10DF62/10DF74 ; KSJ3P008 fait de même à 10C978/10C98A. Ces preuves ne permettent pas d'assimiler 32 à un arrêt universel des sorties du service 30. Il faut établir le rôle de C3/C4 et le retour effectif à la commande normale avant de raccorder les boutons.

## Protection de non-régression

Comparaison du diff 8125b669 avec son parent c2371d82 : le changement d'intitulés des colonnes live supprimait le suffixe existant des anciens champs binaires, au-delà des onze nouvelles demandes de sorties. Rétablissement du traitement antérieur pour tous les champs préexistants, en limitant la règle ajoutée au périmètre des nouvelles demandes de sorties 2J. Aucun changement de décodage, de fréquence, de commande, de DLL, de disposition, ni de firmware autorisé.

Contrôle statique seulement : condition limitée au chemin 2J et au préfixe des onze nouvelles clés ; les autres champs retrouvent l'expression précédente. Pas de compilation, pas de test matériel, pas de certification globale de non-régression.
