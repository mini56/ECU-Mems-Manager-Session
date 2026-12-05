# Lot 136 — fin des routines C1/C2, signification des acquittements et option C1

05/12/2026. Base 2f65c443b96edf1555b006d78bdfedf79b533e62, branche fix-documentary-additive-session-161-20261118. AGENTS.md, registre, index, recherches 46, 49, 50, 52 et lots 134–135 consultés. Neuf ASM de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Analyse statique exclusivement.

## 1. Nouvelle preuve : l'acquittement est construit après le retour du répartiteur

Les neuf automates de communication ont un chemin de classe 4 avec appels synchrones successifs : répartiteur de service, constructeur de réponse, lancement de transmission. L'appel indirect de service 31 n'est pas un lancement en arrière-plan de la routine C1. Le chemin de refus de C1 positionne précisément le bit contrôlé par le constructeur avant la sélection du service 31.

| ROM | Appel répartiteur | Appel constructeur | Lancement TX | Refus C1 (BSET) | Bit d'erreur | Test avant réponse |
|---|---|---|---|---|---|---|
| ADJMP002 | 10CDA8 | 10CDAE | 10CDBA | 10B10C | 057C.3 | 10BA1E |
| ADJMP003 | 10CEB0 | 10CEB6 | 10CEC2 | 10B116 | 0586.3 | 10BB26 |
| KMJ7P003 | 10E120 | 10E126 | 10E132 | 10C484 | 0651.3 | 10CD96 |
| KMJ7V001 | 10EB08 | 10EB0E | 10EB1A | 10C638 | 0659.4 | 10CF4A |
| KSJ3P008 | 10D332 | 10D338 | 10D344 | 10B680 | 05A0.5 | 10BF92 |
| KSJ3P010 | 10D35E | 10D364 | 10D370 | 10B6C2 | 059E.5 | 10BFD4 |
| KSJBI009 | 10CF62 | 10CF68 | 10CF74 | 10B2C6 | 05E0.5 | 10BBD8 |
| KSJBP005 | 10CF3C | 10CF42 | 10CF4E | 10B2A0 | 058C.5 | 10BBB2 |
| KSJBP007 | 10CF62 | 10CF68 | 10CF74 | 10B2C6 | 058C.5 | 10BBD8 |

Les appels du constructeur positif 31 sont respectivement 10BC0C, 10BD14, 10CF84, 10D128, 10C184, 10C1C2, 10BDC6, 10BDA0, 10BDC6. Les neuf comparaisons de service 31 et les deux tests d'erreur placés avant ces comparaisons ont été relus. Sur ADJMP002, l'appel indirect de C1 est 10C37A ; KMJ7V001 10DF40 ; KSJ3P008 10C94E. Ces chemins ne rendent la main qu'après la routine appelée. Les lots 134/135 établissent restauration et écriture du résultat sur le chemin normal C1.

Conséquence : pour une transaction C1 réellement corrélée, arrivée par le chemin normal de classe 4 et non refusée, 71 C1 est une preuve de retour de la routine et non seulement un accusé de réception préalable à l'exécution. Ce n'est toujours pas une preuve d'étincelle, de bon état de bobine ou de mesure physique exacte. Une réponse ancienne ou non corrélée ne prouve rien sur le test actuel. Un refus ne permet pas de distinguer régime non nul, sélection invalide ou autre condition ; ne pas réutiliser l'ancien résultat. Il reste à qualifier exhaustivement le chemin amont de classification et de validation de session ; ne pas généraliser cette conclusion aux chemins non examinés.

C2 est différent : sa routine dépose un paramètre et demande un service matériel puis retourne (KMJ7V001 10ED7C–10ED8C, huit signatures homologues au lot 134). L'ordre des appels ne transforme donc pas 71 C2 en preuve de fin d'impulsion. Ne pas utiliser le prédicat de fin C1 pour C2.

## 2. Option du test C1 : différence de condition de sortie, pas de test supplémentaire démontré

| ROM | Extraction du sélecteur | Masque haut et comparaison 10 | Attente spéciale | Attente ordinaire (test port puis état) |
|---|---|---|---|---|
| ADJMP002 | 10AF40/10AF46 | 10B01A/10B01E | 10B02C | 10B046/10B04C |
| ADJMP003 | 10AF4A/10AF50 | 10B024/10B028 | 10B036 | 10B050/10B056 |
| KMJ7P003 | 10C2B8/10C2BE | 10C392/10C396 | 10C3A4 | 10C3BE/10C3C4 |
| KMJ7V001 | 10C49A (octet entier) | Absente | Absente | 10C572/10C578 |
| KSJ3P008 | 10B4B4/10B4BA | 10B58E/10B592 | 10B5A0 | 10B5BA/10B5C0 |
| KSJ3P010 | 10B4F6/10B4FC | 10B5D0/10B5D4 | 10B5E2 | 10B5FC/10B602 |
| KSJBI009 | 10B0FA/10B100 | 10B1D4/10B1D8 | 10B1E6 | 10B200/10B206 |
| KSJBP005 | 10B0D4/10B0DA | 10B1AE/10B1B2 | 10B1C0 | 10B1DA/10B1E0 |
| KSJBP007 | 10B0FA/10B100 | 10B1D4/10B1D8 | 10B1E6 | 10B200/10B206 |

Les huit variantes à quartet bas utilisent, après détection initiale du niveau haut du port, deux conditions de sortie différentes. Avec quartet haut 10, elles attendent exclusivement le bit d'état du canal matériel. Sinon elles terminent cette phase si le port repasse bas OU si le bit d'état devient non nul. KMJ7V001 traite l'octet entier, ne comporte que le chemin ordinaire. Ne pas déduire une autre fonction physique ou une option sûre de cette seule différence. Les boucles d'attente initiales et finales restent présentes ; aucune durée maximale ni sortie commandée depuis le PC n'est démontrée. La voie ordinaire n'est donc pas automatiquement sûre sur un banc sans charge.

## 3. Longueur utile C1/C2 et transport

Les accès C1 relus dans les neuf ASM lisent l'octet d'index 3 du tampon (index 0 = longueur, 1 = service, 2 = sous-identifiant). Le C2 direct KMJ7V001 10ED52 lit le même index et charge la durée depuis la calibration, sans la lire dans la demande ; les huit signatures C2 du lot 134 sont homologues. Le contenu utile minimal est donc service, sous-identifiant, sélection (3 octets). Ce n'est pas une preuve de validation stricte de cette longueur par toutes les voies de réception. Ne pas copier le remplissage CB/C9 ni proposer un champ de durée C2 réglable sur cette base. Les enveloppes et checksums du format court étaient déjà établis au lot 50 et ne sont pas recomptés.

## 4. Conséquence pour le raccordement existant

mems2jprotocol.h Session et memsinterface.cpp : le test des bobines et des injecteurs existant passe par guardedMemsTestActuator (1054–1066) et un retour historique d'un octet ; il ne constitue pas un raccordement 2J et ne doit pas recevoir un résultat C1 de deux octets tronqué. Il faut une voie dédiée 2J, une confirmation de session, une lecture de régime fraîche, une transaction corrélée sans réémission automatique, puis pour C1 une lecture du mot de résultat dans le contexte du lot 135. La perte du lien ou un timeout ne prouve pas l'achèvement matériel. Ne pas exécuter de test ni envoyer d'autres commandes pour tenter de débloquer une routine C1 ; la preuve de sécurité de fin reste insuffisante. La commande IAC individuelle demeure distincte du retour global. Les sorties discrètes du service 30 ne doivent pas être retardées par la qualification du résultat C1 si leurs propres conditions de sécurité sont démontrées.

Aucune modification de code, DLL, affichage, tests ou workflow. Aucune commande ECU, compilation ou run. Deux nouvelles preuves ciblées : ordre exécution/réponse et traitement différencié de l'option C1 ; longueur utile localisée sans prétendre à une validation stricte du format. Durée C2, sécurité des attentes C1 et arrêt individuel IAC restent ouverts, intégration non effectuée. Aucun bridage par firmware.
