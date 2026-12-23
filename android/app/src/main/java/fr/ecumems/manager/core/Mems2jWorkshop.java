package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
/** Exclusive, qualified normal-session atelier requests, not firmware gates. */
public final class Mems2jWorkshop {
    private Mems2jWorkshop(){}
    public enum Action {
        IGNITION("Test bobine d’allumage (C1)",0xc1),INJECTION("Test injecteur (C2)",0xc2),
        RELEASE("Désactiver tous les actionneurs (fin de session)",0x20);
        public final String label;final int id;
        Action(String label,int id){this.label=label;this.id=id;}
        @Override public String toString(){return label;}
    }
    public static final class Request {
        public final Action action;public final int topology,channel;
        public Request(Action action,int topology,int channel){this.action=action;this.topology=topology;this.channel=channel;}
        public boolean valid(){return action!=null&&(action==Action.RELEASE||
            ((topology==4||topology==6)&&channel>=1&&channel<=(action==Action.IGNITION?topology/2:topology)));}
        byte[] command(){if(!valid())throw new IllegalArgumentException("Topologie");return action==Action.RELEASE?Hex.bytes(0x20):Hex.bytes(0x31,action.id,channel);}
        byte[] expected(){return action==Action.RELEASE?Hex.bytes(0x60):Hex.bytes(0x71,action.id);}
    }
    public static boolean sessionGranted(byte[] p){return p!=null&&p.length>=3&&KwpCodec.prefix(p,Hex.bytes(0x61,0x18))&&Hex.u(p[2])==3;}
    public static boolean engineStopped(byte[] p){return p!=null&&p.length>=4&&KwpCodec.prefix(p,Hex.bytes(0x61,0x09))&&KwpCodec.word(p,2)==0;}
    public static final class Result {
        public final Request request;
        public boolean sessionGranted,engineStopped,attempted,acknowledged,refused,interrupted,failed;
        public byte[] ack;public String detail="";
        Result(Request request){this.request=request;}
        public boolean mustClose(){return request.action==Action.RELEASE&&attempted&&!refused;}
        public boolean uncertain(){return failed||(attempted&&!refused&&(!acknowledged||interrupted));}
        public String description(){
            return request.action.label+(request.action==Action.RELEASE?"":" · "+request.topology+" cylindres, voie "+request.channel)+" : "+
                (!attempted?"Commande non envoyée":refused?"Refus ECU":acknowledged?(request.action==Action.IGNITION?"Retour de routine acquitté":request.action==Action.INJECTION?"Demande service acquittée":"Fin de session acquittée"):"Échange non confirmé")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+(mustClose()?" · Reconnexion manuelle requise":"")+" · Aucun fonctionnement électrique ou mécanique certifié.";
        }
    }
    static Result run(Request request,Mems2jFaultClear.Exchange tx,BooleanSupplier stop){
        Result r=new Result(request);
        if(!request.valid()){r.detail="Topologie/voie non confirmée";return r;}
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            if(request.action!=Action.RELEASE){
                byte[] level=tx.request(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
                r.sessionGranted=sessionGranted(level);
                if(!r.sessionGranted){r.failed=level==null;r.detail="Niveau de session 3 non reçu";return r;}
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                byte[] speed=tx.request(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400,false);
                r.engineStopped=engineStopped(speed);
                if(!r.engineStopped){r.failed=speed==null;r.detail="Régime nul non confirmé";return r;}
            }
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.attempted=true;r.ack=tx.request(request.command(),request.expected(),request.action==Action.RELEASE?1000:2000,false);
            r.acknowledged=Arrays.equals(r.ack,request.expected());r.refused=Mems2jLearnedSettings.refused(r.ack,request.action==Action.RELEASE?0x20:0x31);
        }catch(IOException|RuntimeException e){r.failed=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
