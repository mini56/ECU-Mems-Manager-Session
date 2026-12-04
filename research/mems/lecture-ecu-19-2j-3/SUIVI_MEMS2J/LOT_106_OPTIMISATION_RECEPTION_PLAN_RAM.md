# Lot 106 — optimisation de la réception série et du plan RAM

04/12/2026. Base `c4ff8ed2ff77d182c120f058eecd84e0d3336410`. AGENTS.md, registre, index et lot 105 consultés. Aucun nouveau balayage ROM ou DTC. Périmètre MEMS 2J uniquement.

## Changements sources
- mems2jprotocol.h, Session::receive : le code appelait systématiquement waitForReadyRead(qMin(60,remaining)), même si le tampon de QSerialPort contenait déjà des octets. La lecture des données disponibles ne nécessite pas d'attendre un nouvel événement. Choisir désormais un délai de blocage nul lorsque bytesAvailable()>0, sinon conserver exactement le minimum de 60 ms et du budget restant. L'appel traceReadAll et les tests de longueur/checksum, d'écho, de corrélation 23/63, de délai et d'annulation restent en place. Ne pas prétendre que chaque échange économise 60 ms : c'est une borne du bloc d'attente évité, non une mesure.
- Ram2JTracker::begin/synchronize/reset : le plan des fenêtres était reconstruit à chaque tentative RAM. Mise en cache locale du plan documenté, reconstruction seulement au changement d'identité et effacement au reset. La requête déjà en attente conserve sa propre copie et son invalidation introduite au lot 104. Aucune adresse, longueur, donnée, conversion, ordre de rotation ou condition de lecture ordinaire modifiée.
- Tests sources ajoutés : choix du délai selon octets et budget, ordre exact de 2 rotations pour chacune des 9 cartes (216 requêtes synthétiques), réponse terminale, identité inconnue sans réutilisation d'adresse, lecture ordinaire préservée, reset et reprise.

## Gain statique et limites
- Pour une rotation complète et une identité stable initialement vide : construction du plan 12 fois auparavant, 1 fois maintenant (11 reconstructions évitées sur 12, 91,7 % des constructions). Pas un gain de 91,7 % sur la communication.
- Les 34 identifiants ordinaires, 8 requêtes ordinaires nominales par cycle, 12 fenêtres RAM, 108 requêtes nominales par rotation RAM sont inchangés. Aucun allongement de fenêtre, réduction de mesure, mise en liste noire ou envoi parallèle.
- Une requête réellement envoyée sans réponse terminale reste en attente conformément aux preuves des lots 74/104/105. Aucun nouvel élément ne permet de lever cette protection; ne pas prétendre la reprise résolue.
- Une fusion de fenêtres RAM changerait les octets et adresses affichés dans les données brutes; non appliquée en l'absence d'autorisation de modification de cette présentation. Une mesure de latence sur ECU et des essais de fragments/échos réels restent nécessaires.
- Tests ajoutés non compilés ni exécutés. Contrôle statique seulement, aucun gain réel mesuré. Aucune DLL, ancien libellé, présentation, autre famille, workflow, Setup, publication ou déclenchement manuel. 81 DTC standard conservés.
