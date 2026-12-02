## Suppression de restrictions de lecture — 1er décembre 2026

Base : `0e37a29447ddd18e23a4f49525d58961c06cab99` (branche de travail existante).

Constat : les conversions historiques de 7D/06 (5 mV/octet) et 7D/13 ((octet-128)*25 RPM) étaient conditionnées par le catalogue NA et/ou la taille exacte de la trame dans le décodeur NA, et par deux références ROM dans le chemin 220. Les mêmes conversions existent indépendamment du catalogue dans mainwindow.cpp et mems217_passive.h. La structure complète est alimentée par mems_raw_decode.h (lambda_voltage et idle_speed_offset).

Correction : appliquer ces deux conversions uniquement aux octets présents et valides, y compris les trames courtes/longues et la structure complète reçue sans capture auxiliaire. La relecture des CSV restitue les mêmes valeurs à partir des octets enregistrés. Conserver les protections des commandes actives et les qualifications des autres champs spécifiques. Ne pas inventer d'octets absents.

Tests source : cas anonyme, trame courte, capture absente, relecture CSV, firmware hors profil 220. Tests modifiés, non exécutés ; pas de compilation ni de validation matérielle. Ce correctif n'est pas une certification générale de toutes les restrictions du logiciel. Aucun changement de DLL, de fichier de workflow ni de disposition graphique.

### Suite : états reçus et contrôle des listes

Suppression des critères de catalogue pour l'état de boucle fermée ordinaire 0/1 et le contact de ralenti 0/1 (diagnostic, rapport, historique IA, observation passive). Les valeurs non binaires restent soumises à une interprétation documentée. Tests sources adaptés, non exécutés.

Vérification statique : ecupages.cpp:1219 appelle instrumentSupported, non instrumentDocumented. memsinterface.cpp:633-680 exige une mesure fraîche et les interverrouillages, non la liste documentaire. memsextendeddtc.h:47-75 conserve les octets hors catalogue sous Status::Unverified ; ne pas assimiler un bit inconnu à un défaut confirmé. mainwindow.cpp:1858-1863 transmet le rapport ordinaire à l'IA même sans profil NA ; diagnosticpanel.h:35 fournit le rapport générique. Les conversions injection spécifiques et cartes RAM n'ont pas été généralisées sans preuve. Aucun workflow ni DLL modifié. Certification exhaustive non acquise.

### Profil générique et journal ordinaire enrichi

Le profil générique est un mode de lecture distinct du profil spécialisé NA. Un désaccord PETA empêche uniquement l'attribution d'une cartographie spécialisée. Les noms ASCII imprimables (minuscules, espaces, ponctuation) sont conservés sans normalisation. Les tailles 15–255 (80) et 14–255 (7D) étaient déjà acceptées ; 28/32 ne qualifie que le décodeur NA. Le DTC non qualifié à zéro ne doit pas produire automatiquement une conclusion « aucun défaut ». Le journal enrichi V3 des sessions ordinaires 1.3/1.6/1.9 sans profil NA conserve les champs V2 et les canaux numériques historiques. Les fichiers V2 et les journaux antérieurs restent lisibles ; les sessions structurées et partielles gardent leur chemin existant. Tests sources ajoutés, non exécutés. Les conversions ROM spécifiques et commandes matérielles ne sont pas généralisées sans preuve.

### Contexte IA ordinaire

Le chemin ordinaire de capture IA transmet également les champs bruts enrichis, la disponibilité des DTC et les conversions communes de correction de ralenti et tension lambda. Il conserve les valeurs historiques déjà présentes et ne force pas l'identification NA. Vérifications de source : cas anonyme, préservation d'une valeur existante, absence de conclusion DTC/injection inventée. Tests ajoutés, non exécutés. Ce correctif concerne les données transmises au moteur ; il ne valide pas toutes les réponses du service IA.

### Reprise après AGENTS.md 7a892666

Mesures et DTC du décodeur NA : appliquer les correspondances documentées aux champs effectivement présents, indépendamment de la longueur totale cohérente du paquet. Ne pas déduire un champ absent. Les bits ordinaires de défaut de température liquide et air, TPS et MAP sont lus sans liste de firmwares (références historiques mems_raw_decode.h et ecu-1x-shared.go). Les tests sources sont adaptés, non exécutés. Pas de modification des commandes, DLL, interface graphique ou workflow. Qualification du profil spécialisé et cartographies mémoire distinctes : audit restant, certification globale non acquise.

La qualification complète NA ne requiert plus une longueur exacte : les champs documentés 28/32 peuvent être suivis d'octets additionnels ; une paire courte demeure lisible champ par champ. Trois assertions de taille ont été adaptées. Inventaire séparé des protections de commandes effectivement examinées : AUDIT_SECURITE_COMMANDES_20261201.md. Aucun run ni compilation. Les profils physiques et les restrictions résiduelles ne sont pas certifiés.

### DTC communs hors catalogue

DTC0 01/02 et DTC1 02/20/80 : exploitation des bits communs (lecture historique mems_raw_decode.h, observation MAP mems222_sensor_observation.h et référence ecu-1x-shared.go). Les autres bits restent distincts et non attribués. Un groupe générique incomplet à zéro ne prouve pas l'absence de défaut. Les défauts communs positifs traversent le décodeur, les trames partielles, les groupes DTC existants, le journal, sa relecture et l'IA. Aucun changement de libellé, de disposition ou de commande. Tests sources ajoutés, non exécutés.

### Lecture complète sans journal auxiliaire

Les conversions documentées du décodeur NA utilisent désormais une seule fonction de qualification des champs présents, alimentée aussi par la structure complète réellement reçue. Aucune trame n'est reconstruite. La relecture CSV recalcule les champs qualifiés enregistrés à partir de leurs octets bruts, sans transformer rétroactivement les champs non qualifiés en mesures physiques. Les valeurs et unités existantes restent celles du décodeur. Tests sources adaptés, non exécutés.

### DTC étendus : continuité entre décodeurs

Les chemins enrichis (journal, relecture et IA) utilisent maintenant le décodeur étendu ordinaire déjà présent pour les groupes 2 à 6 hors NA. Les bits qualifiés positifs et les états sont conservés sans exiger la qualification de la totalité du groupe. Les données brutes et les bits non interprétés restent conservés. Une qualification complète non établie n'est pas assimilée à zéro défaut. Aucun nouveau circuit, adresse ou seuil inventé. Tests de source pour lecture et relecture 1.9, non exécutés.

### Tests instruments : longueur de trame et sécurité effective

Suppression du rejet systématique des paires partielles dans mems218_tests.h et le worker memsinterface.cpp. La même vérification de régime nul, vilebrequin arrêté, contact cohérent, fraîcheur, mode, exclusivité, arrêt manuel et restauration est appliquée aux champs effectivement reçus. Une trame courte contenant les champs requis est recevable ; absence de champ de sécurité ou état moteur non sûr interdit toujours la commande. Aucun changement de commande, texte, format ou disposition. mems220_measurements.h : longueur minimale des champs documentés au lieu d'une égalité exacte 28/33. Tests sources adaptés, non exécutés. Compatibilité physique de chaque sortie et chaque variante non démontrée par cette correction.

### Continuité des conversions déjà disponibles pour les trames ordinaires

Les mesures physiques établies dans mems219_units.h et mems220_measurements.h étaient absentes du journal enrichi, de sa relecture et des observations IA pour les profils 1.9 concernés. Les mêmes conversions et le même contrôle des quatre copies de référence TPS sont partagés ; les champs ayant une signification différente (DN/P-N, polarité du contact) ne sont pas assimilés. La correction d'injection déjà documentée (y compris preuve de champ isolé) et les états binaires lambda ne sont plus perdus dans ce chemin. Aucun nouveau calcul de ROM inconnu, seuil, unité, colonne, libellé ou commande. Le brut des champs non qualifiés reste disponible. Assertions sources ajoutées ; aucun run ni compilation.

### Revue transversale : MEMS 2J et 3

Les décodeurs 2J et 3 refusaient les charges utiles de plus de 96 octets et les blocs raccourcis même lorsqu'un champ complet était présent. Les sources RoverMEMS archivées (ecu-2j.go lignes 347–359, ecu-3.go lignes 207–217) montrent une longueur d'un octet ; les réceptions, contrôles et encodeurs utilisent désormais 1–255, avec longueur annoncée, somme/XOR et réponse attendue conservés. Blocs multi-champs 2J (0A/0B/0C/3A) et 3 (00/06/0A/0B) décodés champ par champ aux positions existantes. Aucune valeur ni horodatage actualisé pour un champ absent. Les réponses positives sans champ documenté restent une preuve de liaison, pas une mesure fictive. La bobine de l'Aperçu utilise la présence fraîche de coil1_us, non le nom de famille ; les octets 2J non convertis restent bruts. Les mesures complètes alimentent également le voyant lambda déjà existant et les détails DTC même sans journal auxiliaire. Aucune nouvelle commande ni modification de disposition, traduction, unité ou seuil. Tests sources 1–255 et blocs partiels ajoutés ; non exécutés.

## Identification D1 : suppression du dernier filtre de caractères

`mems16na_session_evidence.h`, `ecuidentification.h` : les huit octets de chaque enregistrement D1 cohérent sont conservés sans filtre ASCII/alphanumérique. `logger.cpp`, `analysistab_impl_part3.inc`, `memsinterface.cpp` : conversion Latin-1 de longueur explicite, journal hexadécimal réversible, sans insertion de caractères de contrôle dans les en-têtes. `mappedinjection_runtime_part2.inc`, `mappedinjection_runtime_part4.inc`, `injectionramtest.cpp` : cartographie active choisie depuis l'identité réellement reçue par le worker, sans normalisation susceptible de confondre deux firmwares. Les lectures génériques restent indépendantes de cette cartographie. Test source ajouté pour 1, 2 et 3 enregistrements contenant NUL, caractères de contrôle et octets non ASCII. Aucun test compilé ni run déclenché.

## Reprise du 02/12/2026 — restrictions résiduelles et cohérence des données

Base 8c314d6b94b9ef6e9ea4dc981ab3fa14e4479fcd. mems80_reply.h : seuil de 15 remplacé par le dernier champ demandé (3 pour RPM seul, 9 avec tension batterie) ; intégrité longueur et écho conservée. memsextendeddtc.h / mainwindow.cpp : les masques MEMS 1.3 déjà documentés à 7D/05 et le champ 7D/03 ne dépendent plus d'une longueur de 14 exactement. Le chemin brut complet sans trace utilise aussi le masque documenté. Aucun masque étendu à un firmware sans preuve. mems16na_decoder.h : les deux états binaires lambda/boucle sont traités à la source pour toutes les identités ; mems_partial_values.h : boucle et contact ralenti reçus alimentent les clés structurées existantes, sans nouvelle colonne de journal. mems16na_session_evidence.h : une commande intercalée invalide effectivement la paire ; le suivi DTC0 commun n'exige plus un profil NA lorsqu'il dispose d'une preuve qualifiée. Contrôles synthétiques adaptés pour les longueurs, réception anonyme et défauts présents/absents ; les anciennes assertions contradictoires avec les données de leur fixture sont corrigées. Tests et compilation non exécutés. Aucun changement de DLL ou des libellés, disposition, unités, graduations.

Limite identifiée dans librosco-x64/protocol.c:245–246 : la fonction native mems_read_frames exige encore 15 octets en 80 et 14 en 7D. Ce seuil est dans la source de la DLL protégée, non modifiée. Les trames plus courtes que ces seuils ne sont donc pas garanties accessibles par le polling natif actuel. Le contrôle 500–1500 de la phase 1 du test rapide définit son expérimentation au ralenti, et n'est pas présenté comme une limite de sécurité matérielle ni appliqué à la lecture courante.

### 02/12/2026 — suppression des minima de longueur dans l'application

Réception passive, validation de paire, relecture des traces, CSV et journal enrichi acceptent désormais tout conteneur non vide de longueur annoncée exacte 1–255, sans seuil global 15/14. Les champs absents restent absents ; le décodeur de structure complète garde son minimum structurel (pas de zéro de remplissage). Le cadran de papillon existant vérifie la présence de 80/09 avant lecture. La comparaison de trace avec une structure complète ne consulte que les octets effectivement présents et vérifie aussi lambda et correction de ralenti. Tests sources : 65 025 combinaisons de longueur, traces minimales, trames incohérentes et relecture CSV. Le test RAM ne refuse plus un régime effectivement reçu faute de tension batterie, utilisée seulement dans le rapport ; le tiret existant remplace la mesure absente. La phase 1 conserve son protocole expérimental au ralenti prévu dans l'interface et confirmé par l'utilisateur. Aucun changement de commande, DLL, format de journal ou disposition. Les limites 15/14 de mems_read_frames dans la DLL restent distinctes et non modifiées ; le polling natif ne peut pas être certifié au-delà de celles-ci. Aucune compilation ou exécution de test.

### 02/12/2026 — observations de capteurs sur trames courtes

Base 8de4353fd38e4b9c026fe04a76715bbf15439861. Dans `mems222_sensor_observation.h`, `sample` exigeait 80/0A pour observer aussi la température d'air (80/05), le MAP (80/07) et le TPS (80/09). Suppression de ce minimum global : présence vérifiée par champ, régime réellement reçu et nul toujours requis pour la progression du TPS et le contact de ralenti. `Observation::observe` ne compte aucune valeur de substitution ; une donnée absente ne prolonge pas son observation. Les conversions, seuils et textes existants restent inchangés. Consommateurs lus : `diagnosticpanel.cpp`, chemins de lecture complète et partielle et rapport de capteurs. `tools/mems222_selftest.cpp` couvre les 255 longueurs, le zéro reçu, la disparition de champs, la continuité des capteurs présents et le moteur tournant. Contrôles de source préparés, non compilés ni exécutés. Aucun changement de DLL, commande, workflow ou présentation. Le seuil de réception natif et la preuve des cartographies spécifiques restent hors validation. Audit global non clos.
