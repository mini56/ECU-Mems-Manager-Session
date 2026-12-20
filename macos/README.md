# Portage macOS Intel
Branche de développement indépendante de Windows. Le code de la DLL Windows et les commandes des calculateurs n'ont pas été modifiés.
## Compilation (à lancer uniquement avec autorisation)
- Mac Intel x86_64 ; version de macOS réellement installée à confirmer avant de fixer la cible de déploiement.
- Outils de développement Apple, CMake, Qt 5 Intel avec Widgets, SerialPort, Charts, Sql, Network, OpenSSL Intel.
- Définir les chemins QT5_PREFIX et OPENSSL_ROOT_DIR et le numéro SESSION unique autorisé (MEMS_BUILD_NUMBER), puis exécuter `bash macos/build-intel.sh`.
- Le script doit produire, après compilation et tests réussis, un DMG de test Intel. Il ne publie rien et ne signe pas avec une identité Apple.
## Périmètre du port initial
- Transport ROSCO POSIX séparé : port série, trames communes et journal brut. K-Line et autres protocoles Qt conservés.
- Découverte des ports par Qt SerialPort (FTDI, CH340/CH341, CDC notamment).
- Paquet macOS avec les huit langues et les ressources existantes.
- Déchiffrement documentaire AES-256-GCM et transport HTTPS natifs/Qt. Le canal de mise à jour macOS est distinct du Setup Windows ; aucun manifeste macOS n'est publié.
## Contrôles encore nécessaires
Compilation et édition de liens sur macOS, Qt et OpenSSL embarqués, validation sur le système de 2018, lancement hors connexion et aide, installation documentaire (dont extraction), IA locale ONNX native, intégrité des enregistrements et essais de communication sur banc pour chaque famille. Les pilotes USB réellement disponibles, le comportement physique K-Line, les spécificités macOS (Dock, raccourcis et réglages) et la signature/notarisation restent à contrôler. Aucune validation matérielle ou compilation n'a été effectuée dans ce port initial.
