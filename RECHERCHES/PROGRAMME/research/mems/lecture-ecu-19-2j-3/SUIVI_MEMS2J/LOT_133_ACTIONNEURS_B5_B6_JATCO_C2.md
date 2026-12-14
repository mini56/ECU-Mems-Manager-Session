# Lot 133 — Attribution B5/B6, exclusion Jatco et piste de test matériel C2

05/12/2026. Base 34b1bb9fb41850fa0beae55c4c2582c57b906efb. Branche fix-documentary-additive-session-161-20261118. AGENTS.md, registre, index, lots 44, 47, 52, 82, 84, 128 et 132 consultés. Sources primaires : neuf ASM et deux XF3 (ADJMP002, KMJ7V001) à ef3a6a52844fa535f903e58dc3a177de55db6ac3, répertoire firmwares-extraits/Firmware Archive/Rover MEMS 2J/. Aucun envoi ECU.

## 1. B5 et B6 : régulation, pas impulsion individuelle

Table 30 ADJMP002 111976 : B5 indice 15 hex et B6 indice 16 hex. KMJ7V001 : répartiteur 10DD88–10DDA6, traitements spéciaux 10F204 et 10F218 puis chemin de masque/valeur générique. Les deux indices sélectionnent respectivement les bits 5 et 6 de l'octet base masque+1 (et base valeur+1). Recherche des BTST directs sur ces bits : cinq sites par ROM, mêmes enchaînements sur les neuf ASM.

| ROM | B5 : premier / second / troisième test | B6 : premier / second test |
|---|---|---|
| ADJMP002/003 | 10A61A / 10A66C / 10A6DE | 107C0C / 107C26 |
| KMJ7P003 | 10B992 / 10B9E4 / 10BA56 | 108F82 / 108F9C |
| KMJ7V001 | 10BB74 / 10BBC6 / 10BC38 | 109164 / 10917E |
| KSJ3P008 | 10AB8E / 10ABE0 / 10AC52 | 10818E / 1081A8 |
| KSJ3P010 | 10ABD0 / 10AC22 / 10AC94 | 1081C2 / 1081DC |
| KSJBI009 | 10A7D4 / 10A826 / 10A898 | 107DC6 / 107DE0 |
| KSJBP005 | 10A7AE / 10A800 / 10A872 | 107DA0 / 107DBA |
| KSJBP007 | 10A7D4 / 10A826 / 10A898 | 107DC6 / 107DE0 |

B5 ADJMP002 10A61A–10A650 et 10A66C–10A716 : agit sur les conditions de régulation de ralenti ; bit 5 de 057E = id_control_abort_status (XF3 1907–1915, ordre 0–7), seuil id_ctest_pres_enbi a5+01F6 (XF3 163), bit 3 de 0575 = id_control_req_status (1844–1852). Le forçage OFF empêche la demande ; FF intervient dans la sélection des conditions, mais ne supprime pas toutes les autres conditions. KMJ7V001 10BB74–10BC70 : bit 6 de 065B = id_control_abort_status (XF3 1933–1941), bit 3 de 0652 = id_control_req_status (1870–1878). Le contrôle préalable KMJ7V001 10F204–10F216 peut lever l'erreur si l'abandon de régulation est actif. Ne pas présenter comme test d'impulsion de bobine ou d'injecteur, ni comme garantie de maintien d'un régime.

B6 ADJMP002 107C04–107C5A : efface le bit du banc sélectionné dans fb_valid_env (04DD, XF3 2087), vérifie fb_common_cond_met (04DF, 1970), puis, hors forçage ON, fb_min_pw_disable (04E2, 2006), fb_o2s_fault (04E4, 2015), fb_o2s_useable (04E8, 2042) et température (fb_clnt_enbi a5+013E, 93 ; ms_coolant_temp 02B2, 1047). Le forçage ON court-circuite certaines conditions mais pas la condition commune ; OFF laisse l'indicateur de validité effacé. KMJ7V001 10915C–1091B2 : mêmes tests sur 05AC, 05AE, 05B1, 05B3, 05B7 (XF3 2050, 2086, 2095, 2122, 2167) ; 10F218–10F244 contrôle préalablement les deux bits de fb_force_on_allowed (05AD, XF3 2077) pour FF. Ce sont des conditions d'autorisation de régulation de richesse, pas une commande directe d'injection ni de chauffage lambda. Les sept autres ASM sont homologues ; leurs XF3 non relus dans ce lot. Les deux opérations B5/B6 ne sont pas proposées comme tests physiques.

## 2. AF/B0 : transfert à la boîte automatique Jatco

KMJ7V001 10DDC6–10DDDA, 10DE02–10DE1A, 10DE34–10DE48 : appels de six routines spécifiques 10F05E, 10F094, 10F0CA, 10F100, 10F136, 10F160. Elles contrôlent puis effacent le bit 1 RAM 02A8 (jl_ready_for_request_sig, XF3 1717–1725), renseignent dg_diag_request 05D4 et dg_output_requested 05D6 ; FF/F0 renseignent aussi dg_output_value 05D7 et dg_output_period 05D5 (XF3 1278–1281). Sélections internes 17 et 0D. Le code délègue à la communication Jatco ; ce n'est pas la commande directe d'un étage d'injection/allumage moteur. Attribution du périphérique précis de boîte et autres variantes non établies ici. Ne pas intégrer à la page des tests moteur sur cette seule preuve.

## 3. Service 31, C2 : piste matérielle nouvelle, non encore qualifiée

KMJ7V001 : sélection service 31 à 10DEE2–10DF42, table 1134D4 de 27 pointeurs C0–DA ; C2 pointe sur 10ED50. À 10ED50–10ED8C, l'octet suivant le sélecteur est transformé en indice, puis le code sélectionne un bloc de paramètres TPU dans la zone FFFFFF40 (pas de 16 octets), charge un mot de calibration a5+025E et demande un service matériel par le registre FFFFFE18. La comparaison signée du code ne constitue pas à elle seule une validation complète de la borne inférieure. Le parcours normal de la même zone est attesté à 104DF0–104E60, 104E62–104F66 et 104F68–104FA6 ; ce dernier chemin possède une écriture et une demande de service homologues à 10ED7C–10ED88. Les sélecteurs C5/C6 sont d'autres réglages (10ED98 / 10EDCE, RAM dg_ign_ofst 0682 et dg_eng_spd_sp_ofst 067A, XF3 956/958), pas des preuves d'impulsions individuelles.

C2 est donc une piste concrète de sollicitation de voie matérielle, distincte du forçage logique 30. Il manque la fonction TPU effective, l'attribution de chaque voie aux injecteurs ou bobines du véhicule, la durée réelle du mot de calibration, les limites et préconditions de réception, le retour à l'état normal et les preuves intervariantes. Aucun test de déclenchement individuel déclaré fonctionnel ; aucune commande brute à exposer ou envoyer avant ces preuves. Ne pas confondre preuve du chemin de service avec preuve de l'impulsion électrique. Ne pas extrapoler une adresse locale à un firmware inconnu.

## Bilan et limites

Deux attributions fonctionnelles de régulation sur neuf ASM (45 BTST, pas 45 fonctions), deux identifiants de boîte qualifiés sur KMJ7V001, un chemin C2 à poursuivre sur cette même ROM. Aucun gain intégré, aucun nouveau DTC. Priorité suivante : chaîne TPU C2 et correspondance physique, vérification sur les autres tables 31, durée/arrêt IAC et niveaux de session. Pas de modification du programme, DLL, affichage, tests ou workflow, pas de commande ECU, pas de run ni validation matérielle. Aucun bridage par firmware.
