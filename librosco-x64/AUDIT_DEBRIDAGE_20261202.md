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

## Correction groupée complémentaire (base 563de08c00eecd813ee0ab42d7ce0a95e896a33c)

- Injection ponctuelle, série et rafale : le régime nul est désormais accepté. Prélecture exclusive de 80, sans dépendance de 7D ; aucune lecture normale simultanée au Mode 4. La rafale conserve aussi les données de source documentée lorsqu'elles ne contribuent pas au calcul. Les résultats à l'arrêt ne prouvent pas une injection physique.
- F0 : le parseur passif conserve tous les 256 états possibles ; les commandes actives conservent leurs contrôles de mode.
- Paire 80/7D : le retour booléen reste faux si la seconde trame échoue, mais la première trame complète est conservée et 7D est marqué absent. Aucun nouvel envoi après une première trame invalide. Les observations d'ajustement exposent la trame disponible avec longueur7d=0. L'interface historique mems_data ne dispose pas de présence par champ et ne fabrique pas un échantillon complet.
- DTC 2J : les neuf tables ROM attestent une réponse de 28 octets, pas les offsets d'une réponse plus longue. Le décodage spécifique ne doit donc pas inventer une attribution sur une longueur contradictoire. Tous les octets bruts restent disponibles, test étendu à 255 octets pour chaque référence et chaque bit. Pas de modification spéculative du décodage.
- Tests adaptés aux nouveaux contrats, non exécutés. Aucun changement de DEF, aucune compilation ou intégration ni run. La compatibilité du consommateur avec l'exploitation des résultats partiels reste à valider.

## Nouvelle recherche des restrictions — révision e407adae57568c23da9dfa401d25ff93c8ef38d1

Programme actif comparé : b8c31b76eba6f3afede77c5d97306ba2dc1fe8dd. Inspection statique des conditions des 32 unités C de production, de mems2j_transaction.inc, mode4_transport_internal.h et des en-têtes pertinents. Ce n'est pas une validation des 224 comportements exportés.

À corriger :
- fault_states.c:30, 296–298 : absence de profil neutralise même les indicateurs communs DTC0 (03) et DTC1 (A2) reconnus sans profil par mems16na_decoder.h:177–178, 219–222 du programme actif. Les conserver avec qualification partielle, sans conclure à l'absence de défaut sur les bits inconnus. Les deux décodeurs sont concernés.
- fault_states.c:35 : le décodeur historique efface unknown_bits et déclare non utilisé un groupe FF sur la seule base du profil et de la longueur. La nouvelle API n'en déduit pas cela (lignes 286–312) : incohérence à résoudre, préserver FF en tant qu'octet et ne classifier non utilisé que sur preuve propre au groupe.
- mode4_memory.c:15,40,57,127 : RAM limitée à huit requêtes par appel et les résultats complets précédant une erreur ne sont pas publiés ; ROM également atomique. Prévoir un chemin de résultats partiels avec compteur/présence et statut de restauration distinct, sans altérer la convention ABI historique ou reprendre une session non restaurée. L'atomicité et les limites de fenêtre ne sont pas à supprimer aveuglément.
- injection_burst.c:74–110 : des échantillons déjà complets sont écartés si une erreur ultérieure survient. Même exigence de résultats partiels, distinction d'échantillons valides et état de session. Ne pas présenter une session non restaurée comme exploitable.
- injection_acquisition.c:47 et injection_burst.c:59 : une trame 80 cohérente sans les deux octets RPM interdit la lecture RAM, bien que RPM soit désormais une métadonnée. Prévoir présence RPM distincte, sans fabriquer zéro, sans retirer le contrôle du mode ni qualification des adresses. Compatibilité de structure à préserver.
- adjustment_snapshot.c:47–51 : retour vrai sur preuve 80 seule après échec 7D ; ne pas assimiler ce résultat partiel à un transport sain. Contrat explicite de statut à établir sans casser l'ABI.
- firmware_io.c:145–147, 214–224 et 236–254 : analyse XF1/XF3 échoue entièrement sur référence non alphanumérique, plafond 64 Kio d'en-tête ou champ reconnu invalide. Préserver séparément les champs valides et diagnostic d'analyse partielle ; vérifier formats réels avant d'élargir les règles, conserver limites de structures.
- mems19_wakeup.c:175–178 : écart de compatibilité indépendant des bridages ; absence de la récupération 5200 ms après fermeture/échec de réveil sur même port introduite par le programme b8c31b7. À aligner et vérifier sans prétendre cause électrique démontrée.

Autres restrictions repérées, à qualifier plutôt que supprimer : fault_states.c:208 (table ROM 2J exacte de 28 octets, brut 255 conservé), rc5_session.c:120–122 (réponse DTC dont la queue n'est pas un nombre entier de couples : réception brute à distinguer du décodage, intégrité checksum conservée), lucas5as_codec.c:60–64 (statut global n'expose les compteurs qu'ensemble ; API get_fob_state:133–138 expose déjà chaque octet), limites de capacité réelles et qualification des adresses. Les anciennes fonctions mems_data n'ont pas de masque de présence ; conserver leurs contrats, exploiter API brutes et prévoir une représentation partielle explicite plutôt que des zéros inventés. Les checksums anciens non établis restent un manque de recherche, pas une preuve de bridage arbitraire.

Aucune modification de source C, DEF, programme ou workflow dans cette recherche. Aucun test compilé ou exécuté. Aucun run demandé/déclenché. Aucun résultat matériel. Cette note n'est pas une certification exhaustive.

## Lot regroupé suivant — base 83bd2c3521e4b5c16e2361749dad6519a09823ea

- Les deux décodeurs DTC historiques et catalogués conservent 03/A2 sans profil, sans déclarer les autres bits connus. FF n'est plus assimilé automatiquement à un groupe inutilisé.
- RAM Mode 4 : limite de huit supprimée, fenêtres bornées et restauration maintenues. Les variantes partielles RAM et ROM publient le préfixe complet et un statut distinct, sans modifier les signatures ni la publication atomique historiques.
- Injection : variantes avec présence RPM explicite, trame 80 courte cohérente acceptée, rafale avec conservation des échantillons complets malgré un échec ultérieur. Les anciennes signatures restent compatibles et exigent RPM disponible, faute de champ de présence. La nouvelle série accepte le RPM absent, transmet sa présence au callback et ne perd pas un échantillon complet en cas d'annulation après acquisition. L'ancienne signature reste conservée.
- Ajustements : variante indiquant si la paire est complète. RC5 : trame brute checksum valide acceptée, seuls les couples DTC complets sont interprétés. Lucas 5AS : compteurs partiels exposés avec masque de présence dans des bits auparavant libres; structure inchangée.
- XF1/XF3 : plafond 64 Kio supprimé, références imprimables acceptées dans la capacité existante, API partielle avec nombre d'anomalies et état du marqueur de fin. Analyse documentaire, pas une preuve d'identité ni permission d'accès.
- MEMS 1.9 : temporisation par port physique sur les ouvertures/fermetures gérées par la DLL; 2000 ms minimum, 5200 ms après fermeture récente d'un réveil 1.9. Reprise de la référence b8c31b7; pas de preuve électrique nouvelle. Les handles externes non ouverts par la DLL n'ont pas d'historique; pas de mémorisation de protocole favori. Les tests de temporisation sont préparés.
- Sept exports additifs 228..234 pour les contrats explicites. Comparaison effective des DEF : les 224 noms/ordinaux antérieurs, dont les 54 de la révision programme b8c31b7, sont conservés sans doublon. Total 231. Contrôles DEF/ABI adaptés. Les anciennes fonctions sans représentation de présence conservent leurs contrats; les nouveaux chemins doivent être utilisés lors de l'intégration pour exploiter ces résultats. La table DTC 2J exacte de 28 octets demeure qualifiée seulement sur les formes démontrées; les octets supplémentaires restent bruts.
- Aucune compilation ou exécution de test, aucun run, aucun changement de programme ou de workflow. Vérification statique uniquement; les chemins d'erreur, les architectures et la communication réelle restent à valider.

Contrôle statique avant enregistrement : 231 noms et ordinaux uniques, les 224 anciens préservés exactement, 54/54 exports programme préservés, 40 tests déclarés dans CMake. Les 40 tests ne sont pas exécutés. Le nom descriptif de l'ancien workflow contient encore 224 ; aucune modification du workflow n'est effectuée pour ne pas déclencher de compilation.

## Lot complémentaire — base 4d8fad5b1f7bd03b393923ce2245b6d705ab2f43

- MEMS 2J ROM : nouvelle variante partielle publiant uniquement les blocs effectivement validés avant un échec. Contrat atomique historique conservé. Ne jamais associer une réponse 63 tardive à une adresse différente ; la protection d'incertitude et l'intervalle qualifié sont maintenus.
- Injection : suppression des plafonds 4096 et 1000 ms dans la série historique également ; suppression du refus d'une capacité de rafale supérieure à 64 dans les deux interfaces. Allocation proportionnée aux échantillons, limite temporelle Mode 4, annulation et restauration conservées.
- Connexion sur port explicite : normalisation des alias COM en cohérence avec le détecteur, sans changer le port demandé ni les familles autorisées par le câble choisi.
- Les interfaces historiques dont la structure ne permet pas de représenter les champs absents restent atomiques ; utiliser les interfaces brutes/partielles existantes ou ajoutées. Les tailles de buffers et les limites de lecture de champs sont nécessaires à l'intégrité, les adresses et commandes restent qualifiées. Aucune hypothèse nouvelle sur la disposition DTC 2J au-delà des réponses documentées.
- 232 exports attendus, nouvel ordinal 235. Tests adaptés et ajoutés aux suites existantes, non compilés et non exécutés. Aucun run, aucune modification du programme ou du workflow. Pas de certification exhaustive.

## Correction suivante — base 6640282604f1f03d54ce9fbb2d565e6c6cf91c0a

- D1/D2 : suppression du plafond interne de 256 octets, réception bornée par capacité réelle et fenêtre de temps existante. Les réponses trop grandes sont consommées dans cette fenêtre, sans écrire hors buffer ni publier un résultat incomplet comme succès. F0 garde son format à deux octets. Vérifications préparées avec 300 octets utiles et écho présent/absent.
- Catalogue : les indices documentaires de nom injection et DTC sont indépendants des correspondances d'archive et de l'identité. L'identité NA confirmée demeure conditionnée à la famille et à une identité valide correspondante ; aucune permission de commande déduite. Les résultats d'archive ne sont plus effacés par une identité hors plage.
- DTC legacy : un profil optionnel invalide ne bloque plus les données reçues valides ; retour à la même interprétation partielle non qualifiée que sans profil. Aucun changement de structure ou de table DEF.
- Contrôle statique seulement, aucun test exécuté, aucune compilation, aucun run, aucun changement de programme. Les interfaces historiques atomiques restent inchangées en cas de trame invalide ou de buffer insuffisant ; les limites de capacité et de temps de transport sont maintenues. Ce lot ne certifie pas l'absence exhaustive de restrictions.

## Lot regroupé — base 66652d273c269f0ad5c911e86f625c9559ef03c1

- Journalisation auto-session : suppression de la perte systématique au-delà de 256 événements. FIFO extensible, libérée au drainage, effacement ou fermeture. En cas d'épuisement mémoire, conserver les événements précédents et signaler les pertes avec les compteurs ; callback brut toujours appelé. La taille de chaque élément ne tronque pas un flux, celui-ci est découpé en éléments successifs.
- Lecture auto-session : une projection facultative incohérente ne peut plus invalider un paquet brut cohérent. Nouvel accès au dernier paquet brut valide de l'opération individuelle même si buffer consommateur insuffisant ou annulation tardive, avec statut de l'opération distinct. Aucun changement de retour des fonctions historiques en cas d'échec. Pas de nouvelle requête ECU pour cet accès.
- Fichiers et images : plafond arbitraire 64 Mio supprimé de la lecture de fichiers et des analyses d'images génériques. Tailles fichier 64 bits, capacité size_t, espace d'adresses 32 bits vérifié sans débordement ; allocation réelle, bornes du format et checksums conservés.
- Un export additif ordinal 236, 233 noms attendus ; les 232 antérieurs inchangés. Tests préparés sur dépassement de FIFO, trames découpées, projection invalide, preuves brutes après échec et fichier supérieur à 64 Mio. Aucun test exécuté, aucune compilation, aucun run, aucun changement de programme. La suppression exhaustive n'est pas certifiée.

## Vérification statique des exports — base 2366172d1a1d41ecdaca5dc26bfad98c6974200f

AGENT.md relu. Les 33 unités C de add_library(rosco SHARED) ont été relues par groupes, avec recherche de conditions de filtrage et repérage des définitions. Quatre dépendances internes inspectées : mems2j_transaction.inc, mode4_transport_internal.h, session_timeouts_internal.h, manager_trace_io.h. Vérification des noms/ordinaux à partir de la table DEF : 213 définitions explicites et 20 wrappers par macro; union de 233 ordinaux distincts, aucun export absent de la recherche, aucun doublon. Ce repérage n'est pas une preuve de correction de chaque chemin. Programme actuel : build 324, 9f9592ab085f4ac6577b92ab39d212316e85d9cb ; 54/54 noms et ordinaux de son DEF conservés. CMake : une source commune x86/x64, 40 tests déclarés, non exécutés.

| Unité d'implémentation | Ordinaux repérés |
|---|---|
| setup.c | 1,3,4,5,7,9,12 |
| protocol.c | 2,6,8,10,11,13–27,28–47 (20 macros),48–54,150–153,216 |
| family.c | 55–65 |
| transient_injection.c | 66,68,69,154 |
| diagnostic_reads.c | 155–157 |
| mode4_memory.c | 158,212,229,230 |
| adjustment_snapshot.c | 159,160,228 |
| fault_states.c | 161,162,207,214,215 |
| dtc_profiles.c | 175 |
| firmware_library.c | 176–185 |
| firmware_io.c | 186–191,233 |
| peta_tables.c | 192–196 |
| firmware_analysis.c | 197–203,209–211,221,222,225–227 |
| timed_actuator.c | 163 |
| instrument_test.c | 172 |
| injection_profiles.c | 164,165 |
| injection_acquisition.c | 166,231 |
| injection_series.c | 167,234 |
| injection_burst.c | 174,232 |
| protocol_catalogue.c | 72–91 |
| lucas5as_codec.c | 92–96,213 |
| lucas5as_session.c | 97–100 |
| lucas5as_output.c | 168 |
| lucas5as_learning.c | 169–171 |
| mems19_wakeup_codec.c | 101–103 |
| mems19_wakeup.c | 104,105 |
| mems2j_session.c | 106–114,218 |
| mems3_session.c | 115–123,219 |
| rc5_session.c | 124–130 |
| serial_adapters.c | 131–133 |
| auto_connect.c | 134–149,204,205,217,220,223,224,236 |
| mems2j_transaction.inc | 173,206,208,235 |

Les deux unités sans export direct sont legacy_trace.c et mems19_recovery.c ; les trois en-têtes internes hors transaction n'exportent pas directement de fonction.

Corrections de ce lot : plafond QueryDosDevice de 1 048 576 caractères supprimé, croissance limitée par DWORD, size_t et allocation réelle. Le test auto_connect introduit au lot précédent utilisait family non déclaré dans la boucle mode : corrigé. Nouveaux contrôles de croissance écrits, non exécutés.

Limites restantes : les lectures historiques à structure fixe (mems_data, RPM sans présence, résultats atomiques) ne peuvent représenter les champs absents ; interfaces brutes/partielles disponibles, mais intégration non faite. Lucas 5AS 127 octets correspond à kMaxDocumentedPacketBytes du programme 324 (lucas5asprotocol.h:76) : ce plafond documentaire n'est pas une preuve de limite physique pour toutes les variantes. DTC 2J 28 octets : disposition ROM exacte connue, brut accessible au-delà. Les commandes actives et adresses qualifiées gardent leurs conditions de sécurité. Les plafonds temporels et les autres chemins d'erreur nécessitent encore une justification complète. La compatibilité de la dernière version, les checksums anciens et le contrôle exhaustif des chemins ne sont pas démontrés. Aucun run ni compilation ni modification du programme. Ne pas certifier l'absence de bridage sur la seule couverture des définitions.

## Lot de correction groupée — base 50e515f5f318e5f0299de85250ebe0eff8123a6b

- Décodage DTC et ajustements 80/7D : valider chaque côté séparément, ne jamais lire les octets du côté invalide; préserver la trame cohérente, longueur 0 pour le côté exclu. Échec si aucune trame valide. Les fonctions de décodage ajoutées (hors ABI historique 54) changent intentionnellement leur comportement sur les entrées mixtes; tests adaptés.
- DTC à règles explicites : une règle erronée devient non qualifiée sans effacer les autres groupes; un nombre de règles invalide désactive la projection facultative. Une référence absente même avec longueur incohérente ne bloque plus le brut DTC 2J ou 1.x/1.9. Pas de qualification spéculative.
- Catalogues injection et DTC : comparaison ASCII insensible à la casse comme les recherches documentaires; 296 et 123 références respectivement vérifiées sans doublons de nom. Famille non reconnue ne masque plus les preuves de nom indépendantes; aucune permission active déduite.
- Lucas 5AS : octets de série partiels conservés avec masque de présence dans des bits libres, structure inchangée. Limite 127 et ambiguïté 0x83 longueur/écho non résolues par ce lot; pas de modification spéculative du transport.
- Aucun export/ordinal ajouté ou modifié. Tests écrits, non exécutés. Aucun run ni compilation ni modification du programme. La démonstration intégrale reste incomplète.

## Lot Lucas 5AS — base 2e4a66d1ba5ef8f307bc4d3340907718c7894063

- Supprime le plafond documentaire 127; longueur annoncée sur un octet, domaine 1..255. Le paquet de longueur 1 ne présente aucun champ. Aucun décodage supplémentaire arbitraire.
- 0x83 est soit écho, soit longueur 131. Extraction sur flux stabilisé, préférence pour un candidat unique finissant à la frontière; sinon candidat complet unique. Ambiguïté non tranchée par invention. Réception avec stockage extensible et délai absolu préexistant; accès au flux reçu, y compris écho, réponse tronquée, ambiguïté ou capacité insuffisante, via ordinal 237. En cas d'échec de l'ouverture initiale la session n'est pas publiée et son stockage est libéré (contrat historique).
- 234 exports, les 233 précédents conservés; contrôles et tests synthétiques 1..255 préparés. Aucune commande active ajoutée, aucune compilation, aucun run, aucun changement de programme. La validation matérielle et la démonstration globale restent à faire.

Cas limite explicite : écho 83 suivi d'une trame de 130 octets et trame directe de 131 octets peuvent avoir exactement le même flux. Les tests exigent alors conservation du flux et absence de qualification automatique, non la suppression des octets. L'appelant ayant établi le début exact peut décoder directement la tranche cohérente. Aucun test exécuté.

## Lot de suppression et preuve statique — base 8bea354839b355a909e788f6328c24b95ed4a062

- Les échanges F0/D1/D2 disposent d'un accès au flux reçu sans taille de sortie imposée, via callback de réception associé au véritable échange. Tous les octets signalés par le pilote, même à la limite du délai, sur erreur ou annulation, sont transmis avant qualification. Aucun envoi additionnel autre que les échanges historiques et leur contrôle F0. Les API atomiques d'origine gardent leur contrat.
- Les lectures 2J transaction et ROM n'imposent plus la plage 50–3000 ms : tout délai non nul représentable par uint32_t est accepté. Le délai de réponse des sessions 2J/3 n'est plus plafonné à 60000 ms ; zéro conserve le délai historique. Les plafonds des timeouts synchrones Win32 restent à justifier séparément, ne pas les confondre avec le délai de réponse.
- Tests préparés pour réponses de 300 octets, erreurs de réception/restauration, mode incorrect, délais extrêmes. 235 exports attendus, nouvel ordinal 238 ; anciennes signatures et ordinaux conservés. Aucun test compilé ni exécuté. Aucun run, aucune modification du programme.

## Lot temporisations synchrones — base 5300462c81b9be93dfa5d5cf9a0e463b7260122e

Suppression des plafonds 60000 ms et 1000 ms/octet. Validation arithmétique sur uint64_t du total constante + multiplicateur × nombre maximal d'octets réellement demandé : legacy INT16_MAX (ABI de retour), réception 2J/3 512 (buffers de transport), émission 257/260 (payload 255 + framing). Modes spéciaux Win32 MAXDWORD acceptés lorsqu'ils garantissent un retour immédiat ou borné ; les configurations ordinaires à attente indéfinie et totaux non représentables restent rejetées. Les réglages explicites de durée ne constituent pas une garantie d'annulation instantanée de ReadFile/WriteFile synchrones. Aucun changement de commandes, de durée par défaut ou de table DEF. Tests préparés pour valeurs au-delà des anciens plafonds, zéro avec multiplicateur non nul, limites de représentation et modes spéciaux. Aucun test compilé ni exécuté, aucun run. Ce contrôle ne constitue pas une preuve globale de tous les chemins.

## Lot regroupé — base 949866eabef95ea752567a62d9f517099cc9afb3

AGENT.md relu, condition préalable à toute compilation appliquée.

- MEMS 2J et 3 natifs : les réponses positives ou négatives correspondant à l'échange et validées par checksum restent accessibles même si la publication à l'appelant échoue ensuite (taille du buffer, contrat de longueur). Dernière réponse intermédiaire conservée si aucune réponse terminale n'arrive. Numéro d'échange et statut filaire indépendants du dernier statut d'appel. Pas d'I/O supplémentaire, pas d'attribution d'une réponse étrangère. Les traces restent la source pour tous les événements et les réponses antérieures.
- Connexion automatique : suppression du plafond de trois réallocations pendant l'énumération de ports en croissance. Arrêt sur erreur réelle, allocation impossible ou annulation. Aucun changement de famille ni de commande de connexion.
- Lucas 5AS : la lecture du paquet initial mémorisé ne dépend plus de l'état de la liaison après une erreur. La lecture active conserve ses conditions de sécurité.
- Deux exports additifs 239/240. Tests préparés sur les réponses de 255 octets avec buffer insuffisant, réponse négative, instantané de ports nécessitant sept réallocations, annulation et lecture du cache après perte de liaison. Aucun test compilé ni exécuté. Les autres chemins et notamment la conservation des acquisitions RAM/injection incomplètes au sein d'un échantillon restent à examiner ; la démonstration exhaustive préalable à toute compilation n'est pas achevée. Aucun run, aucune compilation, aucun changement de programme.

## Lot injection — base 314650e7a3ac45423b66abca6c800436f973d0f0

- Acquisition individuelle : utilisation du moteur RAM partiel avec nombre de lectures validées, conservation indépendante de RPM, état, source et base. Une erreur de calcul, annulation tardive ou restauration échouée n'efface pas les champs disponibles. Un masque séparé identifie la disponibilité du calcul. Les contrats atomiques antérieurs restent accessibles.
- Rafale : conservation des échantillons complets et des champs validés du dernier échantillon incomplet, séparément. Préflight RPM conservé même si annulation après réception. Aucune valeur absente présentée comme une mesure. Pas de modification des commandes ou adresses qualifiées.
- Série : livraison du dernier enregistrement partiel avant arrêt en erreur ; statut distinct du contenu. Aucun nouvel essai sur liaison incertaine.
- Trois exports additifs 241–243, 240 attendus. Tests préparés sur préfixes RAM de longueur 0–3, échec de calcul, restauration, interruption entre lectures, trois transports legacy et série partielle. Aucun test compilé ni exécuté. Les autres chemins de réception et de conservation doivent encore être vérifiés. Interdiction de compiler maintenue selon AGENT.md. Aucun run ni intégration.

## Lot regroupé conservation et cohérence des preuves — base eba0629e1c0fc50582afc25375cff8393eb40aca

AGENT.md relu. Aucune compilation autorisée.

- RC5 : la réponse DTC validée par checksum est désormais accessible indépendamment de la capacité du premier buffer de sortie ; accès au dernier paquet sans nouvelle lecture ECU. Un nouvel échange DTC invalide le cache, mais une autre opération ou un argument rejeté avant échange ne l'efface pas. Aucune commande nouvelle. Limite de 64 octets du cache déterminée par les six bits de longueur du format RC5 (longueur = champ + 1).
- MEMS 1.9 : les deux chemins de réception du réveil (clés et confirmation d'adresse) transmettent au journal les octets effectivement signalés par le pilote, y compris si ReadFile échoue. Ces octets en erreur ne sont pas utilisés pour qualifier une connexion. Tests de défaillance après chaque octet du réveil sans écho.
- MEMS 2J et 3 : le statut d'appel associé au dernier paquet est mémorisé au moment de son échange, et mis à jour lors du rejet de capacité ou de contrat qui concerne ce paquet. Une opération ultérieure rejetée sans échange ne réécrit plus ce statut. Le dernier statut général reste disponible via last_transaction. Tests de conservation après appels invalides, positifs et réponses négatives. Pas de modification des commandes ou des délais.
- 241 exports attendus, ordinal additif 244 ; anciens noms/ordinaux conservés. Contrôles de sources seulement, tests préparés non exécutés. Aucun run, aucune compilation, aucun changement de programme. La démonstration exhaustive exigée par AGENT.md reste incomplète.

## Lot projection legacy et journalisation — base 66ca1abb1a2a9e6b1ca3b130e1ec5fcd22e21358

AGENT.md relu. Les 56 champs de mems_data ont été mis en correspondance avec les affectations de la projection historique (52 champs à un octet, 3 champs à deux octets, un agrégat DTC). Moteur commun : présence indépendante par champ, aucun profil, conservation des longueurs valides 1–255 et des octets de suffixe dans la paire brute. L'ancien contrat mems_read reste complet/atomique parce que sa structure ne comporte pas de présence ; les nouvelles interfaces exposent les données partielles sans inventer des mesures absentes. Le statut de paire reste distinct des preuves. Aucun changement de commande. Tests préparés pour chaque longueur et chaque champ, trame invalide d'un seul côté, trois transports.

Journal Win32 : suppression du plafond 4096 caractères du chemin configuré, dimensionnement selon la taille retournée par l'API et les ressources. Les enveloppes C++ du fichier copié dans la DLL tracent les transferts signalés même sur erreur, uniquement dans les bornes du buffer. Les échecs réels du système de fichiers restent possibles. Deux exports additifs 245–246, 243 attendus. Aucun test compilé ni exécuté, aucun run ni modification du programme. La démonstration globale reste incomplète.

## Lot documentaire XF1/XF3 — base 1f395921033c307d6e0c8d3aa925d69481c8a89b

AGENT.md relu. Le scanner PETA conserve désormais les noms/groupes de longueur arbitraire par vues de la source, sans plafond de 63 caractères, ni plafond du nombre de champs dans l'itérateur de tokens. Les structures historiques restent inchangées; un enregistrement non représentable ne bloque plus le scanner suivant. Les lignes non reconnues demeurent dans le fichier original, aucune qualification de leur structure ou d'adresse ECU n'est inventée. L'interface de vues conserve les offsets et le texte d'origine; les tokens vides et parenthèses sont traités sans interprétation. L'analyse partielle des en-têtes ne rejette plus le marqueur ASCII à cause d'un commentaire non ASCII, et conserve l'identité numérique indépendamment d'une référence non représentable. Le parseur strict conserve son contrat. Tests préparés sur noms de 160 octets, 42 tokens, groupe long, identifiant partiel et section annotée. Trois exports additifs 247–249, 246 au total. Aucun test exécuté, aucun run ni compilation. L'exhaustivité du débridage n'est pas démontrée.

Les symboles PETA peuvent aussi contenir des octets non ASCII : conservation et comparaison exacte sans présumer de leur encodage. Les délimiteurs structurels et caractères de contrôle restent distincts des noms. Test préparé, non exécuté.

## Lot regroupé — intégration des preuves partielles dans l'auto-session — base 801177cb209ab39a4fa0dfbdef3301292c7e6163

AGENT.md relu. La projection partielle des 56 champs legacy et les deux trames brutes sont accessibles par l'auto-session opaque, sans rouvrir le port ni ajouter une requête. Les preuves restent disponibles si 7D échoue après 80 ou si l'opération est annulée tardivement. Statut de l'opération indépendant ; rejet avant I/O ne modifie pas les sorties. Les compteurs et cache de lectures individuelles ne sont pas modifiés par une lecture de paire. Les scopes de trace sans callback ne bloquent plus un consommateur externe ou la trace fichier configurée. Deux assertions textuelles du contrôleur statique ont été actualisées pour refléter le formatage du garde historique de longueur, sans changer ce garde. Tests synthétiques écrits, non exécutés. Ordinal additif 250, 247 exports attendus; aucun changement d'ABI historique, aucun changement de programme, aucune compilation ni run. Démonstration globale encore incomplète.

## Lot auto-session — réponses natives et compteurs de trace — base cc70f130b4eabc421fee11b7a9a610416d40ea8a

AGENT.md relu. Les réponses natives 2J/3 validées et associées à la dernière opération générique (y compris négatives et intermédiaires) sont accessibles depuis la session opaque, par contrôle du numéro d'échange. Aucun nouveau trafic et aucun changement de statut natif ou de permission. Un rejet préalable ou une discordance de séquence ne peut attribuer une ancienne réponse à une autre opération. Les pertes de journalisation par manque de mémoire deviennent consultables même si aucun événement ne reste dans la FIFO; les compteurs suivent insertion, extraction et effacement. Deux exports additifs 251–252, 249 attendus. Tests préparés sur réponse négative, erreur de capacité, séquence discordante, FIFO vide avec perte simulée. Aucun test exécuté, aucun run ni compilation. Démonstration globale encore incomplète.

## Lot réception native — qualification locale après arrêt — base 2db69f0e750b3f941e921f07614c5c91d32d63f5

AGENT.md relu intégralement. Les deux moteurs de réception 2J et 3 ne quittent plus avant d'avoir examiné les octets déjà acquis par ReadFile avec succès lorsqu'une annulation ou une échéance survient entre réception et décodage. La qualification locale conserve une réponse correspondante validée par checksum, positive ou négative, via les accès aux dernières réponses existants. L'appel conserve son échec (annulation prioritaire sur échéance), les sorties historiques restent inchangées, aucune nouvelle lecture n'est effectuée après constat de l'arrêt. Les octets signalés lors d'un échec du pilote restent des traces non qualifiées. Les protections de checksum, écho, correspondance de service et capacité ne changent pas. Tests préparés pour quatre combinaisons par protocole (annulation/échéance, positif/négatif), contrôle des lectures et des sorties. Aucun export ajouté. Aucun test compilé ni exécuté. Démonstration globale encore incomplète.

## Lot périphériques — conservation des preuves d'ouverture et de réception — base 634eebc54beda778cfc628c0d13c4c47f708d626

AGENT.md relu. RC5 : la trame DTC complète déjà reçue reste accessible dans le cache si l'annulation ou l'échéance survient avant son décodage. Aucun succès d'opération ni modification des sorties historiques sur arrêt; aucun nouvel appel de lecture après arrêt constaté. Le checksum et la correspondance du paquet restent exigés. Lucas 5AS : le moteur d'ouverture commun accepte un observateur optionnel des octets de réveil et de la demande/réponse de statut. Il transmet même les octets bornés signalés lors d'un échec du pilote, avant toute qualification, sans rendre une session invalide utilisable. L'ancien contrat d'ouverture garde NULL et fermeture en échec. Aucun ajout de commande ECU; l'observateur cesse à la fin de l'ouverture. Tests préparés (RC5 annulation et échéance avec/sans écho; 5AS réveil erroné, réponse tronquée et ouverture normale). Ordinal additif 253, 250 exports attendus. Aucun test exécuté, aucune compilation ni run. Démonstration globale encore incomplète.

## Lot Mode 4 — conservation du mot en cours — base 54dbeb70c7726771de1c1d8b8abcd5d0cdd109bb

AGENT.md relu intégralement. Le moteur commun RAM, ROM, injection ne perd plus systématiquement la réponse du mot déjà demandé lors d'une annulation. Le seul chemin autorisé à poursuivre la réception après constat d'annulation est celui du mot déjà transmis avec succès : même échéance 120 ms, même silence 12 ms et même contrôle d'échos et de longueur. Aucun nouveau mot demandé après arrêt; les opérations de restauration obligatoires restent distinctes. Les mots incomplets, erronés ou non qualifiés ne sont pas interprétés; le journal brut reste accessible. Les interfaces historiques gardent leurs sorties atomiques sur échec. Les interfaces de preuves conservent les préfixes RAM/ROM, les champs partiels et les échantillons complets d'injection; le statut demeure CANCELLED ou RESTORE_FAILED. Tests préparés pour annulation sur premier mot, écho invalide, ROM, état/source/base injection, et restauration. Aucun nouvel export, aucune compilation ni exécution de tests. La démonstration globale reste incomplète.

## Lot analyse ROM hors ligne — fenêtre Intel HEX — base 73948588eceba897d7ca0977bd57f16f6e28ef33

AGENT.md relu. Le décodeur historique rejetait toute image si un seul enregistrement valide dépassait la fenêtre de destination, ou si un octet était répété. Le nouveau contrat de fenêtre partage son moteur : il conserve les octets qualifiés de la plage choisie, ignore uniquement les données extérieures à celle-ci, accepte les doublons identiques et signale les adresses contradictoires (compteur, présence 0, stockage FF sans valeur présumée). Les octets contradictoires restent dans le fichier source. Le résultat de couverture distingue une fenêtre vide d'un échec du parseur. Le contrat strict antérieur (y compris refus des chevauchements et données hors fenêtre) reste disponible; contrôle de checksum, structure, débordement d'adresse et EOF inchangé. Un fichier syntaxiquement corrompu reste rejeté, aucune récupération de records corrompus n'est revendiquée. Un export additif 254, 251 au total. Vecteurs préparés pour fenêtre intersectée, enregistrements à autres adresses, doublons et conflits persistants, fenêtre vide et fichier invalide. Aucun test compilé ni exécuté, aucun run ni modification du programme. Démonstration globale encore incomplète.

## Lot XF1/XF3 — indépendance de la reconnaissance et des champs — base ac2207c9b24c220512fde219aed28422323a3e2d

AGENT.md relu sur la branche DLL. En mode de preuve partielle, un préambule avant le marqueur explicite de format ne fait plus perdre tous les champs documentaires suivants. Les lignes du préambule restent exclues du décodage et comptées comme anomalies. Un champ numérique XF1 sans valeur ne consomme plus un enregistrement IDENT indépendant qui lui succède. Le mode strict, les capacités ABI, les règles de qualification des champs et l'exigence d'un marqueur de format restent inchangés. Cas synthétiques ajoutés pour préambule XF3, préambule XF1 avec valeur manquante, absence de marqueur et maintien du rejet strict. Contrôle statique : remplacements uniques des blocs, aucune modification de signature ni de DEF. Aucun test compilé ni exécuté, aucun run demandé. Démonstration globale encore incomplète.

## Lot checksums — conservation des champs indépendants — base 09c785b2a6e8931058d2f605f8c310becb66a790

AGENT.md relu intégralement. Le contrôle de couverture des six régions documentées masquait le mot checksum 1.9 reçu ou le marqueur MEMS3 reçu lorsque d'autres octets nécessaires au calcul manquaient. Il conserve désormais ces champs séparément et la somme attendue 2J/3, sans produire de calcul ni comparaison lorsque la couverture requise manque. Les deux octets de chaque mot doivent être présents, avec leur ordre natif. Aucun octet absent n'est inventé; le masque reste la preuve de présence, notamment pour un mot nul. Contrat de comparaison, bornes, régions qualifiées et ABI conservés. Cas ajoutés dans le test existant pour les six régions, marqueurs FFFF, 5AA5, invalide et incomplet. Contrôle statique des blocs et des appels crc_span; aucun test exécuté, aucun run ni compilation. Les anciens checksums non qualifiés ne sont pas résolus par cette modification et la démonstration globale reste incomplète.

## Lot DTC — qualification indépendante des groupes — base 4e70f1af97fd582fc2617149a6a948b95636302a

AGENT.md relu intégralement. Le décodeur de profils legacy n'annule plus les interprétations indépendantes valides DTC0, DTC1, DTC2 lorsqu'une autre description de groupe est invalide. Le groupe invalide conserve le traitement commun non qualifié. Le décodeur des dispositions passives accepte un préfixe de 1 à 7 règles dans l'ordre ABI documenté : les groupes omis restent bruts, sans lecture hors tableau. Les comptes supérieurs à 7 restent non qualifiés faute de contrat de disposition étendue; les contrôles de trame, longueur exacte, masques et circuits restent inchangés. Tests préparés pour chaque groupe invalide, tableau d'une seule règle, absence de règle et compte supérieur au contrat. Contrôle statique : aucune signature ni table DEF modifiée; aucune commande ECU ajoutée. Aucun test compilé ni exécuté, aucun run demandé. Démonstration globale encore incomplète.

## Lot regroupé — réponses natives positives après arrêt et tables XF1/XF3 — base 30ec8c0ccfc37f550258b2974887e9d117738377

AGENT.md relu intégralement. Le cache individuel de l'auto-session 2J/3 invalidait encore une réponse terminale positive complète quand le transport natif avait déjà qualifié et conservé la réponse mais rendu false (annulation/échéance). Les lectures de mesures et DTC récupèrent cette preuve exclusivement via le cache natif associé à la séquence de l'échange courant, au service et au préfixe de réponse attendus. Aucune réattribution d'une réponse ancienne, négative, intermédiaire ou d'un autre service/identifiant; aucune modification de statut ni des sorties atomiques sur échec, aucune nouvelle requête. Les observations comptent la réception positive indépendamment du statut de l'appel. Les deux interfaces d'énumération des tables PETA (structure historique et vue non tronquée) acceptent désormais un préambule avant le marqueur explicite XF1/XF3, comme le lecteur d'en-tête partiel; aucune ligne antérieure au marqueur n'est interprétée. Tests ajoutés pour les deux transports, mesures/DTC, cache périmé, mauvaise réponse, les deux formats PETA et absence de marqueur. Contrôle statique des chemins modifiés et des signatures. Aucun export ajouté ni modifié; aucun test compilé ni exécuté, aucun run demandé. Démonstration globale encore incomplète.

## Lot regroupé — observations 80/7D et qualification DTC indépendante — base ad69fc6d83833a9dcacb26f89a00e3ab44cb98c1

AGENT.md relu intégralement. La lecture explicitement brute de la paire 80/7D publiait ses trames mais ne comptabilisait aucune observation individuelle, contrairement aux lectures séparées. Elle comptabilise désormais 80 et 7D seulement après un 80 valide; aucune tentative fictive de 7D après échec 80, conservation du statut global (notamment annulation) et des longueurs indépendantes. Le cache historique de la dernière lecture individuelle reste inchangé. Le décodeur DTC1 ne masque plus une affectation valide 04 ou 08 parce que l'autre est invalide. Le groupe partiel reste non qualifié, les bits inconnus restent bruts, aucune nouvelle correspondance n'est inventée. La rafale historique ne convertit plus un échec déjà qualifié en annulation sans preuve. Contrôles statiques : les 123 noms du catalogue DTC sont uniques, les blocs modifiés et assertions ciblées sont relus; signatures et DEF non modifiés. Tests préparés pour 256 valeurs de DTC1, deux affectations indépendantes, observations sur paire complète/incomplète/annulée. Aucun test compilé ni exécuté, aucun run. Démonstration globale encore incomplète.

## Lot regroupé — cycles 2J/3 et preuves négatives après arrêt — base daa17b98bdf40412dd0f8bf304eb8ea0ed786f54

AGENT.md relu intégralement. Les deux cycles natifs perdaient dans leur callback une réponse terminale positive déjà qualifiée par le parseur quand la lecture retournait false après annulation ou échéance; le cache était ensuite remplacé par le prochain échange. Le callback et le compteur de réponses valides conservent désormais cette preuve (séquence nouvelle, service, indicateur positif, préfixe et longueur contrôlés), sans modifier le statut de la lecture ni le booléen global du cycle. Arrêt du cycle 3 sur annulation déjà constatée, même si le prédicat est transitoire. Les observations auto comptabilisent une réponse négative terminale effectivement conservée après annulation/échéance indépendamment du statut de l'appel; pending et réponse d'une autre séquence ne sont pas assimilés à un refus. Aucun changement de commandes, délais, ABI ou export. Tests préparés pour les deux cycles avec réponse positive/négative et arrêt, et observation négative après échéance. Contrôle statique des blocs et des contrats; aucun test compilé ni exécuté, aucun run. Démonstration globale encore incomplète.

## Lot regroupé — ports série explicites et résultats partiels Windows — base db87a303ce7fd91a582746ec526e6c12a7254100

AGENT.md relu intégralement. Correction de deux dépendances injustifiées : (1) le choix explicite d'un port et du type physique de câble n'est plus subordonné au succès de l'énumération de tous les ports; les métadonnées sont facultatives, le chemin du port canonique est construit indépendamment, aucun autre port ni protocole incompatible ne peut être tenté; (2) une erreur SetupAPI après des entrées individuellement valides ne les efface plus si QueryDosDevice échoue aussi. L'indicateur detected_by_system qualifie uniquement la ligne observée et non l'exhaustivité de l'inventaire. Aucun changement de bornes COM, de protocole, de commandes, d'ABI ou d'exports. Tests préparés pour énumération absente, vide, erronée, port différent, deux câbles, annulation et conservation du préfixe valide. Correction du commentaire contradictoire sur les observations 80/7D. Contrôle statique seulement, aucun test compilé ni exécuté, aucun run. Démonstration globale encore incomplète.

## Lot regroupé — présence RPM et annulation des actionneurs — base 6f15b8547644c0b12559c0cc664de8ea7b2bc0b1

AGENT.md relu intégralement. Correction de la sortie anticipée de l'acquisition en rafale : la variante avec présence RPM perdait l'indication de la mesure normale déjà reçue si l'annulation ou l'échec de GetCommTimeouts empêchait l'entrée en Mode 4. Les deux variantes étendues conservent désormais cette présence, y compris un régime réellement nul; la valeur sans échantillon complet est accessible dans la variante evidence. Aucun accès RAM supplémentaire, aucune modification de l'atomicité historique. Le test temporisé d'actionneur perdait aussi une annulation ponctuelle entre la boucle d'attente et le contrôle final après OFF. Le statut d'annulation est désormais conservé, OFF reste impératif, RESTORE_FAILED prioritaire. Les neuf paires et les trois configurations de transport sont inchangées. Tests préparés sur trames 80 de 1..3 octets, erreurs de configuration, annulation avant Mode 4, impulsions d'annulation avant/pendant/fin d'attente et échec OFF. Contrôle statique des chemins modifiés; aucun test compilé ni exécuté, aucun run. Démonstration globale encore incomplète.

## Lot regroupé — limites de couverture ROM et observations de démarrage — base e8b21effc6b9173d5e6dd1e705b3a4156969d365

AGENT.md relu intégralement. Correction des contrôles de couverture qui invalidaient une région CRC/somme correctement capturée à cause d'un masque hors de cette région : validation locale des masques pour les six régions et pour le contrat CRC 1.9, refus inchangé des masques invalides dans la zone analysée. Pour l'observation indépendante du démarrage, seuls les octets marqués exactement 1 peuvent qualifier une signature ou des instructions : les autres n'effacent pas les observations indépendantes. Les lectures ROM Mode 4 ne refusent plus une borne impaire inutilisée; elles vérifient les deux octets de chaque mot aligné demandé contre les limites qualifiées, sans élargir le domaine autorisé, modifier les commandes ou inventer de mapping. Les sorties atomiques et partielles partagent ce contrôle. Tests préparés pour les six régions, les masques extérieurs/intérieurs, la signature indépendante, les bornes impaires et la protection des mots traversant les limites. Signatures/structures/exports inchangés. Contrôle statique seulement, aucun test exécuté, aucun run ni compilation. Les checksums anciens non démontrés et la compatibilité fonctionnelle exhaustive restent ouverts.

## Lot regroupé — SAVE 81 et rotation des mesures 2J — base abb3e13711c16acb67944d86892edbfe732fa7fc

AGENT.md relu intégralement. Comparaison avec memsinterface.cpp, lignes 70–150, branche programme fix-documentary-additive-session-161-20261118 : le programme corrige la confirmation SAVE 81 à 700 ms pour les deux transports, mais setup.c de la DLL fixe 100 ms par défaut et protocol.c n'appliquait aucune fenêtre spécifique. Les trois temps 186/189/190 ms sont consignés dans les commentaires de cette révision programme (journaux originaux non relus lors de ce lot). Un seul moteur d'échange à un octet sous verrou applique ce minimum aux appels SAVE historiques, génériques, familiaux, ROSCO et K-Line, préserve les délais plus longs et restaure les réglages originaux. Les autres commandes, notamment 0F/FA, ne reçoivent aucun délai supposé; aucune répétition de commande. Un échec exige récupération par le propriétaire de la session, il ne prouve pas une absence de sauvegarde. Correction 2J : la rotation des mesures primaires et supplémentaires n'avance plus pour les slots non transmis d'un cycle interrompu, en utilisant le marqueur de transmission complète de l'échange courant. Tests synthétiques écrits pour les fenêtres SAVE, les modes de délai Win32, les erreurs, les transports et la reprise de rotation. Contrôle statique, signatures/structures/exports inchangés. Aucun test compilé/exécuté, aucune compilation ni run. Contrôle exhaustif et validation matérielle restent incomplets.

## Lot regroupé — blocs ROM 2J et conservation des réponses périphériques — base 72511585f171b59caa524a374167f4aad949ba5e

AGENT.md relu intégralement. Correction d'une perte de données ROM : mems2j_transaction.inc ne publiait pas le dernier bloc exact déjà reçu et contrôlé par le transport lorsque celui-ci signalait annulation/échéance. Le rapport compte désormais ce bloc, l'API partielle le publie, l'API atomique conserve son contrat. Le statut de l'appel reste en échec; pas de requête supplémentaire. La levée de l'incertitude d'adressage exige la même séquence, transmission complète, service 23, réponse terminale et préfixe/longueur exacts (ou négatif terminal du service); les réponses pending, anciennes, courtes ou contradictoires ne sont pas assimilées à un bloc valide. Les contrôles de plage et d'intervalle qualifié sont maintenus. RC5 et Lucas 5AS : le cache du dernier paquet n'est plus détruit par un échec de purge ou, pour RC5, une annulation avant toute nouvelle tentative d'écriture. Les états de transport restent inchangés. Tests préparés pour sorties atomiques/partielles, annulation et échéance, réponse négative/pending, longueur et séquence, conservation des caches. Contrôle statique seulement, signatures/structures publiques/exports inchangés, aucun test exécuté, aucun run ni compilation. Les checksums anciens et le contrôle exhaustif restent ouverts.

## Lot regroupé — série d'injection et champs documentaires XF1 — base 068dc7f29d2b5374d959f878dc65eb0be998f00f

AGENT.md relu intégralement. Correction d'une perte résiduelle dans la série historique : injection_series.c écartait une acquisition réussie et restaurée si une annulation survenait avant le callback; les deux variantes étendues pouvaient également oublier une annulation ponctuelle entre acquisition et callback. Les trois variantes livrent maintenant le dernier échantillon entièrement acquis, mémorisent l'annulation et s'arrêtent sans nouveau cycle. Les acquisitions échouées restent distinctes, aucune modification du contrôle Mode 4 ni des adresses. PETA : les champs unité des constantes et volatiles XF1 étaient refusés au-delà de 16 tokens, bien que le contrat conserve le suffixe intégral dans un champ de 512 octets. Découpage limité aux champs obligatoires, conservation du suffixe complet, contrôle des parenthèses et de la capacité réelle. Tests sources adaptés pour les trois transports et interfaces avec annulation ponctuelle; ajout des longueurs 1..512 de l'unité XF1 et d'une parenthèse non fermée. Comparaison statique des blocs modifiés, aucune compilation ni exécution de test. Exports, ABI et programme principal inchangés. Contrôle global et checksums anciens non démontrés restent à terminer.
