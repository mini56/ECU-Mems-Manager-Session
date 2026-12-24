package fr.ecumems.manager.core;

import java.io.Closeable;
import java.io.IOException;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;

/** Independent Lucas 5AS normal diagnostic status reader. */
public final class Lucas5AsSession implements Closeable {
    private final SerialLink link;
    private final Wire wire;
    private final BooleanSupplier cancelled;
    private boolean ready,closed;
    private Lucas5AsOutput pendingRelease;
    private Lucas5AsStatusSample lastStatus;
    private final Lucas5AsLearningCycle learning=new Lucas5AsLearningCycle();
    private final Lucas5AsLockCycle lock=new Lucas5AsLockCycle();
    public Lucas5AsSession(SerialLink link,BooleanSupplier cancelled,Consumer<String> trace){
        this.link=link;this.cancelled=cancelled;wire=new Wire(link,cancelled,trace);
    }
    public static boolean slowBitHigh(int i){
        if(i==0)return false;if(i==9)return true;
        if(i<1||i>8)throw new IllegalArgumentException("bit");
        return ((0x1c>>(i-1))&1)!=0;
    }
    /** The length includes itself. Strip only explicitly documented lead-in. */
    public static byte[] extractStatus(byte[] rx,boolean ended){
        int i=0;while(i<rx.length&&Hex.u(rx[i])==0)i++;
        if(i<rx.length&&Hex.u(rx[i])==0x83){
            int next=i+1;
            while(next<rx.length&&(Hex.u(rx[next])==0||Hex.u(rx[next])==0x83))next++;
            boolean longCandidate=rx.length-i>=131||(next<rx.length&&Hex.u(rx[next])>=128);
            if(longCandidate){
                if(!ended)return null;
                int match=-1;
                for(int j=i;j<rx.length;j++){
                    int n=Hex.u(rx[j]);
                    if(n>=2&&rx.length-j==n){if(match>=0)return null;match=j;}
                    if(n!=0&&n!=0x83)break;
                }
                return match<0?null:Arrays.copyOfRange(rx,match,rx.length);
            }
        }
        while(i<rx.length&&(Hex.u(rx[i])==0||Hex.u(rx[i])==0x83))i++;
        if(i>=rx.length)return null;
        int n=Hex.u(rx[i]);
        if(n<2||rx.length-i<n)return null;
        return Arrays.copyOfRange(rx,i,i+n);
    }
    public static String describe(byte[] packet){
        if(packet.length<2||Hex.u(packet[0])!=packet.length)throw new IllegalArgumentException("Invalid 5AS status");
        StringBuilder out=new StringBuilder();
        if(packet.length>35){
            int end=35;while(end<Math.min(49,packet.length)&&Hex.u(packet[end])>=32&&Hex.u(packet[end])<=126)end++;
            if(end>35)out.append("Modèle : ").append(new String(packet,35,end-35,StandardCharsets.US_ASCII)).append('\n');
        }
        if(packet.length>22)out.append("Série (ordre reçu) : ").append(Hex.of(Arrays.copyOfRange(packet,20,23))).append('\n');
        int[] offsets={1,6,9,11};String[] labels={"Capot — niveau bit 7","Contact — niveau bit 7","Portes — niveau bit 7","Coffre possible — niveau bit 7"};
        for(int j=0;j<offsets.length;j++)if(offsets[j]<packet.length)
            out.append(labels[j]).append(" : ").append((Hex.u(packet[offsets[j]])&128)!=0?"haut":"bas").append('\n');
        for(int i=16;i<=19&&i<packet.length;i++)out.append("Télécommande ").append(i-15).append(" — compteur instantané brut : ").append(Hex.u(packet[i])).append('\n');
        out.append(Lucas5AsInputs.describe(packet)).append('\n');
        out.append("83 : ").append(Hex.of(packet));
        return out.toString();
    }
    public String connect()throws IOException{
        if(closed||ready)throw new IllegalStateException("Session 5AS déjà utilisée");
        link.configure(9600,SerialLink.Parity.NONE);link.setBreak(false);wire.discardInput();wire.pause(300);
        long start=Wire.now();
        try{for(int i=0;i<10;i++){wire.check();link.setBreak(!slowBitHigh(i));wire.waitUntil(start+(i+1)*200L);}}
        finally{link.setBreak(false);}
        byte[] wake=Hex.bytes(0x55,0x83,0x76);int pos=0;long deadline=Wire.now()+2200;
        while(pos<wake.length){int b=wire.next(deadline);pos=b==Hex.u(wake[pos])?pos+1:b==Hex.u(wake[0])?1:0;}
        lastStatus=new Lucas5AsStatusSample(status(),System.currentTimeMillis());
        ready=true;return lastStatus.describe();
    }
    private byte[] status()throws IOException{
        wire.discardInput();wire.send(Hex.bytes(0x83));
        long deadline=Wire.now()+2000;byte[] rx=new byte[0];
        while(true){
            try{
                int value=wire.next(deadline);
                if(rx.length>=257)throw new IOException("Trame 5AS trop longue");
                rx=Arrays.copyOf(rx,rx.length+1);rx[rx.length-1]=(byte)value;
                byte[] packet=extractStatus(rx,false);if(packet!=null)return packet;
            }catch(SocketTimeoutException e){
                byte[] packet=extractStatus(rx,true);
                if(packet!=null)return packet;
                throw e;
            }
        }
    }
    public Lucas5AsStatusSample lastStatus(){return lastStatus;}
    public Lucas5AsStatusSample readStatusSample()throws IOException{
        if(!ready||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive())throw new IOException("5AS non connecté");
        lastStatus=new Lucas5AsStatusSample(status(),System.currentTimeMillis());return lastStatus;
    }
    public String readStatus()throws IOException{return readStatusSample().describe();}
    public static final class ConfigurationResult {
        public final Lucas5AsConfiguration configuration;
        public final String normalStatus,message;
        ConfigurationResult(Lucas5AsConfiguration configuration,String normalStatus,String message){
            this.configuration=configuration;this.normalStatus=normalStatus;this.message=message;
        }
    }
    /** Serial worker only. No status requests during configuration; publish only after normal recovery. */
    public ConfigurationResult readConfiguration()throws IOException{
        if(!ready||closed||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive())throw new IOException("5AS non connecté ou sortie en cours");
        ready=false;lastStatus=null;Lucas5AsConfiguration candidate=null;String problem=null;
        wire.send(Hex.bytes(0xf6)); // termination transmission is not an acknowledgement
        link.suspendForRestart();link.resumeAfterRestart();
        try{
            Lucas5AsConfigTransport config=new Lucas5AsConfigTransport(link,cancelled);
            config.enter();candidate=Lucas5AsConfiguration.readVerified(config::read);
        }catch(IOException e){problem=e.getMessage();}
        // There is no established configuration exit command. Reopen the same USB port.
        wire.check();link.suspendForRestart();link.resumeAfterRestart();
        final String restored;
        try{restored=connect();}
        catch(IOException e){throw new IOException("Session normale 5AS non récupérée ; reconnexion nécessaire",e);}
        if(candidate==null)return new ConfigurationResult(null,restored,"Lecture non confirmée : "+problem+" ; session normale rétablie.");
        return new ConfigurationResult(candidate,restored,candidate.describe()+"\nSession normale rétablie.");
    }
    public static final class ApplyConfigurationResult{
        public final Lucas5AsNamedSettings.Result result;
        public final Lucas5AsNamedSettings confirmed;
        public final String normalStatus;
        ApplyConfigurationResult(Lucas5AsNamedSettings.Result result,Lucas5AsNamedSettings confirmed,String normalStatus){
            this.result=result;this.confirmed=confirmed;this.normalStatus=normalStatus;
        }
    }
    /** Explicit named settings only, exclusive configuration transaction and normal-mode recovery. */
    public ApplyConfigurationResult applyConfiguration(Lucas5AsNamedSettings expected,Lucas5AsNamedSettings target)throws IOException{
        if(!ready||closed||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive()||expected==null||target==null)throw new IOException("Application configuration 5AS indisponible");
        ready=false;lastStatus=null;wire.send(Hex.bytes(0xf6));link.suspendForRestart();link.resumeAfterRestart();
        Lucas5AsNamedSettings.Result result=new Lucas5AsNamedSettings.Result(Lucas5AsNamedSettings.State.UNAVAILABLE,false);
        try{
            Lucas5AsConfigTransport config=new Lucas5AsConfigTransport(link,cancelled);config.enter();
            result=Lucas5AsNamedSettings.apply(expected,target,config::read,config::writeNamed);
        }catch(IOException e){/* No write was attempted before verified entry. Recovery still required. */}
        final String restored;
        try{wire.check();link.suspendForRestart();link.resumeAfterRestart();restored=connect();}
        catch(IOException e){throw new IOException("Retour normal 5AS non confirmé"+(result.writeAttempted?" après tentative d’écriture":"")+" ; reconnecter et relire, sans nouvelle écriture automatique",e);}
        return new ApplyConfigurationResult(result,result.confirmed()?target:null,restored);
    }
    /** Exclusive pulse, 900 ms nominal as in PC; STOP is attempted even after a failed START. */
    public String pulseOutput(Lucas5AsOutput output,BooleanSupplier stopRequested)throws IOException{
        if(!ready||closed||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive()||output==null)throw new IOException("Test 5AS indisponible");
        wire.check();if(stopRequested.getAsBoolean())return "Test annulé avant émission.";
        wire.discardInput();wire.check();if(stopRequested.getAsBoolean())return "Test annulé avant émission.";
        pendingRelease=output;boolean complete=false;
        try{
            wire.send(output.start());
            long end=Wire.now()+900;
            while(Wire.now()<end&&!stopRequested.getAsBoolean())wire.waitUntil(Math.min(end,Wire.now()+20));
            complete=!stopRequested.getAsBoolean();
        }finally{
            releaseOutput();
        }
        wire.check();
        return output+" : "+(complete?"impulsion terminée":"arrêt demandé")
            +" ; START et STOP transmis, pas d’acquittement établi. Observer physiquement la sortie.";
    }
    public Lucas5AsLockCycle.Output activeLockOutput(){return lock.possiblyActive();}
    /** START/STOP are transmission-only. The worker must suspend ordinary 83 polling. */
    public boolean startLockOutput(Lucas5AsLockCycle.Output output,BooleanSupplier stopRequested)throws IOException{
        if(!ready||closed||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive()||output==null)
            throw new IOException("Essai de verrouillage indisponible");
        wire.check();if(stopRequested.getAsBoolean())return false;
        wire.discardInput();wire.check();if(stopRequested.getAsBoolean())return false;
        lastStatus=null;
        boolean sent=lock.begin(output,cmd->wire.send(Hex.bytes(cmd)));
        if(!sent||cancelled.getAsBoolean()||stopRequested.getAsBoolean()){
            if(lock.possiblyActive()!=null)stopLockOutput();
            return false;
        }
        return true;
    }
    /** STOP remains available after uncertain START or STOP, and on closure. */
    public boolean stopLockOutput(){
        if(closed)return false;
        return lock.finish(cmd->wire.withCleanup(()->{wire.send(Hex.bytes(cmd));return null;}));
    }
    public boolean learningPossiblyActive(){return learning.possiblyActive();}
    /** Must be initiated only by an explicitly confirmed service action. */
    public boolean startLearning()throws IOException{
        if(!ready||closed||pendingRelease!=null||lock.possiblyActive()!=null||learning.possiblyActive())throw new IOException("Apprentissage 5AS indisponible");
        wire.check();wire.discardInput();wire.check();lastStatus=null;
        return learning.begin(command->wire.send(Hex.bytes(command)));
    }
    /** STOP must remain possible after cancellation or an uncertain START. */
    public boolean finishLearning(){
        if(closed||!learning.possiblyActive())return false;
        return learning.finish(command->wire.withCleanup(()->{wire.send(Hex.bytes(command));return null;}));
    }
    private void releaseOutput()throws IOException{
        if(pendingRelease==null)return;
        try{wire.withCleanup(()->{wire.send(pendingRelease.stop());return null;});pendingRelease=null;}
        catch(IOException e){throw new IOException("STOP 5AS non confirmé ; vérifier la sortie et interrompre l’alimentation si nécessaire selon la procédure atelier",e);}
    }
    @Override public void close()throws IOException{
        if(closed)return;ready=false;lastStatus=null;
        try{
            if(lock.possiblyActive()!=null&&!stopLockOutput())throw new IOException("STOP verrouillage 5AS non transmis ; sécuriser physiquement la sortie");
        }finally{
            try{releaseOutput();}finally{
                try{if(learning.possiblyActive()&&!finishLearning())throw new IOException("Sortie d’apprentissage 5AS non confirmée");}
                finally{closed=true;try{link.setBreak(false);}finally{link.close();}}
            }
        }
    }
}
