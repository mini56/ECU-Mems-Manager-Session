package fr.ecumems.manager.core;
/** DDBR9200 LASTTEST: report of previously completed isolated electrical checks.
 * No inferred pinouts, no tolerance around the 12 V nominal, no ECU command. */
public final class Mems2jStepperCircuit {
    private Mems2jStepperCircuit(){}
    public static final String[] CONTINUITY={"Non vérifié","Tous les fils contrôlés selon le schéma, conformes","Anomalie de continuité constatée"};
    public static final class Report {
        public final Double supply;
        public final int continuity;
        public Report(String voltage,int continuity){
            if(continuity<0||continuity>=CONTINUITY.length)throw new IllegalArgumentException("État de continuité invalide");
            this.continuity=continuity;
            if(voltage==null||voltage.trim().isEmpty()){supply=null;return;}
            double v;
            try{v=Double.parseDouble(voltage.trim().replace(',','.'));}catch(NumberFormatException e){throw new IllegalArgumentException("Saisir une tension réellement mesurée");}
            if(!Double.isFinite(v)||v< -100||v>100)throw new IllegalArgumentException("Tension hors plage numérique");
            supply=v;
        }
        public String description(){
            return "Alimentation : "+(supply==null?"non vérifiée":supply+" V")+" · Référence nominale 12 V, tolérance non documentée.\nContinuité autres fils : "+
                CONTINUITY[continuity]+"\nRelevés externes déclarés ; aucun verdict automatique. LASTPOST complémentaire possible. Couper et isoler l’alimentation avant tout rebranchement.";
        }
    }
}
