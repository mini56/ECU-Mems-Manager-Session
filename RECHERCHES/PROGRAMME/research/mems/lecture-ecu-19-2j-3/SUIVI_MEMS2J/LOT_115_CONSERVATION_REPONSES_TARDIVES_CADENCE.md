# Lot 115 — conservation des réponses ordinaires tardives et contrôle de cadence

04/12/2026. Base `614dabfc7a604db11ca3c5d83df3d90b71e814ff`. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md, lots 104–108, 111 et 114 ainsi que rapports 44–45 consultés. Branche de travail comparée au lot 114 : identique avant modification.

## Défaut de raccordement établi

mems2jprotocol.h (base, lignes 965–976 et 1546–1570) : une réponse 61 valide mais non concordante avec la transaction courante était retirée du tampon sans rejoindre les preuves structurées; même perte des réponses 61 et 7F 21 déjà en attente dans le tampon avant la lecture RAM. Elles restaient dans la trace de communication, mais pas dans la preuve JSON du journal. Un 7F 21 78 (attente) ne doit jamais être interprété comme refus terminal.

Correction : conservation séparée du dernier paquet non attribué par identifiant explicite 61/XX ou motif 7F/21/XX, horodatage et séquence. Aucun changement de conversion, de DTC courant, d'identité courante, de refus attribué, de commande, de cadence, d'ancienne ligne d'affichage, de colonne ou de DLL. L'horodatage entre dans la journalisation et la preuve de communication, pas dans la fraîcheur des champs physiques. Tests sources : réponses tardives régime/DTC/ID inconnu, refus/attente, indépendance du décodage courant, JSON et preuve isolée; tests non compilés/non exécutés. Plusieurs trames d'un même identifiant dans un même cycle peuvent toujours se remplacer dans ce cache; la trace TX/RX demeure la preuve complète. Un 7F 21 terminal survenu pendant une autre transaction 21 demeure ambigu car il ne contient pas l'identifiant local; ce point n'est pas résolu ici. Une réponse tardive de même ID qu'une nouvelle demande reste également indissociable sans preuve supplémentaire.

## Cadence : analyse statique, pas une mesure

pollPlan et readCycle (base lignes 669–695, 1382–1455) : 34 identifiants, huit demandes nominales (régime + DTC, quatre sur neuf primaires, deux sur 23 complémentaires) et au plus une demande RAM par cycle. Une rotation primaire couvre ses neuf ID en trois cycles; une rotation complémentaire ses 23 ID en douze cycles; quatorze fenêtres RAM en quatorze cycles, soit 126 échanges nominaux si chacune aboutit. En l'absence de réponse aux huit premières, l'exploration peut monter à 34 demandes ordinaires. Budgets d'attente de réponse : 400 ms par échange; neuf échanges = 3,6 s cumulées de budget de réponse seul, 34 = 13,6 s hors RAM et hors temps d'émission. Ce ne sont ni des durées observées ni des délais garantis. Le budget d'émission s'ajoute; le temps des réponses réelles est souvent inférieur au plafond. L'abandon de lectures ou une liste noire par firmware ne sont pas des optimisations acceptables.

## Fonctions actives

Dispatch (memsinterface_dispatch.cpp base lignes 43–137) : effacement DTC dédié aux sessions 2J/3; déplacement IAC et actionneurs historiques exigent la session ROSCO. Rapports 44–45 et 111 : le sens des opérations IAC et purge est étayé, mais les formats d'acquittement, conditions de session, bornes opérationnelles et traitement de rupture restent à qualifier. Ne pas remplacer un réglage actif par une lecture passive ni réutiliser une commande d'une autre famille. Aucune commande nouvelle introduite.

## Limites

Pas de validation matérielle, compilation, run manuel, Setup ni publication. Pas de nouveau DTC. Pas de gain de vitesse mesuré. Les tests de non-régression et la comparaison de la branche restent nécessaires; contrôle statique du diff seulement.
