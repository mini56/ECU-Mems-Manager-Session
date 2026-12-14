# Lot 68 — structure KMJ7V001 et réponse négative commune

04/12/2026. Base `32153c7a7ade3d918c705055f89343c25f4dfac5`. AGENTS.md et REGISTRE.md relus à cette base (branche de travail, non main). Sources: archive `ef3a6a52844fa535f903e58dc3a177de55db6ac3`, répertoire `firmwares-extraits/Firmware Archive/Rover MEMS 2J/`. Neuf ASM et un BIN consultés. Question nouvelle : attribution du bit manquant sur KMJ7V001 et voie indirecte observable du défaut de structure. Adresses hexadécimales.

## 1. Attribution KMJ7V001
Comparaison des routines sub_10D544 (KMJ7P003, lignes 24514–24595) et sub_10DCA6 (KMJ7V001, lignes 25293–25363).
- P : BCLR #3,($651).w à 10D544 ; BSET #3 à 10D608 et 10D628.
- V : BCLR #4,($659).w à 10DCA6 ; BSET #4 à 10DD4E (recherche du sous-identifiant 30, marqueur FF atteint) et 10DD82 (valeur différente de FF, F0 et 00, dans le chemin où le premier octet vaut 3).
- V : BTST #4 à 10DB6C, branche vers 10DB82 et appel de sub_10D56A, constructeur de réponse négative. P : même enchaînement à 10D40A, 10D420 et sub_10D0E8.
Le bit de structure est donc 0659/4, masque 10, sur V. Les chemins de commande diffèrent ; ce n'est pas une extrapolation d'adresse. Les neuf variantes ont maintenant une attribution statique. Le bit est réinitialisé à l'entrée de la routine, non un DTC historique.

## 2. Voie indirecte de diagnostic
Recherche des BTST des neuf adresses attribuées, puis des appels de sous-routine dans les 18 lignes suivantes. Contrôle du constructeur : écritures longueur 03, service 7F, motif 10. Trois sites par ASM trouvés (27 sites). Le tableau donne les sites et les instructions de construction.

| ROM | RAM/bit | Trois BTST | Constructeur | Écriture 7F / 10 |
|---|---|---|---|---|
| ADJMP002 | 057C/3 | 10BA1E,10BB56,10C092 | 10BD70 | 10BD9E/10BDA6 |
| ADJMP003 | 0586/3 | 10BB26,10BC5E,10C19A | 10BE78 | 10BEA6/10BEAE |
| KMJ7P003 | 0651/3 | 10CD96,10CECE,10D40A | 10D0E8 | 10D116/10D11E |
| KMJ7V001 | 0659/4 | 10CF4A,10D072,10DB6C | 10D56A | 10D598/10D5A0 |
| KSJBI009 | 05E0/5 | 10BBD8,10BD10,10C24C | 10BF2A | 10BF58/10BF60 |
| KSJBP005 | 058C/5 | 10BBB2,10BCEA,10C226 | 10BF04 | 10BF32/10BF3A |
| KSJBP007 | 058C/5 | 10BBD8,10BD10,10C24C | 10BF2A | 10BF58/10BF60 |
| KSJ3P008 | 05A0/5 | 10BF92,10C0CE,10C578 | 10C2E8 | 10C316/10C31E |
| KSJ3P010 | 059E/5 | 10BFD4,10C10C,10C648 | 10C326 | 10C354/10C35C |

V : lignes 24604–24627, la réponse a la forme 03 7F SID 10 checksum. Le service d'origine est recopié selon les bits hauts de l'en-tête. Le constructeur est partagé, notamment avec le test 2A4/1 dans sub_10DB6C ; un 7F SID 10 n'établit donc pas à lui seul un défaut de structure précis. Même partage constaté sur P (2A1/1). Les trois sites sont des correspondances statiques de proximité appel/test, le chemin détaillé a été contrôlé sur P et V. Ne pas compter les réponses négatives comme DTC ni provoquer de requête invalide sur ECU pour les obtenir.

## 3. Complément de l'export direct, nouvelle adresse uniquement
BIN kmj7v001.bin : 88064 octets après décodage base64. Table 21 de 113540 à 113724 (offsets BIN 13540–13724), 88 champs au total, 67 directs (longueur & C000 == 0), marqueur final FF. Aucun intervalle direct ne contient 0659. Cette seule nouvelle zone complète le total du lot 67 à 45 zones sans intersection ; les anciennes 44 n'ont pas été rescannées. Une lecture 23/63 d'un octet à 0659 avec masque 10 reste candidate, pas validée sur ECU.

## 4. Exploitation et limites
La réponse négative commune peut être conservée et interprétée comme refus diagnostique, indépendamment du firmware, sans masquer les DTC valides ni déduire une panne physique. Le bit RAM spécifique ne peut être interprété que lorsque son adresse et la corrélation de réponse sont établies. Prévoir tests : 7F SID 10 seul, autres causes de refus, réponse positive suivante, bit 4 isolé et autres bits seuls, réponse tardive, identité inconnue et conservation des DTC. Aucun nouveau DTC 61/19 : 81 couples historiques inchangés. Aucun changement de programme, DLL, affichage, test ou workflow. Aucune commande ECU ni compilation ni run manuel. Les tests proposés ne sont pas exécutés. Restent l'initialisation/effacement du tampon, les autres voies indirectes, le cadre d'exception et l'exploitation applicative autorisée. Ne pas reprendre l'attribution de structure sans nouvelle preuve.
