# A31 — DAVP0011 / récurrence des défauts de température
- MEMS 1.6 et 1.9, dialogue ROSCO normal. Source : branche PC, Mems222::LegacyTemperatureRecurrence et MEMSInterface, traitement temperature.
- Action atelier distincte de l'observation passive. Confirmation explicite : CC affecte les défauts mémorisés, non seulement les températures. Pas de restauration.
- Moteur arrêté : paire 80/7D fraîche, données brutes journalisées avant CC. Un seul envoi, acquittement strict 00 ; aucun nouvel envoi en cas de doute.
- Lectures 80 distinctes en séquence exclusive, arrêt de l'observation après au moins 10 s et deux lectures valides, limite globale 30 s. Arrêt sur annulation, perte du dialogue ou régime non nul.
- DTC0 avant, dernier, union, occurrences et délai de première réception pour 01/02/10/20 ; aucune affectation universelle, aucun horodatage interne ECU déduit. Les anciennes valeurs ne servent pas de résultat après CC.
- Tests unitaires ajoutés, non exécutés. Validation physique et compilation à réaliser à la demande.
