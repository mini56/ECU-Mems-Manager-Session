# ECU MEMS Manager — Android

Port indépendant, branche `port/android`. Base Windows : f6ea70d003e846ffb9d2734b38247c3a9c96d279 (18/12/2026). Aucun fichier Windows/macOS ou DLL modifié.

Objectif : retrouver les fonctions de diagnostic existantes sur téléphone/tablette, hors ligne, avec une couche de transport indépendante des protocoles. Pas de dépendance à la DLL Windows ni d'émulation de l'EXE.

Choix initial : Java / Android natif, Android 7.0 (API 24) minimum, SDK 35, JDK 17, Gradle 8.9, AGP 8.7.3. USB Host/OTG en premier, USB-série mik3y 3.9.0. Wi-Fi/Bluetooth à adapter aux interfaces transparentes effectivement compatibles, pas aux commandes AT d'un ELM327 par défaut.

Le journal `PROGRESSION.md` est tenu au fil de chaque commit. La connexion dépend du dialogue réel, jamais d'un catalogue de firmwares. Les données non établies restent absentes et les trames sont conservées.

Aucune compilation/run ou publication sans l'autorisation de Claude. Projet à ouvrir depuis le dossier android sous Android Studio. La génération du wrapper Gradle et la préparation de l'APK restent à valider.
