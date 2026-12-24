# Préparation du premier APK de test — déclenchement uniquement sur ordre de Claude

Le projet Android reste sur `port/android`. Premier APK de test produit au run nº 5, voir ci-dessous.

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

Le workflow `.github/workflows/android-apk-request.yml` est ajouté uniquement à `port/android`, sans demande de run. Il réagit exclusivement à un push sur cette branche modifiant `android/ci/run-request.txt`. Ce fichier n'est pas créé lors de la préparation. Sur ordre explicite de Claude, un commit modifiant uniquement ce fichier contiendra le SHA complet de son parent, suivi d'un saut de ligne. Le workflow vérifie ce chemin unique, la provenance et le SHA du parent puis construit la source désignée, en lecture seule. Pas de release, pas de déploiement, et pas de lancement à chaque commit de code. Contrôle de préparation A176–A180 : 296 workflows hérités examinés, 282 avec événement push tous sur d’autres branches nommées, 14 manuels sans push ; aucun ne cible port/android. Vérifier de nouveau si ces workflows ont été modifiés depuis ce contrôle. Ne jamais déposer une demande sans autorisation explicite. Les commits de préparation et de documentation portent `[skip ci]`.

Documentation officielle : https://docs.github.com/en/actions/reference/workflows-and-actions/events-that-trigger-workflows

## Premier retour de compilation (24/12/2026)

Run nº 1, code envisagé 101 : arrêt à l’installation SDK (`sdkmanager: command not found`), avant Gradle assemble/test/lint. JDK et Gradle correctement installés. A181 ajoute l’installation autonome du SDK Linux via les outils officiels Google 22.0 (build 15859902, SHA-256 vérifié), puis licence et packages API 35 / Build Tools 35.0.0. Aucun changement de code diagnostic. Un nouveau run a son propre numéro de paquet ; 101 n’est pas réutilisé.

## Résultat du premier APK (24/12/2026)

- Run nº 5 : **vert**, [run GitHub](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51595033478).
- Source exacte A184 : `719a329dbaa41da535962843f3806c429f342d1f` ; APK `ECU-MEMS-Android-0.1.0-test-5.1-501-719a329dbaa4.apk`.
- Assemblage debug, suite unitaire (327 cas, sources de tests identiques au run nº 4), lint, contrôles d’identité/permissions/signature et somme SHA-256 : réussis. Avertissements de lint/outils non bloquants restent à examiner. Aucun essai physique Android effectué.
- [Artefact ZIP APK et contrôles](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51595033478/artifacts/17772132412), digest ZIP SHA-256 `9d780b8f59f0d6f5ea1b31e6bad224ab0995bfe917f75405eb26e8ee64b1b233`, échéance 07/01/2027. Conserver l’APK et son rapport avant échéance.
- Les runs 1–4 ont eu des numéros distincts et n’ont pas distribué d’APK ; détail des corrections dans PROGRESSION.md.

## Signature et validation

APK debug, pour essai seulement : à la demande de Claude, les APK verts de cette phase peuvent être mis à disposition sur le site MAJ en tant que préversions de test explicitement séparées, pas comme version stable. Android exige le même certificat pour une mise à jour ; un runner GitHub neuf peut produire une autre clé debug. Ne pas désinstaller une application existante sans avoir sauvegardé ses sessions locales ; définir une clé de signature dédiée et durable avec Claude avant distribution. Ne jamais déposer une clé privée ni un mot de passe dans le dépôt. La validation logicielle et les tests physiques restent distincts. Aucune affirmation de fonctionnement sur véhicule avant le banc.

Avant le run, communiquer le pourcentage d’avancement de la grille et le SHA retenu. Le numéro de paquet GitHub sera calculé à partir du numéro effectif du run et de sa tentative (premier run : code 101 si numéro 1/tentative 1). Le commit de demande est le seul commit autorisé sans `[skip ci]` pour cette opération ; aucune fusion PC.

## Mise à disposition Android sur MAJ (24/12/2026)

Claude demande une publication après run vert sur le dépôt existant [ECU-Mems-Manager-Session-MAJ](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ). Le premier transfert concerne exclusivement le run privé 5 validé : une tâche de publication distincte vérifie le run, l'archive et l'empreinte de l'APK, puis crée une préversion Android avec le seul APK renommé pour téléchargement et son SHA-256. Aucune source, aucun journal interne, aucune donnée de session n'est transféré. Le manifeste Windows et sa Release latest ne sont pas modifiés. Le résultat de la publication doit être vérifié avant d’annoncer un lien disponible. Les builds futurs devront utiliser une signature durable configurée en secret avant de promettre une installation de mise à jour conservant les sessions. Aucun téléchargement réseau depuis l’application Android ; mise à disposition externe au programme.

Transfert 501 terminé, [run de publication vert](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/actions/runs/51597401444) ; [préversion publique](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/tag/mems-android-test-501), [APK direct](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/download/mems-android-test-501/ECU-MEMS-Android-test-501.apk). SHA-256 APK : `27be6fca9745c66852dfef1c01a4bcf4a0a1578bebb7f5041615f6ca520e935e`. Télécharger sans accès au dépôt source privé. Le README public contient désormais la section Android. Pour un prochain transfert, toujours utiliser les identifiants réels du nouveau run vert, et un tag inédit ; le workflow de 501 n’accepte que l’artefact exact de 501 et ne publie jamais un autre build.

## Vérification d’installation et démarrage du 501

APK téléchargé du site MAJ, SHA-256 vérifié, sans reconstruction. Les quatre jobs de tests sur Android 7 (24), 15 (35), 16 (36) et 17 (37.2 stable) ont réussi 24 vérifications chacun : [API 24/35/36](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51599714161), [API 37](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51600430326). Le premier run a corrigé une assertion sur le libellé aapt2 ; le job 37 a été relancé seul après identification de la nomenclature du SDK, aucun défaut d'installation du 501 constaté. Le test simulé n'a testé ni communication USB matérielle ni diagnostic ECU. Libellés anglais partiels et positionnement de titre sous barre d'état après navigation à corriger (voir PROGRESSION.md). Artefacts 14 jours, APK de test public conservé.

## Validation d’interface avant diffusion des APK suivants

À partir d’A196, le run sur demande construit et vérifie l’APK puis le teste sur émulateurs Android 7 (API 24), 16 (API 36), 17 (image stable 37.2). Les jobs utilisent le même APK, contrôlent son SHA-256, l’installation, la navigation et la position du titre 5AS sous les barres système ainsi que les libellés anglais de connexion. Il ne s’agit pas d’un test de communication physique. Les captures restent dans les artefacts privés de tests ; seul l’APK et son SHA-256 sont mis à disposition après run vert.

Résultat 601 (0.1.0-test-6.1) : [run 6 vert](https://github.com/mini56/ECU-Mems-Manager-Session/actions/runs/51613056278), 87/87 contrôles d’émulateur sur API 24/36/37.2, [publication MAJ verte](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/actions/runs/51614102501), [APK 601](https://github.com/mini56/ECU-Mems-Manager-Session-MAJ/releases/download/mems-android-test-601/ECU-MEMS-Android-test-601.apk). SHA-256 APK : `a04fa300cdd540472f7bb3210c326e9d7cce2f3b43b4c102478451c362e72217`. Certificat 601 différent du 501 ; Android refuse une installation en mise à jour par-dessus le 501. Les APK 501 et 601 sont toujours des préversions ; une clé durable doit être configurée avant une chaîne de mises à jour installables sans désinstallation.
