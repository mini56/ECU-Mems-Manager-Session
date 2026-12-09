# MEMS 2J — preuve nouvelle dans MEMS Mapper EU2 : assistant de réglage mécanique du ralenti

09/12/2026. Base 54f8b205db23cfccda1deb0285ae29a14898506f. Source : MemsMapper.EU2.64.exe fourni par l'utilisateur, PE32+ x86-64, SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc. Inspection statique locale avec objdump et lecture des métadonnées RTTI ; aucune exécution de l'exécutable, aucune copie du programme tiers dans le dépôt. Les adresses de ce rapport sont des VA de l'exécutable PC, pas des adresses ECU. Acquis T03, T06, lot 122 et preuve précédente réutilisés.

## 1. Distinction des réglages dans le programme tiers

- Métadonnées RTTI : TServiceAdjustmentsRoverMems19Form.IdleDecayAdjustmentButtonClick, VA B11AA0, table fichier 710535 : envoi de l'identifiant de commande fourni par le bouton au helper 8195A0, avec intitulé service adjustment command. Réponse index 1, soustraction de 40 (B11B40), affichage numérique. Cette routine appartient au 1.9, non au dialogue K-Series.
- TServiceAdjustmentsRoverKSeriesForm : méthodes d'augmentation et diminution de richesse, avance et régime ; le gestionnaire IdleSpeedIncreaseButtonClick est à B0FAF0. Aucun gestionnaire IdleDecayAdjustmentButtonClick identifié dans cette classe.
- TStandardMems3.LearnIdleDeadbandPosition, VA 87F600 : avant l'envoi, test du bit correspondant au type de calculateur avec masque 0C (87F6C3, constante 87F946), branche d'exception si vrai. Si les gardes passent, un paramètre 82 est construit et associé au service 31 à 87F798–87F7B0. Ne pas transposer 31 82 au 2J : absent des services 31 étudiés. Le mapping complet des types internes du logiciel tiers n'est pas réétabli dans ce lot.

## 2. Fonction réellement trouvée : Adjust Throttle Stop

ToolsAdjustThrottleStopScrew1Click B71C80 construit le dialogue FThrottleStopForm (B362C0) et son traitement (B37C90). Le worker B38740 appelle Connect (86B430, B389A0), DiagnosticSession (8715B0, B38AEB), puis ParamsToMessage (8664B0) et SendMessage (86FD40). Attribution des quatre helpers par métadonnées RTTI et références directes.

| Requête utile (sans encadrement) | Site de construction | Rôle d'après le code et son texte de diagnostic |
|---|---|---|
| 21 09 | B38B55 / B38B6E | régime |
| 21 01 | B38C5B / B38C74 | température LDR |
| 21 02 | B38DCE / B38DE7 | température huile |
| 21 0F | B38ED4 / B38EED | état moteur |
| 21 15 | B39009 / B39022 | charge électrique |
| 21 12 | B3914D / B39166 | position IAC |
| 30 B5 FF | B392D4 / B392DE / B392F8 | forçage de la régulation pendant le réglage de la butée |
| 21 09 | B393D5 / B393EE | surveillance régime |
| 21 15 | B39517 / B3952D | surveillance charge |
| 21 12 | B39652 / B39668 | surveillance position IAC |

La branche active construit exactement deux octets de paramètres B5 FF, puis SID 30 et appel du constructeur à B39302. Le texte associé est « adjusting throttle stop » à B39F38. La boucle interne revient vers B3927F (B39840) si l'indicateur contrôlé reste nul ; une boucle externe revient vers B38B0F (B3995F). Le programme tiers renvoie donc B5 FF pendant la procédure, pas une commande incrément/décrément de id_dbpos. Le réglage physique reste à la charge de l'opérateur. Ce chemin fournit enfin une utilisation diagnostique concrète de B5, en complément de T03 et de la preuve des neuf ROM. Le test B5 n'est pas à assimiler au test B2.

Contrôles du dialogue : B36849–B3690C compare la position reçue aux bornes 0x20 et 0x34, bornes internes de cet assistant et non course universelle d'un IAC. B3970E contrôle le régime > 500, B39721/B39732 vérifient deux indicateurs. Les comparaisons de température et les autres conditions du logiciel tiers sont à interpréter avec leur conversion et montage exacts avant une intégration. Aucune valeur arbitraire transférée dans le programme.

La fin du worker appelle B3ACF0, y compris via B39CF0 (sortie exceptionnelle). Le callback clôture l'activité de l'interface et traite les erreurs. Aucun 30 B5 00 ni service 20 explicite trouvé dans le corps B38740–B399EB ; l'effet de la destruction de l'objet de communication et des autres appels indirects reste à démontrer. Ne pas conclure de cette observation que le tiers garantit le relâchement, et ne pas recopier une boucle illimitée. Les limites déjà prouvées T03-A/B (refus possible de B5, libération globale, retour à gestion naturelle à contrôler) restent applicables.

## 3. Conclusion pour les deux boutons actuels

La procédure d'atelier est maintenant identifiée dans un outil existant et son ordre actif est démontré. Elle ne modifie pas directement la position de base mémorisée par deux boutons +/−. Elle ne remplace donc pas ces boutons sans décision explicite sur leur rôle et présentation. Ne pas prétendre avoir trouvé une commande d'écriture du mot appris. Réutiliser la preuve de B5 pour une éventuelle procédure atelier autorisée ultérieurement, avec validation de l'arrêt/retour normal et sécurité moteur. Aucun filtrage firmware, aucune écriture arbitraire RAM, aucune commande ECU, code de production, DLL, affichage, test compilé ou run modifié.

Complément distinct : contrôle des 9 BIN de la table ROM C9 (lot 122), offsets +18/+19 : 00 50 dans les neuf images, soit 40 pas initiaux. C9 reste une remise à zéro de page et non une correction +/- indépendante. Aucun nouveau résultat matériel.
