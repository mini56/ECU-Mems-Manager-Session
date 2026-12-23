package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;

/** TestBook DDBR3600 host guidance. The original SML branch predicates are
 * not reproduced. Correlate documented register bits, not translated names. */
public final class Mems2jFaultGuidance {
    private Mems2jFaultGuidance(){}
    public static final String[] CIRCUITS={"MAP","Air admission","Papillon","Liquide de refroidissement","Lambda banc 1","Lambda banc 2","Température carburant","Température huile","Température extérieure"};
    private static final int[] LOW={5,5,5,4,5,5,4,4,4},MASK={1,2,4,4,16,32,8,16,64},EXTRA={8,2,0,1,0,0,0,4,0};
    public enum State{INCOMPLETE,PRESENT,DETECTED_ONLY,HISTORICAL_ONLY,NO_DOCUMENTED_FAULT}
    static boolean valid(int circuit){return circuit>=0&&circuit<CIRCUITS.length;}
    public static final class Observation{
        public final int circuit;public final State state;public final boolean present,detected,historical;
        Observation(int circuit,State state,boolean present,boolean detected,boolean historical){
            this.circuit=circuit;this.state=state;this.present=present;this.detected=detected;this.historical=historical;
        }
        public boolean offerLastPost(){return state==State.PRESENT&&circuit>=0&&circuit<4;}
        public String description(){
            if(!valid(circuit))return "Circuit non sélectionné";
            String detail;
            switch(state){
                case INCOMPLETE:detail="Lecture actuelle complète nécessaire ; aucun diagnostic conclu.";break;
                case PRESENT:detail=offerLastPost()?"Défaut présent reçu ; contrôles électriques manuels LASTPOST proposés.":"Défaut présent reçu. DDBR7999 : contrôle détaillé non établi dans ce TestBook.";break;
                case DETECTED_ONLY:detail="Détection enregistrée ; état actif ou intermittent non établi.";break;
                case HISTORICAL_ONLY:detail="Historique seul (orientation INTFAULT) : vérifier connecteurs, verrouillage des contacts et faisceau selon le schéma, alimentation isolée avant débranchement. Une lecture ne prouve pas une intermittence.";break;
                default:detail="Aucun défaut documenté reçu pour ce circuit ; cela ne prouve pas son bon fonctionnement.";
            }
            return CIRCUITS[circuit]+" · "+detail+" · Présent "+(state==State.INCOMPLETE?"—":present?"1":"0")+" / Détecté "+(state==State.INCOMPLETE?"—":detected?"1":"0")+" / Historique "+(state==State.INCOMPLETE?"—":historical?"1":"0");
        }
    }
    private static boolean set(byte[] p,int i,int mask){return (Hex.u(p[i])&mask)!=0;}
    static Observation analyze(int circuit,byte[] payload){
        if(!valid(circuit)||!Mems2jFaultClear.complete(payload))return new Observation(circuit,State.INCOMPLETE,false,false,false);
        int low=LOW[circuit],mask=MASK[circuit],extra=EXTRA[circuit];
        boolean present=set(payload,low+8,mask),detected=extra!=0&&set(payload,23,extra);
        boolean historical=set(payload,low,mask)||set(payload,low+4,mask)||extra!=0&&set(payload,25,extra);
        State state=present?State.PRESENT:detected?State.DETECTED_ONLY:historical?State.HISTORICAL_ONLY:State.NO_DOCUMENTED_FAULT;
        return new Observation(circuit,state,present,detected,historical);
    }
    static void run(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())return;
        byte[] response=tx.request(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19),400,false);
        if(stop.getAsBoolean())return;
        r.guidance=analyze(r.request.channel,response);r.detail=r.guidance.description();
        if(response==null||!Mems2jFaultClear.complete(response)&&!Mems2jLearnedSettings.refused(response,0x21))r.failed=true;
    }
}
