# Dossier permanent de suivi — MEMS 2J

**ORDRE DU 04/12/2026 APRÈS LE LOT 86 : RECHERCHE DES PANNES EXCLUSIVEMENT. ARRÊT DES RECHERCHES SUR LE FONCTIONNEMENT INTERNE DU CALCULATEUR ET SUSPENSION DE L'INTÉGRATION DES RÉSULTATS ACTUELS JUSQU'À NOUVEL ORDRE EXPLICITE.** Priorité aux sondes et capteurs, puis aux autres organes et pannes moteur de toutes les générations compatibles. Voir AGENTS.md et [nouvel ordre de reprise](REGISTRE.md#ordre-de-reprise). Les anciennes orientations et propositions d'intégration sont historiques.

04/12/2026 — Base 7742e75c5e59087fb7035b969be2c94f463c5ac0. AGENTS.md relu sur cette base (blob b490482368c83b03b42a86c0cde9a296dbdb8b66).

Objectif : enrichir le logiciel en priorité avec les DTC et toutes les erreurs effectivement lisibles. Ne plus recommencer une recherche déjà documentée sans nouvelle hypothèse, nouvelle source ou lacune précise.

**Réorientation ordonnée le 04/12/2026 après le lot 85 :** les recherches partent désormais des lectures diagnostiques et du décodeur existant. Une adresse interne sans voie de lecture démontrée ne compte pas comme enrichissement. Voir [ordre de reprise actualisé](REGISTRE.md#ordre-de-reprise) et AGENTS.md. Les résultats des lots précédents restent disponibles; leur exploitation passe avant de nouvelles analyses internes sans débouché.

- [Index des 27 rapports existants](INDEX_PREUVES.md) : lots 35–61, liens et SHA.
- [Registre des recherches et décisions](REGISTRE.md) : acquis, limites, suites et conditions de reprise.
- [Carte DTC et correspondances intégrées](DTC_INTEGRES.md) : inventaire statique du décodeur à la base.
- [Pistes supplémentaires de la recherche 61/13 et lambda](LOT_62_RECHERCHE.md) : résultats de lecture des neuf tables et ASM de la séance précédente, jusque-là non enregistrés.

- [Lot 63 : défauts lambda, comparaison et export direct](LOT_63_LAMBDA.md) : deux adresses supplémentaires attribuées par ASM et preuve négative sur les neuf tables 21.

- [Lot 64 : déclenchements lambda et fenêtre de lecture](LOT_64_LAMBDA_DECLENCHEMENT.md) : trois chemins, sélection de banc, plan de lecture court validé statiquement.

- [Lot 65 : erreurs SCI et statut de session](LOT_65_ERREURS_SCI.md) : quatre indicateurs internes sur neuf ROM et distinction du statut 61/18.

- [Lot 66 : tampon, sauvegarde et pile système](LOT_66_ERREURS_INTERNES.md) : écritures par masque, deux avertissements distincts, structure de message et deux mots d'exception.

- [Lot 67 : export et pile d'exception](LOT_67_EXPORT_ERREURS.md) : 44 zones vérifiées, masques de tampon, vecteurs CPU et plan de lecture complémentaire.

- [Lot 68 : structure et réponse négative](LOT_68_STRUCTURE_REPONSE_NEGATIVE.md) : KMJ7V001 attribué, trois sites par ROM vers réponse 7F SID 10, nouvelle zone 21 vérifiée.

- [Lot 69 : initialisation RAM](LOT_69_INITIALISATION_RAM.md) : effacement du tampon et de la pile sur le chemin d'initialisation complète, distinction avec l'acquittement DTC.

- [Lot 70 : effacement DTC sélectif](LOT_70_EFFACEMENT_DTC_31_CB.md) : cinq historiques modifiés par 15 octets de masque, neuf gestionnaires résolus.

- [Lot 71 : persistance EEPROM](LOT_71_PERSISTANCE_DTC_EEPROM.md) : neuf chemins de sauvegarde/restauration, inclusion des cinq historiques.

- [Lot 72 : déclenchement et validation des banques](LOT_72_DECLENCHEMENT_SAUVEGARDE_DTC.md) : conditions de stockage, sélection et somme de vérification.

- [Lot 73 : réactivation des historiques](LOT_73_REACTIVATION_HISTORIQUES_DTC.md) : réinscription par contrôle ou signal, état 3 lambda sans réinscription.

- [Lot 74 : corrélation des erreurs complémentaires](LOT_74_CORRELATION_ERREURS_COMPLEMENTAIRES.md) : audit des consommateurs, masques, réponses tardives et fraîcheur après effacement.

- [Lot 75 : format de la pile d'exception CPU32](LOT_75_FORMAT_EXCEPTION_CPU32.md) : SR, PC, format et vecteur, limites d'interprétation.

- [Lot 76 : défauts des sondes d'air et températures de secours](LOT_76_DEFAUTS_SONDES_AIR_SECOURS.md) : priorité sondes/moteur, deux drapeaux localisés et vérification export direct.

- [Lot 77 : MAP, causes et état du mode secours](LOT_77_MAP_CAUSES_MODE_SECOURS.md) : distinction des deux causes, état actif, automate et contrôle d'export.

- [Lot 78 : état de défaut papillon](LOT_78_PAPILLON_ETAT_DEFAUT.md) : distinction défaut électrique, état interne et seuils relatifs sur neuf ROM.

- [Lot 79 : démarrage et synchronisation](LOT_79_DEMARRAGE_SYNCHRONISATION.md) : échec validation dent manquante sur neuf ROM et démarrage sur quatre.

- [Lot 80 : variantes démarrage et perte synchro AAC](LOT_80_DEMARRAGE_KSJ_SYNCHRO_AAC.md) : différence des cinq KSJ, deux KMJ et 23 zones vérifiées.

- [Lot 81 : intervalle dent manquante et signal AAC](LOT_81_INTERVALLE_DENT_SIGNAL_AAC.md) : neuf chemins incompatibilité table et sept variantes AAC complémentaires.

- [Lot 82 : inhibition injection et arrêt bobines](LOT_82_INHIBITION_INJECTION_ALLUMAGE.md) : trois états de stratégie cartographiés sur neuf ROM, distincts des défauts électriques.

- [Lot 83 : export de la coupure injection et défauts électriques](LOT_83_EXPORT_COUPURE_INJECTION_DEFAUTS_ELECTRIQUES.md) : copie 61/14/80 sur neuf ROM et recherche symbolique ciblée.

- [Lot 84 : effets aval injection/allumage et port E](LOT_84_CONSOMMATEURS_INJECTION_ALLUMAGE_PORT_E.md) : 36 consommateurs directs et distinction des autres entrées du port.

- [Lot 85 : abandon ralenti et adaptations](LOT_85_ABANDON_RALENTI_ADAPTATIONS.md) : deux indicateurs et 36 écritures sur neuf ASM.

- [Lot 86 : exploitation lambda](LOT_86_EXPLOITATION_LAMBDA.md) : état fitted dans la fenêtre existante, bit 1 de 61/13 non projeté, requêtes et vecteurs préparés.

À chaque lot suivant : lire ce dossier et AGENTS.md avant de rechercher; inscrire la question nouvelle, la preuve (firmware, adresse, fichier, ligne), le résultat négatif éventuel, la décision d'intégration, les tests réellement exécutés et les limites. Mettre à jour le registre et l'index. Ne pas traiter une preuve statique comme une validation sur ECU. Ne jamais utiliser les neuf firmwares comme liste d'autorisation. Pas de modification de DLL, anciens libellés, disposition, workflows ni lancement de run sans autorisation. Ne pas déclarer la recherche exhaustive avant preuve.

Périmètre du dossier : recherches MEMS 2J récentes, pas l'intégralité historique des cinq générations. Les anciens dossiers et rapports demeurent inchangés. Les modifications d'application déjà enregistrées ne sont pas revalidées par cet index.

- [Lot 87 : MM2 Mini MPI et seuils des pannes de capteurs](LOT_87_PANNES_CAPTEURS_CALIBRATIONS_MM2.md). Campagne active exclusivement MEMS 2J, intégration suspendue.

- [Lot 88 : intégration lambda et états moteur](LOT_88_INTEGRATION_LAMBDA_ETATS.md) : reprise autorisée, priorité à l'intégration des preuves existantes avant de nouvelles recherches.

- [Lot 89 : défauts lambda dans Erreurs et Analyse](LOT_89_EXPLOITATION_DEFAUTS_LAMBDA.md) : distinction 61/19 / 23/63, maintien des preuves.

- [Lot 90 : états moteur 61/14](LOT_90_INTEGRATION_ETATS_MOTEUR.md) : cinq états raccordés, tests non exécutés.

- [Lot 91 : secours MAP et sondes d'air](LOT_91_INTEGRATION_SECOURS_CAPTEURS.md) : intégration, preuves et limites.

- [Lot 92 : papillon, démarrage et synchronisation](LOT_92_INTEGRATION_PAPILLON_DEMARRAGE_SYNC.md) : intégration des preuves existantes.

- [Lot 93 : SCI, ralenti et adaptations](LOT_93_INTEGRATION_SCI_RALENTI.md) : raccordement des preuves antérieures.

- [Lot 94 : sauvegarde et erreurs internes](LOT_94_INTEGRATION_SAUVEGARDE_ERREURS.md) : raccordement et limites.

- [Lot 95 : inhibition injection et demande arrêt bobines](LOT_95_INTEGRATION_INJECTION_ALLUMAGE.md) : raccordement des preuves antérieures.

- [Lot 96 : copie brute CPU32](LOT_96_INTEGRATION_PILE_CPU32.md) : conservation des registres, aucun DTC inventé.

- [Lot 97 : références diagnostiques MM2](LOT_97_INTEGRATION_REFERENCES_MM2.md) : 32 entrées et 14 paramètres, sans prétendre mesurer les seuils.

- [Lot 98 : entrées 61/0F](LOT_98_INTEGRATION_ENTREES_0F.md) : complément PSCAN sans nouveau polling.

- [Lot 99 : lambda par variante](LOT_99_INTEGRATION_LAMBDA_VARIANTES.md) : distinction moyenne/banc 2 sans restriction des lectures.

- [Lot 100 : vitesse et VVC](LOT_100_INTEGRATION_VITESSE_VVC.md) : cinq projections, positions 11 contrôlées.

- [Lot 101 : test de régulation du ralenti](LOT_101_INTEGRATION_TEST_RALENTI.md) : trois observations supplémentaires, sans nouvelle requête.

- [Lot 102 : phase et mesures du ralenti](LOT_102_INTEGRATION_PHASE_MESURES_RALENTI.md) : quatre champs, fenêtres 23/63 et limites.

- [Lot 103 : comparaison PSCAN et immobilisation](LOT_103_COMPARAISON_PSCAN_IMMOBILISATION.md) : comparaison ciblée et un champ passif sans requête supplémentaire.

- [Lot 104 : contrôle des raccordements et continuité RAM](LOT_104_AUDIT_RACCORDEMENTS_CONTINUITE_RAM.md) : audit et correctif de projection, sans validation matérielle.

- [Lot 105 : reprise partielle RAM et preuves transport](LOT_105_REPRISE_RAM_PREUVES_TRANSPORT.md) : distinction absence d'envoi et absence de réponse.

- [Lot 106 : optimisation réception et plan RAM](LOT_106_OPTIMISATION_RECEPTION_PLAN_RAM.md) : coût d'attente et reconstructions évitables, preuves et limites.

- [Lot 107 : intégrité émission et cadence](LOT_107_INTEGRITE_EMISSION_CADENCE.md) : vérification du contrat Qt et limites de réduction des requêtes.

- [Lot 108 : corrélation tampon avant RAM](LOT_108_CORRELATION_TAMPON_AVANT_RAM.md) : traitement des réponses antérieures à la demande suivante.

- [Lot 109 : retour passif IAC](LOT_109_INTEGRATION_RETOUR_IAC.md) : distinction forçage/verrouillage sans commande active.

- [Lot 110 : positions IAC](LOT_110_INTEGRATION_POSITIONS_IAC.md) : trois positions distinctes de la position courante.

- [Lot 111 : mouvement IAC et adaptations](LOT_111_INTEGRATION_MOUVEMENT_IAC_QUALIFICATION_ADAPTATIONS.md) : retour logiciel et qualification ciblée des candidats de remise à zéro.

- [Lot 112 : inhibitions diagnostiques](LOT_112_INTEGRATION_INHIBITIONS_DIAGNOSTIQUES.md) : retour passif injection/allumage et qualification des adaptations.

- [Lot 113 : retour de purge](LOT_113_INTEGRATION_RETOUR_PURGE.md) : quatre valeurs complémentaires sans confondre commande et mesure physique.

- [Lot 114 : contrôle transversal RAM](LOT_114_AUDIT_TRANSVERSAL_FENETRES_RAM.md) : catalogue, conservation et tests sources des neuf rotations.

- [Lot 115 : réponses tardives et cadence](LOT_115_CONSERVATION_REPONSES_TARDIVES_CADENCE.md) : journal brut, contrôle des budgets et limites des commandes actives.

- [Lot 116 : prévalidation et effacement](LOT_116_PREVALIDATION_JOURNAL_EFFACEMENT.md) : conservation du journal pendant les échanges d'effacement, contrôle de la cible de test et des libellés.

- [Lot 117 : optimisation des projections](LOT_117_OPTIMISATION_PROJECTION_PAR_TRAME.md) : regroupement des métadonnées 61/63 et des accès dans les tableaux, sans changement de cadence ni d'affichage.

- [Lot 118 : traductions complémentaires](LOT_118_TRADUCTIONS_2J.md) : catalogue complet de propositions pour les six langues, non chargé par le logiciel.

- [Lot 119 : raccordement des traductions](LOT_119_RACCORDEMENT_TRADUCTIONS_2J.md) : six catalogues, pages de données, erreurs et rapport, contrôles sources.

- [Lot 120 : prévalidation](LOT_120_PREVALIDATION_CORRELATION_ET_COMMANDES.md) : corrélation des réponses déjà présentes, limites des commandes actives et vérifications à exécuter au prochain run autorisé.

- [Lot 121 : textes secondaires](LOT_121_TRADUCTIONS_SECONDAIRES_2J.md) : groupes d'erreurs, Oui/Non, références MM2, contrôle des ressources.

- [Lot 122](LOT_122_QUALIFICATION_RESET_PAGE_ADAPTATIONS.md) — chemin C9 confirmé statiquement dans neuf ROM ; réinitialisation de page, adaptations et historiques ; erratum BSET du lot 111. Aucun envoi ECU ni run.

**Rectification utilisateur (04/12/2026).** La remise à zéro C9 concerne les données internes du calculateur. L'effacement des historiques internes est un effet normal de cette commande, et non un motif de blocage. Aucune sauvegarde préalable obligatoire ni action sur les journaux PC. Correction documentaire uniquement ; format d'émission et raccordement actif encore à établir. Aucun run.

- [Lot 123](LOT_123_RACCORDEMENT_RESET_C9.md) — raccordement C9 au bouton de réinitialisation ECU, acquittement distinct de CB, relecture normale priorisée, sans restriction par firmware. Tests sources non exécutés.

- [Lot 124](LOT_124_PREUVE_RECEPTION_C9.md) — format court C9 démontré par les neuf récepteurs ASM et répartiteurs 31 ; trame existante conservée, tests de longueur/checksum renforcés. Aucun run.

- [Lot 125](LOT_125_CORRECTION_VALIDATION_C9.md) — correction de l'annonce prématurée C9 : lecture du niveau de session sans condition d'autorisation, relecture effective 19/3A avant confirmation, données indépendantes conservées, tests sources renforcés. Aucun run.

- [Lot 126](LOT_126_LIBERATION_IAC_PREUVES_TRANSITIVES.md) — preuve supplémentaire : d6 réutilisé dans l'acquisition analogique entre transactions; le format court B2 efface uniquement le masque, sans appeler le gestionnaire IAC. Libération universelle et délai effectif non démontrés, aucune commande active ajoutée.

- [Lot 127](LOT_127_LIBERATION_GLOBALE_SESSION.md) — rectification du lot 113 : cancellation du forçage par changement de session présente dans les neuf ROM, y compris KMJ7V001; service 20 classe 2 et nettoyage global reliés, ACK distinct de la libération. Arrêt individuel B2 et validation matérielle restent ouverts.

- [Lot 128](LOT_128_AUDIT_LIBERATION_VERROU_IAC.md) — audit des deux ASM directs : la libération de type 2 ne traite pas le verrou IAC indépendant (type 6) ; la confirmation du retour normal exige de distinguer les deux états. Aucune commande active ni validation matérielle.

- [Lot 129](LOT_129_VERIFICATION_C9_CINQUIEME_HISTORIQUE.md) — preuve croisée du cinquième historique 61/19 octet 27 initialisé à zéro par C9 sur les neuf ROM; correction du prédicat de relecture et tests sources des 15 octets historiques. Aucun nouveau DTC, aucune commande modifiée, aucun run.

- [Lot 130](LOT_130_DEFAUTS_COHERENCE_TEMPERATURES.md) — deux défauts de cohérence huile/liquide : comparaison interne de la température utilisée et acquise, seuil strict de 50 unités brutes (5 °C avec les facteurs XF3), neuf ROM, lecture commune 61/00 déjà disponible. Distinction des défauts électriques et de la mémorisation. Aucun nouveau DTC ajouté, aucune modification d'affichage, aucun run.
