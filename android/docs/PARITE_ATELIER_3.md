# MEMS 3 — couverture Android A151 (périmètre inchangé depuis A109)

Référence PC : `mems3protocol.h`, `diagnosticpanel.cpp`, `mems222_sensor_observation.h`. Le module PC MEMS 3 est distinct du MEMS 2J et de ROSCO. Réveil normal et session 9600 8E1 ; framing XOR. VIN 5A87 : onze caractères suivis de trois octets représentés en six caractères hexadécimaux. Une réponse non interprétée n'est pas une restriction de firmware.

| Index PC | Fonction | Android |
|---:|---|---|
| 0 | Potentiomètre papillon | TPS (61/06, position mV et régime nul dans la même réponse, 60 s maximum, confirmation du cycle par opérateur) |
| 1 | Températures | TEMPERATURE (61/00, liquide/huile/air) |
| 2 | MAP | MAP (61/06, pression, papillon, régime) |
| 3 | Lambda | LAMBDA (61/0A, correction et tension) |
| 4 | Durées de charge | COILS (61/0B, deux voies distinctes µs) |
| 5 | Écart régime brut | IDLE_DEVIATION (61/21 mot brut, signe et unité inconnus) |

Les cinq acquisitions automatiques durent au maximum 15 s, ≥3 réceptions distinctes sur ≥500 ms, intervalle ≤3 s. Les données absentes ne sont pas remplacées. TPS confirme un mouvement de pédale, pas une course mécanique certifiée ni une tolérance constructeur. Les contrôles sont des observations du bloc ciblé, worker exclusif, aucune commande active.

Effacement normal des DTC : 18 000000 avant, 14 0000 une fois avec réponse 54 0000, 18 000000 après. Acquittement et nouvelle lecture sont distincts.

6/6 entrées atelier PC ont une adaptation Android. Sur consigne explicite de Claude du 24/12/2026, conserver strictement les fonctions du programme PC : les deux jalons génériques sorties et adaptations sont non applicables (aucun protocole correspondant n'est documenté dans `mems3protocol.h` ni dans ce catalogue PC). Ne jamais ajouter une fonction ni déduire une commande 3 à partir de celle du 2J. Aucun changement de code MEMS 3 dans A147–A151. Aucun APK, build, exécution de tests ou validation matérielle.

Grille applicable : 6/6, 100 % de couverture indicative du périmètre PC connu, non pourcentage de validation. Ancienne grille : 6/8, deux jalons N/A explicitement exclus et non réalisés.
