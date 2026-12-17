# Comparaison ciblée ISO0008 / ISO0023 — 17/12/2026
Sources : ISO0008/INVENTAIRE_ASCII_SYSTEMATIQUE.md (b58be5eb), ISO0023/INVENTAIRE_06.md (233d09bc), ISO0023/RECOUPEMENT_01_MEMS.md (9ec9834f), registre lots 209–210. Les inventaires ASCII sont clos, pas le décodage fonctionnel intégral.
## Familles communes
5AS : System Test (DAT 67281269 / 108435344), Lucas Mode System Test (67547731 / 108676351–108701806). Initialisation/fermeture : CD1 Rosco 68502147 et Lucas 68502772 ; CD2 108414505. CD2 variantes Map Abort/End RDS et Lucas 109588822–109611289. CD1 cartes LUCAS5AS.SS et ROSCO5AS.SS, lots 209–210. Aucun protocole nouveau établi ; Rosco/RDS non assimilés automatiquement.
SRS : TRW, TRW single point, Autoliv, TRW GEN4, SRE Smart AC4, EC5/RC5 identifiés par titres dans les deux inventaires. Pas de nouvelle fonction ni compatibilité véhicule déduite.
MEMS : les deux CD référencent notamment initialisation, test système, contact, Force & Measure, Force & Drain/Probe, forçage périodique, pas-à-pas, défauts, MEMS3 et effacement EEPROM 1.6 Turbo. Ne pas traiter les titres comme de nouvelles fonctions.
## Vérification binaire ciblée nouvelle
ISO0008/part-0006.bin (révision 99d8c8c9, blob d0589f2c86048792fbf70559f4aab6da26725b6c) et ISO0023/part-0008.bin (blob 0bf7b1247a2319fc8fda4f2e81ff4b3a3de71880). Décodage base64 par fenêtres ; offsets relatifs au DAT, base zéro ; origines DAT dans ISO respectivement 38471680 et 37875712.
| Module | CD1 preuve | CD2 preuve |
|---|---|---|
| DAVP0050 System Test | description 70879799, nom original 70880019 | description 107486012, nom original 107486232 |
| DAVP0054 Force & Drain | description 70986691, nom original 70986955 | description 107592904, nom original 107593168 |
| DAVP0055 Force & Probe | description 71017126, nom original 71017390 | description 107623339, nom original 107623603 |
| DAVP0057 Periodic Force | description 71040905, nom original 71041173 | description 107656561, nom original 107656829 |
| DAVP0058 Stepper Motor Test | description 71066732, nom original 71066992 | description 107682388, nom original 107682648 |
| DAVP0059 Fault Reporting | référence 71067558, recette 73137698 | description 107712311, nom original 107712583 |
### DAVP0058 : comparaison directe
En-têtes MZ avec e_lfanew pointant sur NE validés à DAT 71041952 (CD1) et 107657608 (CD2). Comparaison directe des 24000 premiers octets de chaque exécutable à partir du MZ : 0 octet différent. Les deux titres apparaissent exactement aux mêmes déplacements relatifs (1293 et 24780). Le fichier suivant commence par une référence DAVP0059.EXE à déplacement 25606 dans les deux CD. La comparaison de 24000 octets ne certifie pas l'identité intégrale des fichiers.
CD2 : imports DAXX0009 (107658841), ECU_IOCONTROLBYLOCALID (107658850), ECU_GETSCALEDVALUE (107658873). CD1 : recette contenant davp0058.h,r1.0 à 73137627, intitulé à 73137646. Le test combine pilotage et mesure ; le cycle, les critères et les paramètres ne sont pas décodés dans ce lot.
DAVP0050 CD2 : imports lecture résultats de routine, lancement/arrêt de routine, contrôle I/O, lecture valeurs/chaînes et DTC (107457857–107458016). Ne pas assimiler le test système complet au seul autotest ECM.
## Reprise
Ne pas refaire le balayage ASCII ni la recherche des noms DAVP0050/54/55/57/58/59. Priorité : examiner le code de DAVP0058 déjà localisé et la carte DDBR5201, comparer à request2JIacObservation / request2JIacMove dans fix/session398-workshop-finish. Puis DAVP0054/55/50, vérifier les différences réelles avant intégration. Honda III écarté ; MEMS 3 différé. Aucune commande nouvelle validée, aucun changement de production/DLL/firmware/UI, aucun run ni essai matériel.
