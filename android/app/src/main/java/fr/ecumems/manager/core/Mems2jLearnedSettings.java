package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
/** 2J learned-page maintenance: exact receipt and independent readback. */
public final class Mems2jLearnedSettings {
    private Mems2jLearnedSettings(){}
    public enum Action {
        RESET("Réinitialiser les adaptations et historiques (C9)");
        public final String label;
        Action(String label){this.label=label;}
        @Override public String toString(){return label;}
    }
    static boolean full(byte[] p){return p!=null&&(p.length==8||p.length==10)&&KwpCodec.prefix(p,Hex.bytes(0x61,0x3a));}
    static boolean defaults(byte[] p){if(!full(p))return false;for(int i=2;i<p.length;i++)if(p[i]!=0)return false;return true;}
    static boolean refused(byte[] p,int service){return p!=null&&p.length==3&&Hex.u(p[0])==0x7f&&Hex.u(p[1])==service&&Hex.u(p[2])!=0x78;}
    public static final class Result {
        public final Action action;
        public boolean attempted,acknowledged,interrupted,failed;
        public int sessionLevel=-1;
        public byte[] before,ack,afterFaults,afterAdaptations;
        public String detail="";
        Result(Action action){this.action=action;}
        public boolean complete(){return acknowledged&&!interrupted&&!failed&&defaults(afterAdaptations)&&Mems2jFaultClear.readback(afterFaults)==Mems2jFaultClear.Readback.CLEARED;}
        public boolean uncertain(){return failed||(attempted&&!acknowledged&&!refused(ack,0x31))||(attempted&&interrupted);}
        public String description(){
            return action.label+" : "+(!attempted?"Commande non envoyée":!acknowledged?(refused(ack,0x31)?"Refus ECU":"Acquittement non confirmé"):
                complete()?"Acquittement 71 C9 et relectures conformes":"Acquitté ; relecture incomplète ou valeurs restantes")+
                (sessionLevel<0?"":" · Niveau de session reçu "+sessionLevel)+
                (acknowledged?" · Adaptations "+(defaults(afterAdaptations)?"à zéro":full(afterAdaptations)?"non nulles":"non confirmées")+" · Historiques "+Mems2jFaultClear.readback(afterFaults):"")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+" · Aucune preuve de persistance ni d’effacement des défauts présents.";
        }
    }
    static Result run(Action action,Mems2jFaultClear.Exchange tx,BooleanSupplier stop){
        Result r=new Result(action);
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            // Observe 61/18; it is not an authorization or firmware gate for C9.
            byte[] level=tx.request(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
            if(level==null){r.failed=true;r.detail="Lecture du niveau de session sans réponse";return r;}
            if(level.length>=3&&KwpCodec.prefix(level,Hex.bytes(0x61,0x18)))r.sessionLevel=Hex.u(level[2]);
            else if(!refused(level,0x21)){r.failed=true;r.detail="Réponse de session non qualifiée";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.attempted=true;r.ack=tx.request(Hex.bytes(0x31,0xc9),Hex.bytes(0x71,0xc9),1000,false);
            r.acknowledged=Arrays.equals(r.ack,Hex.bytes(0x71,0xc9));
            if(!r.acknowledged)return r;
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.afterFaults=tx.request(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19),400,false);
            if(r.afterFaults==null){r.failed=true;r.detail="Relecture défauts interrompue";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.afterAdaptations=tx.request(Hex.bytes(0x21,0x3a),Hex.bytes(0x61,0x3a),400,false);
            if(r.afterAdaptations==null){r.failed=true;r.detail="Relecture adaptations interrompue";}
        }catch(IOException|RuntimeException e){r.failed=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
