# Lot 105 — Reprise partielle de rotation RAM et conservation des preuves de transport

04/12/2026. Base `1ab2623455bec72839ef7bdc0d94a2217bf36368`. AGENTS.md, registre, index, lots 74/104 et rapports 36/37/38/49/50 relus. Pas de nouveau balayage DTC. Contrôle ciblé ADJMP002 ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Preuves et limites de reprise

Le service 23 ADJMP002 est appelé directement à 10BB3A dans le répartiteur, copie la mémoire vers le tampon commun 0546 à 10C032–10C03C, construit son checksum à 10C07E–10C088 et retourne à 10C090. Les six appels du répartiteur 10BA0A (10CB72, 10CD2E, 10CD54, 10CDAE, 10CDD4, 10CE00) sont suivis du bit de transmission et de l'appel à 10D734. Le refus commun 10BD96–10BDC4 utilise aussi ce tampon. Cela établit la construction synchrone d'une réponse dans cette ROM, pas l'absence de réponse tardive, de doublon ou la vidange du transport USB sur tous les ECU. Aucune preuve suffisante pour libérer une lecture réellement émise sur simple délai ou après un 61 arbitraire. Ne pas introduire de seconde lecture absolue concurrente ni de réinitialisation automatique de session non qualifiée.

Défaut indépendant confirmé dans les sources : Session::exchange renvoyait Timeout aussi bien avant toute écriture que pour une réponse réellement absente. Session::readCycle conservait dans tous les cas l'attente de Ram2JTracker, même si aucune requête n'avait pu être soumise. Désormais, distinction du cas prouvé sans soumission (annulation/transport indisponible avant write, trame vide ou retour write de zéro) et de toute écriture ambiguë (retour négatif, partiel, échec de vidange ou délai de réponse). Le premier libère la rotation sans créer de réception; le second garde la corrélation unique et les protections précédentes. Les autres fenêtres peuvent donc reprendre au cycle suivant dans le premier cas. Aucune nouvelle commande ni temporisation inventée. Le cas d'une absence définitive après émission réelle reste ouvert.

Autre perte : Ram2JTracker::accept écartait les 63/7F23 sans demande en attente et les 7F2378 non terminaux. Conservation désormais dans le JSON existant (dernière preuve positive, négative orpheline et attente par session, heure et séquence, contexte de demande seulement lorsqu'il existe). Les trames restent brutes, ne créent ni adresse supposée, ni valeur, ni défaut, ni nouvel élément d'affichage. Le journal de communication brut reste la source de tous les événements, la map conserve les dernières occurrences par catégorie. Les données ordinaires et les DTC ne sont pas modifiés.

## Cadence : référence de calcul, pas mesure de gain

La capture 340 documente 980 réponses positives ordinaires et 20 refus; aucun temps de rotation RAM matériel n'est établi dans ce rapport. Plan actuel : 34 ID ordinaires, 8 requêtes nominales par cycle et une RAM au maximum, douze fenêtres RAM. Une rotation RAM nominale consomme 96 requêtes ordinaires et 12 RAM, hors reprise et délais. Aucune cadence ni longueur modifiée ici, aucun gain global mesuré. Les protections après absence de réponse ne sont pas supprimées arbitrairement.

## Vérification

Modifications limitées à mems2jprotocol.h (Ram2JTracker::accept/releaseUnsent, Session::readCycle/exchange) et au test synthétique de mems2jprotocol_test.cpp (libération sans envoi, absence de faux reçu, réponse orpheline, pending, JSON, refus terminal). Tests non compilés/non exécutés; cas réel d'échec de write non simulé dans le transport Qt. Pas de certification multi-ECU ni validation matérielle. Aucun changement de DLL, anciens libellés, disposition, autres familles, workflow, Setup, publication ou déclenchement manuel. 81 correspondances DTC inchangées.

Suite : preuve d'une barrière de reprise pour une requête émise sans réponse, optimisation mesurable de la cadence, fraîcheur rapport, fonctions actives et traductions.
