# Correctif de régression MEMS 1.9 — lot 12
Base 1cff32dde79133af675d384b4c5bfe06c821d9cf. Référence Manager actuelle inspectée : 2ff71cc20df0e29598ef6b8e1259aa3417fd175f, memsinterface_dispatch.cpp.
Le lot 9 exigeait deux E9 si ACK=E9. Cette exigence pouvait rejeter un ECU valide sur câble sans écho. Elle est retirée.
- ACK différent de E9 : traitement habituel inchangé.
- ACK E9, un seul E9 : réveil provisoire sans écho; une lecture supplémentaire utilise le délai série déjà configuré. Deux E9 : réveil avec écho.
- Une occurrence E9 seule ne prouve pas l'identité du calculateur. L'API connect_identify garde la vérification CA/75/F4/D0 sur le même port; elle ne publie pas l'identité après un échec et ferme le port.
- Cas de simulation écrits : absence d'écho, double E9, écho seul sans ECU, absence de toute confirmation. Le simulateur d'init vérifie maintenant le mode d'écho et l'absence de confirmation, contrairement à l'ancien simulateur qui acceptait arbitrairement l'init.
- Limites : timing de la deuxième réponse et indistinguabilité d'un E9 solitaire à qualifier sur matériel. Aucun nouveau verrou, aucune commande supplémentaire, aucun export modifié. Aucun run ni compilation, aucune modification Manager.
