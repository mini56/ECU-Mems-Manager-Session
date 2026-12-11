# Registre — 10 décembre 2026
Objectif autorisé : déterminer si un MEMS 2J d'une autre application peut devenir un ECU Mini MPI 1275, sans modification électronique si possible, par diagnostic K-Line. Recherche documentaire et statique, aucune intégration ni essai matériel.
| Lot | Résultat |
|---|---|
| 1–5 | Comparaison préliminaire des connecteurs Mini/MGF, hypothèse de plateforme commune ; voir BROCHAGES |
| 6 | Tune Select documenté pour certaines applications VVC ; source publique à revalider |
| 7 | Lecture/transfert de calibration documentés sous conditions ; écriture permanente sur ECU standard non démontrée |
| 8 | Comparaison MKC104292/MKC104001 ; différence lambda rapportée |
| 9 | Sept XF3, structures et tailles de calibration |
| 10 | États d'injection et variables communes |
| 11 | Cylindrée classée constante de calibration |
| 12 | 4 positions/corrections cylindres dans cinq XF3, 6 dans deux KMJ |
| 13 | Échec du calcul direct adresse XF3 + offset dans BIN |
| 14 | Recherche brute de 1275 dans neuf BIN : six positifs, non probants |
| 15 | Recherche de pointeurs naïve : candidats ADJMP003 non validés, ne pas réutiliser comme preuve |
| 16 | A5 et routine de sélection identifiés dans ADJMP002 |
| 17 | Routine homologue confirmée dans les neuf ASM |
| 18 | BIN tronqués à la frontière code/calibration identifiée ; cartographies à rechercher |
Lire RESULTATS_CONFIRMES et RECHERCHES_RESTANTES avant chaque nouveau lot. Ajouter les résultats positifs et négatifs avec source et statut, sans refaire les lots clos. Les numéros 1–5 regroupent rétrospectivement les échanges préliminaires, pas des rapports antérieurs distincts.

| 19 | Inventaire des deux arbres GitHub : aucune calibration 2J séparée identifiée ; rapprochement avec lots antérieurs 137/138, voie de lecture native déjà étudiée. Voir LOT_19_INVENTAIRE_CARTOGRAPHIES.md |

| 20 | Bibliothèque en ligne Andrew Revill : 13 MM2 identifiés dont 3 Mini MPI, références firmware/calibration retrouvées ; contenu binaire à analyser. Voir LOT_20_BIBLIOTHEQUE_ANDREW_REVILL.md |

| 21 | Documentation NOSELECT et cartographies multiples confirmée ; téléchargement MM2 bloqué, contenu non analysé. Voir LOT_21_ORGANISATION_CARTOGRAPHIES.md |

| 22 | Analyse des 13 MM2 fournis : huit images ROM distinctes, sept firmwares, identifiants et tailles de calibration vérifiés, cylindrées extraites avec XF3 ; aucune calibration Mini sélectionnable dans les images non Mini étudiées. Voir LOT_22_ANALYSE_MM2.md |

| 23 | Extraction des paramètres moteur de huit calibrations et comparaison de blocs du code de sept firmwares ; différences de fin de cycle et de code établies. Voir LOT_23_COMPARAISON_MOTEUR.md |

| 24 | Comparaison de quatre ASM Mini/VVC : sélection des trois modes et intervalles internes homologues ; affectation physique des sorties non résolue. Voir LOT_24_STRATEGIES_INJECTION.md |

| 25 | Quatre canaux internes TPU et routines homologues Mini/VVC ; échelle angulaire confirmée par XF3 ; câblage réel non résolu. Voir LOT_25_CANAUX_TPU.md |

| 26 | Initialisation TPU commune 4/4 ; masque candidat identifié comme sélection début/fin d'injection et non présence physique. Voir LOT_26_INITIALISATION_TPU.md |

| 27 | Comparaison documentaire des faisceaux : quatre broches injection C158 12/13/14/35, regroupement Mini rapporté ; étages internes non identifiés. Voir LOT_27_ETAGES_PUISSANCE.md |

| 28 | Schéma Mini contrôlé visuellement, jonctions SJ3/SJ1 confirmées ; témoignage original retrouvé ; broches CPU TPU4–7 identifiées pour QFP132, photo carte NND 100520 Issue A ; étages et pistes non établis. Voir LOT_28_PREUVES_MATERIELLES.md |

| 29 | Publication originale Revill 31/05/2025 retrouvée : comparaison physique MKC104292/MKC104001 et différence lambda 0 Ω ; existence d'un extrait de schéma usine LM1964V signalée dans un fil ultérieur. Drivers injection non identifiés. Voir LOT_29_COMPARAISON_CARTES.md |

| 30 | Index Revill et arbres GitHub contrôlés ; schéma interne complet non retrouvé. Document Rover 90172 : philosophie modulaire confirmée pour MEMS 1.2 ; PETA d'origine mentionné par Revill, fichiers bruts non acquis. Repère MAP Mini 0,896 publié par Portman. Voir LOT_30_SCHEMA_USINE.md |

| 31 | Quatre XF3 et ASM : six tableaux de 32 mots pour entrées analogiques, conversion linéaire commune vérifiée, paramètres de multiplexage/ventilateurs/vitesse lus par code. Valeurs MM2 indisponibles. Voir LOT_31_CONFIGURATION_ENTREES_SORTIES.md |

| 32 | Deux ASM KSJ3 : six tableaux analogiques retrouvés par homologie, chemin MAP et paramètres multiplexage/ventilateurs/vitesse localisés. Valeurs MM2 toujours non extraites. Voir LOT_32_CONFIGURATION_KSJ3.md |

| 33 | Six ASM : automate VVC appelé dans quatre ROM, appel homologue vide dans deux Mini ; états immédiats RAM, pas de commutateur de calibration démontré. Voir LOT_33_STRATEGIE_VVC.md |

| 34 | Six ASM : correction du remplissage dans quatre VVC, copie directe dans deux Mini et consommation par l'injection ; paramètres ralenti communs, coupure haut régime et indicateur VVC étudiés. Aucun sélecteur général démontré. Voir LOT_34_INFLUENCES_VVC.md |

| 35 | Six ASM : reconnaissance des dents paramétrée, effacement explicite de la demande d'élévation VVC dans Mini, seuil haut régime fixe Mini/table VVC. Recentrage sur transfert calibration/firmware et compatibilité matérielle. Voir LOT_35_SYNCHRONISATION.md |

| 36 | ROM AT27C1024 OTP et absence de chargeur autonome sur ECU standard documentées ; adaptation AT29C1024 de Revill permet écriture firmware/cartographies K-Line après modification. Conversion précise donneur/Mini non prouvée. Voir LOT_36_REPROGRAMMATION_ROM.md |

**Rectification utilisateur du 11/12/2026 après lot 36 :** transformation exclusivement logicielle sur calculateur de série intact, par utilisation d'un autre firmware ou d'une configuration compatible. Remplacement mémoire, soudures, composants et modifications physiques exclus. Les solutions matérielles du lot 36 sont hors périmètre et ne doivent pas être poursuivies.

| 37 | RAM interne 2 Kio, initialisation mémoire commune Mini/KSJ3P010, fenêtre externe 512 Kio non preuve de RAM installée ; mode développement avec RAM supplémentaire documenté et dumps EEPROM série 512 octets. Pas de voie native de substitution démontrée. Voir LOT_37_SUBSTITUTION_NATIVE.md |

| 38 | Périmètre strict : remplacement firmware à sa place ROM d'origine, sans modification physique. Comparaison binaire 8/8 paires VVC/Mini : passages 0->1 nécessaires, OTP déjà programmée incompatible. Variante usine réinscriptible non identifiée. Voir LOT_38_ROM_ORIGINE.md |
