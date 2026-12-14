# Lot 66 — tampon d'émission, données de sauvegarde, structure de message et pile d'exception

04/12/2026. Base be22228fc0e36852870bc3d9d529c3cc0d9bfefe; AGENTS.md et REGISTRE.md relus sur la branche de travail. Sources ASM/XF3 : archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Recherche statique, neuf ASM consultés, sept XF3. Pas de nouveau balayage des erreurs SCI ni de 61/18. Les adresses de code et RAM sont hexadécimales; bits numérotés depuis zéro.

## 1. Perte de données à l'émission : écriture indirecte par masque

Le lot 65 n'avait pas trouvé de BSET direct. La recherche des écritures OR.B précédées de MOVE.L #4,D0 retrouve une routine homologue dans les neuf ASM. Les sept XF3 nomment le bit 2 ma_output_buffer_too_small. Exemple ADJMP002, sub_1136B2, lignes ASM 32720–32758 : test du bit 0 (tampon plein), branche 1136CC vers 1136F4 si plein, puis OR.B de 04 à 1136FA. Sinon stockage du nouvel octet dans le tampon circulaire et retour à zéro de l'index à 0x25. Le bit 0 signale le tampon plein; le bit 2 indique qu'une tentative d'ajout n'a pas stocké l'octet. Ce n'est pas la perte de données à la réception SCI du lot 65.

| ROM | RAM/bit | Instruction OR.B |
|---|---|---|
| ADJMP002 | 05B4/2 | 1136FA |
| ADJMP003 | 05BC/2 | 1137EE |
| KMJ7P003 | 068A/2 | 114C76 |
| KMJ7V001 | 0692/2 | 114912 |
| KSJBI009 | 0618/2 | 113F2E |
| KSJBP005 | 05C4/2 | 113A5E |
| KSJBP007 | 05C4/2 | 113ABE |
| KSJ3P008 | 05D8/2 | 113D76 |
| KSJ3P010 | 05D4/2 | 113EBE |

Les deux KSJ3 ont le même enchaînement OR.B et comparaison d'index, non une adresse extrapolée. Pas de BSET/BCLR/BTST direct du bit 2 trouvé dans les sept ASM avec symbole; ce résultat est désormais expliqué pour l'activation, pas pour l'effacement.

## 2. Deux avertissements distincts au démarrage

Les sept XF3 nomment pd_data_default_warning (données de remplacement utilisées au démarrage) et pd_data_not_latest_warning (dernières données de sauvegarde non utilisées). Les deux KSJ3 montrent les mêmes paires BSET/BCLR contiguës.

| ROM | Remplacement RAM/bit | Dernière sauvegarde RAM/bit | BSET respectifs | BCLR respectifs |
|---|---|---|---|---|
| ADJMP002 | 0221/1 | 0222/1 | 1046C8,1046CE | 1046D6,1046DC |
| ADJMP003 | 0221/1 | 0222/1 | 1046C8,1046CE | 1046D6,1046DC |
| KMJ7P003 | 029F/0 | 02A0/2 | 105BDA,105BE0 | 105BE8,105BEE |
| KMJ7V001 | 02A2/0 | 02A3/2 | 105CCE,105CD4 | 105CDC,105CE2 |
| KSJBI009 | 027E/4 | 027F/4 | 1048AE,1048B4 | 1048BC,1048C2 |
| KSJBP005 | 022C/4 | 022D/4 | 10488A,104890 | 104898,10489E |
| KSJBP007 | 022C/4 | 022D/4 | 1048AE,1048B4 | 1048BC,1048C2 |
| KSJ3P008 | 0235/4 | 0236/4 | 1048DA,1048E0 | 1048E8,1048EE |
| KSJ3P010 | 0235/4 | 0236/4 | 1048AE,1048B4 | 1048BC,1048C2 |

ADJMP002 ASM 8490–8554 : la copie de valeurs ROM vers une zone RAM se termine par l'activation des deux bits; la routine suivante efface les deux avant de comparer les quatre bits de poids fort de deux mots longs (034,038) à A0000000 puis 50000000. Si la seconde comparaison sélectionne l'une des deux sauvegardes, seul le second avertissement est activé (104724 ou 10473A). Donc les deux indicateurs ne sont ni synonymes ni deux codes DTC. Ces avertissements ne suffisent pas à diagnostiquer une EEPROM défectueuse. La logique détaillée de sélection a été lue dans ADJMP002; les paires d'écriture ont été vérifiées sur les neuf ASM.

## 3. Structure de message : confirmation partielle

Six XF3 nomment kp_message_contents_error; les écritures BSET/BCLR sont présentes. Dans ADJMP002 (ASM 22340–22375), 10C290 active le bit lorsque la recherche d'une entrée de table atteint le marqueur FF, et 10C2B0 l'active pour une valeur non admise par les comparaisons du champ suivant (FF, F0, 0). Le bit est remis à zéro à 10C1CC avant traitement; ne pas le présenter comme historique permanent. Les deux KSJ3 présentent des écritures homologues lors du contrôle de structure.

| ROM | RAM/bit | Exemples BSET |
|---|---|---|
| ADJMP002 | 057C/3 | 10C290,10C2B0 |
| ADJMP003 | 0586/3 | 10C398,10C3B8 |
| KMJ7P003 | 0651/3 | 10D608,10D628 |
| KSJBI009 | 05E0/5 | 10C44A,10C46A |
| KSJBP005 | 058C/5 | 10C424,10C444 |
| KSJBP007 | 058C/5 | 10C44A,10C46A |
| KSJ3P008 | 05A0/5 | 10C75A,10C78E |
| KSJ3P010 | 059E/5 | 10C846,10C866 |
| KMJ7V001 | non attribué | symbole absent; aucun bit extrapolé |

Ne pas confondre ce statut de contenu avec une erreur physique de trame SCI.

## 4. Pile système : deux mots longs, pas deux DTC

Les sept XF3 nomment mc_sys_fault_stack[0 et [1. Les neuf ASM montrent deux MOVE.L consécutifs de (SP) puis 4(SP) suivis d'un RTE. Les deux KSJ3 ont les mêmes instructions. La nature exacte des champs (format de cadre d'exception, PC, etc.) et la durée de conservation ne sont pas établies; aucun code défaut ne doit être inventé à partir de ces valeurs.

| ROM | Deux adresses RAM | Deux instructions MOVE.L |
|---|---|---|
| ADJMP002 | 0040,0044 | 1040A6,1040AA |
| ADJMP003 | 0040,0044 | 1040A6,1040AA |
| KMJ7P003 | 0048,004C | 1053C8,1053CC |
| KMJ7V001 | 0048,004C | 1054BC,1054C0 |
| KSJBI009 | 0094,0098 | 104094,104098 |
| KSJBP005 | 0040,0044 | 104070,104074 |
| KSJBP007 | 0040,0044 | 104094,104098 |
| KSJ3P008 | 0040,0044 | 1040C0,1040C4 |
| KSJ3P010 | 0040,0044 | 104094,104098 |

Exemple ADJMP002 ASM 7807–7810 : RESET, les deux MOVE.L, RTE. KMJ7V001 : BGND avant les deux MOVE.L. Ne pas déduire une cause unique ou une persistance garantie.

## Suite et limites

Trois indicateurs internes localisés avec écritures sur neuf ASM; un quatrième sur huit ASM (structure); deux mots bruts sur neuf ASM. Aucun export par service diagnostic vérifié dans ce lot; pas de lecture ECU, ni validation d'effacement/fraîcheur. Compteur DTC 61/19 inchangé à 81. Ne pas répéter le balayage direct BSET pour le tampon. Suite : vérifier export direct/indirect de ces nouvelles adresses et la remise à zéro du bit de tampon, puis attribution KMJ7V001 et format des mots d'exception. Ne jamais en faire des conditions de connexion ou de lecture commune. Aucune modification programme, DLL, affichage, test ou workflow; aucun run manuel.
