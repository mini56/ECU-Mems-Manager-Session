# Lot 43 — validation complète des identifiants COM du registre

Défaut : une valeur REG_SZ contenant COM3 suivi d'un NUL puis d'un suffixe non nul pouvait être interprétée comme COM3. Correction : examiner la longueur retournée par le registre, refuser un suffixe non nul après le premier NUL, accepter un nom correctement formé même sans terminateur (cas autorisé par Win32), borner la copie et conserver les règles de normalisation ASCII existantes.

Production : 2cd1510a9c38a79098c3e4da7cb7d894cffeed87 ; tests : a9802325225d9e7eb2117119433cb73dcb70a1cc.

Banc isolé GCC C11, -Wall -Wextra -Werror -fsanitize=address,undefined : 9/12 avant, 12/12 après, plus 4/4 cas de limites supplémentaires après correction. Sortie effectivement obtenue : REGISTRY_PORT_PASS before=9/12 after=12/12 additional=4/4. Empreinte FNV-1a de la nouvelle fonction 2695009193 (384 caractères), contrôlée sur GitHub après enregistrement. Le banc simule les chaînes retournées par le registre, pas SetupAPI ni le pilote Windows. Seize scénarios enregistrés dans le selftest Windows existant ; non exécutés sur Windows.

Périmètre : uniquement DLL, aucun changement des 153 exports, de Manager, des commandes ECU ou des workflows. Aucun run déclenché volontairement. Pas de compilation Windows ni de validation matérielle.
