package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
/** Bounded force with independently attempted release. Logical readback is optional
 * only when a ROM layout is established; ordinary forcing never needs a ROM name. */
public final class Mems2jTimedOutput {
    private Mems2jTimedOutput(){}
    enum State{UNKNOWN,NORMAL,OFF,ON,PARAMETER}
    static int maskAddress(String rom){
        if(rom==null)return -1;
        switch(rom){
            case "ADJMP002":case "ADJMP003":return 0x0230;
            case "KMJ7P003":return 0x02b0;case "KMJ7V001":return 0x02ac;
            case "KSJ3P008":return 0x0240;case "KSJ3P010":return 0x0248;
            case "KSJBI009":return 0x0290;case "KSJBP005":case "KSJBP007":return 0x023c;
            default:return -1;
        }
    }
    static State state(int id,byte[] reply){
        if(reply==null||reply.length!=9||Hex.u(reply[0])!=0x63)return State.UNKNOWN;
        int bit=id-0xa0;if(id==0xb1)bit=17;
        if(bit<1||bit>26)return State.UNKNOWN;
        long mask=((long)KwpCodec.word(reply,1)<<16)|KwpCodec.word(reply,3);
        long value=((long)KwpCodec.word(reply,5)<<16)|KwpCodec.word(reply,7);
        long flag=1L<<bit;
        if((mask&flag)==0)return State.NORMAL;
        if(id==0xb1)return State.PARAMETER;
        return (value&flag)==0?State.OFF:State.ON;
    }
    static byte[] start(int id,int value){
        if(id==0xb1){if(value<0||value>10000)throw new IllegalArgumentException("Purge");return Hex.bytes(0x30,id,0xff,value>>>8,value&255);}
        if(id<0xa1||id>0xaa||value<0||value>1)throw new IllegalArgumentException("Sortie");
        return Hex.bytes(0x30,id,value==1?0xff:0xf0);
    }
    static byte[] release(int id){return Hex.bytes(0x30,id,0);}
    interface Transport {
        byte[] read(byte[] request,byte[] expected,int timeout)throws IOException;
        void prepare()throws IOException;
        byte[] start(byte[] request,byte[] expected)throws IOException;
        byte[] release(byte[] request,byte[] expected)throws IOException;
        State logical(int id,boolean cleanup)throws IOException;
        boolean unresolved();
        void pause(int millis)throws IOException;
    }
    public static final class Result {
        boolean attempted,acknowledged,refused,releaseAttempted,releaseAck,ambiguous,interrupted,failed,ramUnresolved;
        State beforeRelease=State.UNKNOWN,afterRelease=State.UNKNOWN;
        String detail="";
        public boolean uncertain(){return failed||ramUnresolved||(attempted&&!refused&&(!acknowledged||!releaseAck||ambiguous||(afterRelease!=State.UNKNOWN&&afterRelease!=State.NORMAL)));}
        public String description(){
            return (!attempted?"Commande non émise":refused?"Forçage refusé":acknowledged?"Forçage acquitté":"Forçage non confirmé")+
                (releaseAttempted?" · Libération "+(releaseAck&&!ambiguous?"acquittée":"NON CONFIRMÉE"):"")+
                " · État logique pendant "+label(beforeRelease)+" ; après "+label(afterRelease)+(interrupted?" · Interrompu":"")+
                (detail.isEmpty()?"":" · "+detail)+(ramUnresolved?" · Lecture RAM non résolue ; reconnexion nécessaire":"")+
                " · Aucun état physique ni durée électrique certifiés.";
        }
        private String label(State s){switch(s){case NORMAL:return "normal";case OFF:return "forcé arrêt";case ON:return "forcé marche";case PARAMETER:return "forçage paramètre";default:return "non disponible";}}
    }
    static Result run(int id,int value,Transport tx,BooleanSupplier stop,LongSupplier clock){
        Result r=new Result();byte[] command=start(id,value),expected=Hex.bytes(0x70,id);
        State desired=id==0xb1?State.PARAMETER:value==1?State.ON:State.OFF;
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            byte[] level=tx.read(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400);
            if(!Mems2jWorkshop.sessionGranted(level)){r.failed=level==null;r.detail="Niveau de session 3 non reçu";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            byte[] rpm=tx.read(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400);
            if(!Mems2jWorkshop.engineStopped(rpm)){r.failed=rpm==null;r.detail="Régime nul non confirmé";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            tx.prepare();if(stop.getAsBoolean()){r.interrupted=true;return r;}
            long end=clock.getAsLong()+1000;
            r.attempted=true;byte[] response=tx.start(command,expected);
            r.acknowledged=Arrays.equals(response,expected);r.refused=Mems2jLearnedSettings.refused(response,0x30);
            r.ambiguous=!r.acknowledged&&!r.refused;
            if(r.acknowledged&&!stop.getAsBoolean()){
                // A failed 23 prevents another address-less 23; never delay release for it.
                r.beforeRelease=tx.logical(id,false);
                if(r.beforeRelease==State.UNKNOWN||r.beforeRelease==desired)
                    while(!tx.unresolved()&&!stop.getAsBoolean()&&clock.getAsLong()<end)tx.pause((int)Math.min(25,Math.max(1,end-clock.getAsLong())));
                else r.detail="État logique obtenu différent de la demande";
            }
        }catch(IOException|RuntimeException e){r.failed=true;r.ambiguous|=r.attempted&&!r.acknowledged&&!r.refused;r.detail="Échange interrompu : "+e.getMessage();}
        finally{
            // A refused start does not justify changing another existing force.
            if(r.attempted&&!r.refused){
                r.releaseAttempted=true;
                try{r.releaseAck=Arrays.equals(tx.release(release(id),expected),expected);}
                catch(IOException|RuntimeException e){r.releaseAck=false;}
                if(!tx.unresolved())try{r.afterRelease=tx.logical(id,true);}catch(IOException|RuntimeException e){r.failed=true;}
            }
            r.ramUnresolved=tx.unresolved();r.interrupted|=stop.getAsBoolean();
        }
        return r;
    }
}
