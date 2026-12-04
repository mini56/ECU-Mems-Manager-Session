# Lot 124 — preuve de réception de la trame C9

04/12/2026. Base 084f548a9b613247593f1b2c6640b37fdf84dcdb. AGENTS.md et registre relus. Nouvelle vérification du récepteur amont, archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, neuf ASM complets. Complète les lots 122 et 123.

| ROM | Longueur courte +2 | Comparaison checksum | Accumulateur | Répartition 31 / appel |
|---|---|---|---|---|
| ADJMP002 | 10D480 | 10D552 | 10D696 | 10C31A / 10C37A |
| ADJMP003 | 10D588 | 10D65A | 10D79E | 10C422 / 10C482 |
| KMJ7P003 | 10E7F8 | 10E8CA | 10EA0E | 10D692 / 10D6F2 |
| KMJ7V001 | 10F2BA | 10F38C | 10F4D0 | 10DEE2 / 10DF40 |
| KSJ3P008 | 10DB8E | 10DC60 | 10DDA4 | 10C8EE / 10C94E |
| KSJ3P010 | 10DA36 | 10DB08 | 10DC4C | 10C8D0 / 10C930 |
| KSJBI009 | 10D63A | 10D70C | 10D850 | 10C4D4 / 10C534 |
| KSJBP005 | 10D614 | 10D6E6 | 10D82A | 10C4AE / 10C50E |
| KSJBP007 | 10D63A | 10D70C | 10D850 | 10C4D4 / 10C534 |

Les neuf récepteurs masquent le premier octet par C0 et 3F. Pour 02 : format court, longueur utile 2, compteur cible 4. La routine d'accumulation stocke chaque octet et additionne sur 8 bits. Le compteur est comparé à longueur totale moins 1 avant de traiter le checksum. ADJMP002 : 10D480–10D4AE, 10D51E–10D57C, 10D696–10D6BC. Calcul : 02+31+C9=FC. Après trois octets le quatrième est comparé au cumul et accepté. Les répartiteurs 31 lus dans les neuf ASM prennent le sélecteur au troisième octet du tampon et ne vérifient pas de longueur spécifique supplémentaire dans cette branche. Les routines C9 à deux BSET et RTS établies au lot 122 ne lisent pas de paramètre. Le cas KMJ7V001 conserve son contrôle d'accès ECU. Les tests de longueur 3 du lot 49 appartiennent au service 30 et non au service 31. Réponse positive constructeur du lot 46 : 02 71 C9 3C. La trame existante 02 31 C9 FC est donc confirmée par inspection statique, sous réserve d'une session acceptée par l'ECU.

Code : conserver le raccordement C9 du lot 123, documenter sa preuve, renforcer les tests synthétiques du format de requête et réponse, longueur et checksum invalides. Aucun nouveau contrôle de firmware, changement DLL, affichage, autres familles ou workflow. Aucun test compilé ni exécuté, aucun run, aucun envoi ECU. La preuve statique du format ne remplace pas la validation matérielle de la session et des effets réels de la réinitialisation.

**Audit lot 125 :** les preuves de réception générale avaient déjà été enregistrées au rapport 50 ; ne pas recompter cette vérification comme une nouvelle découverte. Seule l'application au chemin C9 est complémentaire. Voir [lot 125](LOT_125_CORRECTION_VALIDATION_C9.md).
