# RC5 / EC5 — clôture de la recherche statique 3C et entrées collision
Base : 396ed6277cbf55abce3a679278433bc85da5faaa. Relecture des fichiers originaux transmis et de la table binaire, sans modification de la DLL ni intervention matérielle.

## 3C : structure et association démontrées
DAVI0021.DLL, SHA-256 941904802ca7486bfdfa5c6ff32fca0470f6d861108ba98e6ff3a52e8fff35bf. NE, segment code 0x0A00, segment données 0x4200 (offsets relatifs aux segments).
- Données 0x798 : requête 82 3C 41.
- Code 0x1B1–0x1CC : nombre de paires calculé par (en-tête & 0x1F - 2)/2, comparaison du service à 3C. La longueur de trame et la somme de contrôle du transport sont contrôlées dans le programme actuel.
- Code 0x307–0x325 : initialisation du tableau local des indices. 0x39F–0x451 : lecture des DTC 33 et mémorisation, à leur position, de l'indice de la première entrée correspondante dans la table 0x490. 0x45A appelle la routine 3C avec ce tableau.
- Code 0x209–0x277 : pour chaque paire 3C, récupère l'indice correspondant; si non nul, écrit le premier octet dans AH puis ajoute le deuxième dans AL (via AX avec AH remis à zéro), dans le mot de l'enregistrement à 0x498 + 10 * indice. Résultat = octet fort * 256 + octet faible.
- Table 0x250 : entrées 101–143 de type 3, liées aux mêmes enregistrements 15–57 que les défauts. Export 21 ECUS_GetScaledValue (code 0x5B4–0x5ED) convertit ce mot non signé sans facteur de mise à l'échelle identifiable; export 9 ECUS_GetScaledString (0x74C–0x775) et ECUS_ValueToString (0x8E2–0x90B) passent le mot au format "%d" (données 0x843 et 0x86E). Le maximum textuel générique 65535.0 existe à 0x8F6. Ceci ne prouve ni unité ni signification physique.
- DDJHCOMM.TSG et scénario DDJHCOMM de l'extrait maps-B10000: DOREADFAULT appelle DAUU0027 avec 43 libellés, puis FIRSTFAULT, NEXTFAULT, LISTFAULTS. Les variables de comptage concernent la liste de défauts. Aucun libellé spécifique n'établit la signification du mot 3C. DAUU0027, tactique générique, ne fournit pas cette preuve dans les données examinées. Aucun autre fichier des deux ZIP fournis ne contient simultanément les deux signatures de requête 33 et 3C.
- Recherche publique complémentaire : Blackbox Solutions SM040 décrit la mémoire DTC et l'identification EC5/RC5, sans définir 3C. La documentation Range Rover 2000 décrit des informations temporelles sur un autre système SRS; elle ne constitue pas une preuve de l'unité ou de la fonction de ce mot sur EC5/RC5. Aucune extrapolation.

## Entrées collision : ambiguïté démontrée dans cette version
DDJHCOMM.TSG NLSPARM 62 et 63 : deux fois le même texte "Kollision.".
Table données 0x490 : 58 enregistrements de 5 mots de 16 bits, pas 10 octets. L'index 1 (0x49A), 56 (0x6C0), 57 (0x6CA) contient exactement les mêmes cinq mots [0,0,1,0,0].
Table de références 0x250 : index 1 type 0 (identification); index 56 et 57 type 1 (état de défaut), 99/100 type 2, 142/143 type 3. Le parcours de 33 (0x3EC–0x457) compare uniquement les mots +2,+4,+6 et sort au PREMIER match. Les deux lignes collision sont donc inaccessibles via cette recherche dans cette DLL, masquées par l'index 1. Aucun code distinct n'est démontré. 1008/2008 restent inconnus dans le programme, sans annoncer ni exclure un événement de collision. Aucune opération de remise à zéro de collision n'est introduite. Cela ne démontre pas l'absence de diagnostic collision dans toutes les variantes du calculateur.

## Intégration
- Décodage des mots 3C dans rc5protocol.h, association positionnelle uniquement si trame valide, paires complètes et nombre identique de DTC. Les codes inconnus conservent leurs données. La réponse brute est toujours conservée si elle est valide; un échec 3C ne transforme pas les DTC 33 en absence de panne.
- Information numérique sans unité dans l'infobulle de description existante de la table RC5, clé 297763022 traduite dans les huit langues. Pas de nouvelle colonne, aucune modification des anciennes chaînes.
- Tests source pour zéro, 0x1234, 65535, code inconnu, historique, nombre différent, octet isolé, checksum, service incorrect, écho et ambiguïté collision historique. Contrôle JSON des huit ajouts; tests compilés non exécutés. Aucun run demandé.
- Restent ouverts : signification physique du mot 3C, unité, codes collision distincts, si une spécification constructeur propre au RC5 ou des captures déjà existantes les établissent. Ne pas demander de provoquer une collision, de déclencher un airbag ni de modifier le SRS pour valider ces pistes.
