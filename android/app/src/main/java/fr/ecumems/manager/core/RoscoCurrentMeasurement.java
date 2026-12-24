package fr.ecumems.manager.core;

import java.math.BigDecimal;
import java.util.Locale;

/** DDBC6901 / DDBC5601: comparison of operator-entered clamp readings.
 * No ECU command and no inferred electrical diagnosis. Values in mA internally.
 */
public final class RoscoCurrentMeasurement {
    private RoscoCurrentMeasurement(){}
    public enum Output {
        FAN1("Ventilateur 1",2),FAN2("Ventilateur 2",3),LAMBDA("Chauffage lambda",4),
        PURGE("Purge canister",5),AC("Relais climatisation",12),PTC("Relais PTC",13),
        BOOST("Wastegate",14),FUEL("Pompe carburant",15),BOTH_FANS("Deux ventilateurs en parallèle (mesures relevées)",-1);
        public final String label;final int id;
        Output(String label,int id){this.label=label;this.id=id;}
        @Override public String toString(){return label;}
    }
    public enum Reference {
        FREE("Mesure libre / montage non établi"),
        STANDARD("CHECKENGINETYPE standard — sortie indépendante"),
        XDEV("XDEV — sortie indépendante"),
        SERIES("CHECKENGINETYPE standard — deux ventilateurs en série"),
        PARALLEL("CHECKENGINETYPE standard — deux ventilateurs en parallèle");
        public final String label;Reference(String label){this.label=label;}
        @Override public String toString(){return label;}
    }
    public static RoscoWorkshop.Action action(Output output){
        if(output==null)return null;
        switch(output){case FAN1:return RoscoWorkshop.Action.FAN1;case FAN2:return RoscoWorkshop.Action.FAN2;case LAMBDA:return RoscoWorkshop.Action.LAMBDA_HEATER;case PURGE:return RoscoWorkshop.Action.PURGE;case AC:return RoscoWorkshop.Action.AC;case PTC:return RoscoWorkshop.Action.PTC;case BOOST:return RoscoWorkshop.Action.BOOST;case FUEL:return RoscoWorkshop.Action.FUEL_PUMP;default:return null;}
    }
    public static final class Trial {
        public final Output output;public final Reference reference;public final int before;public final RoscoWorkshop.Action action;
        public Trial(Output output,Reference reference,int before){
            if(!applicable(output,reference)||action(output)==null||before<0||before>500000)throw new IllegalArgumentException("Mesure initiale / sortie invalide");
            this.output=output;this.reference=reference;this.before=before;this.action=action(output);
        }
        public String report(int active){return compare(output,reference,before,active).description().replace("aucune commande ECU ni certification électrique.","essai de sortie séparé avec libération reçue ; aucune certification électrique.");}
    }
    public enum Comparison {FREE,INVALID,BELOW,WITHIN,ABOVE}
    public static boolean applicable(Output output,Reference ref){
        if(output==null||ref==null)return false;
        switch(ref){
            case FREE:return true;
            case STANDARD:case XDEV:return output!=Output.BOTH_FANS;
            case SERIES:return output==Output.FAN1;
            case PARALLEL:return output==Output.FAN2||output==Output.BOTH_FANS;
            default:return false;
        }
    }
    public static final class Range {
        public final int low,high;
        Range(int low,int high){this.low=low;this.high=high;}
    }
    public static Range range(Output output,Reference ref){
        if(!applicable(output,ref)||ref==Reference.FREE)return null;
        if(ref==Reference.SERIES)return new Range(2000,50000);
        if(ref==Reference.PARALLEL)return new Range(6500,100000);
        boolean xdev=ref==Reference.XDEV;
        switch(output){
            case FAN1:case FAN2:return xdev?new Range(10000,100000):new Range(5000,80000);
            case LAMBDA:return new Range(500,8000);
            case PURGE:return new Range(100,1000);
            case AC:return new Range(1000,10000);
            case PTC:return new Range(0,10000);
            case BOOST:return new Range(xdev?400:100,1000);
            case FUEL:return new Range(xdev?3000:2000,10000);
            default:return null;
        }
    }
    /** Accept comma or period, exactly representable to 1 mA. No scientific notation. */
    public static int parse(String value){
        String s=value==null?"":value.trim().replace(',','.');
        if(!s.matches("[+-]?[0-9]+(\\.[0-9]{1,3})?"))throw new IllegalArgumentException("Valeur en A, trois décimales au maximum");
        try{
            int ma=new BigDecimal(s).movePointRight(3).intValueExact();
            if(ma<-500000||ma>500000)throw new IllegalArgumentException("Plage de saisie −500 à 500 A");
            return ma;
        }catch(ArithmeticException e){throw new IllegalArgumentException("Valeur hors plage",e);}
    }
    public static final class Result {
        public final Output output;public final Reference reference;public final int before,active,delta;
        public final Range range;public final Comparison comparison;
        Result(Output output,Reference reference,int before,int active){
            this.output=output;this.reference=reference;this.before=before;this.active=active;this.delta=active-before;this.range=range(output,reference);
            comparison=before<0||active<before||active>500000?Comparison.INVALID:range==null?Comparison.FREE:delta<range.low?Comparison.BELOW:delta>range.high?Comparison.ABOVE:Comparison.WITHIN;
        }
        public String description(){
            String state=comparison==Comparison.INVALID?"Comparaison indisponible : vérifier sens et stabilité":comparison==Comparison.FREE?"Mesure libre — aucune plage applicable":
                comparison==Comparison.BELOW?"Sous la plage indicative":comparison==Comparison.ABOVE?"Au-dessus de la plage indicative":"Dans la plage indicative";
            return "DDBC6901 · "+output.label+" · "+reference.label+"\nI0 "+amps(before)+" A · I1 "+amps(active)+" A · ΔI "+amps(delta)+" A"+
                (range==null?"":"\nRéférence "+amps(range.low)+" à "+amps(range.high)+" A")+"\n"+state+"\nMesures déclarées par l’opérateur, aucune commande ECU ni certification électrique.";
        }
    }
    private static String amps(int ma){return String.format(Locale.FRANCE,"%.3f",ma/1000.0);}
    public static Result compare(Output output,Reference ref,int before,int active){
        if(!applicable(output,ref)||before<-500000||before>500000||active<-500000||active>500000)throw new IllegalArgumentException("Référence ou mesure invalide");
        return new Result(output,ref,before,active);
    }
}
