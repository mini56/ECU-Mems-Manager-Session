# A26 – Montée en température MEMS 1.x
Sources : mems222_sensor_observation.h lignes 472–503 ; diagnosticpanel.cpp runLegacyWarmup (2178–2252).
- DDBC/DDBF/DDBG/DDBW/DDBK4301 au choix, référence inconnue possible. Acquisition 80/03 température, 80/01–02 régime et 80/0D bit 01. Compte seulement les réceptions réellement qualifiées ; état manquant/hors échelle remet le compteur de séquence à zéro.
- Cible SML 88 (°C supposés) indicative, confirmée par trois nouvelles réceptions consécutives sur ≥500 ms, référence connue. Fin automatique de l'observation seulement. En l'absence de référence ou de franchissement, fin manuelle possible si dernière mesure valable et fraîche.
- Arrêt de l'observation sur régime reçu nul, historique sonde liquide reçu, température reçue >110 °C (borne hôte, pas limite constructeur), perte session/fraîcheur. 15 s maximum sans première mesure valide, 3 s ensuite, 600 s total. Surveillance physique et alertes nécessaires ; aucun ordre de mise en marche, d'accélération ou d'arrêt moteur. N'établit pas l'état du thermostat ni du circuit.
- Tests source ajoutés, non exécutés ; aucun run, compilation, essai matériel ni modification Windows/DLL.
