package fr.ecumems.manager.core;

/** DDBC4702 stationary ECM receipt and DDBC5922 visual lamp observation.
 * No assumed ignition polarity, EEPROM integrity or internal self-test.
 */
public final class RoscoContactObservation {
    public static final String[] LAMP_STATES={"Non observé / non équipé","Allumé","Éteint","Clignotant"};
    public static final String[] LAMP_CYCLE_STATES={"Non observé","Deux états visuels observés","Aucun changement visuel observé","Réaction incertaine / intermittente"};
    private final RoscoSensorObservation.Range primary=new RoscoSensorObservation.Range(),secondary=new RoscoSensorObservation.Range(),trim=new RoscoSensorObservation.Range();
    private int receipts,primaryMissing,secondaryMissing,trimMissing;
    private long first=-1,last=-1;
    public boolean add(RoscoSample sample,long time){
        if(time<=last)return true;
        if(!RoscoInputObservation.stopped(sample))return false;
        if(receipts++==0)first=time;
        last=time;
        Integer p=RoscoSensorObservation.value(sample,"ignition_primary_raw"),
            s=RoscoSensorObservation.value(sample,"input_80_1B_raw"),t=RoscoSensorObservation.value(sample,"injection_correction_raw");
        if(p==null)primaryMissing++;else primary.add(p);
        if(s==null)secondaryMissing++;else secondary.add(s);
        if(t==null)trimMissing++;else trim.add(t);
        return true;
    }
    public boolean ready(long now){return receipts>=3&&last-first>=500&&now>=last&&now-last<=3000;}
    /** Compare raw corrections only across two distinct, complete receipt windows. */
    String compareTrim(RoscoContactObservation after,boolean identityMatched){
        if(!identityMatched||after==null||receipts<3||after.receipts<3||last-first<500||after.last-after.first<500||after.first<=last
            ||trimMissing!=0||after.trimMissing!=0||trim.count!=receipts||after.trim.count!=after.receipts)return "Non comparable";
        if(trim.changed()||after.trim.changed())return "Variable";
        return trim.low==after.trim.low?"Inchangée":"Modifiée";
    }
    public String details(){
        return "Contact 7D/01 : "+primary.describe("brut")+" ; absentes "+primaryMissing
            +"\nContact 80/1B : "+secondary.describe("brut")+" ; absentes "+secondaryMissing
            +"\nCorrection brute 7D/0B : "+trim.describe("brut")+" ; absentes "+trimMissing+" ; "+receipts+" lectures";
    }
    public String result(long now,int visual){
        String conclusion=ready(now)?"Réponses ECM reçues, moteur arrêté":"Observations insuffisantes";
        return conclusion+"\n"+details()+(visual>=0&&visual<LAMP_STATES.length?"\nMIL — déclaration visuelle opérateur : "+LAMP_STATES[visual]:"")
            +"\nAucun autotest interne, aucune polarité universelle ni bon état électrique certifiés. Aucun cycle d’écriture EEPROM.";
    }
}
