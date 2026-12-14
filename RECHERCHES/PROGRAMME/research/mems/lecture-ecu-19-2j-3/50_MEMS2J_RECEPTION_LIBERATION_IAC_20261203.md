# MEMS 2J — réception, intégrité des trames et libération IAC (lot 50)

Base 9878e5a056cdc4c0f1d3440d81b2ed06b24a9c9b, AGENTS.md relu. Sources : neuf ASM du répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/ au commit archive ef3a6a52844fa535f903e58dc3a177de55db6ac3. Inspection statique, aucune commande envoyée.

## Récepteur commun : longueur déclarée et checksum

Les neuf désassemblages présentent les opérations homologues ci-dessous. Dans la branche de format court (bits hauts nuls et longueur basse non nulle), les six bits bas du premier octet fournissent L ; le compteur cible est L+2 (longueur, contenu, checksum). Le compteur d'octets est comparé à la cible moins un ; à la position du dernier octet, le récepteur compare celui-ci à la somme additive sur huit bits accumulée auparavant.

| ROM | Extraction L | Cible L+2 (stockage) | Comparaison compteur | Comparaison checksum | Stockage octet / somme | Saturation indice tampon |
|---|---|---|---|---|---|---|
| ADJMP002 | 10D470 | 10D482 | 10D524 | 10D552 | 10D69E / 10D6A4 | 10D6B6 |
| ADJMP003 | 10D578 | 10D58A | 10D62C | 10D65A | 10D7A6 / 10D7AC | 10D7BE |
| KMJ7P003 | 10E7E8 | 10E7FA | 10E89C | 10E8CA | 10EA16 / 10EA1C | 10EA2E |
| KMJ7V001 | 10F2AA | 10F2BC | 10F35E | 10F38C | 10F4D8 / 10F4DE | 10F4F0 |
| KSJ3P008 | 10DB7E | 10DB90 | 10DC32 | 10DC60 | 10DDAC / 10DDB2 | 10DDC4 |
| KSJ3P010 | 10DA26 | 10DA38 | 10DADA | 10DB08 | 10DC54 / 10DC5A | 10DC6C |
| KSJBI009 | 10D62A | 10D63C | 10D6DE | 10D70C | 10D858 / 10D85E | 10D870 |
| KSJBP005 | 10D604 | 10D616 | 10D6B8 | 10D6E6 | 10D832 / 10D838 | 10D84A |
| KSJBP007 | 10D62A | 10D63C | 10D6DE | 10D70C | 10D858 / 10D85E | 10D870 |

ADJMP002 : 10D54E–10D57C valide la somme, arrête le temporisateur et signale la réception ; 10D57E–10D58C réinitialise compteurs et état en cas de checksum incorrect. 10D664–10D68A abandonne une réception incomplète à expiration du temporisateur. Valeur effective de calibration du délai non établie. Le stockage des octets plafonne l'indice à 0x24 dans les neuf ROM ; cela ne démontre ni une longueur universelle de 36 octets ni un rejet de toutes les trames plus longues. Ne pas convertir cette observation interne en limite de réception du logiciel multicalculateurs.

Pour le format court, un contenu de 3 octets occupe donc 5 octets sur le fil, et un contenu de 5 en occupe 7. Le récepteur valide l'enveloppe, pas à lui seul la sémantique du service 30. Les formats étendus et le contrôle exhaustif des longueurs par commande restent à qualifier.

## Libération IAC : différence critique entre les deux architectures

Sept routines à tables ont été relues : ADJMP002 112520–112566, ADJMP003 112612–112658, KMJ7P003 113A9A–113AE0, KSJ3P010 112CE4–112D2A, KSJBI009 1128CC–112912, KSJBP005 112884–1128CA, KSJBP007 1128E2–112928. Le chemin FF lit les deux octets de position ; l'autre chemin, après validation du sélecteur au répartiteur, efface le bit de forçage, écrit le type 2 et appelle directement le gestionnaire IAC, sans lire les deux octets de position. Cela démontre la logique locale, non une validation de toutes les longueurs au niveau supérieur.

Dans KMJ7V001 et KSJ3P008, une longueur 3 sélectionne la branche discrète (lot 49). Pour une autre longueur, le chemin de libération efface le bit de forçage à 10DEC6 / 10C8D2 puis compare d6 à B2 à 10DEC8 / 10C8D4. Or le chargement explicite de l'identifiant dans d6 (10DE96 / 10C8A2) appartient au chemin FF, que la branche de libération saute (10DE92 / 10C89E). L'entrée du répartiteur 10DCA6 / 10C6B2 et le chemin local jusqu'à cette comparaison ne montrent pas d'initialisation de d6 pour la branche 00. Il faut donc vérifier la provenance de d6 chez les appelants avant d'affirmer que la sous-routine de libération IAC est systématiquement appelée. Le bit de masque effacé ne suffit pas à démontrer l'arrêt physique ou le retour du gestionnaire à son mode normal. Ne pas qualifier cette anomalie de défaut certain du firmware tant que le contexte d'appel et le comportement matériel ne sont pas établis.

## Suite

Étudier la provenance de d6, les lectures de retour d'état, les limites mécaniques et les conditions réelles d'arrêt. Ne pas raccorder les boutons sur une libération supposée. Aucune liste d'autorisation par firmware, aucune modification du programme, des tests, de la DLL, de l'affichage ou du workflow. Recherche seule, aucun run manuel, [skip ci]. Validation matérielle non effectuée.