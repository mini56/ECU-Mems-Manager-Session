# MEMS 1.3 / 1.6 ROSCO et MEMS 1.9 — couverture atelier Android A172

Base : `diagnosticpanel.cpp`, catalogue `workshopCatalog("legacy")` et dispatch associé. Code de référence PC lu, non modifié. Les 27 entrées sont représentées ; certains chemins sont des adaptations du PC, pas une reproduction SML intégrale. Chaque index est un identifiant de catalogue, jamais un octet ECU.

| Index | Fonction PC | Point d’entrée Android |
|---:|---|---|
| 0 | Potentiomètre papillon | TPS |
| 1 | DDBC3907 batterie | BATTERY |
| 2 | DDBC5703 P/N | PN |
| 3 | DDBC5301 température | TEMPERATURE |
| 4 | DDBC5101 MAP | MAP, références/transitoire |
| 5 | Pas à pas actif sans dérivation | STEPPER |
| 6 | DAVP0011 température et défauts | TEMP_RECURRENCE, consentement CC |
| 7 | Lambda 7D | LAMBDA |
| 8 | Vilebrequin 80 | CRANK |
| 9 | DDBC5702 climatisation | AC |
| 10 | DDBC5405 régulation lambda | LAMBDA_REGULATION |
| 11 | DDBC5201 ralenti | IDLE, références IAC brutes |
| 12 | DDBC4702 contact/ECM | CONTACT / cycle de contact séparé |
| 13 | DDBC5922 témoin moteur passif | MIL |
| 14 | DDBC4101 injecteurs | INJECTOR_LEGACY / MPI / 14 / 23, observation acoustique |
| 15 | DDBC6901 courant | Comparaison externe / essai court et I0/I1 déclarés |
| 16 | DDBC5921 position à chaud | HOT_COMPARE/INCREMENT/DECREMENT/AUTOMATIC |
| 17 | DDBC5922 témoins actifs | MIL_LAMP / AMBIENT_LAMP, observation réelle |
| 18 | DDBC4301 montée en température | WARMUP |
| 19 | DDBC4601 actionneurs actifs | huit sorties qualifiées et observation opérateur |
| 20 | DDBC2906 | menu 14 sous-tests manuels, pas d’ordonnanceur automatique |
| 21 | DDBC/F/G/W/K3902 | 15 profils, trois tranches, références brutes sans écriture |
| 22 | DDBC3906 moteur tournant | RUNNING |
| 23 | DDBC3904 réception | LINK |
| 24 | DDBC5901 jauge | GAUGE, observation température sans pilotage |
| 25 | DDBC3903 précontrôle | PRECHECK |
| 26 | DDBC4701 conditions ralenti | IDLE_CONDITIONS |

Les cinq dernières observations sont séparées (≥3 réceptions consécutives, ≥500 ms, limite d’observation 15 s) ; pas de certification de l’organe. Les commandes de test existantes (autres actionneurs, compte-tours, jauge, adaptations, réinitialisation FA, correction réversible) restent également disponibles selon périmètre documenté. Les fonctions qui commandent les actionneurs conservent leurs préconditions et la libération. Une réponse reçue ne démontre pas une activation physique ou un courant.

A100–A101 apportent six réglages individuels 79/7A, 91/92, 93/94 et les mouvements IAC ±/cible absolue 0–180 du PC, avec relecture et libération pour le mouvement. A152–A155 et A159 raccordent la lecture Mode 4 ponctuelle sur banc du PC (voir [Mode 4](MODE4_BANC.md)). A161–A164 raccordent la lecture dynamique, les conversions PC selon la carte exacte et le régime frais, quatre séries graphiques et le CSV. A165–A167 raccordent le test rapide en deux phases pour les 125 cartes ROSCO 1.6 à compteur événementiel sur octet ; les autres stratégies restent accessibles par les acquisitions adaptées, mais ne sont pas assimilées à ce test rapide. Aucune cadence matérielle ni équivalence complète des variantes PC n’est affirmée. Aucun protocole supposé. Les références du véhicule sont assistées mais jamais imposées au dialogue via le firmware.

Aucun test unitaire exécuté, build, APK ou validation physique Android. 27/27 entrées de catalogue représentées, 12/12 jalons ROSCO de la grille de code des chemins identifiés (pas de validation intégrale).
