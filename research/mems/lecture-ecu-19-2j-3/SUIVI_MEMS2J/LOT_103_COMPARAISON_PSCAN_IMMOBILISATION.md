# Lot 103 — Comparaison PSCAN et état d'immobilisation moteur MEMS 2J

04/12/2026. Base 6df44c8f7042fece4db0405dfcfbfd960411c221. AGENTS.md, REGISTRE.md, inventaire 01–86 et lots 98/101/102 relus. Nouvelle vérification ciblée de la lacune sécurité relevée dans la comparaison antérieure. Le périmètre est la lecture passive du MEMS 2J, jamais une commande de modification de l'antidémarrage.

## Comparaison fonctionnelle

Source publique : https://pscan.uk/features/mems2j.html (fiche fabricant : DTC, effacement, mesures, état entrée 5AS, apprentissage 5AS, réglage pas à pas et remise à zéro adaptations). Les trois captures utilisateur ne sont pas directement accessibles dans ce contrôle ; reprise de la synthèse antérieure et comparaison avec le décodeur réel. Ne pas annoncer un nombre exact de lignes PSCAN ou une parité complète. Les relevés ci-dessous sont une inspection du code, pas un essai véhicule.

| Domaine | Manager, base 102 ou présent lot | Limites |
|---|---|---|
| Régime, pression admission, papillon, températures, tension batterie | 61/00–10, mesures traitées et acquises | Valeurs non mesurées sur véhicule ici |
| Position moteur pas à pas | 61/12, facteur historique 0,5 | Réglage actif distinct |
| Écart régime, correction ralenti, correction allumage | 61/21, 61/3A | Correction de consigne, pas consigne absolue |
| Vitesse | 61/0D, octet en km/h | 0–255 seulement |
| Synchronisation, positions AAC/vilebrequin et historique | 61/11 | Différence présent/historique préservée |
| VVC, période et angles | 61/25, quatre mots sur longueur documentée | Selon équipement |
| Lambda | 61/0A, 61/13 et complément 23/63 | Attribution banc 2 selon preuve de format |
| Charge bobines et injection calculée | 61/0B/0C et 23/63 | Slots calculés, pas comptage injecteurs physiques |
| Contact, papillon, demande climatisation, Drive/Neutre, entrée ventilateur et sécurité | 61/0F | Entrées, pas retour d'actionneur ou autorisation moteur |
| Demandes pompe, MIL, climatisation, ventilateurs, chauffage lambda, VIS, etc. | 61/15, onze bits; purge 61/16 | Demandes, pas mesures électriques |
| États démarrage, arrêt, régulation, coupures | 61/14 et 23/63 | Stratégies, pas DTC |
| Test automatique de ralenti | Sept champs lots 101–102 | Lecture du test interne, pas commande de réglage |
| Immobilisation moteur rapportée par ECU | Nouveau champ du lot 103 | Distinct de l'entrée électrique; pas diagnostic du boîtier 5AS |
| DTC et effacement | 61/19 et commande explicite existante | Pas de vérification matérielle; 81 correspondances ne signifient pas 81 pannes distinctes |
| Réglage actif du pas à pas, remise à zéro des adaptations, apprentissage 5AS | Non établis en MEMS 2J dans les chemins examinés | Ne pas réutiliser les commandes ROSCO ni extrapoler |

Preuves application : mems2jprotocol.h 865–1088 (blocs communs), 1268 et suivants (effacement) ; memsinterface_dispatch.cpp 103–116 (dispatch effacement) ; mainwindow.cpp 2906–2927 (réglages/réinitialisations ROSCO seulement). Les fonctions actives PSCAN ne doivent pas être confondues avec la lecture des observations ajoutées. Pas de nouvelle commande active dans ce lot.

## Preuves du nouvel état passif

Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Sept XF3 : symbole ri_immobilised, polarité 0 moteur mobilisé, 1 immobilisé. Neuf ASM : écritures directes BCLR/BSET et lecture du bit. Les deux KSJ3 sans XF3 ont des routines homologues vérifiées dans leur contexte. Adresses et masques hexadécimaux.

| ROM | RAM/masque | Ligne XF3 | BCLR/BSET ROM |
|---|---|---|---|
| ADJMP002 | 0571/80 | 1834 | 10FD56/10FD5E |
| ADJMP003 | 057B/80 | 1843 | 10FE48/10FE50 |
| KMJ7P003 | 0646/40 | 1910 | 11117A/111182 |
| KMJ7V001 | 064E/40 | 1778 | 111BC0/111BC8 |
| KSJBI009 | 05D6/01 | 1875 | 10FCCC/10FCD4 |
| KSJBP005 | 0582/01 | 1879 | 10FCA6/10FCAE |
| KSJBP007 | 0582/01 | 1880 | 10FCE2/10FCEA |
| KSJ3P008 | 0596/01 | — | 11021E/110226 |
| KSJ3P010 | 0594/01 | — | 1100DE/1100E6 |

295 entrées de tables 21 (rapport 36) parcourues pour cette cible uniquement : aucun segment RAM direct (espace 0) ne contient le nouvel octet. Ne pas exclure une copie indirecte non identifiée. Lot 98 et contrôle ADJMP002 10D068–10D07E établissent que 61/0F bit 20 provient de l'entrée di_security_status, pas du nouvel état. Ne pas déduire une autorisation de démarrage de l'un ou l'autre état seul. Aucun code d'apprentissage, commande de sécurité ou donnée secrète lu ou transmis.

## Intégration et contrôle ciblé des consommateurs

Les neuf adresses sont déjà à l'intérieur de la fenêtre 23/63 capteurs/états de 21 octets ; mêmes douze fenêtres, mêmes longueurs, même cadence et aucune requête supplémentaire. Nouveau champ ecu_immobilised dans le catalogue existant, preuves reçues, invalidation après refus/effacement, aucune condition de connexion. Il ne devient pas un DTC. Ne pas assimiler absence de réponse ou effacement des DTC à la désactivation de l'antidémarrage. Pas de changement d'ancien libellé, de disposition, DLL ou autre famille.

Chemins contrôlés sur la base 102 : summarytab.cpp 688–715 et rawpage.cpp 99 (les lignes complémentaires utilisent received2JDisplayRows); diagnosticpanel.cpp 773–785 (catalogues du rapport, horodatage); logger.cpp 117–121 et 185–205 (colonnes et JSON intégral); ecupages.cpp 1374–1408 (cinq groupes d'observations supplémentaires distincts des DTC). Les mesures du nouveau champ entrent dans ces catalogues génériques de données et de rapport, pas dans la liste des pannes. L'âge des champs du rapport suit fieldCurrentForReport, qui utilise fieldFresh et 3000 ms, tandis que les tableaux passifs utilisent la dernière réception acceptée (mems_structured_sample_qt.h 20–51). Cette différence est existante; à réexaminer lors de l'optimisation, sans modifier à l'aveugle les protections. Les libellés complémentaires utilisent actuellement rawLabel en français, notamment rapport et tableaux: traduction à terminer avec autorisation. Pas d'audit complet de tous les chemins Analyse, IA, notifications ni de test visuel. Tests sources adaptés, neuf cartes x 256 valeurs, indépendance de l'entrée et des masques, journal, effacement et réponse tardive; non compilés et non exécutés.

## Suite

Comparaison ligne par ligne des trois captures non clôturée; ne pas prétendre avoir dépassé PSCAN. Audit général lots 88–103, rafraîchissement, traduction des champs complémentaires, fonctions actives manquantes à documenter sans commande ni modification matérielle. Aucune validation matérielle, compilation, run manuel, Setup ni publication.
