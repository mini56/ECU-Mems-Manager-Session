package fr.ecumems.manager.core;

/** DDBC5201 passive warm-idle reception, never an IAC calibration or force command. */
public final class RoscoIdleObservation {
    public static final String[] REFERENCES={
        "Référence non établie",
        "DDBC3902 R17LTI20","DDBC3902 R17LTI20 AUTO","DDBC3902 R17LTI20_T","DDBC3902 R17LTI20_T200PS",
        "DDBF3902 R6TBI11_8","DDBF3902 R6TBI14_8","DDBF3902 R6TBI14_8CVT","DDBF3902 R6TBI14_16",
        "DDBG3902 R6MPC14_16","DDBG3902 R6MPB14_16","DDBW3902 R8GMPI1416","DDBW3902 R8GMPI1616",
        "DDBW3902 R8GMPI1616CVT","DDBW3902 R8GMPI1816","DDBK3902 SYNCHRO_T2PS"};
    public static final String[] BANDS={"Tranche non établie","MILE1 — < 16 km (10 mi)","MILE2 — > 16 km (10 mi), < 850 km (500 mi)","MILE3 — > 850 km (500 mi)"};
    private static final int[][] STANDARD={{30,40,60},{20,35,55},{15,30,50}};
    private static final int[][][] LIMITS={STANDARD,STANDARD,STANDARD,STANDARD,STANDARD,STANDARD,STANDARD,STANDARD,
        {{30,40,55},{20,35,55},{15,30,50}},{{20,30,50},{15,30,45},{10,20,40}},
        {{20,30,55},{15,30,50},{10,20,35}},{{20,30,65},{15,30,60},{10,20,35}},
        {{20,30,65},{15,30,60},{10,20,55}},{{20,30,65},{15,30,60},{10,20,35}},STANDARD};
    static int[] referenceLimits(int reference,int band){return reference>0&&reference<REFERENCES.length&&band>0&&band<BANDS.length?LIMITS[reference-1][band-1].clone():null;}
    private final int reference,band;
    private final RoscoSensorObservation.Range rpm=new RoscoSensorObservation.Range(),position=new RoscoSensorObservation.Range(),
        hot=new RoscoSensorObservation.Range(),base=new RoscoSensorObservation.Range(),coolant=new RoscoSensorObservation.Range(),
        pairedGap=new RoscoSensorObservation.Range();
    private int receipts,positionMissing,hotMissing,baseMissing,contactMissing,warmUnqualified,invalid;
    private long first=-1,last=-1;
    public RoscoIdleObservation(int reference,int band){
        if(!validReferences(reference,band))throw new IllegalArgumentException("Référence ralenti");
        this.reference=reference;this.band=band;
    }
    static boolean validReferences(int reference,int band){return reference>=0&&reference<REFERENCES.length&&band>=0&&band<BANDS.length;}
    static boolean eligible(RoscoSample s){
        Integer rpm=RoscoSensorObservation.value(s,"rpm"),closed=RoscoSensorObservation.value(s,"throttle_closed");
        return rpm!=null&&rpm>0&&(closed==null||closed==1);
    }
    private static boolean positionValid(Integer v){return v!=null&&v>=0&&v<=254;}
    public boolean add(RoscoSample sample,long time){
        if(time<=last)return true;
        if(!eligible(sample))return false;
        if(receipts++==0)first=time;
        last=time;rpm.add(RoscoSensorObservation.value(sample,"rpm"));
        Integer closed=RoscoSensorObservation.value(sample,"throttle_closed");
        if(closed==null)contactMissing++;
        Integer pos=RoscoSensorObservation.value(sample,"idle_steps"),h=RoscoSensorObservation.value(sample,"hot_idle_raw"),
            b=RoscoSensorObservation.value(sample,"idle_base_steps"),temp=RoscoSensorObservation.value(sample,"coolant_c"),dtc=sample.dtcBytes().get(0);
        if(positionValid(pos))position.add(pos);else{positionMissing++;if(pos!=null)invalid++;}
        if(positionValid(h))hot.add(h);else{hotMissing++;if(h!=null)invalid++;}
        if(positionValid(b))base.add(b);else{baseMissing++;if(b!=null)invalid++;}
        boolean tempQualified=temp!=null&&dtc!=null&&(dtc&1)==0;
        if(tempQualified)coolant.add(temp);
        boolean warm=tempQualified&&temp>=88&&temp<=110;
        if(!warm)warmUnqualified++;
        if(warm&&closed!=null&&closed==1&&positionValid(pos)&&positionValid(h))pairedGap.add(h-pos);
        return true;
    }
    public boolean ready(long now){return receipts>=3&&last-first>=5000&&now>=last&&now-last<=3000;}
    private boolean completeReception(long now){
        return reference>0&&ready(now)&&warmUnqualified==0&&invalid==0&&contactMissing==0
            &&position.count==receipts&&hot.count==receipts&&base.count==receipts&&coolant.count==receipts&&pairedGap.count==receipts;
    }
    public String details(){
        return "Régime "+rpm.describe("tr/min")+" ; liquide "+coolant.describe("°C")+" ; conditions thermiques non qualifiées "+warmUnqualified
            +"\nIAC 80/12 : "+position.describe("brut")+" ; absentes/non exploitables "+positionMissing
            +"\nPosition à chaud 80/10 : "+hot.describe("brut")+" ; absentes/non exploitables "+hotMissing
            +"\nPosition de base 7D/0F : "+base.describe("brut")+" ; absentes/non exploitables "+baseMissing
            +"\nÉcart chaud − IAC (même réception qualifiée) : "+pairedGap.describe("brut")
            +" ; contact inconnu "+contactMissing+" ; positions hors échelle "+invalid;
    }
    public String result(long now){
        boolean qualified=completeReception(now);
        String conclusion=qualified?"Réception complète des mesures au ralenti chaud":"Réception partielle ou conditions non qualifiées";
        String ref="Référence non établie ; observation seule";
        if(reference>0){
            int nominal=reference==15?800:875;
            ref=REFERENCES[reference]+" ; régime nominal CD "+nominal+" tr/min";
            if(ready(now)&&contactMissing==0&&warmUnqualified==0&&rpm.count>=3)
                ref+=" ; écart indicatif régime "+(rpm.low-nominal)+" à "+(rpm.high-nominal)+" tr/min";
            if(band>0){
                int[] v=LIMITS[reference-1][band-1];
                ref+=" ; "+BANDS[band]+" ; IAC min/nom/max SML "+v[0]+"/"+v[1]+"/"+v[2];
            }else ref+=" ; tranche non établie";
            ref+=" ; HalfAirBypass CD 10 (échelle non établie, aucun forçage).";
        }
        return conclusion+"\n"+details()+"\n"+ref+"\n88–110 °C : qualification hôte indicative. Échelle des références SML et tolérances non confirmées ; aucune certification mécanique ni réglage automatique.";
    }
}
