# Lot 45 — conservation des traces RX en cas d'échec partiel

Base : 656caa1935beda88aeede26c3869fc5e1872859c.

Le bloc mems_read_serial ignorait les octets éventuellement déclarés par ReadFile quand la fonction signalait un échec. Alignement de la journalisation RX sur la règle TX existante : tracer uniquement le nombre borné d'octets signalés, sans les compter dans le résultat de lecture réussie en cas d'échec. Aucun changement de commande, d'unité, de décodage ni de signature. Un échec reste un échec ; aucun octet supplémentaire n'est déclaré valide au programme appelant.

Production : ab6f914cce10394bc24da7f7812e0d8af919d4a2. Test Windows ajouté : 61bca83b04b480239b09bb32b167683501d9e242.

Exécution locale réelle du banc isolé GCC, -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined : READ_TRACE before=135/144 after=144/144. Les cas combinent un premier transfert valide de 0 à 2 octets, un résultat déclaré de 0 à 5 octets, succès/échec, connexion et accès au verrou. Contrôles : nombre d'octets valides retournés, nombre d'appels de lecture, contenu des traces et libération du verrou. FNV-1a des fonctions avant/après : 112732829/3597370388 ; longueur 872/1092 caractères. Empreinte après vérifiée sur GitHub. Le pilote est simulé : aucune preuve qu'un pilote réel fournisse un nombre non nul en cas d'échec, ni que ces octets soient exploitables comme données valides. Le test Windows ajouté n'a pas été exécuté ici.

Périmètre DLL exclusivement. Aucun changement des exports, de Manager ou des workflows. Aucun run déclenché manuellement ; pas de compilation Windows ni de test matériel.
