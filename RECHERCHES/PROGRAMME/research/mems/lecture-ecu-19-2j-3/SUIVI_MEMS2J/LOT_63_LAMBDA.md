# Lot 63 — défaut propre de sonde lambda : adresses et recherche d'export direct

04/12/2026. Base ab1a16a56f9c30f93f3f7379f0628b4f32c10302; AGENTS.md relu sur la base applicative 7742e75c5e59087fb7035b969be2c94f463c5ac0, inchangé par le dossier. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Ce lot poursuit le lot 62, sans refaire les masques DTC.

## Identification des deux variantes dépourvues de XF3

Les sept adresses nommées sont recensées au lot 62. Pour les deux KSJ3, la comparaison des instructions ASM avec ADJMP002 établit les écritures de deux registres homologues de défaut propre de sonde lambda. Ne pas les confondre avec la tension analogique hors plage ou la correction de carburant hors limites.

| ROM | Registre défaut | Registre historique | Deux écritures BSET d0 | Autre paire BSET d0 | Effacement conjoint BCLR d0 |
|---|---|---|---|---|---|
| ADJMP002 | 04E4 | 04E7 | 107332 / 107336 | 1080AC / 1080B0 | 10805A / 10805E |
| KSJ3P008 | 0507 | 050A | 1078B4 / 1078B8 | 10862E / 108632 | 1085DC / 1085E0 |
| KSJ3P010 | 0505 | 0508 | 1078E8 / 1078EC | 108662 / 108666 | 108610 / 108614 |

Les trois chemins ont également les mêmes écritures d'état #3 ou #4 après les deux BSET, et #1 après la séquence BCLR. Le premier registre est testé dans deux chemins distincts (ADJMP002 107BD0/107C40; KSJ3P008 108152/1081C2; KSJ3P010 108186/1081F6). Il ne s'agit pas d'une simple extrapolation de décalage d'adresse. Les adresses de ces deux variantes ont une preuve ASM; les sept autres ont une preuve symbolique XF3. Le sens exact des conditions de déclenchement et l'index effectif de d0 par banc doivent encore être qualifiés.

## Vérification d'un export direct par service 21

Les neuf BIN ont été décodés depuis leur contenu base64. Pour chacun, recherche du descripteur initial unique 00 06 00 0A suivi de dix couples adresse/longueur 0002. Parcours des descripteurs de quatre octets d'en-tête (identifiant, permissions, nombre de champs big-endian), puis quatre octets par champ (adresse et longueur/indicateurs) jusqu'au marqueur FF. Recherche d'intersection des deux adresses de défaut avec chaque intervalle de lecture directe RAM dont les indicateurs hauts 0xC000 sont nuls.

| ROM | RAM défaut/historique | Début table | Fin table (premier FF) | Intersection directe |
|---|---|---|---|---|
| ADJMP002 | 04E4 / 04E7 | 11177E | 11195A | aucune |
| ADJMP003 | 04EE / 04F1 | 111870 | 111A4C | aucune |
| KMJ7P003 | 05AD / 05B0 | 112B9E | 112D92 | aucune |
| KMJ7V001 | 05B3 / 05B6 | 113540 | 113724 | aucune |
| KSJBI009 | 0548 / 054B | 111B1C | 111D0C | aucune |
| KSJBP005 | 04F4 / 04F7 | 111AD4 | 111CC4 | aucune |
| KSJBP007 | 04F4 / 04F7 | 111B32 | 111D22 | aucune |
| KSJ3P008 | 0507 / 050A | 11204C | 11222C | aucune |
| KSJ3P010 | 0505 / 0508 | 111F2E | 11211E | aucune |

Conclusion limitée : aucun de ces deux registres n'est directement inclus dans les champs RAM directs de cette table 21. Ce contrôle n'exclut ni une copie indirecte vers un autre registre exposé, ni une autre table, ni une lecture mémoire séparée. Ne pas refaire ce balayage sans nouvelle hypothèse.

## Voie suivante

Le code applicatif comporte déjà la lecture mémoire courte 23/63 (mems2jprotocol.h, lignes 112–145 sur la base applicative), avec fenêtre documentée, contrôle de taille et association à une requête en attente. Il faut établir le sens de chaque bit, l'accessibilité des deux registres et l'exploitation sans restreindre le protocole commun à une liste d'identités. Une adresse spécifique inconnue n'est pas à deviner. Aucun résultat de lecture ECU de ces registres n'est fourni par ce lot.

Aucun nouveau DTC 61/19 (81 couples toujours programmés), aucun ajout de code, test, DLL, affichage ou workflow. Aucune commande ECU, compilation ou run manuel. Validation matérielle et non-régression non effectuées.
