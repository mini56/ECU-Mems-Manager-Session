package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
/** MEMS 3 framed fault read 18 000000 and explicit clear 14 0000. */
public final class Mems3FaultClear {
    private Mems3FaultClear(){}
    interface Exchange {byte[] request(byte[] cmd,byte[] expected,int timeout)throws IOException;}
    public static boolean complete(byte[] p){return p!=null&&p.length>=2&&Hex.u(p[0])==0x58&&(p.length-2)%3==0;}
    private static boolean refused(byte[] p){return p!=null&&p.length>=3&&Hex.u(p[0])==0x7f&&Hex.u(p[1])==0x14&&Hex.u(p[2])!=0x78;}
    public static final class Result {
        public byte[] before,ack,after;
        public boolean attempted,acknowledged,refused,interrupted,lost;
        public boolean uncertain(){return lost||attempted&&!refused&&(!acknowledged||!complete(after));}
        public String description(){
            String state=!attempted?"Commande non émise":refused?"Effacement refusé":!acknowledged?"Émission/réponse non confirmée":!complete(after)?"Acquittement reçu ; relecture incomplète ou absente":after.length==2?"Acquittement puis relecture complète sans enregistrement DTC":"Acquittement puis relecture complète : "+((after.length-2)/3)+" enregistrement(s) encore reçu(s)";
            return "MEMS 3 — "+state+(interrupted?" · Interrompu":"")+"\nAvant : "+KwpDtc.mems3(before).text+(attempted&&!refused?"\nAprès : "+KwpDtc.mems3(after).text:"")+
                "\nUn défaut actif peut persister ; aucune répétition automatique ni preuve de réparation."+(uncertain()?" Reconnexion manuelle requise.":"");
        }
    }
    static Result run(Exchange tx,BooleanSupplier stop){
        Result r=new Result();
        try{
            if(stop.getAsBoolean())return r;
            r.before=tx.request(Hex.bytes(0x18,0,0,0),Hex.bytes(0x58),450);
            if(stop.getAsBoolean())return r;
            r.attempted=true;r.ack=tx.request(Hex.bytes(0x14,0,0),Hex.bytes(0x54,0,0),1000);
            r.refused=refused(r.ack);r.acknowledged=r.ack!=null&&KwpCodec.prefix(r.ack,Hex.bytes(0x54,0,0));
            if(!r.acknowledged||stop.getAsBoolean())return r;
            r.after=tx.request(Hex.bytes(0x18,0,0,0),Hex.bytes(0x58),450);
        }catch(IOException|RuntimeException ex){r.lost=true;}
        finally{r.interrupted=stop.getAsBoolean();}
        return r;
    }
}
