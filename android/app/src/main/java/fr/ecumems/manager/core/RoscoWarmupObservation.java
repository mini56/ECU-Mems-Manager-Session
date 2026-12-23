package fr.ecumems.manager.core;

/** DDBC4301 and related 4301 cards: indicative thermal target only.
 * Never starts, accelerates or stops the engine; only ends the observation.
 */
public final class RoscoWarmupObservation {
    public static final String[] REFERENCES={"Référence non établie","DDBC4301","DDBF4301","DDBG4301","DDBW4301","DDBK4301"};
    private final int reference;
    private final long started;
    private final RoscoSensorObservation.Range coolant=new RoscoSensorObservation.Range(),rpm=new RoscoSensorObservation.Range();
    private long last=-1,lastValid=-1,firstTarget=-1;
    private int consecutive,invalid;
    private String error="";
    public RoscoWarmupObservation(int reference,long started){
        if(!validReference(reference))throw new IllegalArgumentException("Référence 4301");
        this.reference=reference;this.started=started;
    }
    static boolean validReference(int reference){return reference>=0&&reference<REFERENCES.length;}
    private boolean fail(String message){error=message;return false;}
    String error(){return error;}
    public boolean add(RoscoSample sample,long time){
        if(time<=started||time<=last)return true;
        last=time;
        if(time-started>=600000)return fail("durée maximale de l’observation atteinte");
        if(lastValid<0?time-started>15000:time-lastValid>3000)return fail("mesures qualifiées absentes ou périmées");
        Integer speed=RoscoSensorObservation.value(sample,"rpm"),temp=RoscoSensorObservation.value(sample,"coolant_c"),dtc=sample.dtcBytes().get(0);
        if(speed!=null&&speed==0)return fail("moteur arrêté");
        if(dtc!=null&&(dtc&1)!=0)return fail("défaut liquide mémorisé reçu");
        if(temp!=null&&temp>110)return fail("température reçue supérieure à la borne d’observation ; contrôler les alertes du véhicule");
        if(speed==null||temp==null||dtc==null){
            invalid++;consecutive=0;firstTarget=-1;return true;
        }
        lastValid=time;coolant.add(temp);rpm.add(speed);
        if(reference==0||temp<88){consecutive=0;firstTarget=-1;return true;}
        if(consecutive++==0)firstTarget=time;
        return true;
    }
    public boolean ready(long now){return error.isEmpty()&&coolant.count>0&&lastValid==last&&now>=lastValid&&now-lastValid<=3000;}
    public boolean reached(long now){return reference>0&&ready(now)&&consecutive>=3&&lastValid-firstTarget>=500;}
    public String details(){
        return "Liquide "+coolant.describe("°C")+" ; régime "+rpm.describe("tr/min")+" ; non qualifiées "+invalid
            +" ; durée "+(last<0?0:(last-started)/1000)+" s"
            +"\n"+REFERENCES[reference]+(reference>0?" ; cible indicative CD 88 (°C supposés), réceptions consécutives "+consecutive:" ; aucune comparaison de cible");
    }
    public String result(long now){
        String verdict=reached(now)?"Cible thermique indicative observée":ready(now)?"Observation terminée sans confirmation de la cible thermique":"Observation incomplète";
        return verdict+"\n"+details()+"\nCe contrôle n’établit ni l’état du thermostat, ni celui du circuit de refroidissement. Surveillance réelle du véhicule indispensable.";
    }
}
