package fr.ecumems.manager.core;
/** Post-test operator evidence; only offered after a complete exchange and release. */
public final class RoscoActuationObservation {
    private RoscoActuationObservation(){}
    public static String[] choices(RoscoWorkshop.Action action){
        if(action.lamp())return RoscoContactObservation.LAMP_CYCLE_STATES.clone();
        if(action.pulse()&&action!=RoscoWorkshop.Action.IGNITION_COIL)return new String[]{"Non observé","Tous les injecteurs sélectionnés ont cliqué","Un ou plusieurs clics absents"};
        if(action.instrument())return new String[]{"Non observé","Réaction de l’instrument et retour observés","Réaction absente, anormale ou retour non confirmé"};
        return new String[]{"Fonctionnement non vérifié","Actionnement observé","Actionnement absent ou anormal"};
    }
    public static String note(RoscoWorkshop.Action action,int index){
        String[] answers=choices(action);
        if(index<0||index>=answers.length)throw new IllegalArgumentException("Observation");
        return action.label+" : déclaration opérateur — "+answers[index]+" ; échanges et libération reçus ; ni mesure de courant ni certification électrique.";
    }
}
