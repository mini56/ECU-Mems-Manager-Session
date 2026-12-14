# Lot 108 — corrélation des trames déjà reçues avant une lecture RAM

04/12/2026. Base `7d801aec264364e45dd0711270e4db8589e20863`. AGENTS.md, registre, index, lots 103/105/107 consultés. Périmètre MEMS 2J ; aucun nouveau balayage de firmware.

## Défaut confirmé dans le chemin de réception
Session::receive retourne immédiatement sur la première réponse attendue. Des octets supplémentaires peuvent rester dans m_receive, ou déjà être disponibles dans QSerialPort. Session::readCycle ouvrait ensuite Ram2JTracker::begin avant de traiter ces octets. Un ancien refus 7F 23 (sans adresse) déjà dans le tampon pouvait ainsi terminer à tort la nouvelle lecture. Un ancien 63 de même longueur pouvait aussi être projeté sous une nouvelle adresse. Scénarios déduits statiquement, pas une capture de doublons émis par le calculateur.

## Correction
- Extraction du parseur d'enveloppe existant dans takeFramedPayload, sans changement des règles de longueur, checksum, suppression de l'écho complet ou conservation des fragments.
- Avant une nouvelle requête absolue, Session::readCycle lit uniquement les octets déjà disponibles (aucune attente supplémentaire), puis consumeBeforeRam traite les trames valides sous le contexte précédent. Une réponse terminale peut résoudre une ancienne requête, mais les suivantes sans contexte restent dans les preuves brutes _ram_unattributed du lot 105, sans adresse ou valeur inventée. Les trames non RAM tardives restent dans la trace de communication, comme précédemment sans attribution à une autre requête.
- Un fragment encore incomplet ou une demande RAM non résolue diffère uniquement la nouvelle requête supplémentaire. Aucun blocage des 21, aucune adresse supposée, aucun changement de fréquence des 21, aucune restriction de firmware nouvelle. Vérification finale du tampon Qt, de l'annulation et du transport avant begin. Aucun envoi concurrent.
- Test source : refus orphelin et 63 déjà présents, fragment puis complétion, ancien pending + terminal + doublon + refus, nouvelle demande légitime, pending sans terminal, écho fragmenté suivi d'une réponse ordinaire. Le parseur est partagé par receive et le prétraitement. Pas de test compilé ni exécuté.

## Limites
Cette correction ne démontre pas une barrière de synchronisation physique : de nouveaux octets peuvent encore arriver après le contrôle, ou rester dans le matériel USB. Une réponse définitivement absente après émission ne libère toujours pas la corrélation. Ne pas supprimer la protection sur simple timeout, ne pas annoncer une reprise complète. Aucune mesure de vitesse réelle. 34 identifiants, 12 fenêtres, 81 correspondances DTC inchangés. Aucun changement de DLL, anciens libellés, affichage, autres familles, workflow, Setup, publication ni déclenchement de run. L'absence de preuve de commandes actives sûres signalée au lot 103 reste à examiner.
