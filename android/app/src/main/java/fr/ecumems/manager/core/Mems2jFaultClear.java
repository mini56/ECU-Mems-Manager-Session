package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;

/** Explicit 2J CB routine and independent 61 19 readback. */
public final class Mems2jFaultClear {
    private Mems2jFaultClear(){}
    static final int[] HISTORIES={2,3,4,5,6,7,8,9,18,19,20,21,24,25,27};
    interface Exchange {
        byte[] request(byte[] command,byte[] expected,int timeout,boolean explicitPending)throws IOException;
    }
    public static boolean complete(byte[] p){return p!=null&&p.length>=28&&KwpCodec.prefix(p,Hex.bytes(0x61,0x19));}
    public enum Readback {UNAVAILABLE,REMAIN,CLEARED}
    public static Readback readback(byte[] p){
        if(!complete(p))return Readback.UNAVAILABLE;
        for(int i:HISTORIES)if(p[i]!=0)return Readback.REMAIN;
        return Readback.CLEARED;
    }
    public static final class Result {
        public boolean sessionAttempted,attempted,acknowledged,interrupted,failed;
        public byte[] before,ack,after;
        public String detail="";
        public boolean uncertain(){return failed||(sessionAttempted&&!acknowledged)||(attempted&&readback(after)==Readback.UNAVAILABLE)||interrupted&&sessionAttempted;}
        public String description(){
            return "Effacement historiques MEMS 2J — "+(!attempted?"CB non envoyé":!acknowledged?"Acquittement 71 CB non confirmé":readback(after)==Readback.CLEARED?"Les cinq groupes historiques ciblés sont relus à zéro":readback(after)==Readback.REMAIN?"Des bits historiques ciblés restent ou réapparaissent":"Acquitté, relecture non concluante")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+" · Les défauts présents peuvent persister ; aucune réparation ni persistance certifiée.";
        }
    }
    private static boolean stage(Exchange tx,byte[] command,byte[] expected,Result result,BooleanSupplier stopped,byte[][] receipt)throws IOException{
        if(stopped.getAsBoolean()){result.interrupted=true;return false;}
        result.sessionAttempted=true;byte[] p=tx.request(command,expected,900,true);
        receipt[0]=p;
        if(stopped.getAsBoolean()){result.interrupted=true;return false;}
        if(p==null||!KwpCodec.prefix(p,expected)){result.detail="Renouvellement de session non confirmé";return false;}
        return true;
    }
    static Result run(byte[] before,Exchange tx,BooleanSupplier stopped){
        Result r=new Result();
        if(!complete(before)){r.detail="Lecture DTC complète préalable requise";return r;}
        r.before=before.clone();
        try{
            byte[][] receipt={null};
            if(!stage(tx,Hex.bytes(0x10,0xa0),Hex.bytes(0x50),r,stopped,receipt))return r;
            if(!stage(tx,Hex.bytes(0x27,1),Hex.bytes(0x67,1),r,stopped,receipt))return r;
            if(receipt[0].length<4){r.detail="Réponse de session incomplète";return r;}
            int seed=KwpCodec.word(receipt[0],2);
            if(seed!=0){
                int key=KwpCodec.key(seed);
                if(!stage(tx,Hex.bytes(0x27,2,key>>>8,key&255),Hex.bytes(0x67,2),r,stopped,receipt))return r;
            }
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            byte[] command=new byte[17];command[0]=0x31;command[1]=(byte)0xcb;
            r.attempted=true;r.ack=tx.request(command,Hex.bytes(0x71,0xcb),1000,true);
            r.acknowledged=Arrays.equals(r.ack,Hex.bytes(0x71,0xcb));
            if(!r.acknowledged)return r;
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            r.after=tx.request(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19),400,false);
        }catch(IOException|RuntimeException e){r.failed=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stopped.getAsBoolean();}
        return r;
    }
}
