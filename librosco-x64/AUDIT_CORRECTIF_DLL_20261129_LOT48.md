# Lot 48 — robustesse du journal TX/RX

Correctif de production affc73becffa2e18e7866ab9dea87686b404d5d9, limité à manager_trace_io.h. Le code antérieur ignorait le résultat de WriteFile et continuait à écrire des blocs après une écriture incomplète. Le nouveau code s'arrête après un échec ou une écriture partielle (ne répare pas le fragment déjà écrit), contrôle la taille du texte, refuse les libellés autres que TX/RX et formate les octets sans appels snprintf répétés. Format nominal conservé octet pour octet sur les scénarios testés.

Validation locale réelle : comparaison de l'ancien et du nouveau fichier, empreintes Git 594b020ca3733d3bcd21d5c8ddf0fe3ac10e4895 et 8507d85637993eb09b4caab27027f3b03983b5af. Banc Win32 simulé enregistré dans tests-portable/trace-file (windows.h blob 7ca4c275798643bbe2dc64a7953061cc42395a76 ; trace_file_test.c blob bc75911983af73d5820114a720d57a657f0de7f7). Ces trois derniers blobs concordent avec git hash-object des fichiers compilés localement. Avant : TRACE_FILE_TEST 1169/1175 (six échecs). Après : TRACE_FILE_TEST 1182/1182 avec GCC et Clang, chacun compilé avec -std=c11 -Wall -Wextra -Werror -g -fsanitize=address,undefined. Aucun diagnostic sanitizer. Sept contrôles supplémentaires portent sur les libellés invalides et ne sont exécutés qu'après correction. Banc couvrant 578 couples longueur/direction et huit scénarios d'échec d'écriture, plus cas sans fichier et paramètres invalides.

Reproduction depuis librosco-x64 sur Linux :

```sh
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -Itests-portable/trace-file -I. tests-portable/trace-file/trace_file_test.c -o /tmp/mems-trace-test
/tmp/mems-trace-test
```

Limites : API fichiers Windows simulées, pas de compilation Windows complète ni de test réel du système de fichiers ou de l'ECU. Aucun changement de l'application Manager, des exports, des commandes ECU ou des workflows. Aucun run lancé manuellement.
