# SESSION 249 — Cohérence du diagnostic et de l'IA

Deux corrections regroupées : 1) en MEMS 2J/3, une lecture DTC partielle ne peut plus retirer les défauts précédemment confirmés de la référence d'alerte ; seuls les nouveaux défauts positivement décodés enrichissent une référence valide, et seule une lecture complète la remplace. 2) une demande explicitement relative à une autre génération ne réutilise plus les mesures RAM ou le chemin générique des valeurs du calculateur courant ; recherche documentaire conservée, sinon donnée non disponible. Pas de restriction de famille ou firmware dans les commandes, aucune DLL modifiée.

Le 249 est lancé avec une étape Linux légère distincte qui attend la fin du run 248 exact (46201420698, f965c2cfb1868e59c05ca829a311a9fd0e0a0d38). Cette étape ne compile rien et ne lance aucun test. La compilation Windows n'est autorisée qu'après succès du 248 ; en cas d'échec, annulation ou expiration de la surveillance, elle reste bloquée. Pas de groupe partagé pour le run en attente, afin de ne pas évincer le 248 déjà en attente (GitHub ne garde qu'un run pending par groupe). Aucun Setup, index, distribution ou nouveau test. Contrôle statique seulement ; les deux corrections sont réunies pour éviter un 250 artificiel.

## Résultat
Run 46201623489 terminé success : prérequis 248 et compilation Windows, contrôles ciblés réussis. Pas de validation matérielle.
