# Lot 129 — C9 : cinquième registre historique oublié dans la vérification

05/12/2026. Base 786cb78fe0f5a90dd172f24906da937fed877393, SESSION 352 verte. AGENTS.md, README, REGISTRE, INDEX_PREUVES, DTC_INTEGRES et lots 53, 55, 60, 70, 122–128 consultés. Question nouvelle : la vérification C9 couvre-t-elle tous les historiques effectivement initialisés ? Pas de répétition des recherches de commande ou de réinitialisation de page.

## Preuve nouvelle par intersection des cartes déjà établies

Le descripteur 61/19 d'offset 27 (lot 53) est le défaut déduit mémorisé : vitesse, boîte selon équipement, corrections carburant (lot 55). Le lot 70 établit sa destination dans les cinq historiques de CB. Le lot 122 établit le périmètre de la page recopiée par C9. Leur rapprochement, suivi de la relecture des neuf tables de valeurs initiales dans les ASM primaires de l'archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, donne :

| ROM | Base RAM page | RAM historique 27 | Offset relatif décimal | Octet ROM source | Valeur |
|---|---|---|---:|---|---|
| ADJMP002 | 0588 | 05B0 | 40 | 114534 | 00 |
| ADJMP003 | 0590 | 05B8 | 40 | 114628 | 00 |
| KMJ7P003 | 065C | 0686 | 42 | 115AB2 | 00 |
| KMJ7V001 | 0664 | 068E | 42 | 11574E | 00 |
| KSJ3P008 | 05AC | 05D4 | 40 | 114BB0 | 00 |
| KSJ3P010 | 05A8 | 05D0 | 40 | 114CF8 | 00 |
| KSJBI009 | 05EC | 0614 | 40 | 1151B0 | 00 |
| KSJBP005 | 0598 | 05C0 | 40 | 114898 | 00 |
| KSJBP007 | 0598 | 05C0 | 40 | 1148F8 | 00 |

Adresses hexadécimales. Dans sept tables le dernier long vaut 0000FFFF (offsets 40–43), donc offset 40 = 00. Les deux KMJ ont un long 13880000 à +36 suivi de dcb.l $17,0 dès +40, donc +42 = 00. Le compteur de copie du lot 122 couvre ces octets dans les 44/46 octets. Source ASM : adjmp002 blob 0b62ee0ddce124db68530052cf9b8a9aa5bfcbeb, adjmp003 630005ea73a7d1e1955841eeacb896d582a7f313, kmj7p003 aecb2b378f3196d8fbbd5f428b39316805600138, kmj7v001 05a41053a58e30f97688b89819dbd7186d181080, ksj3p008 d70d1b5a18810738ef3b16f248704b6e86b9530e, ksj3p010 14ff63ae9c24b6143a064f899e381322bab02e57, ksjbi009 2cf9c825a9a2a5e1384690f827ffd161262a0e0d, ksjbp005 75a8b11333db6a8e76432269788fe2634f0ac21b, ksjbp007 2bb77161d5108a289ab4f0bcaebc3e6290b5d559. Les tables utilisent des directives répétées avec l'adresse du premier groupe; les offsets sont calculés selon leur longueur réelle et le format big-endian.

## Correction fonctionnelle

mems2jprotocol.h, LearnedResetReadback::historiesAtDefaults (lignes 442–449 sur la base) vérifiait seulement 14 octets (quatre blocs) au lieu de 15. memsinterface.cpp, lignes 286–292 : consistent() conditionne ECUResetSuccess après ACK et relecture. Une lecture avec un historique non nul à 27 pouvait donc être déclarée conforme. Ajout du contrôle de l'octet 27, sans nouvelle lecture, sans modifier la commande C9, CB, le protocole de connexion ni les quatre blocs courants/détectés. Ce contrôle ne constitue pas un nouveau bridage de commande : C9 reste envoyé sur demande et un ACK est conservé même si la relecture ne confirme pas l'état attendu. Les historiques peuvent se réactiver; l'absence de conformité n'est pas une preuve d'échec de C9. Aucun journal PC affecté.

Tests sources: 120 cas d'un bit historique non nul, 11 octets courants/détectés indépendants, état conforme, cas antérieurs de lecture tronquée/refus et deux bancs conservés. Non compilés, non exécutés. 81 correspondances DTC inchangées. Aucun nouveau DTC. Aucun changement de DLL, anciens libellés, disposition, autre génération, workflow ni run. Validation physique, persistance après coupure et libération individuelle IAC restent ouvertes.
