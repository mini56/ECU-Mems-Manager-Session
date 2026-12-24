# ECU MEMS Manager — Android

Port indépendant, branche `port/android`. Base Windows : f6ea70d003e846ffb9d2734b38247c3a9c96d279 (18/12/2026). Aucun fichier Windows/macOS ou DLL modifié.

Objectif : retrouver les fonctions de diagnostic existantes sur téléphone/tablette, hors ligne, avec une couche de transport indépendante des protocoles. Pas de dépendance à la DLL Windows ni d'émulation de l'EXE.

Choix initial : Java / Android natif, Android 7.0 (API 24) minimum, SDK 35, JDK 17, Gradle 8.9, AGP 8.7.3. USB Host/OTG en premier, USB-série mik3y 3.9.0. Périmètre explicite de Claude : exclusivement USB OTG (KKL / ROSCO USB). Aucun Wi-Fi, Bluetooth, réseau ou ELM327 dans le port Android.

Le journal `PROGRESSION.md` est tenu au fil de chaque commit. La connexion dépend du dialogue réel, jamais d'un catalogue de firmwares. Les données non établies restent absentes et les trames sont conservées.

Aucune compilation/run sans l'autorisation de Claude. Sur sa demande du 24/12/2026, publier les APK validés par un run vert sur le dépôt MAJ dans un canal Android séparé ; les APK debug restent des préversions de test. Projet à ouvrir depuis le dossier android sous Android Studio. La génération du wrapper Gradle reste à valider. La chaîne de préparation APK de test est désormais décrite dans [PREPARATION_APK](docs/PREPARATION_APK.md), avec script manuel et workflow à demande explicite uniquement sur port/android ; la branche principale reste inchangée. Premier build demandé par Claude terminé au run nº 5 ; [APK de test 501 et contrôles](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51595033478/artifacts/17772132412). L’écran de connexion utilise l’API USB Host avec dialogue en arrière-plan. Les premiers chemins de connexion/acquisition 1.9, ROSCO direct 1.3/1.6, 2J et 3 sont raccordés et compilés ; les essais matériels restent à faire. Les premiers dialogues de lecture Lucas 5AS et SRS RC5/EC5 sont également raccordés dans deux blocs indépendants. Leur couverture complète est suivie dans PROGRESSION.md.

[APK Android de test 501 — site MAJ public](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/tag/mems-android-test-501). Version test seulement, signature temporaire. Voir docs/PREPARATION_APK.md.
