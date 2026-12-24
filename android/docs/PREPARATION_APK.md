# Préparation du premier APK de test — déclenchement uniquement sur ordre de Claude

Le projet Android reste sur `port/android`. Aucun build, test ou APK n'a été exécuté ou produit.

## Construction manuelle sur Mac/Linux

Préparer JDK 17 (`JAVA_HOME`), Gradle 8.9, Android SDK plateforme API 35 et Build Tools 35.0.0. Le script ne télécharge pas les outils et ne lance rien à son installation. Le Gradle Wrapper n'est pas encore généré (pas de JAR ajouté).

Depuis le dossier `android`, après accord explicite et choix d'un numéro inédit :

```bash
bash ci/build-apk.sh 101 0.1.0-test-101
```

101 est seulement un exemple ; ne pas réutiliser un numéro pour deux paquets différents. Sous Windows, ouvrir le projet dans Android Studio avec JDK 17 et les mêmes SDK/Gradle, ou utiliser un environnement Bash compatible ; le script est prévu d'abord pour Mac/Linux.

Le script vérifie les versions, l'absence de modifications non enregistrées dans android/, exécute assemblage debug, tests unitaires locaux et lint, contrôle les permissions du manifeste **de l'APK résultant** (réseau, Wi-Fi et Bluetooth interdits), la version/identifiant, puis la signature. Un seul APK de test, son SHA-256 et un rapport de contrôle sont copiés dans un dossier de version sous dist/. Aucun déploiement ADB ni publication.

## GitHub Actions — exclusivement port/android

Claude a refusé la modification de la branche principale. Le modèle `ci/android-apk-manuel.yml` reste donc inactif. GitHub exige un workflow présent sur la branche par défaut pour `workflow_dispatch` ; le mécanisme de cette branche utilise à la place une demande de run par commit distinct, comme les demandes ciblées déjà utilisées dans ce dépôt.

Le workflow `.github/workflows/android-apk-request.yml` est ajouté uniquement à `port/android`, sans demande de run. Il réagit exclusivement à un push sur cette branche modifiant `android/ci/run-request.txt`. Ce fichier n'est pas créé lors de la préparation. Sur ordre explicite de Claude, un commit modifiant uniquement ce fichier contiendra le SHA complet de son parent, suivi d'un saut de ligne. Le workflow vérifie ce chemin unique, la provenance et le SHA du parent puis construit la source désignée, en lecture seule. Pas de release, pas de déploiement, et pas de lancement à chaque commit de code. Contrôle de préparation A176–A180 : 296 workflows hérités examinés, 282 avec événement push tous sur d’autres branches nommées, 14 manuels sans push ; aucun ne cible port/android. Vérifier de nouveau si ces workflows ont été modifiés depuis ce contrôle. Ne jamais déposer une demande sans autorisation explicite. Le commit de préparation porte `[skip ci]`.

Documentation officielle : https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows

## Premier retour de compilation (24/12/2026)

Run nº 1, code envisagé 101 : arrêt à l’installation SDK (`sdkmanager: command not found`), avant Gradle assemble/test/lint. JDK et Gradle correctement installés. A181 ajoute l’installation autonome du SDK Linux via les outils officiels Google 22.0 (build 15859902, SHA-256 vérifié), puis licence et packages API 35 / Build Tools 35.0.0. Aucun changement de code diagnostic. Un nouveau run a son propre numéro de paquet ; 101 n’est pas réutilisé.

## Signature et validation

APK debug, pour essai seulement, non destiné à diffusion. Android exige le même certificat pour une mise à jour ; un runner GitHub neuf peut produire une autre clé debug. Ne pas désinstaller une application existante sans avoir sauvegardé ses sessions locales ; définir une clé de signature dédiée et durable avec Claude avant distribution. Ne jamais déposer une clé privée ni un mot de passe dans le dépôt. La validation logicielle et les tests physiques restent distincts. Aucune affirmation de fonctionnement sur véhicule avant le banc.

Avant le run, communiquer le pourcentage d’avancement de la grille et le SHA retenu. Le numéro de paquet GitHub sera calculé à partir du numéro effectif du run et de sa tentative (premier run : code 101 si numéro 1/tentative 1). Le commit de demande est le seul commit autorisé sans `[skip ci]` pour cette opération ; aucune fusion PC.
