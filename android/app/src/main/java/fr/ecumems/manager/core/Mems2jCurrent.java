package fr.ecumems.manager.core;
import java.math.BigDecimal;
import java.math.RoundingMode;
import java.util.Locale;
/** DDBR6901 differential current on an external DC clamp. Inputs are
 * measurements supplied by the operator; none are inferred from ECU data. */
public final class Mems2jCurrent {
    private Mems2jCurrent(){}
    public static final String[] PROFILES={"Mini","PR3","R17 KV6","Autre/inconnu"};
    public static final String[] OUTPUTS={"Pompe carburant","Embrayage climatisation","Ventilateur 1","Ventilateur 2","Chauffage lambda","Ventilateur compartiment moteur","Relais d’inhibition régulateur (banc isolé)"};
    public static final int[] IDS={0xa1,0xa3,0xa4,0xa5,0xa6,0xa9,0xaa};
    static int index(int id){for(int i=0;i<IDS.length;i++)if(IDS[i]==id)return i;return -1;}
    public static int parse(String value){
        try{
            BigDecimal n=new BigDecimal(value.trim().replace(',','.'));
            if(n.signum()<0||n.compareTo(BigDecimal.valueOf(500))>0)throw new ArithmeticException();
            return n.movePointRight(3).setScale(0,RoundingMode.UNNECESSARY).intValueExact();
        }catch(RuntimeException e){throw new IllegalArgumentException("Courant réel de 0 à 500 A, précision 0,001 A");}
    }
    static int[] reference(int profile,int id){
        if(profile<0||profile>2)return null;
        switch(id){
            case 0xa1:return new int[]{1000,12000};
            case 0xa3:return new int[]{700,10000};
            case 0xa4:return new int[]{1000,20000};
            case 0xa5:return new int[]{1000,25000};
            case 0xa6:return profile==2?null:new int[]{500,7000};
            case 0xa9:return profile==1?new int[]{500,5000}:null;
            case 0xaa:return new int[]{500,5000};
            default:return null;
        }
    }
    static boolean valid(int profile,int id,int baseline,int active,boolean report){
        return profile>=0&&profile<PROFILES.length&&index(id)>=0&&baseline>=0&&baseline<=500000&&(!report||active>=0&&active<=500000);
    }
    static String amps(int ma){return String.format(Locale.FRANCE,"%.3f",ma/1000.0);}
    static String description(int profile,int id,int baseline,int active){
        if(!valid(profile,id,baseline,active,true))throw new IllegalArgumentException("Mesures non valides");
        int[] ref=reference(profile,id);int delta=active-baseline;
        String verdict=ref==null||delta<0?"Mesure consignée, conditions ou référence insuffisantes":delta>=ref[0]&&delta<=ref[1]?"Variation dans la plage constructeur":"Variation hors plage : contrôler le circuit";
        return PROFILES[profile]+" · "+OUTPUTS[index(id)]+" · I0 "+amps(baseline)+" A · I1 "+amps(active)+" A · ΔI "+amps(delta)+" A"+
            (ref==null?" · Référence non établie":" · Référence "+amps(ref[0])+"–"+amps(ref[1])+" A")+" · "+verdict+" · Mesures externes confirmées par l’opérateur, comparaison indicative.";
    }
}
