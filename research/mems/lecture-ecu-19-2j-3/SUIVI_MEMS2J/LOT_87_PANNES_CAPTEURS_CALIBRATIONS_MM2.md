# Lot 87 — Trois MM2 Mini MPI : seuils réels des pannes de capteurs

04/12/2026. Base aa42906788b75b2f046fec4d5ee43b689ff08bc3. AGENTS.md, registre et lots 53,60,61,76–81 consultés. **Périmètre actif précisé par l'utilisateur : exclusivement MEMS 2J.** Intégration suspendue; aucune recherche de fonctionnement interne hors preuve de panne. Question nouvelle : les calibrations réelles manquantes aux lots 60/61 permettent-elles d'identifier les défauts de capteurs supplémentaires ? Source primaire : les trois MM2 fournis par l'utilisateur; analyse en lecture seule, sans publier les binaires. Référence archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## 1. Identification prouvée

Chaque fichier fait 131744 octets (0x202A0). MKC104290 et MKC104291 sont identiques octet pour octet (SHA-256 identique); deux images distinctes au total, non trois calibrations indépendantes.

| Référence | Firmware / calibration | Début calibration dans fichier | Longueur déclarée | SHA-256 MM2 |
|---|---|---|---|---|
| MKC104290/291 | adjmp002 / adhme002 | 0x14600 | 0x1DE0 | 11583fc8abed8903a8cf3c6cba85d3cd4cbf9664455d240c464ffd8de8585248 |
| MKC104292 | adjmp003 / adhme005 | 0x14700 | 0x1E7E | 6e6309f4f29b854a8c08f32a1067dddabd2ad862a4a58831153b479d36de35a8 |

Les préfixes binaires (respectivement 83456 et 83712 octets) ont des identifiants Git blob calculés SHA-1 sur "blob <taille>\0" + octets : 3c642b22c1bda885440c5e9f96f43a279abf29f0 et dd5d2a5f37b3f5996a257f121df5f372c8fc9832. Correspondance exacte avec les objets BIN de l'arbre Git de l'archive, sans besoin d'extrapoler le firmware. Les noms adhme002/005 sont présents en ASCII aux offsets 0x14602/0x14702. Les mots de longueur et les bases ROM 0x114600/0x114700 concordent avec les ASM 0x1017EC–0x101820 et les tailles déclarées XF3. SHA-256 des zones de calibration de longueur déclarée : 6addd1a3c7bb16c14ff2cd16f35c3e78bc0b9ea888ccdcb2550ea88a46d4ae64 et 9c534cb5b03e2543e1ba929219a19f9a40da976405041d2382161d81fe5f363e.

## 2. Seuils des 32 voies de panne analogique — nouveaux résultats

Lecture Python struct.unpack_from('>32h', image, base+offset) sur chaque fichier. ADJMP002 XF3 lignes 416–479 : seuil bas 0x3F4, haut 0x434, secours 0x3B4 (lignes 367–398). ADJMP003 lignes 419–482 : 0x3FA, 0x43A, secours 0x3BA. Valeurs identiques pour les trois fichiers. Unités brutes, pas volts ou degrés. Attribution des indices 0–16 d'après l'inventaire DTC existant (circuit exact du système non établi). Le comparateur ASM 0x100E26–0x100E62, déjà documenté au lot 60, pose l'historique haut si valeur strictement supérieure au seuil haut et bas si strictement inférieure au seuil bas. Egalité non fautive pour cette comparaison.

| Indice | Attribution existante | Bas | Haut | Secours brut | Portée |
|---:|---|---:|---:|---:|---|
| 0 | MAP | 10 | 940 | 843 | Seuils restrictifs |
| 1 | Air admission | 31 | 1001 | 586 | Seuils restrictifs |
| 2 | Papillon | 46 | 891 | 290 | Seuils restrictifs |
| 3 | Cliquetis | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 4 | Lambda banc 1 | 0 | 1023 | 368 | 0–1023, pas de dépassement dans la plage nominale |
| 5 | Lambda banc 2 | 0 | 1023 | 368 | 0–1023, pas de dépassement dans la plage nominale |
| 6 | Potentiomètre EGR | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 7 | Batterie | 239 | 837 | 558 | Seuils restrictifs |
| 8 | Système (circuit physique non établi) | 882 | 1013 | 980 | Seuils restrictifs |
| 9 | Pression atmosphérique | 10 | 940 | 843 | Seuils restrictifs |
| 10 | Température liquide | 31 | 1001 | 252 | Seuils restrictifs |
| 11 | Température carburant | 31 | 1001 | 252 | Seuils restrictifs |
| 12 | Température huile | 26 | 1001 | 252 | Seuils restrictifs |
| 13 | Alimentation capteurs | 742 | 1013 | 928 | Seuils restrictifs |
| 14 | Température extérieure | 31 | 1001 | 593 | Seuils restrictifs |
| 15 | Purge | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 16 | VIS 1 | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 17 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 18 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 19 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 20 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 21 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 22 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 23 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 24 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 25 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 26 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 27 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 28 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 29 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 30 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |
| 31 | Non attribué | 0 | 1023 | 1 | 0–1023, pas de dépassement dans la plage nominale |

11 indices ont des seuils restrictifs; 21 ont la plage nominale complète 0–1023 (dont les 15 indices inconnus 17–31). Les valeurs 0/1023 ne prouvent pas l'inexistence d'autres diagnostics propres au composant. Notamment lambda : ne pas confondre le contrôle analogique générique et le diagnostic fonctionnel de sonde des lots 63–64. Aucun nouveau DTC physique attribué sur ces 15 indices.

Les tables de sélection réelles permettent de lever une deuxième incertitude des lots 60/61 : au déplacement 0x36C/0x372, count=3 puis canaux 7,8,9, au 0x384/0x38A count=0; au 0x39C/0x3A2 count=5 puis 1,2,3,5,6. Tous les canaux sont numérotés à partir de 1 avant soustraction 1 dans 0x100E2C. ai_no_chnl_per_mux à +0x80 = 8. Les appels du comparateur déjà étudiés : 0x100BB4/0x100C18/0x100B16, boucle directe 0x100DF6 (indices 0–8) et multiplexée 0x100AB2–0x100ACE (indices 9–16, compteur 0–7). Dans ces chemins, aucune sélection des indices 17–31 avec ces deux calibrations. Ce résultat porte uniquement sur les Mini MPI fournis et ces chemins analogiques; ne pas généraliser à VVC/KV6 ni transformer les calibrations en liste d'autorisation.

## 3. Paramètres de défauts fonctionnels retrouvés

Valeurs identiques pour les deux calibrations, lecture des mots signés big-endian selon les entrées XF3. Ce sont des paramètres de calibration, non une nouvelle preuve de DTC ni une règle autonome d'analyse à appliquer sans les conditions complètes. Ils précisent les causes de panne documentées antérieurement et donnent de nouvelles valeurs réelles.

| Paramètre XF3 | Offset adhme002 / adhme005 | Brut | Valeur selon XF3 |
|---|---|---:|---|
| fb_clamp_hi_corr | 0132 / 0132 | 12000 | 120 % |
| fb_clamp_lo_corr | 0134 / 0134 | 8000 | 80 % |
| fb_clamp_hi_time | 0128 / 0128 | 120 | 120 s |
| fb_clamp_lo_time | 012A / 012A | 60 | 60 s |
| fb_o2s_check_count | 0140 / 0140 | 1500 | 1500 tours |
| fb_o2s_detect_count | 014C / 014C | 2000 | 2000 tours |
| pbu_low_dif_limit | 02C0 / 02C6 | 60 | 60, sans unité XF3 |
| pbu_pres_dif_enbd | 007C / 007C | 100 | 1 kPa |
| pbu_pres_enbi | 02BE / 02C4 | 8001 | 80,01 kPa |
| vs_0_4_sensor_fitted | 0264 / 026A | 2 | 2, code non interprété |
| vs_fault_jump_enbi | 0262 / 0268 | 20 | 20 km/h |
| vs_fault_spd_enbi | 0254 / 025A | 250 | 250 km/h |
| vs_load_test_time | 0256 / 025C | 500 | 5 s |
| cam_tooth_int_limit | 033E / 0344 | 4 | 4 tours |

Ne pas assimiler 120/80 % à un diagnostic immédiat de sonde lambda HS. Les durées et conditions d'activation doivent être recoupées avec les preuves de panne correspondantes avant toute utilisation. Aucun nouveau code d'erreur ni détection sur véhicule attestée.

## 4. Suite et limites

Deux calibrations Mini MPI désormais disponibles là où les lots 60/61 manquaient de valeurs. Rechercher les autres MM2 2J (VVC, KV6) et comparer en priorité leurs seuils et sélections aux Mini MPI. Les 15 indices non attribués ne doivent pas être poursuivis aveuglément sur les deux calibrations fournies; reprendre uniquement si une autre calibration sélectionne un indice ou apporte une preuve de panne. Les paramètres de défauts spécifiques (lambda, MAP, vitesse, AAC) servent à préciser des pannes, non à relancer des recherches générales de fonctionnement. Les noms de fichier ne valent pas validation matérielle. Aucun nouveau DTC intégré ou nouveau type de panne physique certifié; 81 correspondances déjà programmées inchangées. Aucun fichier MM2 téléversé dans GitHub; seules les données de preuve et résultats extraits sont consignés. Aucun changement de programme, DLL, affichage, test, workflow, commande ECU ou run manuel.
