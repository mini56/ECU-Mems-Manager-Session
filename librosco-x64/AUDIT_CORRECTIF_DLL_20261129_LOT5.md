# Audit correctif lot 5 — 29 novembre 2026
Base aa33e93c3f20a3221938c77b678f740c789098cd. Aucun run. Référence Manager courante d53c8e2e6c560a3ebdad9c399f3665bf685a0932 : définition des exports identique à 264.

- Codecs 2J/3 : encodage en place écrasait le premier octet ; décodage avec chevauchement utilisait memcpy (comportement indéfini) ; échec de conversion modifiait la sortie. Correction memmove, résultat atomique, bornes 96. Cas source ajoutés, non exécutés.
- Adaptateurs : libellé pouvait contredire VID reconnu ; remplacement d'un doublon pouvait effacer VID/PID. Priorité numérique, fusion conservatrice des métadonnées. Cas source ajoutés.
- 2J/3/RC5 : deux lectures du compteur entre condition et soustraction pouvaient provoquer un délai sous-débordé ; correction avec un seul échantillon. 2J/3 : annulation pendant analyse, arrêt du cycle sur perte physique de port et retour faux même après succès partiel. 
- Les réponses tardives après timeout et la resynchronisation restent à traiter séparément : aucune purge systématique ajoutée sans preuve du comportement matériel. Aucun changement des commandes, exports, workflow ou Manager. Pas de compilation ni d'essai ECU.
