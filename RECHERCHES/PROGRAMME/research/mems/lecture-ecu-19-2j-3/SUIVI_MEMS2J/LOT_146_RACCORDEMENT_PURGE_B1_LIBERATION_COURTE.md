# Lot 146 — purge proportionnelle B1 et libération courte

05/12/2026. Base 2e2611a3a6b96c42841c58d678b41a106e62cff9. AGENTS.md (blob inchangé du lot 145), registre/index, lots 45–50, 113, 126–128, 141–145 consultés. Sources primaires : neuf ASM archive ef3a6a52844fa535f903e58dc3a177de55db6ac3.

## Preuve ciblée nouvelle : libération B1 indépendante de d6
Le chemin long 00 peut appeler le gestionnaire IAC avec d6 hérité sur les deux répartiteurs directs (lot 126). Le chemin court 30 B1 00 évite cette comparaison. KMJ7V001 : 10DD60–10DD88, 10DE50–10DE66 ; KSJ3P008 : 10C76C–10C794, 10C85C–10C872 ; table B111, bit 17, aucun appel de B2 sur ce chemin. Sept répartiteurs à tables : sélection par ID, contrôle du sélecteur 00/FF, branche B1 00 ne lit aucun octet supplémentaire et ne fait que retirer le bit de masque. Adresses de libération relues : ADJMP002 112514, ADJMP003 112606, KMJ7P003 113A8E, KSJ3P010 112CD8, KSJBI009 1128C0, KSJBP005 112878, KSJBP007 1128D6. Enveloppe courte L=3 déjà démontrée lot 50. Pas de nouvelle preuve de libération B2 : sur les deux répartiteurs directs le format court n'appelle pas le gestionnaire IAC. Ne pas extrapoler cette solution à B2.

## Raccordement
- mems2jprotocol.h : B1 FF suivi du mot 0–10000 (0,01 %), borne physique issue du lot 48 (calcul signé du PWM, complément 100 ms). B1 00 court pour retour normal, pas de réutilisation de la commande discrète F0. ACK exact, état de bit 17 indépendant du mot de valeur; ce retour confirme seulement le forçage, pas le rapport appliqué ni le mouvement.
- Réutilisation du même chemin de transaction, avec demande initiale et libération propres à B1, session et régime frais, maintien PC nominal 1 s, annulation et libération après émission possible, récupération en cas d'incertitude. Pas de modification des commandes des huit sorties précédentes.
- memsinterface.h/cpp : demande proportionnelle sur le même mutex, jeton, worker et résultat. Aucun second propriétaire du port, aucune liste de firmwares.
- ecupages.cpp : ligne purge dans la section 2J autorisée, valeur initiale 0 %, précision 0,01 %, bouton de test et arrêt individuel du test. Confirmation physique et contrôle de connexion partagés, aucune activation hors connexion. Traductions nouvelles FR/EN/DE/IT/ES/PT/NL. Les données passives de purge déjà intégrées restent inchangées.
- mems2jprotocol_test.cpp : vecteurs limites 0/50/100 %, valeurs invalides, format court/long, checksum, ACK exact et bit de masque indépendant. Tests ajoutés mais non exécutés.

## Limites
Analyse statique, aucune commande ECU, aucune compilation ni run. Le délai PC n'est pas une garantie de durée physique. La lecture logique B1 ne vérifie pas la consigne effectivement appliquée; les données passives existantes restent disponibles. Contrôle visuel et matériel nécessaires. IAC reste ouvert, notamment l'arrêt individuel et le verrou indépendant; ne pas le présenter comme raccordé. DLL, workflows, autres générations et anciens libellés inchangés.
