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
