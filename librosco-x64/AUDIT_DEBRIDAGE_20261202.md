# Contrôle de débridage — 02/12/2026

Référence programme : build 322, d77096359d4681ebc1f1111414a79d3fcc7b5a2b.
Révision de départ : 408af35637ed5f896cef136d90881f4ecbc26f62.
Révision des corrections avant cette note : 074ae541963c963a96102be65c1d420f04eee28f.

Corrections groupées :
- 273c0ab : réception brute 80/7D de 1 à 255 octets, DTC partiels, D1 répétés, mesures transitoires sans longueur arbitraire.
- 07f667b : suppression du verrou catalogue des instruments sur le contrat du programme, préservation des sécurités physiques ; prélecture injection limitée aux champs requis ; lecture F0 brute indépendante de la valeur du mode.
- 9099e0d : capacité MEMS 2J/3 de 96 portée à 255 octets, mesures partielles conservées champ par champ.
- 074ae54 : priorité de détection identique au build 322 et référence ABI issue des deux vrais en-têtes du programme, avec tests dédiés.
- Cette révision ajuste également le test d'annulation ponctuelle : le deuxième essai (2J) doit être atteint après le premier essai 1.9, avant de déclencher l'annulation simulée.

Vérifications effectuées : relecture ciblée des sources des 32 unités C de production et de dépendances internes ; comparaison des noms et ordinaux dans les DEF réels ; 224 exports, 54/54 exports programme présents aux mêmes ordinaux, aucun ordinal dupliqué. Le DEF principal est strictement inchangé (blob 1d8573a69a05c927bff13da0e7e9b34bfb6aa240). Les quatre commits de correction modifient 38 fichiers exclusivement sous librosco-x64/.

Protections maintenues : cohérence longueur annoncée/reçue, checksum, bornes de chaque champ, absence de valeurs inventées, compatibilité du transport, exclusivité des transactions, conditions et arrêt des tests actifs, qualification des adresses et commandes. Les profils spécialisés ne sont pas assimilés à une preuve physique de prise en charge universelle.

Limites : contrôle statique ciblé, non certification exhaustive de chaque comportement. Tests de non-régression écrits mais non exécutés ; pas de compilation Windows x86/x64, pas de test sur ECU, pas de run déclenché, pas d'intégration ni publication. Le contrôle compare_rosco_complete.py du programme exige toujours exactement 54 exports et nécessite une adaptation avant intégration des 224 ; il reste inchangé hors périmètre. Aucun changement de programme principal. Les binaires ne sont pas validés.
