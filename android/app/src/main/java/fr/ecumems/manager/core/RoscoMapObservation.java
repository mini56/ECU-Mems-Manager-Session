package fr.ecumems.manager.core;

/** DDBC5101 and homologous reference tables, copied from desktop diagnosticpanel.cpp.
 * No vehicle is selected by ECU firmware; related cards remain indicative.
 */
public final class RoscoMapObservation {
    private static final String[] VEHICLES={
        "DDBC3902 R17LTI20","DDBC3902 R17LTI20 AUTO","DDBC3902 R17LTI20_T","DDBC3902 R17LTI20_T200PS",
        "DDBF3902 R6TBI11_8","DDBF3902 R6TBI14_8","DDBF3902 R6TBI14_8CVT","DDBF3902 R6TBI14_16",
        "DDBG3902 R6MPC14_16","DDBG3902 R6MPB14_16",
        "DDBW3902 R8GMPI1416","DDBW3902 R8GMPI1616","DDBW3902 R8GMPI1616CVT","DDBW3902 R8GMPI1816","DDBK3902 SYNCHRO_T2PS"};
    private static final String[] MILES={"MILE1 — < 16 km (10 mi)","MILE2 — > 16 km (10 mi), < 850 km (500 mi)","MILE3 — > 850 km (500 mi)"};
    private static final int[] LOW={0,37,34,34,37,34,33,37,33,33,37,33,33,28,28,28,28,28,28,28,28,28,28,28,28,30,30,30,30,30,30,36,34,32,36,32,31,36,34,32,34,32,27,37,33,33};
    private static final int[] HIGH={0,52,48,41,52,48,41,50,45,38,50,45,38,42,38,35,42,38,35,42,38,35,42,38,35,45,42,39,45,42,39,45,43,39,43,40,38,47,45,41,42,40,36,50,45,40};
    public static final String[] IDLE_REFERENCES=new String[1+VEHICLES.length*3];
    public static final String[] TRANSIENT_REFERENCES={
        "Référence non établie","DDBC5101 — atmosphérique","DDBC5101 — turbo",
        "DDBF5101 — atmosphérique (indicatif)","DDBF5101 — turbo (indicatif)",
        "DDBG5101 — atmosphérique (indicatif)","DDBG5101 — turbo (indicatif)",
        "DDBW5101 — atmosphérique (indicatif)","DDBW5101 — turbo (indicatif)",
        "DDBK5101 — atmosphérique (indicatif)","DDBK5101 — turbo (indicatif)"};
    static {
        IDLE_REFERENCES[0]="Référence non établie";
        for(int i=1;i<IDLE_REFERENCES.length;i++)IDLE_REFERENCES[i]=VEHICLES[(i-1)/3]+" "+MILES[(i-1)%3]+(i>12?" (indicatif)":"")+" — "+LOW[i]+"–"+HIGH[i]+(i>12?" brut":" kPa");
    }
    static int[] referenceLimits(int reference,int band){if(reference<1||reference>VEHICLES.length||band<1||band>3)return null;int index=1+3*(reference-1)+(band-1);return new int[]{LOW[index],HIGH[index]};}
    private final int idleRef,transientRef;
    private RoscoSensorObservation.Range idle=new RoscoSensorObservation.Range(),pressure=new RoscoSensorObservation.Range(),rpm=new RoscoSensorObservation.Range();
    private boolean started,closedNow,storedFault,faultUnknown;
    private long transientAt=-1,last=-1;
    public RoscoMapObservation(int idleRef,int transientRef){
        if(!validReferences(idleRef,transientRef))throw new IllegalArgumentException("Référence MAP");
        this.idleRef=idleRef;this.transientRef=transientRef;
    }
    static boolean validReferences(int idleRef,int transientRef){
        return idleRef>=0&&idleRef<IDLE_REFERENCES.length&&transientRef>=0&&transientRef<TRANSIENT_REFERENCES.length;
    }
    boolean add(RoscoSample sample,long time){
        Integer kpa=RoscoSensorObservation.value(sample,"map_kpa"),speed=RoscoSensorObservation.value(sample,"rpm"),closed=RoscoSensorObservation.value(sample,"throttle_closed");
        if(kpa==null||speed==null||speed<=0||closed==null)return false;
        closedNow=closed==1;
        Integer dtc=sample.dtcBytes().get(1);
        if(dtc==null)faultUnknown=true;else storedFault|=(dtc&0x20)!=0;
        last=time;
        if(started){if(time>transientAt){pressure.add(kpa);rpm.add(speed);}}
        else if(closedNow)idle.add(kpa);
        else idle=new RoscoSensorObservation.Range();
        return true;
    }
    private boolean fresh(long now){return last>=0&&now>=last&&now-last<=3000;}
    boolean canAdvance(long now){return !started&&idle.count>=3&&closedNow&&fresh(now);}
    boolean advance(long now){if(!canAdvance(now))return false;started=true;transientAt=now;return true;}
    boolean canFinish(long now){return started&&pressure.count>=3&&closedNow&&fresh(now);}
    String details(){
        return (started?"Transitoire":"Ralenti")+" · MAP ralenti "+idle.describe("kPa")+" ; MAP transitoire "+pressure.describe("kPa")+" ; régime "+rpm.describe("tr/min")
            +" ; papillon "+(closedNow?"fermé":"non fermé")+" ; défaut mémorisé "+(storedFault?"reçu":faultUnknown?"inconnu":"non reçu");
    }
    String result(long now){
        String verdict="Observations insuffisantes pour une comparaison";
        String comparison="";
        if(canFinish(now)&&rpm.high>3500){
            verdict="Mesures transitoires reçues";
            if(storedFault||faultUnknown)verdict+=" ; comparaison non qualifiée par l’état du DTC MAP";
            else {
                boolean idleKnown=idleRef>0,transientKnown=transientRef>0;
                boolean within=idleKnown&&idle.low>=LOW[idleRef]&&idle.high<=HIGH[idleRef];
                if(idleKnown)comparison+=" ; ralenti "+(within?"dans":"hors de")+" la plage sélectionnée";
                int upper=transientRef%2==1?70:90;
                boolean high=transientKnown&&pressure.high>upper,low=transientKnown&&pressure.low<25;
                if(transientKnown)comparison+=" ; max > "+upper+" "+(high?"observé":"non observé")+" ; min < 25 "+(low?"observé":"non observé");
                if(idleRef>=1&&idleRef<=12&&transientRef>=1&&transientRef<=2){
                    if(!within)verdict="Mesure de ralenti hors plage de référence sélectionnée";
                    else if(high&&low)verdict="Contrôles MAP reçus dans la référence";
                    else verdict="Franchissement non observé : résultat non concluant";
                }else if(idleRef>12||transientRef>2)verdict="Comparaison indicative des cartes homologues (unités non confirmées indépendamment)";
                else verdict="Référence complète non établie ; observation seule";
            }
        }
        return verdict+comparison+" · "+details()+" · Ralenti : "+IDLE_REFERENCES[idleRef]+" · Transitoire : "+TRANSIENT_REFERENCES[transientRef]
            +" · Pics internes non transmis et état complet du circuit non certifiés.";
    }
}
