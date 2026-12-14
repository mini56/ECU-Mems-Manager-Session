# Lot 116 — prévalidation et conservation des réceptions pendant l'effacement DTC

04/12/2026. Base `d0bf9650a956351e98e6a5dbafc74e89a8faff07`. Branche `fix-documentary-additive-session-161-20261118` identifiée via la liste des références GitHub. AGENTS.md, REGISTRE.md, INDEX_PREUVES.md, lots 114–115 et rapports 44–45 consultés. Aucun nouveau balayage firmware.

## Défaut et correction ciblée

`memsinterface_dispatch.cpp` (base, lignes 103–127), `mems2jprotocol.h` (1484–1500, 1563–1600), `memsinterface.cpp` (486–542) : pendant l'effacement explicite, l'échange peut recevoir des réponses tardives 21 ou RAM 23, enregistrées dans la session. Le journal de l'acquittement utilise la copie antérieure à l'échange, puis le cache est remplacé par l'état postérieur ; si la session s'arrête avant le prochain cycle, les nouvelles réceptions ne sont pas garanties dans le journal structuré. Après annulation, le prochain cycle peut être entièrement sauté. Correction limitée au 2J : publier la preuve post-échange comme historique lorsque hasNewEvidence la distingue de la copie antérieure, avant l'acquittement existant et la mise à jour du cache, ou en cas d'annulation. Ne pas publier de nouvelles données live ; aucun changement de commande, délai, affichage, DLL, ni autre famille. En cas d'échec sans annulation, conserver le traitement de la prochaine boucle déjà existant.

Tests sources supplémentaires : réception tardive 61 inconnue et 63 liée à une fenêtre en attente, conservation JSON, comparaison des séquences, indépendance de la mesure de régime et de l'acquittement. Le contrôle utilise une fenêtre synthétique de 16 octets ADJMP002. Il ne simule pas le port série ni la connexion Qt du journal ; compilation et exécution non réalisées.

## Prévalidation du run

- CMakeLists.txt 186–195 : mems2j_protocol_selftest déclaré, lié à Qt5 Core et SerialPort, dépendance de l'application et POST_BUILD ; le test sera compilé et exécuté lors de la construction de la cible principale si ce chemin CMake est utilisé.
- Catalogue : 147 entrées complémentaires littérales, dont 80 RAM (63), toutes avec identifiant de traduction 0 et rawLabel direct. Consommateurs contrôlés : mems_structured_sample_qt.h 495–517, summarytab.cpp 686–715, rawpage.cpp 94–100, diagnosticpanel.cpp 773–785. Les traductions des nouveaux libellés restent à préparer ; ne pas modifier la présentation sans autorisation précise.
- Acquisition : les limites du lot 115 demeurent. Pas de mesure de cadence réelle, pas de réutilisation d'une réponse ambiguë, pas de nouvelle requête. Pas de preuve de récupération sûre après absence définitive d'une réponse RAM.
- Fonctions actives IAC/purge et adaptation : preuves de sémantique interne dans les rapports 44–45 et 111–112, insuffisantes pour une nouvelle commande matérielle sûre. Aucun raccordement de commande forcée non qualifiée.

Aucun run, compilation, test matériel ou publication déclenché. Contrôle statique seulement, pas de certification de parité PSCAN ni de non-régression globale.
