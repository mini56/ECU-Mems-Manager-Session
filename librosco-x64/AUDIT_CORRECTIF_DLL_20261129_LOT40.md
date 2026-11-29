# Lot 40 — acquittement MEMS 1.9 : annulation et trace

Base bc8f641d1730d00cc3705075f85bb985e7a538a3.

Défaut : WriteFile pouvait échouer au moment d'une demande d'annulation ; la branche d'erreur renvoyait ACK_FAILED sans vérifier cette demande. Le byte éventuellement signalé comme écrit n'était pas enregistré. Le correctif conserve la trace d'un octet effectivement déclaré par le pilote, vérifie l'annulation avant d'interpréter le résultat et ne modifie ni le byte d'acquittement ni les temporisations ni les commandes. Aucun filtrage de firmware ajouté.

Production : d5c331723bca69c68ae44c9fd860295f791d87e0. Tests complets ajoutés : a29944f7ba1f679722ff33abf0c418791ef90e79.

Test effectivement exécuté localement sous GCC C11 -Wall -Wextra -Werror -fsanitize=undefined sur le bloc d'acquittement extrait (WriteFile, trace et callback simulés) : 5/12 avant, 12/12 après. Les 12 combinaisons couvrent retour BOOL vrai/faux, nombre déclaré 0/1/2 et annulation oui/non. FNV-1a avant 3644078840 (260 caractères), après 2226158498 (508 caractères), vérifié sur le fichier enregistré. Le test mesure la sortie immédiate du bloc, pas l'ensemble du réveil ; notamment l'ancien chemin d'écriture réussie pouvait détecter l'annulation plus tard. Six scénarios de réveil et un scénario d'identification/fermeture ont été ajoutés au selftest Windows existant, non exécuté ici.

Périmètre : uniquement librosco-x64. Aucun changement des 153 exports, de Manager ou des workflows. Aucun run lancé. Pas de compilation Windows ni de test sur ECU réel.
