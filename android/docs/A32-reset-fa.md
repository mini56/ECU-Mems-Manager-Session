# A32 — Réinitialisation complète FA
Portage de MEMSInterface::executeResetCommand(0xFA) côté MEMS 1.6/1.9. Moteur arrêté et confirmation explicite ; échange unique de 700 ms, aucun renvoi. Acquittement strict 00 seulement, pas de preuve de redémarrage. Fermeture de session systématique après tentative et reconnexion manuelle. Distinct de 0F et CC ; aucune opération 2J transposée.
Tests unitaires ajoutés, pas exécutés ; pas de compilation ni de validation sur banc.
