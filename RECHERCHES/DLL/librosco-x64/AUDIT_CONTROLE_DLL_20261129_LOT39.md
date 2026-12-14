# Lot 39 — inventaire des 153 exports et de la couverture du contrat DLL

Révision contrôlée : 154ad65d46fde4a9f37619266d8aa66856eee87c. Contrôles statiques exécutés sur les fichiers GitHub de cette révision, sans compilation.

- 153/153 noms du .def ont une déclaration dans exactement un des douze en-têtes examinés. Répartition : rosco.h 58, family.h 11, transient_injection.h 6, protocol_catalogue.h 20, lucas5as.h 9, mems19_wakeup.h 5, mems2j_session.h 9, mems3_session.h 9, rc5_session.h 7, serial_adapters.h 3, auto_connect.h 16, session_timeouts.h 0.
- 153/153 noms ont une définition ou une instanciation de ROSCO_LEGACY_WRAPPER dans exactement un des quinze modules de production : setup.c 7, protocol.c 51, legacy_trace.c 0, family.c 11, transient_injection.c 6, protocol_catalogue.c 20, lucas5as_codec.c 5, lucas5as_session.c 4, mems19_wakeup_codec.c 3, mems19_wakeup.c 2, mems2j_session.c 9, mems3_session.c 9, rc5_session.c 7, serial_adapters.c 3, auto_connect.c 16. Les 15 modules figurent dans CMakeLists.txt. Aucun nom manquant ou déclaré/défini dans plusieurs fichiers selon cette recherche.
- 54/54 noms et ordinaux correspondent au .def de référence Session 264.
- manager_dll_contract_selftest.cpp contient les 54 vérifications de signature et 54 références de liaison, sans omission. abi_selftest.c contient 153 entrées dans le même ordre que les 153 ordinaux du .def. CMake déclare 17 tests CTest. Ces tests n'ont pas été exécutés dans ce lot ; les contrôles portent sur leur couverture déclarée, pas leur résultat.

## Obstacle à la validation Windows

Le workflow existant .github/workflows/rosco-45-exports-x64-audit.yml cible toujours Session 205 et appelle verify_session205_windows.ps1, qui utilise l'ancienne référence 205. Il ne permet pas d'attester la compatibilité avec une version récente de Manager. La référence Session 264 est disponible ; aucune source exacte de Session 286 n'a été identifiée dans ce lot. Pas de modification du workflow, pas de run, pas de publication, pas de changement de production DLL ni de Manager.
