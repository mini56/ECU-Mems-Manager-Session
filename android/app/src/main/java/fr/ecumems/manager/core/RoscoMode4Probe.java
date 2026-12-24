package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.function.BooleanSupplier;

/** One exclusive read-only Mode 4 bench probe; mirrors desktop mappedinjection_runtime_part4.inc.
 * No normal polling while mode 3/4 is active, no arbitrary address, write or calculated duration.
 */
public final class RoscoMode4Probe {
    private RoscoMode4Probe(){}
    interface Transport {
        byte[] exchange(int command)throws IOException;
        boolean stationary()throws IOException;
        boolean restore(boolean localEcho)throws IOException;
    }
    public static final class Reading {
        public final int address,value;public final boolean byteValue;public final long receivedAtMs;
        Reading(int address,int value,boolean byteValue){
            this.address=address;this.value=value;this.byteValue=byteValue;this.receivedAtMs=System.currentTimeMillis();
        }
        public String key(){return String.format(Locale.ROOT,"ram_%04x_%s",address,byteValue?"byte":"word");}
        public String describe(){return String.format(Locale.ROOT,"%s = 0x%0"+(byteValue?2:4)+"X (%d)",key(),value,value);}
    }
    public static final class Result {
        public final String firmware;public final boolean mapped;
        private final ArrayList<Reading> data=new ArrayList<>();
        public boolean modeChecked,attempted,entered,normalConfirmed,complete,interrupted,linkFault;
        public String detail="";
        Result(String firmware,boolean mapped){this.firmware=firmware;this.mapped=mapped;}
        public List<Reading> readings(){return Collections.unmodifiableList(data);}
        public boolean uncertain(){return linkFault||(modeChecked&&!normalConfirmed);}
        public String description(){
            StringBuilder b=new StringBuilder("Mode 4 — ").append(firmware.isEmpty()?"firmware non identifié":firmware);
            b.append(complete?(mapped?" : lectures RAM cartographiées terminées":" : mot RAM brut reçu, carte inconnue"):interrupted?" : interrompu":" : lecture non concluante");
            if(modeChecked)b.append(normalConfirmed?" · Retour normal F0 50 confirmé":" · Mode normal NON CONFIRMÉ");
            if(!detail.isEmpty())b.append(" · ").append(detail);
            for(Reading r:data)b.append('\n').append(r.describe());
            if(!data.isEmpty())b.append("\nValeurs brutes ; aucun temps d’injection calculé.");
            if(uncertain())b.append("\nArrêt des lectures ; vérifier le dialogue, reconnecter manuellement.");
            return b.toString();
        }
    }
    static boolean mode(byte[] bytes,int expected,boolean echo){
        return bytes!=null&&bytes.length==(echo?3:2)&&Hex.u(bytes[0])==0xf0&&
                (!echo||Hex.u(bytes[1])==0xf0)&&Hex.u(bytes[bytes.length-1])==expected;
    }
    static boolean acknowledged(byte[] bytes,int command,boolean echo){
        return bytes!=null&&bytes.length==(echo?2:1)&&Hex.u(bytes[0])==command&&
                (!echo||Hex.u(bytes[1])==command);
    }
    static int word(byte[] bytes,int command,boolean echo)throws IOException{
        int offset=echo?2:1;
        if(bytes==null||bytes.length!=offset+2||Hex.u(bytes[0])!=command||
                (echo&&Hex.u(bytes[1])!=command))throw new IOException("Mot RAM incomplet ou écho non qualifié");
        return Hex.u(bytes[offset])|(Hex.u(bytes[offset+1])<<8);
    }
    private static void require(boolean valid,String detail)throws IOException{
        if(!valid)throw new IOException(detail);
    }
    private static final class InterruptedProbe extends IOException{
        InterruptedProbe(){super("Arrêt demandé");}
    }
    private static void check(BooleanSupplier stopped)throws IOException{
        if(stopped.getAsBoolean())throw new InterruptedProbe();
    }
    private static final class Reader {
        final Transport transport;final boolean echo;final BooleanSupplier stopped;
        int block=-1;
        Reader(Transport transport,boolean echo,BooleanSupplier stopped){this.transport=transport;this.echo=echo;this.stopped=stopped;}
        Reading field(int address,boolean byteValue)throws IOException{
            if(address<0||address>0xffff||(!byteValue&&(address&1)!=0))throw new IOException("Adresse non alignée");
            check(stopped);int target=address>>8;
            if(block!=target){
                require(acknowledged(transport.exchange(0xdc),0xdc,echo),"Sélection DC non confirmée");
                // Complete the paired block selection even when the operator
                // requests cancellation after DC; no other command can interleave.
                require(acknowledged(transport.exchange(target),target,echo),"Bloc RAM non confirmé");
                block=target;
            }
            check(stopped);int cmd=(address&0xfe)>>1;
            int value=word(transport.exchange(cmd),cmd,echo);
            if(byteValue)value=(value>>((address&1)*8))&255;
            return new Reading(address,value,byteValue);
        }
    }
    static Result run(boolean mems19,String firmware,boolean echo,Transport transport,BooleanSupplier stopped){
        String id=firmware==null?"":firmware;
        RoscoMode4Map.Map map=RoscoMode4Map.find(mems19,id);
        Result r=new Result(id,map!=null);
        try{
            check(stopped);
            r.modeChecked=true;
            require(mode(transport.exchange(0xf0),0x50,echo),"Session initiale F0 50 non confirmée");
            r.normalConfirmed=true;
            check(stopped);
            if(!transport.stationary()){r.detail="Régime nul frais non confirmé";return r;}
            check(stopped);
            r.attempted=true;r.normalConfirmed=false;
            transport.exchange(0xf5);
            require(mode(transport.exchange(0xf0),0x14,echo),"Mode 3 F0 14 non confirmé");
            check(stopped);
            transport.exchange(0xc4);
            require(mode(transport.exchange(0xf0),0x1e,echo),"Mode 4 F0 1E non confirmé");
            r.entered=true;
            Reader reader=new Reader(transport,echo,stopped);
            if(map==null)r.data.add(reader.field(0,false));
            else{
                r.data.add(reader.field(map.base,false));
                if(map.source!=0)r.data.add(reader.field(map.source,false));
                if(map.state!=0)r.data.add(reader.field(map.state,!map.stateWord));
            }
            check(stopped);r.complete=true;
        }catch(InterruptedProbe e){r.interrupted=true;r.detail=e.getMessage();}
        catch(IOException e){
            r.interrupted=stopped.getAsBoolean();
            r.detail=e.getMessage()==null?"Échange non confirmé":e.getMessage();
            if(!r.attempted)r.linkFault=true;
        }finally{
            if(r.attempted){
                try{r.normalConfirmed=transport.restore(echo);}
                catch(IOException e){r.normalConfirmed=false;}
            }
        }
        return r;
    }
}
