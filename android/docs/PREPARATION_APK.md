# Préparation du premier APK de test — déclenchement uniquement sur ordre de Claude

Le projet Android reste sur `port/android`. Aucun build, test ou APK n'a été exécuté ou produit par les lots A147–A148.

## Construction manuelle sur Mac/Linux

Préparer JDK 17 (`JAVA_HOME`), Gradle 8.9, Android SDK plateforme API 35 et Build Tools 35.0.0. Le script ne télécharge pas les outils et ne lance rien à son installation. Le Gradle Wrapper n'est pas encore généré (pas de JAR ajouté).

Depuis le dossier `android`, après accord explicite et choix d'un numéro inédit :

```bash
bash ci/build-apk.sh 101 0.1.0-test-101
```

101 est seulement un exemple ; ne pas réutiliser un numéro pour deux paquets différents. Sous Windows, ouvrir le projet dans Android Studio avec JDK 17 et les mêmes SDK/Gradle, ou utiliser un environnement Bash compatible ; le script est prévu d'abord pour Mac/Linux.

Le script vérifie les versions, l'absence de modifications non enregistrées dans android/, exécute assemblage debug, tests unitaires locaux et lint, contrôle les permissions du manifeste **de l'APK résultant** (réseau, Wi-Fi et Bluetooth interdits), la version/identifiant, puis la signature. Un seul APK de test, son SHA-256 et un rapport de contrôle sont copiés dans un dossier de version sous dist/. Aucun déploiement ADB ni publication.

## GitHub Actions

`ci/android-apk-manuel.yml` est un **modèle non actif**. Il n'est pas placé dans .github/workflows, donc aucun événement ne peut le déclencher. Quand Claude autorisera le premier run GitHub, il faudra rendre ce workflow disponible dans la branche par défaut, car GitHub exige la présence de workflow_dispatch sur cette branche. Il sélectionne le SHA complet d'une révision de `port/android`, vérifie son appartenance à la branche, utilise un runner Linux, et ne déclenche aucun workflow PC. Pas de push, cron ni release. Permissions contents: read uniquement.

Documentation officielle : https://docs.github.com/fr/actions/how-tos/manage-workflow-runs/manually-run-a-workflow

## Signature et validation

APK debug, pour essai seulement, non destiné à diffusion. Android exige le même certificat pour une mise à jour ; un runner GitHub neuf peut produire une autre clé debug. Ne pas désinstaller une application existante sans avoir sauvegardé ses sessions locales ; définir une clé de signature dédiée et durable avec Claude avant distribution. Ne jamais déposer une clé privée ni un mot de passe dans le dépôt. La validation logicielle et les tests physiques restent distincts. Aucune affirmation de fonctionnement sur véhicule avant le banc.

Avant le run, communiquer le pourcentage d'avancement de la grille, le SHA retenu et le numéro de paquet.
