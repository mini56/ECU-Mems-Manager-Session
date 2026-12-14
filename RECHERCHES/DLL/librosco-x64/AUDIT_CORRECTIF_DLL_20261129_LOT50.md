# Lot 50 — journal RX du transport RC5

Base 41e860c0d5c7731fa06dc7ccfe969a388ac1734d. Correctif limité au bloc read_more de rc5_session.c. Une lecture échouée pouvait perdre la trace des octets éventuellement déclarés par le pilote. Le nouveau code trace uniquement un nombre borné d'octets sans les ajouter au tampon de décodage si le pilote signale un échec. Le résultat d'échec et l'invalidation de la session sont conservés.

Production cee5143567f2e45512879e60b82398ac4d7e760d ; test de session fa48bea0974d59ddf2f905ad8e26758a2530cf2a. Empreintes FNV-1a des fonctions extraites avant 2029726087 (576 caractères), après 1563409342 (739 caractères), vérifiées sur le code GitHub.

Exécution locale effective du banc isolé C11 avec GCC et Clang, -O1 -Wall -Wextra -Werror -fsanitize=undefined. Sortie de chacun : RC5_RX 9256/10280 avant, RC5_RX 10280/10280 après. Le banc couvre 257 positions de tampon (0..256), deux résultats de lecture, deux états d'annulation préalable, deux résultats de l'attente et cinq nombres d'octets déclarés. Vérification du retour, de l'état de session, du compteur, des traces, des limites et des appels d'attente. Aucun diagnostic UBSan. Ce sont des combinaisons synthétiques, dont certaines redondantes ; elles ne représentent pas des incidents réels. Le premier essai Clang a été bloqué par l'indentation du banc local ; les accolades ont été corrigées avant les exécutions finales. Test de session Windows ajouté mais non exécuté.

Périmètre uniquement librosco-x64, aucun changement de Manager, d'export, de commande ou de workflow. Aucun run lancé par l'assistant. Compilation Windows et validation matérielle non effectuées. Aucun octet transmis à un ECU réel.
