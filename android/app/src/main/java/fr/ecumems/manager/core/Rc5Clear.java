package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
/** Normal RC5/EC5 DTC service only; no crash-data erase, programming or actuation. */
public final class Rc5Clear {
    private Rc5Clear(){}
    interface Transport {Rc5Diagnostic.Report read()throws IOException;byte[] clear()throws IOException;}
    public static final class Result {
        public Rc5Diagnostic.Report before,after;
        public boolean attempted,acknowledged,interrupted,lost;
        public boolean uncertain(){return lost||attempted&&(interrupted||!acknowledged||after==null||!after.complete);}
        public Rc5DtcComparison.Result comparison(){return Rc5DtcComparison.compare(acknowledged&&!interrupted&&!lost?before:null,after);}
        public String description(){
            Rc5DtcComparison.Result delta=comparison();
            return (!attempted?"Ordre non envoyé":!acknowledged?"Effacement SRS non confirmé":after==null||!after.complete?"Acquittement reçu ; relecture non complète":after.faults.isEmpty()?"Acquittement et relecture sans DTC reçu":"Acquittement puis défauts encore reçus : "+after.faults.size())+
                (interrupted?" · Interrompu":"")+
                (before==null?"":"\nAvant : "+before.describe())+(after==null?"":"\nAprès : "+after.describe())+
                (delta.complete?"\n"+delta.describe():"")+"\nEffacement normal des DTC seulement, ne démontre ni réparation ni disponibilité du SRS."+ (uncertain()?" Reconnexion et diagnostic SRS requis.":"");
        }
    }
    static Result run(Transport tx,BooleanSupplier stop){
        Result r=new Result();
        try{
            if(stop.getAsBoolean())return r;r.before=tx.read();
            if(stop.getAsBoolean()||r.before==null||!r.before.complete)return r;
            r.attempted=true;r.acknowledged=Arrays.equals(tx.clear(),Hex.bytes(0xc2,0xc3,0x7a));
            if(r.acknowledged&&!stop.getAsBoolean())r.after=tx.read();
        }catch(IOException|RuntimeException ex){r.lost=true;}
        finally{r.interrupted=stop.getAsBoolean();}
        return r;
    }
}
