# A17 — MEMS 1.x : injection, allumage et libération
Portage des commandes existantes (source desktop : mems222_sensor_observation.h, librosco-x64/rosco.h, memsinterface.cpp, mainwindow.cpp).
- F7 : injection historique ; EF : MPI ensemble ; DA / DB : groupes GMPI 1-4 / 2-3 ; F8 : bobine ; F4 : libération générale.
- Choix explicite de la topologie réelle ; aucune sélection par whitelist du firmware. La disponibilité réelle dépend du calculateur.
- Lecture 80 récente, régime et signal de rotation nuls, confirmation matérielle explicite. Une émission par commande. Pour EF/DA/DB, seul 00 confirme l'acceptation ; F7/F8 ne prouvent qu'un échange lorsqu'une réponse arrive. Observation logicielle bornée à une seconde pour l'injection. F4 demandé même en cas de réponse manquante ou d'annulation après tentative.
- Bouton F4 indépendant ; pas de lectures simultanées. Si l'état final est incertain, fin de session et journalisation. Une réponse ne prouve jamais le fonctionnement physique ou la coupure de l'alimentation.
- Cas unitaires ajoutés : groupes, réponse non nulle, bobine, échec et libération. Ils restent à exécuter. Pas de compilation, CI, ni essai matériel à ce stade. Pas de changement desktop ou DLL, pas de Wi-Fi/Bluetooth.
