# Lot 144 — raccordement du gestionnaire de commandes 2J

05/12/2026. Base aec41d0d0b6e442f233d82ee6a778baf0497b11c, branche fix-documentary-additive-session-161-20261118 vérifiée identique. AGENTS.md relu intégralement, lots 132, 140–143 et registre/index consultés. Aucun échange ECU.

## Intégration

- memsinterface.h/cpp : API directe thread-safe request2JDiscreteTest, cancel2JDiscreteTest et résultat discrete2JTestFinished. Un jeton monotone par demande; mutex court protégeant les paramètres et l'annulation, jamais tenu pendant les échanges série. Une seule demande active ou en attente. L'appelant doit confirmer les précautions physiques avant admission. Aucune condition d'identité firmware.
- Exécution par runServiceLoop sur le seul thread propriétaire de la session 2J, avant un cycle ordinaire et sans processEvents pendant la transaction; les autres générations empruntent leur chemin inchangé. Le protocole du lot 143 garde les contrôles frais session et régime et réalise la libération individuelle même si l'arrêt ou la déconnexion sont demandés. Annulation par jeton, une ancienne demande d'arrêt ne peut annuler une nouvelle demande. La fermeture attend le retour de la transaction; à la sortie, admission fermée puis purge de la demande non exécutée, sans émission.
- Résultat séparé par jeton : émission possible, ACK, refus, ambiguïté, état logique observé, retour normal accepté, récupération nécessaire. Aucune confirmation électrique inventée. Pas de modification des signaux historiques.

## Contrôle et limites

Inspection des points d'entrée et de sortie du worker, des flags de déconnexion/arrêt et des méthodes lot 143. Contrôles à exécuter ultérieurement : demande en double, jeton périmé, annulation avant émission/pendant maintien, fermeture pendant libération, refus de session, ACK tardif, perte du port, inconnus firmware, autres générations. Pas de test nouveau exécutable pour le thread ni de compilation; ces scénarios restent non validés. La validation matérielle et les précautions de chaque sortie restent nécessaires. Le raccordement des boutons et la confirmation des précautions par l'interface restent ouverts; pas de modification de l'affichage ni de la DLL. Aucun run.
