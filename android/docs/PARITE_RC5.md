# RC5 / EC5 — correspondance Android et programme PC (A175)

Périmètre fourni par `rc5protocol.h` et la colonne SRS de `othercontrolunitstab.h` de la base Windows. Aucune nouvelle commande ni programmation d’airbag.

| Fonction du programme PC | Android |
|---|---|
| Connexion, réveil, ping 00 | Session USB 2400 8N1, annulable, preuve de réception ECU |
| Identification EE | Auto au démarrage puis à la demande ; type, configuration, octets reçus, code-barres de 4 octets, signalement si moins de 15 octets |
| Lecture 33 | Automatique une fois après connexion puis bouton de nouvelle lecture ; état complet/partiel explicite |
| Complément 3C | Seulement si 33 complet et non vide ; association par décompte égal, unité non établie |
| Effacement normal C3 | Confirmation séparée, nouvelle lecture initiale complète, acquittement exact, relecture obligatoire |
| Surveillance de la liaison | Ping 00 lorsque libre, délai nominal 500 ms après opération, deux échecs consécutifs terminent la session |
| Sauvegarder journal SRS | Journal local des échanges et export ZIP de la session ; rapport TXT associé |
| Aide branchement et utilisation | USB OTG uniquement, aide SRS dédiée et avertissements |

Le code-barres n’est pas un VIN et la configuration reçue ne démontre pas la présence physique des allumeurs. Le code suit le chemin de diagnostic connu du PC ; ni la stabilité USB réelle ni chaque variante de boîtier ne sont validées. Aucun test ni build exécuté. Pas d’accès aux données de choc, programmation ou commande d’allumeur.

## Complément Android — journal et comparaison SRS (2 janvier 2027)
- Le panneau RC5/EC5 possède désormais deux commandes locales : historique des rapports SRS et export dédié du journal de communication `.log`, filtrés par la famille réellement inscrite en première ligne. La copie est effectuée après déconnexion, en flux, puis relue et comparée par SHA-256 et taille. Une erreur de destination est signalée ; aucune commande de calculateur.
- La table des défauts indique explicitement une lecture sans enregistrement ou partielle et affiche la valeur 3C lorsqu'elle est associée, sans unité supposée. La charge utile d'identification et la configuration déclarée sont présentées sans conclure à l'état physique.
- La comparaison avant/après de l'effacement DTC normal existant exige l'acquittement et deux lectures complètes. Elle compte les codes exacts, y compris les doublons, encore reçus, absents à la relecture et nouveaux. Les changements de code actif/historique restent distincts. Une interruption ou lecture partielle ne valide pas de comparaison. Aucun effacement de collision ni nouvelle commande.
- Aide et libellés en huit langues. Les essais de communication sur véhicule restent à faire ; compilation complète de ce lot à demander.
