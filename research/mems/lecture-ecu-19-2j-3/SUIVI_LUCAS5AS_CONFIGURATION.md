# Suivi de la configuration Lucas 5AS — lot 01 — 12 décembre 2026

Base : branche fix/session380-traductions-integrales, commit 8e31d37c9c24d527f63f612a6c77030adf58af61.
Sources analysées localement, sans exécuter les binaires :
- Lucas5asTools.64.exe SHA-256 cc9f57a46367a151e5a67c12a6fda2ffee8598bf5e14073717c4eee3ad3352ab
- MemsMapper.EU2.64.exe SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc

Les tables de descripteurs sont concordantes dans les deux fichiers (code partagé, pas deux validations indépendantes).
Le type interne 0A est celui du Lucas 5AS (lecture normale 83); le type 0B relève du 10AS (lecture normale 9B).
Sources complémentaires : registre 31_ARCHIVE_LUCAS5AS_EEPROM_ANDREW_REVILL_20261121.md, documentation Portman diagnostics and configuring.md.
Aucune donnée EEPROM réelle, code de sécurité ou donnée de télécommande enregistrée.

## Tableau de suivi

| Fonction | Preuve | Code métier | Raccordement écran | Tests compilés / banc |
|---|---|---|---|---|
| Clignotants au déclenchement de l'alarme (lecture) | [x] | [x] | [ ] | [ ] |
| Voyant pile faible au déverrouillage (lecture) | [x] | [x] | [ ] | [ ] |
| Double appui en cas de pile faible (lecture) | [x] | [x] | [ ] | [ ] |
| Polarité du contacteur de capot (lecture) | [x] | [x] | [ ] | [ ] |
| Ouverture locale d'une image 5AS identifiée (256 octets) | [x] | [x] | [ ] | [ ] |
| Comparaison de ces quatre réglages | [x] | [x] | [ ] | [ ] |
| Lecture série de configuration 5AS | [ ] | [ ] | [ ] | [ ] |
| Identification interne/externe et date de fabrication | [ ] | [ ] | [ ] | [ ] |
| Autres réglages de carrosserie effectivement 5AS | [ ] | [ ] | [ ] | [ ] |
| Historique des alarmes spécifique au 5AS | [ ] | [ ] | [ ] | [ ] |
| Sauvegarde des paramètres nommés | [ ] | [ ] | [ ] | [ ] |
| Écriture et vérification de paramètres compatibles | [ ] | [ ] | [ ] | [ ] |
| Restauration des paramètres compatibles | [ ] | [ ] | [ ] | [ ] |
| Traductions de la future page | [ ] | [ ] | [ ] | [ ] |

## Résultats
- Les quatre réglages ci-dessus sont décodés dans lucas5asconfiguration.h ; deux polarités directes de pile, polarité inversée des clignotants, polarité du capot. Vérification des quatre descripteurs dans les deux exécutables.
- Le lecteur local est raccordé au worker 5AS dans lucas5asreader.h, mais aucun contrôle graphique ne l'appelle encore.
- La comparaison ne retourne que les champs modifiés ; aucune copie brute de l'image ni sauvegarde complète.
- Les tests synthétiques du décodeur sont ajoutés au selftest 5AS existant. Non compilés, non exécutés. Aucun essai matériel.
- Éclairage d'accueil, gestion intelligente de l'éclairage intérieur et seuil du capteur volumétrique : descripteurs 0B/10AS retrouvés. Ne pas les attribuer au 5AS sur cette seule preuve.
- Lecture série : début de preuve trouvé dans les binaires (routine distincte du mode normal), mais pas encore intégré. Vérifier séquence complète, sortie du mode et retour au diagnostic normal avant de raccorder une opération physique. Pas de commandes nouvelles dans ce lot.
- Règle AGENTS.md : aucune modification d'affichage, de DLL ou de workflow. Aucun run ni compilation demandé.

Les cases de code métier cochées ne signifient ni fonctionnalité accessible à l'écran ni validation matérielle. Prochain lot : lecture physique limitée aux paramètres de configuration identifiés, contrôle de fin de session et raccordement d'une page après autorisation précise de l'affichage.
