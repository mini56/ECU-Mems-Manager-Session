# A24 – Entrées P/N et demande climatisation MEMS 1.x
Sources : mems222_sensor_observation.h lignes 647–696 ; diagnosticpanel.cpp runLegacyPn ; RECHERCHES/REGISTRE.md lots 48, 56.
- DDBC5703 : champ reçu 80/0B, bit unique ou zéro. Boîte automatique équipée seulement, séquence P/D/P confirmée par l'opérateur. Aucun contournement de verrouillage.
- DDBC5702 : champ 80/0C strictement 0/1. Véhicule équipé, arrêts/marche/arrêt confirmés. Ne force pas le compresseur.
- Chaque étape démarre sur une confirmation distincte, ≥3 lectures couvrant ≥500 ms, avance automatique du rapport après chaque acquisition, écart de réception maximal 3 s, étape ≤15 s et total ≤60 s. Moteur arrêté vérifié sur les réceptions, masque non nul cohérent, résultat selon stabilité, changement et retour. Ne jamais assimiler à une polarité/un fonctionnement physique certifié. Annulation/session perdue → incomplet, rappel position initiale.
- Intégration dans le sélecteur existant et journal ; tests synthétiques ajoutés, non exécutés. Aucun run, compilation ni essai matériel. Aucune commande ECU additionnelle, aucun changement Windows/DLL.
