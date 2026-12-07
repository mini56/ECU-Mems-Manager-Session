# Plan de fiabilisation après essais réels SESSION 356 — 07/12/2026

Ordre utilisateur : suspendre toutes les recherches de nouvelles fonctions au T10-C (T10-B enregistré, T10-C non clôturé). Priorité absolue : connexion fiable, lecture fiable, cadrans et courbes stables avant présentation des défauts. Ne pas modifier MEMS 1.6, DLL, autres générations, ni lancer de run. Conserver protections, fonctions, mesures réelles et compatibilité firmware inconnu. Suivre dans l'ordre et afficher intégralement le tableau à chaque bilan. Ne cocher une ligne que sur preuve de son critère de fin. Ne pas masquer les défauts en gelant les aiguilles, en lissant artificiellement, en inventant des zéros ou en supprimant des fonctions. Préserver le plan 354 et l'historique.

| N° | Travail | Critère de fin | État |
|---|---|---|---|
| F01 | Pertes de connexion, reprise RAM | Cause établie, correction source et tests ciblés préparés, limites indiquées | ☐ En cours |
| F02 | Innocuité, accélération spontanée signalée, séquencement et intégrité des échanges | Audit commandes effectivement envoyées, absence de chevauchement, récupération sûre; origine de l'accélération non présumée | ☐ |
| F03 | Bouton Connecter principal | Comparaison chemins bouton supérieur / Test 2J, résultat correct et demande unique | ☐ |
| F04 | Indication de connexion | Texte exact « Connexion en cours », barre orange animée rapidement de droite à gauche, sans pourcentage, visible durant toute tentative, retirée sur résultat/annulation; message explicite en cas d'échec de connexion, sans assimiler une tentative intermédiaire ou une annulation volontaire à un échec final | ☐ |
| F05 | Acquisition et cadence | Vérifier réponses corrompues, refus 21 17/25, interrogations nécessaires à la page sauf enregistrement complet, sans restriction firmware | ☐ |
| F06 | Aiguilles disparaissant/réapparaissant | Cause des indisponibilités intermittentes prouvée, pas de fausse mesure | ☐ |
| F07 | Actualisation des cadrans | Données réelles disponibles et correctement actualisées, pas de zéro inventé ni gel artificiel | ☐ |
| F08 | Courbes et saccades | Continuité sur réceptions valides, ruptures véritables distinguées, cadence adaptée sans interpolation fictive | ☐ |
| F09 | Cohérence des mesures | Injection, allumage/Dwell, lambda, températures, batterie, MAP; unités et équipements effectivement montés, sans seuil ou conversion inventés | ☐ |
| F10 | Toutes les données et Toutes les mesures | Lecture lisible, une ligne par mesure, valeurs et défauts compréhensibles, sans suppression | ☐ |
| F11 | Page Erreurs | Libellés humains, nature et statut du défaut, octets techniques conservés en preuves; aucun défaut ECU masqué; distinguer équipement absent | ☐ |
| F12 | Page Analyse | Sélection automatique des bons fichiers, CSV/JSON et choix des courbes exploitables | ☐ |
| F13 | Actionneurs | Contrôles de sécurité et fonctionnement, sans nouveaux tests de recherche | ☐ |
| F14 | Validation finale | Compilation x64 sur ordre, nouveau numéro disponible, essai réel 2J puis contrôle 1.6 selon consigne | ☐ |

## F01 — Preuve initiale, archive utilisateur du 07/12/2026

Archive 2026-12-07_15-06-35-090_5f908739f2af4de18313aed4b077d44f_MEMS-2J.zip : trois journaux établis, deux tentatives non établies, trois fichiers mesures CSV/JSON. Analyse des RX contenant l'écho exact du TX suivi d'une réponse : 34 enveloppes non conformes en longueur/somme additive (18/10/6), dont 31 service 21 et 3 service 23. Le journal brut est conservé; les anomalies ne permettent pas d'attribuer la cause physique au câble, ECU ou PC.

| Heure RX | TX RAM | Anomalie | Dernière réponse ordinaire avant clôture |
|---|---|---|---|
| 15:09:04.340 | 05 23 00 05 1C 0C 55 | 14 octets au lieu de 15 après écho | 15:09:05.628 : 03 7F 21 10 B3 (refus valide) |
| 15:10:41.935 | 05 23 00 02 80 10 BA | somme attendue E6, reçue E4 | 15:10:43.254 : 61 32, valide |
| 15:12:01.223 | 05 23 00 05 35 02 64 | somme attendue 6A, reçue B5 | 15:12:01.753 : 61 0C, valide |

Événements MEMS2J_RAM_REPRISE_SESSION à 15:09:05.697, 15:10:43.327 et 15:12:01.817, suivis ERREUR_LECTURE et SESSION_TERMINEE. Source SESSION 356 : mems2jprotocol.h blob b730dcc4bda22d59bda0d73517c1fab3e3221ad3 lignes 1504–1520, 2484–2519; memsinterface.cpp 540–585; mainwindow.cpp 330–333. readCycle peut retourner true (réponse ordinaire valide) et demander une reprise RAM; le worker ferme alors la session sur recoverRam et émet readError malgré la communication encore fonctionnelle. Une réponse 63 n'écho pas son adresse : interdiction de libérer l'adresse sur trame corrompue, de supprimer le contrôle de somme ou de relancer 23 sur un autre contexte. Les mesures terminales des deux premières sessions enregistrent respectivement 1774 et 1195 tr/min. Troisième session : dernier fichier de mesures à 15:11:22.544, ne pas inventer RPM exact à 15:12:01.

Décision de correction ciblée à vérifier : différer la fermeture automatique pour reprise RAM en l'absence d'une mesure régime valide, fraîche et nulle du cycle courant. Conserver l'adresse RAM en attente, les lectures ordinaires, le chemin de récupération existant et ses protections; ne pas ajouter de balayage ou commande active. Si une page ne fournit pas de régime récent, reprise automatique différée; une déconnexion/reconnexion explicite sûre reste possible moteur arrêté. Cette mesure ne corrige pas la corruption physique des réponses; ne pas considérer la stabilité matérielle comme validée. F01 reste ouverte.

### F01-A — Première correction source enregistrée, 07/12/2026

- Production : [551555cb270f954bb898afa4dacf4b8c25052c04](https://github.com/mini56/ECU-Mems-Manager-Session/commit/551555cb270f954bb898afa4dacf4b8c25052c04), `mems2jprotocol.h`, blob 75acf89891ee7d68933d799279ae44e1716393b6. Condition supplémentaire de reprise RAM automatique : disponibilité explicite du régime, réception valide du cycle courant, fraîcheur existante (3 s), conversion numérique réussie et régime nul. Les réponses ordinaires continuent; le contexte RAM en attente, l'intégrité, le budget de récupération et les protections actionneurs ne sont pas modifiés. Aucune nouvelle commande envoyée, aucune restriction de connexion par firmware. Reprise différée si régime inconnu, non nul, ancien ou invalide; possible ultérieurement si le régime nul est effectivement lu et la demande de reprise demeure justifiée. Une page sans lecture de régime récente peut nécessiter un retour sur une page qui la fournit ou une reconnexion explicite moteur arrêté. Les valeurs RAM non confirmées restent indisponibles, jamais inventées.
- Tests source : [de9a780a36148d6a2ba43914af2f63877c706bd9](https://github.com/mini56/ECU-Mems-Manager-Session/commit/de9a780a36148d6a2ba43914af2f63877c706bd9), `mems2jprotocol_test.cpp`, blob f12921b86014c33b1a45703c7e39b7dc06ffa65d. Vérifie régime absent, 1774 et 1195 tr/min, zéro actuel, zéro ancien, périmé, invalide et non numérique, les trois enveloppes RAM endommagées de la capture et le refus ordinaire valide. Fichiers relus après écriture; aucun test compilé ni exécuté.
- Décision de sécurité conservatrice : ne pas provoquer de réinitialisation de session pour une lecture complémentaire défaillante lorsque le moteur tourne ou que son arrêt n'est pas établi. Ce n'est pas une preuve d'innocuité des communications, ni une correction de la corruption des trames. L'accélération signalée reste non attribuée; vérifier avant un autre essai moteur tournant.
- Restant F01 : analyser cause de la corruption (réception, cadence, liaison) et la récupération des champs réellement disponibles; vérifier par relecture des échanges et tests préparés que la communication ordinaire ne s'interrompt plus pour une seule lecture complémentaire, sans perte de fonctionnalité ni fausse valeur. Les autres causes de déconnexion restent à vérifier. F01 ouverte; F02 à F14 non commencées. Aucun changement UI, DLL, MEMS 1.6, workflow ou numéro de version, aucun run.
