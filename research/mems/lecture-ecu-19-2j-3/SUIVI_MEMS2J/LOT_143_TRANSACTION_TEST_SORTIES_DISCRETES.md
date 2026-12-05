# Lot 143 — transaction active temporisée des huit sorties discrètes

05/12/2026. Base 989c22df571460ed7254240f23a6ea6095733153. Branche fix-documentary-additive-session-161-20261118 vérifiée identique à la base avant modification. AGENTS.md relu intégralement, index et rapports 46, 49, 65, 127, 132, 140–142 consultés. Aucun échange avec ECU réel.

## Raccordement transport

- mems2jprotocol.h : Session::testDiscreteOutput utilise le propriétaire série existant, sans nouveau port ni firmware autorisé par liste. Huit sorties A1/A3–A9, test en marche ou arrêt forcé, puis libération individuelle 00. Aucun appel de cette méthode par l'interface dans ce lot.
- Préconditions : lecture fraîche 61/18 (niveau 3, masque 30/04 démontré aux lots 49/65) et 61/09 (régime zéro, mesure commune déjà décodée); pas d'élévation de session ni de contournement. L'immobilisation du véhicule et les précautions physiques restent à faire respecter par l'appelant. Ne pas extrapoler une donnée absente.
- Durée de maintien côté PC de 1 s à partir du début de la transaction, reprise du délai du test existant memsinterface.cpp, avec vérification d'annulation toutes les 10 ms pendant l'attente. La lecture de confirmation et les délais de transport peuvent retarder la libération; ce n'est pas une borne physique de durée ECU. Aucun réarmement.
- Après émission possible, même en cas d'annulation ou ACK incertain, tentative de retour normal individuel tant que le port est utilisable. Si refus explicite initial ou absence certaine d'émission, aucune modification supplémentaire. L'annulation manuelle et la demande de déconnexion doivent laisser cette transaction terminer son nettoyage borné avant la fermeture effective du port.
- ACK strict 70/ID, distinct de la lecture facultative de masque/valeur et de la confirmation électrique. Un ACK de démarrage tardif après un timeout a le même ID qu'un ACK de libération (lot 46) : marquer la libération ambiguë, jamais la présenter comme confirmée. Un retour logique contradictoire empêche de créditer la libération. Sans carte RAM, ACK non ambigu possible mais aucun état électrique/logique déclaré confirmé. L'incertitude bloque tout nouveau test discret dans la session, pas les lectures, la connexion ou les autres générations. Un nouveau dialogue ne constitue pas à lui seul une preuve de libération électrique.
- Aucun test de réarmement automatique ni sortie de session globale silencieuse. Une rupture du lien peut empêcher la libération; arrêt physique non garanti.

## Contrôles et limites

Tests sources ajoutés dans mems2jprotocol_test.cpp : niveau session, régime, trames tronquées/incorrectes, ACK sans lecture, trois états et ACK ambigu. Aucun test compilé ni run. Ces vecteurs testent les décisions pures, pas l'intégralité des échanges série ni la temporisation. Inspection des changements : ajouts ciblés dans le transport et les tests; aucun changement DLL, affichage, anciennes générations ou workflow.

Reste à raccorder : dispatch de la transaction sur le thread propriétaire 2J, arrêt individuel via l'annulation, fermeture ordonnée, préconditions matérielles et remontée fidèle des résultats dans les commandes autorisées. IAC, purge, injecteurs/bobines, instruments restent distincts. Aucune validation matérielle.
