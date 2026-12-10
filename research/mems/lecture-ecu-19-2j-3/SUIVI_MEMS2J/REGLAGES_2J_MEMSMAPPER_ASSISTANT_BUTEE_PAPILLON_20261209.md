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

## 5. Complément — session d'entrée et sortie de l'assistant (09/12/2026)

Même EXE fourni, SHA-256 revérifié. Désassemblage x86-64 statique et RTTI. Aucune exécution ni communication réelle. Nouveaux chemins examinés, sans refaire les recherches des boutons ou producteurs id_dbpos.

**Entrée exacte : 10 A0.** B38AE2 charge l'objet de communication du worker (+68), B38AE6 met DL=0 et B38AE8 R8=0, appel B38AEB vers DiagnosticSession 8715B0. Ce wrapper transmet le sélecteur 0 à 870CA0 (8715D9). La branche 870D7F–870D9C sélectionne ce mode, construit le paramètre unique A0 à 870DEF et le SID 10 à 870DFD, appelle ParamsToMessage à 870E07, SendMessage à 870E3E. Aucune sélection de session 86/85 dans cette voie. C'est l'entrée effectivement utilisée par l'assistant, et non une extrapolation depuis le service 30.

**Sortie de l'assistant : fermeture et arrêt des renouvellements.** RTTI TThrottleStopForm : DoneButtonClick B37960 appelle Close (751A20) à B37970. FormCloseQuery B36500 appelle le traitement parent puis pose l'indicateur d'annulation +C82 à B36530 et autorise la fermeture à B3653B. Le worker teste ce même indicateur à B38A84, B39858 et B398AC ; le dernier test prend le chemin d'exception/annulation. Le callback final B3ACF0, transmis à B3998B–B399A7 en sortie ordinaire et B39D1C–B39D38 dans le finally, appelle Hide (7521F0) et Close (751A20) à B3AD1B/B3AD2B. Le reste de ce callback traite l'interface et les erreurs ; B57AC0 avec argument nul efface le pointeur +C18 (B57AD9). Il ne construit pas de message B5. Le callback B3A830 est l'autre étape d'état de l'interface après tentative de connexion, non un ordre de libération ECU.

**Destruction des communications :** RTTI du TThrottleStopThread donne Destroy B37ED0 ; le destructeur retire le pointeur +68 et le libère à B37F13. Le helper 40FCC0 appelle le destructeur virtuel à VMT-20. Le type TStandardMems3 a VMT 856070, slot -20 = 89B640, partagé avec TMems (VMT 7EA440). Le chemin de destruction 89B640–89B74C ferme le transport selon son type (89B690 appelle 7D2E70, RTTI Close à 7CEFF2), libère les objets +20/+10, puis appelle le destructeur parent. 7D2E70 appelle AbortAllAsync 7D44A0, ferme ses ressources et appelle une méthode virtuelle du transport +B0. Aucun constructeur ParamsToMessage ni SendMessage explicite dans ces corps. Le constructeur du worker choisit néanmoins la classe de communication via un pointeur d'usine indirect B37D91 ; l'ensemble des éventuels sous-types et callbacks du transport n'a pas été tracé. Ne pas déduire une garantie d'absence de toute trame de sortie de ce seul parcours.

**Conséquence :** le chemin inspecté établit 10 A0, renouvellement B5 FF, puis interruption du worker et libération de l'objet de communication. Aucun ordre explicite de retour normal supplémentaire établi dans l'assistant. La gestion de l'expiration du forçage est démontrée indépendamment dans les neuf ROM (T03-B et lots 52/127) ; ne pas assimiler arrêt des renouvellements à confirmation de libération. Pour un éventuel assistant intégré, les protections existantes exigent vérification de la libération effective, y compris si B5 00 est refusé ; ne pas copier aveuglément le mécanisme de fermeture tiers. Aucune nouvelle commande +/- de id_dbpos trouvée. Aucune modification du code, DLL, affichage ni run. Les deux boutons restent ouverts.

## Complément du 10/12/2026 — identification certaine des deux familles 2J dans les gardes de MEMS Mapper

EXE utilisateur MemsMapper.EU2.64(2).exe, SHA-256 97a2fb47643b4f9ae9c1b9cbbe074c8472b7247c8fca00868b1f8f69ef1c47fc, relu directement. Pas de nouvelle analyse des 54 producteurs déjà étudiés. RTTI TEcu.TFamily, offset fichier 0x49887d–0x4988f4 : enum minimum 0 maximum 13, noms successifs mfRoverKSeriesLucasPektron (0), mfRoverKSeriesBmwEws (1), mfRoverMems2J4Cyl (2), mfRoverMems2J6Cyl (3), mfRoverMems19 (4). RTTI FFamily à l'offset fichier 0x458c7d : référence de type 0x899478, offset d'objet 8, confirmée par le second descripteur FFamily à 0x49900a. Dans LearnIdleDeadbandPosition (VA 0x87f600), lecture FFamily à 0x87f6b5, masque 0x0C à 0x87f946, branche conditionnelle 0x87f6d6 ; pour familles 2 et 3 le bit est présent et le chemin 0x87f6d8–0x87f740 lève l'erreur « %s is not supported by %s ECUs.%s » (texte UTF-16LE VA 0x87f8bc) avant le constructeur 31 82 situé 0x87f798–0x87f7b0. Même exclusion pour ForceIdleAirControlValve (VA 0x884830), masque 0x0C à 0x884b76, branche 0x884906, exception 0x884908–0x884970, avant la construction 31 C9 à 0x8849c8–0x8849e0. La garde de ces deux méthodes est donc maintenant attribuée aux deux variantes 2J sans ambiguïté. Ce n'est pas une règle d'autorisation par firmware à reproduire dans notre code ; cela établit que ces chemins précis de l'outil tiers ne fournissent pas la fonction cherchée. Le dialogue de réglages 1.9 est le seul porteur du gestionnaire IdleDecayAdjustmentButtonClick identifié. Pour le 2J, l'assistant mécanique 30 B5 FF est une autre opération, ni incrémentation ni décrémentation du mot appris. Ne pas substituer C6, B2, C9 ou B5 aux deux commandes attendues. La documentation PSCAN https://pscan.uk/features/mems2j.html décrit elle aussi une procédure de réglage du pas-à-pas, pas une preuve d'écriture directe du mot appris. Les boutons restent non réalisés en 2J ; aucune nouvelle commande +/- démontrée. Pas de modification de production, DLL, affichage, test ni run. P01/P04/P08/P10/P12 inchangées.
