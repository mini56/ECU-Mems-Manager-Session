# Protections de commandes examinées — 01/12/2026

Révision de base : 5966445014002049eba21d22ac853881eef58f08. AGENTS.md : supprimer les bridages injustifiés, ne pas inventer d'adresses ni envoyer de commandes matériellement incompatibles. Ce relevé est limité aux chemins effectivement examinés.

| Fichier / fonction | Condition conservée | Justification |
|---|---|---|
| protocolcontext.h / allowsGenericCommand, allowsMutation | Mode normal confirmé pour les commandes historiques ; F0 autorisé en récupération | D1 en mode 4 a une autre signification et peut programmer la calibration. |
| memsinterface_dispatch.cpp / guardedClearFaults | Service structuré propre aux 2J/3, échange normal et réponse selon transport | Ne pas envoyer un octet ROSCO dans un dialogue structuré. |
| memsinterface.cpp / serviceInstrumentTest, finishInstrumentTest | Régime et signal vilebrequin nuls, contact, fraîcheur, exclusion des autres sorties forcées, temporisation et restauration | Eviter une sortie forcée en fonctionnement moteur, ou laissée active après interruption. Le test exige maintenant les champs de sécurité présents (80/01–02, 80/19, 7D/01 et 80/1B quand la représentation du contact le nécessite), pas une longueur totale arbitraire. Le worker applique la même interconnexion fraîche aux paires courtes sans structure rembourrée. Les commandes et la restauration sont inchangées. |
| mems218_tests.h / instrumentDocumented, instrumentSupported | Catalogue documentaire distinct de l'éligibilité par protocole | Les listes ROM ne sont pas un permis de commande. La compatibilité physique des sorties sur toutes les variantes reste à démontrer. |
| injectionramtest.cpp / exactNaReply, sendNormal, sendMode3, sendMode4, fastReadMode4Word | Identité stable, mode confirmé, lectures limitées aux adresses établies, retour au mode normal | Les adresses de mesure et les commandes changent selon mode et ROM. La lecture d'un autre emplacement ne prouve pas une valeur d'injection ; certaines commandes peuvent écrire. |
| mappedinjection.cpp / injectionRapidPlanForNa ; mappedinjection_maps.inc ; injection_mode4_rpm_profile.h | Carte et échelles associées ; retour à la lecture RPM normale lorsqu'aucune adresse RPM n'est établie | Ne pas inventer une adresse ou appliquer la carte d'un autre calculateur. |
| injectionramtest.cpp / phase 1 | Régime de 500–1500 tr/min | Condition de mesure au ralenti, pas une limite constructeur de sécurité prouvée. A auditer, ne pas présenter comme protection matérielle démontrée. |

Les listes de décodage de mems219_units.h, mems220_measurements.h et memsextendeddtc.h ne constituent pas une protection matérielle ; il faut établir les correspondances physiques des champs variant réellement selon ROM, sans bloquer la réception ou le traitement des champs communs. Les conditions non examinées et les variantes non vérifiées ne sont pas certifiées. Aucune commande, DLL, présentation ou configuration de CI modifiée par cet inventaire. Aucun test compilé ou matériel exécuté.

### Contrôles de réception structurée conservés

mems2jprotocol.h et mems3protocol.h : longueur annoncée exacte, somme de contrôle / XOR, préfixe de réponse et écho, délai maximal et annulation. Le plafond 96 n'était pas requis par le format d'un octet ; il est remplacé par la capacité 255. Les positions des champs ne changent pas. Une réponse positive n'établit aucune nouvelle mesure si les octets nécessaires sont absents. Aucune nouvelle commande ECU ni modification de DLL.

### Identité et cartographie RAM

Le nom D1 est opaque pour la lecture ordinaire. Une adresse RAM spécifique n'est sélectionnée que depuis l'identité réelle de la session et une cartographie établie, jamais depuis un libellé GUI différé ou normalisé. L'identité incohérente ne peut donc pas autoriser l'utilisation des adresses d'un autre firmware. Le chemin générique et les vérifications de mode existants restent en place. Aucun nouvel accès mémoire ni aucune nouvelle commande introduits.

02/12/2026 : mems80_reply.h exige la présence de chaque champ demandé, pas celle des octets sans rapport. Le contrôle réel de régime et de tension utilisé par le test RAM, la cohérence de la longueur et de l'écho demeurent ; aucune modification des commandes. Le seuil interne de réception natif dans librosco-x64/protocol.c reste en dehors de la modification autorisée de l'application.

02/12/2026, suite : les minimums de trame dans l'application sont remplacés par des vérifications d'octets individuellement présents. Les contrôles de régime et autres champs nécessaires au forçage des instruments restent exigés ; une paire sans champ de sécurité ne permet aucune commande. Dans le test rapide, la tension batterie n'est pas un interverrouillage (elle n'était utilisée que pour le rapport) ; l'absence de tension n'annule plus le contrôle du régime. Les confirmations de mode et de restauration ne changent pas.

02/12/2026 : `injectionramtest.cpp` lecteur rapide Mode 4 : la taille de réponse est déterminée par l'écho effectivement confirmé par F0 1E. Trois octets sans écho local, quatre avec ; contrôle strict du préfixe et de la taille, confirmation cohérente de DC/bloc. Les mêmes adresses autorisées, mode, exclusivité, délais et restauration sont maintenus. Aucun accès actif supplémentaire. Le seuil 500–1500 de la phase 1 est une condition d'expérimentation au ralenti, pas une preuve de sécurité matérielle. Les compatibilités physiques non démontrées ne sont pas déclarées acquises.

02/12/2026 — lecture permanente et test stationnaire Mode 4 : `MappedSerialContext` dissocie la trace du contrôle d'écho. La forme exacte F0 (50/14/1E) établit l'écho ROSCO une fois ; le K-Line conserve l'écho négocié. Toute incohérence ultérieure est refusée, et un écho du câble seul ne confirme pas DC/bloc. Mode, adresses, temporisation, exclusivité et restauration inchangés. Aucun essai matériel effectué.
