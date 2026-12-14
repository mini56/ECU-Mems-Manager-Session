# MEMS 2J — DTC : groupes de commande A/B/C (lot 56)

04/12/2026. Base 3f416ccba56194c0f98fec8ca958dbe82c2c7921, AGENTS.md relu. Archive ef3a6a52844fa535f903e58dc3a177de55db6ac3, firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Neuf ASM et sept XF3 examinés, aucun envoi ECU.

## Trois groupes identifiés
Le port E FFFFFA11 est lu directement par la routine de statut de commande (ADJMP002 102482–1024DA). Les bits 3,2,1 à zéro positionnent respectivement di_drive_group_a_tripped, di_drive_group_b_tripped, di_drive_group_c_tripped ; les mêmes bits à un effacent les drapeaux. Le port est également inversé et accumulé (ADJMP002 101154–10115A). La routine 1040D8–104138 copie les bits 3,2,1 accumulés vers les bits 2,3,4 des deux registres transmis aux offsets 15 et 19 de 61 19. Comparaison directe des neuf ASM et des noms XF3 :

| ROM | Test port E 3/2/1 | BSET drapeaux A/B/C RAM:bit | BSET registre interne 2/3/4 | XF3 lignes A/B/C |
|---|---|---|---|---|
| ADJMP002 | 102482/102498/1024AE | 0225:1/0227:2/0223:4 | 1040F8/104110/104128 | 1747/1640/1633 |
| ADJMP003 | 102482/102498/1024AE | 0225:1/0227:2/0223:4 | 1040F8/104110/104128 | 1756/1649/1642 |
| KMJ7P003 | 102B7A/102B90/102BA6 | 02A3:6/02A6:4/02A2:1 | 1054EC/105504/10551C | 1838/1782/1824 |
| KMJ7V001 | 102C92/102CA8/102CBE | 02A6:6/02A9:4/02A5:1 | 1055E0/1055F8/105610 | 1706/1650/1692 |
| KSJBI009 | 102484/10249A/1024B0 | 0282:5/0284:6/0281:0 | 1041C0/1041D8/1041F0 | 1745/1701/1731 |
| KSJBP005 | 102472/102488/10249E | 0230:5/0232:6/022F:0 | 10419C/1041B4/1041CC | 1749/1705/1735 |
| KSJBP007 | 102484/10249A/1024B0 | 0230:5/0232:6/022F:0 | 1041C0/1041D8/1041F0 | 1750/1706/1736 |
| KSJ3P008 | 102472/102488/10249E | 0239:5/023B:6/0238:0 | 1041EC/104204/10421C | chemin ASM homologue |
| KSJ3P010 | 102484/10249A/1024B0 | 0239:5/023B:6/0238:0 | 1041C0/1041D8/1041F0 | chemin ASM homologue |

Les écritures historiques correspondantes suivent chaque BSET interne (adresse instruction +8). Correspondances : 15/04 groupe A, 15/08 groupe B, 15/10 groupe C ; 19/04, 19/08, 19/10 historiques déjà décodés au lot 54. La nature accumulée de la source ne permet pas de dire que le déclenchement est encore instantanément présent. Les trois nouveaux libellés disent donc déclenchement détecté. Les libellés historiques existants restent inchangés conformément à AGENTS.md ; leur attribution A/B/C est établie ici. Le bit 15/02 provient du bit 4 du port E, non attribué ; conservation brute, sans inventer un composant. Aucun regroupement injecteur/bobine/pompe physique certifié.

## Intégration
Ajout des trois correspondances à decodeFaults (76 au total, 73 dans le layout 28 octets), sans profil ni lecture RAM. Flux existant Session::poll → MEMSInterface → updateErrorStructuredFaults dans mainwindow.cpp. Tests ajoutés : groupes séparés et simultanés, réponse partielle, état historique indépendant, bit voisin non attribué. Aucun changement de libellé ancien, de disposition, de DLL, de workflow, de commande ou d'autre génération. Tests non exécutés, traduction et validation visuelle/matérielle et non-régression globale non certifiées. Pas de run demandé. Attribution physique des groupes, bit 4 du port E et second groupe air admission à approfondir.
