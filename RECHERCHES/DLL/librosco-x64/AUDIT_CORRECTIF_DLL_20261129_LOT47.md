# Lot 47 — isolation et durée de vie des journaux internes

Défauts démontrés : la fermeture d'une portée extérieure avant une portée intérieure laissait la première dans la chaîne des callbacks ; une seconde ouverture de la même portée pouvait créer un cycle. Une portée NULL n'était pas protégée à l'ouverture. Le correctif retire toute portée active à sa fermeture, ignore une ouverture dupliquée et accepte NULL sans effet. Le routage normal par handle et par thread est conservé. Aucun changement d'export, de commande ou de structure publique.

Production : ebb3f11fa844584bc196a4430d3bb53c8685ace8 ; test Windows complété : 3145c84449740837b33c8bde6411d65a4fe5dd00.

Exécution locale effective : fichier legacy_trace.c avant (git hash-object f9f30f988d4dcd37e19e135e8e089a611b0e8484) et après (81ea2b79425db3dc520508d5c276a9dec878ed5e), en-tête legacy_trace.h 48e1737dc56ecbe4207c331f236157e2e618bde6, identiques aux blobs GitHub. Compilation du module entier avec un en-tête minimal HANDLE/mems_info de substitution, sans ROSCO_BUILD_DLL. Banc pthread local : GCC UBSan avant TRACE_SCOPE_BASELINE 7/9, deux échecs de routage après fermeture hors ordre ; après GCC et Clang ASan/UBSan : TRACE_SCOPE_PASS 12/12 chacun, aucun diagnostic sanitizer. Les cas dupliqué et NULL n'ont été exécutés qu'après correction pour éviter blocage/crash du code initial. Test d'isolation d'un second thread compris. Le banc local n'est pas le CTest Windows, lequel reste à exécuter. Le scénario de fermeture hors ordre est un test de robustesse interne, pas une preuve de sa survenue dans Manager.

Périmètre : uniquement librosco-x64. Aucun changement de Manager, de workflow ou de filtrage firmware ; aucun run déclenché manuellement. Aucune compilation Windows ni validation matérielle.
