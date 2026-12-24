package fr.ecumems.manager.core;
/** Conditional TestBook follow-ups. A lost or ambiguous release can never
 * authorize a corrective procedure; none of these states sends a command. */
public final class Mems2jIdleFollowUp {
    private Mems2jIdleFollowUp(){}
    public enum Advice { NONE, STEPPER_CIRCUIT, CLOSED_THROTTLE, CHECK_AND_ADAPTATIONS }
    static Advice stepper(boolean complete,boolean forceSubmitted,boolean releaseVerified,boolean rise,boolean interrupted,boolean failed){
        return complete&&forceSubmitted&&releaseVerified&&!rise&&!interrupted&&!failed?Advice.STEPPER_CIRCUIT:Advice.NONE;
    }
    static Advice throttle(boolean lostIdleConditions,boolean lastComplete,boolean throttleClosed,
        boolean forceSubmitted,boolean releaseVerified,boolean targetFinished,boolean interrupted,boolean failed){
        if(failed||interrupted||forceSubmitted&&!releaseVerified)return Advice.NONE;
        if(lostIdleConditions&&lastComplete&&!throttleClosed)return Advice.CLOSED_THROTTLE;
        if(targetFinished&&forceSubmitted&&releaseVerified)return Advice.CHECK_AND_ADAPTATIONS;
        return Advice.NONE;
    }
    public static String description(Advice advice){
        switch(advice){
            case STEPPER_CIRCUIT:return "Hausse de 200 tr/min non observée à la limite du parcours, libération et retour qualifiés. Contrôler le pas à pas et l’admission selon la documentation. DDBR9200 propose la consignation des relevés externes, après arrêt et isolation électrique.";
            case CLOSED_THROTTLE:return "Le calculateur ne reconnaît plus la fermeture du papillon. Si cela résulte du réglage de la vis et que la procédure exacte DDBR5203 s’applique au véhicule, suivre la procédure constructeur en atelier, véhicule immobilisé : environ 1200 tr/min, arrêter le moteur, contact II sans démarrer, cycle complet de pédale cinq fois en dix secondes au maximum. Redémarrer puis relancer volontairement le test ; la vis ne se règle ensuite que dans le sens de fermeture jusqu’à la cible. Si l’essai s’interrompt à nouveau, refaire le cycle de pédale sans toucher à la vis ; si le défaut persiste, contrôler ralenti et pas à pas. Ne pas intervenir sans la documentation exacte, immobilisation, ventilation et possibilité de coupure moteur. Aucune action automatique.";
            case CHECK_AND_ADAPTATIONS:return "Cible observée, libération B5 et retour au ralenti qualifiés. Vérifier le réglage mécanique selon la documentation. Le constructeur conseille ensuite la réinitialisation des adaptations. Cette opération C9 est distincte, efface également des historiques et requiert sa propre confirmation ; elle ne sera pas lancée par cette proposition.";
            default:return "";
        }
    }
}
