# ROVER-DAT-03 — Identification des mesures RTI
17 décembre 2026. Suite de b926fc3e35ddb9f8555cc5e82f961e81c894d33f. Lecture directe des payloads ISO0008 catalogués (offsets absolus, base64 des fragments GitHub décodée par plage).
## Sources
- part-0003.bin f864717f4b42e6a7e7f91f5bfad48838562eaf08 : DDBRRTI4.SS à 48923920 (49664 octets), DDBRRTI6.SS à 48973811 (48060).
- part-0005.bin 1d7ff4a8f651b7d055d3e56387fc578dbf3a1fcf : DDBRRTI4.NSG à 84055544 (12835), DDBRRTI6.NSG à 84068606 (15182), DDBRRTIM.NSG à 84084015 (3382). Chaînes allemandes et quelques chaînes anglaises, lecture ASCII (accents non restitués).
- part-0006.bin d0589f2c86048792fbf70559f4aab6da26725b6c : DAUU0028.EXE à 103913792 (46080), signature MZ et ressource FileDescription « Generic Real Time Display ».
- mems2jprotocol.h branche fix/session398-workshop-finish blob 5462b0423494eae55a1b2f26e1f3b5c4fae91926, diagnosticpanel.cpp même branche b25006b65063eb1dc1dadd4b38e2440cc7632185.
## Nouvelles confirmations
| Sujet | Preuve TestBook | Rapprochement code |
|---|---|---|
| FUELRAIL6 | NSG : Kraftstoffverteilertemperatur / Kraftstofftemperatur ; le texte décrit la température carburant et son effet sur les corrections d'injection et le redémarrage à chaud | fuel_temp_c, 61/00 et 61/05, déjà décodé. Ne pas ajouter de pression de rampe. |
| VI4 | NSG : Sollwert Nockenwellenstellung / Istwert Nockenwellenverstellung, unité degrés ; RTIM décrit la commande VVC | 61/25, vvc_requested_period_deg, vvc_measured_period_deg, vvc_start_angle_deg, vvc_end_angle_deg, déjà décodés si taille reçue = 10. Les deux premières clés sont candidates pour les deux cadrans ; la correspondance exacte des descripteurs SML reste à prouver. |
| Deux bancs KV6 | NSG : O2 Sens. A/B, Bank 1/2 Feedback, deux états boucle ouverte/active | 61/0A et 61/13 : tension, correction et état deuxième banc déjà décodés selon layout. Le texte A et B mentionne tous deux les trois cylindres arrière : ne pas en déduire l'affectation physique. |
| Contacts | NSG : contact, papillon, Fahrschalter, climatisation, demande ventilateur | 61/0F, ignition_on, throttle_closed, drive_neutral_input, ac_requested, fan_request_input existent. Fahrschalter ↔ drive_neutral_input est un rapprochement fonctionnel, pas une preuve du sens électrique. |
| Synchronisation | NSG : vilebrequin et AAC doivent afficher OK moteur en marche ; états distincts | 61/11 primary_sync et secondary_sync existent ; ne pas confondre états actuels et sync_loss_logged. |
| IAC | NSG : position calculée par ECM, sans mesure directe ; zéro ou valeur élevée peut indiquer réglage/défaut | 61/12 idle_steps existe. Une réponse de commande ne prouve pas un déplacement mécanique. |
| MAP | Aide RTI4 : environ 100 kPa moteur arrêté, 25–40 kPa au ralenti ; RTI6 : environ 100 kPa arrêté, 30–50 kPa au ralenti | Repères indicatifs d'aide constructeur, pas seuils automatiques universels ; pression atmosphérique et variantes moteur à considérer. |
## DAUU0028
Chaînes d'import : DAXX0009, ECU_GETSCALEDVALUE, ECU_GETSCALEDSTRING, ECU_GETABSMINVALUE/MAXVALUE, ECU_GETDECPLACES ; DAOU0005, CMETERCREATE, METERUPDATE, TEXTMETERUPDATE. L'exécutable contient également des imports d'écriture/commande : leur présence ne prouve pas leur utilisation dans un écran particulier. Paramètres SML nommés @iType%d, @iMeter%d, @iParm%d, @iMode%d, @sParm%d, @fScaler%d, @fOffset%d, @fMin%d, @fMax%d, @iPlaces%d, @iStates%d, @iRate%d, @iHowOften%d, @iHowLate%d, @iAverage%d, @sPassBand%d. Ne pas déduire le mapping K-Line des seuls noms.
Les nœuds SENSORS4MINI (48932968), ENGINE4 (48924126), VI4 (48946432), FUELRAIL6 (48998225) appellent tous DAUU0028, puis ASN (descripteurs de cadrans), IOC, PAR. Les nombres de cadrans 7, 9, 2 et 1 coïncident avec le deuxième entier de PAR ; le troisième entier 100 reste non interprété.
## Suite et limite
Vérifier le raccordement des champs déjà décodés à la présentation structurée et à l'enregistrement (leur présence dans le décodeur ne suffit pas à valider leur affichage). DAXX0009 et DAVP0078 ne figurent pas comme entrées dans le catalogue ROVER.DAT ; chercher dans les autres fichiers ISO avant de les déclarer absents du CD. Ne pas inventer de nouvelle requête. Pas de modification du code de production, DLL, affichage, firmware ou workflow ; pas de CI demandée. Honda III hors priorité.
