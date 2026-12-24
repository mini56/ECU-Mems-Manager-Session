package fr.ecumems.manager.core;

import java.io.Closeable;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;

/** 9600 8N1 ROSCO with optional ISO9141 5-baud wake-up, based on the desktop protocol.
 * No firmware allowlist. A port open is not an ECU connection.
 * All access must be serialized by the caller, including close.
 */
public final class RoscoSession implements Closeable {
    private final SerialLink link;
    private final Wire wire;
    private final Consumer<String> trace;
    private final boolean mems19;
    private boolean localEcho, connected, closed;
    private byte[] identity;
    private boolean haveSample,identityAttempted;
    private String firmwareName="",rapidPhase1Firmware="";

    public RoscoSession(SerialLink link, boolean mems19, BooleanSupplier cancelled, Consumer<String> trace) {
        this.link=link; this.mems19=mems19; this.trace=trace;
        this.wire=new Wire(link,cancelled,trace);
    }
    public static boolean slowBitHigh(int i) {
        if(i==0)return false;
        if(i==9)return true;
        if(i<1||i>8)throw new IllegalArgumentException("bit");
        return ((0x16>>(i-1))&1)!=0;
    }
    public static int quietMs(long elapsedSinceClose) {
        return elapsedSinceClose<0||elapsedSinceClose>=5200?2000:Math.max(2000,5200-(int)elapsedSinceClose);
    }
    public static int complement(int key) { return (~key)&255; }
    public byte[] connect(long elapsedSinceClose) throws IOException {
        if(closed||connected)throw new IllegalStateException("Session déjà utilisée");
        link.configure(9600,SerialLink.Parity.NONE);
        if(mems19)wake(quietMs(elapsedSinceClose));
        else wire.pause(200);
        command(0xCA);
        command(0x75);
        command(0xF4);
        wire.expect(0,Wire.now()+800,"Acquittement F4");
        command(0xD0);
        identity=wire.exact(4,1200);
        connected=true;
        trace.accept("IDENTITE "+Hex.of(identity));
        return identity.clone();
    }
    private void wake(int quiet) throws IOException {
        link.setBreak(false);
        wire.pause(quiet);
        trace.accept("TX-5BAUD 16");
        long start=Wire.now();
        try {
            for(int i=0;i<10;i++) {
                wire.check();
                link.setBreak(!slowBitHigh(i));
                wire.waitUntil(start+(i+1)*200L);
            }
        } finally { link.setBreak(false); }
        long deadline=Wire.now()+2000;
        while(wire.next(deadline)!=0x55) { /* search the sync byte in observed traffic */ }
        int key1=wire.next(deadline),key2=wire.next(deadline);
        trace.accept("ISO9141 KEYS "+Hex.of(Hex.bytes(0x55,key1,key2)));
        int ack=complement(key2);
        wire.pause(50);
        wire.send(Hex.bytes(ack));
        deadline=Wire.now()+1600;
        boolean echoed=false;
        while(true) {
            int value=wire.next(deadline);
            // If ack itself equals E9, an isolated E9 is ambiguous. Require
            // an independent ECU confirmation rather than connect on TX echo.
            if(value==ack&&!echoed) { echoed=true; continue; }
            if(value==0xE9) {localEcho=echoed;break;}
        }
        trace.accept("ISO9141 OK ECHO="+localEcho);
    }
    private void command(int value) throws IOException {
        wire.send(Hex.bytes(value));
        long deadline=Wire.now()+1000;
        if(localEcho)wire.expect(value,deadline,"Écho du câble");
        wire.expect(value,deadline,"Écho ECU");
    }
    private byte[] frame(int command) throws IOException {
        if(!connected)throw new IOException("ECU non connecté");
        command(command);
        int n=wire.next(Wire.now()+1000);
        if(n==0)throw new IOException("Longueur ROSCO nulle");
        byte[] result=new byte[n];result[0]=(byte)n;
        byte[] body=wire.exact(n-1,1200);
        System.arraycopy(body,0,result,1,body.length);
        return result;
    }
    private byte[] frameWithin(int cmd,long deadline)throws IOException{
        if(!connected)throw new IOException("ECU non connecté");
        wire.sendWithin(Hex.bytes(cmd),deadline);
        if(localEcho)wire.expect(cmd,deadline,"Écho du câble");
        wire.expect(cmd,deadline,"Écho ECU");
        int count=wire.next(deadline);
        if(count==0)throw new IOException("Longueur ROSCO nulle");
        byte[] raw=new byte[count];raw[0]=(byte)count;
        for(int i=1;i<count;i++)raw[i]=(byte)wire.next(deadline);
        return raw;
    }
    public String firmwareName(){return firmwareName;}
    private void readOptionalFirmware()throws IOException{
        identityAttempted=true;
        wire.send(Hex.bytes(0xd1));
        Wire.Burst reply=wire.capture(350,750,2048);
        if(!reply.quiet){
            // A continuous or delayed response has no safe next-TX boundary.
            // Drain the tail with a second bounded observation. Do not treat
            // a truncated capture as an identification, even if it matches D0.
            Wire.Burst tail=wire.capture(350,750,2048);
            trace.accept("D1 NON QUALIFIE : limite de réception");
            if(!tail.quiet)throw new IOException("Ligne ROSCO occupée après D1");
            return;
        }
        if(!reply.overflow)firmwareName=RoscoIdentity.firmware(identity,reply.bytes,localEcho);
        trace.accept(firmwareName.isEmpty()?"D1 non disponible ou non confirmé":"D1 FIRMW="+firmwareName);
    }
    public RoscoSample readSample() throws IOException {
        if(haveSample&&!identityAttempted)readOptionalFirmware();
        return readPair();
    }
    /** Explicit normal-session CC, same transport as the diagnostic read.
     * The additional byte confirms receipt only; it is not proof of clearing.
     * A failed exchange is not repeated and must be treated as uncertain.
     */
    public int clearFaults()throws IOException{
        if(!connected||!haveSample||closed)throw new IOException("Session diagnostic non établie");
        trace.accept("CLEAR CC demandé");
        command(0xCC);
        int receipt=wire.next(Wire.now()+1000);
        trace.accept("CLEAR CC REPLY "+Hex.of(Hex.bytes(receipt)));
        return receipt;
    }
    private int workshopByte(int cmd)throws IOException{
        if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
        command(cmd);
        int answer=wire.next(Wire.now()+1000);
        trace.accept("ATELIER "+Hex.of(Hex.bytes(cmd,answer)));
        return answer;
    }
    // A canceled command can have left delayed bytes on the line. Observe
    // a bounded quiet interval before this one attempt at global release.
    private boolean releaseWorkshop()throws IOException{
        return wire.withCleanup(()->{
            Wire.Burst tail=wire.capture(60,350,512);
            int response=workshopByte(0xf4);
            boolean confirmed=tail.quiet&&!tail.overflow&&response==0;
            trace.accept(confirmed?"ATELIER F4 LIBERATION CONFIRMEE":"ATELIER F4 LIBERATION NON CONFIRMEE");
            return confirmed;
        });
    }
    /** Single 0F or 81 exchange, 700 ms total, no retry and no F4. */
    public RoscoAdjustment.Result adjust(RoscoWorkshop.Action action,RoscoSample before,BooleanSupplier stopped){
        return RoscoAdjustment.run(action,before,new RoscoAdjustment.Transport(){
            @Override public boolean stationary()throws IOException{
                long start=Wire.now();byte[] raw=frameWithin(0x80,start+RoscoWorkshop.MAX_SAMPLE_MS);
                return RoscoWorkshop.Safety.from80(raw,Wire.now()-start).stationary;
            }
            @Override public int command(RoscoWorkshop.Action selected)throws IOException{
                if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
                int cmd=selected.on;long deadline=Wire.now()+700;
                wire.sendWithin(Hex.bytes(cmd),deadline);
                if(localEcho)wire.expect(cmd,deadline,"Écho du câble");
                wire.expect(cmd,deadline,"Écho ECU");
                int answer=wire.next(deadline);
                trace.accept("ADAPTATIONS "+Hex.of(Hex.bytes(cmd,answer)));
                return answer;
            }
            @Override public RoscoSample readback()throws IOException{return readPair();}
        },stopped);
    }
    /** Separate maintenance transaction: no timed force, F4 or save. */
    public RoscoHotAdjustment.Result hotAdjustment(RoscoWorkshop.Action action,BooleanSupplier stopped){
        return RoscoHotAdjustment.run(action,new RoscoHotAdjustment.Transport(){
            @Override public RoscoHotAdjustment.Sample read(long deadline)throws IOException{
                if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
                return RoscoHotAdjustment.Sample.fromFrame(frameWithin(0x80,Math.min(deadline,Wire.now()+RoscoWorkshop.MAX_SAMPLE_MS)));
            }
            @Override public int command(int cmd,long deadline)throws IOException{
                long until=Math.min(deadline,Wire.now()+1000);
                wire.sendWithin(Hex.bytes(cmd),until);
                if(localEcho)wire.expect(cmd,until,"Écho du câble");
                wire.expect(cmd,until,"Écho ECU");
                int response=wire.next(until);
                trace.accept("HOTDBPOS "+Hex.of(Hex.bytes(cmd,response)));
                return response;
            }
        },stopped,Wire::now);
    }
    public RoscoSingleCorrection.Result singleCorrection(RoscoWorkshop.Action action,BooleanSupplier stopped){
        return RoscoSingleCorrection.run(action,new RoscoSingleCorrection.Transport(){
            @Override public RoscoSingleCorrection.Sample read(long deadline)throws IOException{
                long start=Wire.now();byte[] a=frameWithin(0x80,Math.min(deadline,start+RoscoWorkshop.MAX_SAMPLE_MS));
                byte[] b=frameWithin(0x7d,Math.min(deadline,Wire.now()+RoscoWorkshop.MAX_SAMPLE_MS));
                return RoscoSingleCorrection.Sample.from(action,a,b,Wire.now()-start);
            }
            @Override public int command(int cmd,long deadline)throws IOException{
                long until=Math.min(deadline,Wire.now()+1000);
                wire.sendWithin(Hex.bytes(cmd),until);
                if(localEcho)wire.expect(cmd,until,"Écho du câble");
                wire.expect(cmd,until,"Écho ECU");int response=wire.next(until);
                trace.accept("CORRECTION "+Hex.of(Hex.bytes(cmd,response)));return response;
            }
        },stopped,Wire::now);
    }
    /** A single reversible correction exercise. No write on closure. */
    public RoscoTrimExercise.Result trimExercise(BooleanSupplier stopped,BooleanSupplier sessionActive){
        return RoscoTrimExercise.run(new RoscoTrimExercise.Transport(){
            @Override public RoscoTrimExercise.Sample read(long deadline)throws IOException{
                long start=Wire.now();
                byte[] a=frameWithin(0x80,Math.min(deadline,start+RoscoWorkshop.MAX_SAMPLE_MS));
                long elapsed=Wire.now()-start;
                byte[] b=frameWithin(0x7d,Math.min(deadline,Wire.now()+RoscoWorkshop.MAX_SAMPLE_MS));
                // The stationary evidence must still be fresh at the end of both frames.
                return RoscoTrimExercise.Sample.fromFrames(a,b,Math.max(elapsed,Wire.now()-start));
            }
            @Override public int command(int cmd,long deadline)throws IOException{
                long until=Math.min(deadline,Wire.now()+1000);
                wire.sendWithin(Hex.bytes(cmd),until);
                if(localEcho)wire.expect(cmd,until,"Écho du câble");
                wire.expect(cmd,until,"Écho ECU");
                int response=wire.next(until);trace.accept("DAVP0002 "+Hex.of(Hex.bytes(cmd,response)));return response;
            }
        },stopped,()->connected&&!closed&&sessionActive.getAsBoolean(),Wire::now);
    }
    public RoscoRestart.Result restartEcu(BooleanSupplier stopped){
        return RoscoRestart.run(new RoscoRestart.Transport(){
            @Override public RoscoWorkshop.Safety read()throws IOException{
                long start=Wire.now();byte[] raw=frameWithin(0x80,start+RoscoWorkshop.MAX_SAMPLE_MS);
                return RoscoWorkshop.Safety.from80(raw,Wire.now()-start);
            }
            @Override public int restart(long deadline)throws IOException{
                wire.sendWithin(Hex.bytes(0xfa),deadline);
                if(localEcho)wire.expect(0xfa,deadline,"Écho du câble");
                wire.expect(0xfa,deadline,"Écho ECU");int response=wire.next(deadline);
                trace.accept("RESETFA "+Hex.of(Hex.bytes(response)));return response;
            }
        },stopped,Wire::now);
    }
    public RoscoTemperatureRecurrence.Result temperatureRecurrence(BooleanSupplier stopped){
        return RoscoTemperatureRecurrence.run(new RoscoTemperatureRecurrence.Transport(){
            @Override public byte[] read(boolean baseline,long deadline)throws IOException{
                long start=Wire.now();long until=Math.min(deadline,start+RoscoWorkshop.MAX_SAMPLE_MS);
                byte[] a=frameWithin(0x80,until);
                if(baseline){
                    byte[] b=frameWithin(0x7d,until);
                    trace.accept("DAVP0011 BEFORE 80 "+Hex.of(a)+" / 7D "+Hex.of(b));
                }else trace.accept("DAVP0011 AFTER 80 "+Hex.of(a));
                return a;
            }
            @Override public int clear(long deadline)throws IOException{
                long until=Math.min(deadline,Wire.now()+1000);
                wire.sendWithin(Hex.bytes(0xcc),until);
                if(localEcho)wire.expect(0xcc,until,"Écho du câble");
                wire.expect(0xcc,until,"Écho ECU");
                int response=wire.next(until);trace.accept("DAVP0011 CC "+Hex.of(Hex.bytes(response)));return response;
            }
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
        },stopped,Wire::now);
    }
    public boolean releaseAllActuators()throws IOException{
        if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
        return releaseWorkshop();
    }
    public RoscoWorkshop.PulseResult testPulse(RoscoWorkshop.Action action,BooleanSupplier stopped){
        return RoscoWorkshop.pulse(action,new RoscoWorkshop.PulseTransport(){
            @Override public RoscoWorkshop.Safety sample()throws IOException{
                long start=Wire.now();byte[] raw=frameWithin(0x80,start+RoscoWorkshop.MAX_SAMPLE_MS);
                return RoscoWorkshop.Safety.from80(raw,Wire.now()-start);
            }
            @Override public int impulse(RoscoWorkshop.Action selected)throws IOException{return workshopByte(selected.on);}
            @Override public boolean release()throws IOException{return releaseWorkshop();}
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
        },stopped,Wire::now);
    }
    public RoscoWorkshop.InstrumentResult testInstrument(RoscoWorkshop.Action action,BooleanSupplier stopped){
        return RoscoWorkshop.instrument(action,mems19,new RoscoWorkshop.InstrumentTransport(){
            @Override public boolean safe(long budgetMs)throws IOException{
                long start=Wire.now(),deadline=start+budgetMs;byte[] a=frameWithin(0x80,deadline),b=frameWithin(0x7d,deadline);
                boolean na=RoscoProfile.select(mems19,firmwareName,identity)!=null;
                return RoscoWorkshop.instrumentSafe(a,b,Wire.now()-start,mems19,na);
            }
            @Override public int start(RoscoWorkshop.Action selected)throws IOException{return workshopByte(selected.on);}
            @Override public boolean release()throws IOException{return releaseWorkshop();}
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
        },stopped,Wire::now);
    }
    /** Existing PC read-only D2 observation, no programming or protection command. */
    public RoscoSignalObservation.Result observe5asSignal(BooleanSupplier stopped){
        boolean attempted=false,pending=false;
        try{
            if(!connected||closed||!haveSample||stopped.getAsBoolean())return new RoscoSignalObservation.Result("Non effectué",false,false,-1);
            long start=Wire.now();byte[] raw=frameWithin(0x80,start+1200);
            if(!RoscoWorkshop.Safety.from80(raw,Wire.now()-start).stationary)
                return new RoscoSignalObservation.Result("Moteur arrêté non confirmé",false,false,-1);
            if(stopped.getAsBoolean())return new RoscoSignalObservation.Result("Interrompu",false,false,-1);
            Wire.Burst before=wire.capture(60,150,512);
            if(!before.quiet||before.overflow||before.bytes.length!=0)
                return new RoscoSignalObservation.Result("Ligne non résolue",true,false,-1);
            long deadline=Wire.now()+5000;
            while(!stopped.getAsBoolean()&&deadline-Wire.now()>=500){
                attempted=true;wire.sendWithin(Hex.bytes(0xd2),Math.min(deadline,Wire.now()+250));
                int remaining=(int)Math.min(750,deadline-Wire.now());
                if(remaining<350)break;
                Wire.Burst reply=wire.capture(350,remaining,512);
                if(stopped.getAsBoolean())return new RoscoSignalObservation.Result("Interrompu",true,pending,-1);
                RoscoSignalObservation.Receipt decoded=RoscoSignalObservation.decode(reply.bytes,localEcho,reply.quiet&&!reply.overflow);
                if(decoded.kind==RoscoSignalObservation.Kind.PENDING){pending=true;continue;}
                return new RoscoSignalObservation.Result(decoded.kind.label,true,pending,decoded.code);
            }
            return new RoscoSignalObservation.Result(stopped.getAsBoolean()?"Interrompu":"Délai atteint",attempted,pending,-1);
        }catch(IOException|RuntimeException e){
            return new RoscoSignalObservation.Result(stopped.getAsBoolean()?"Interrompu":"Communication non confirmée",true,pending,-1);
        }
    }
    public RoscoWorkshop.OutputResult testOutput(RoscoWorkshop.Action action,BooleanSupplier stopped){
        return RoscoWorkshop.output(action,new RoscoWorkshop.OutputTransport(){
            @Override public RoscoWorkshop.Safety sample()throws IOException{
                long start=Wire.now();byte[] raw=frame(0x80);
                return RoscoWorkshop.Safety.from80(raw,Wire.now()-start);
            }
            @Override public int on(RoscoWorkshop.Action selected)throws IOException{return workshopByte(selected.on);}
            @Override public int off(RoscoWorkshop.Action selected)throws IOException{
                return wire.withCleanup(()->{
                    Wire.Burst tail=wire.capture(60,350,512);
                    int answer=workshopByte(selected.off);
                    return tail.quiet&&!tail.overflow?answer:-1;
                });
            }
            @Override public boolean release()throws IOException{return releaseWorkshop();}
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
        },stopped,Wire::now);
    }
    public RoscoIacMove.Result moveIac(RoscoWorkshop.Action action,int target,BooleanSupplier stopped){
        return RoscoIacMove.run(action,target,stepperTransport(),stopped,Wire::now);
    }
    public RoscoWorkshop.StepperResult testStepper(BooleanSupplier stopped){
        return RoscoWorkshop.stepper(stepperTransport(),stopped,Wire::now);
    }
    private RoscoWorkshop.StepperTransport stepperTransport(){
        return new RoscoWorkshop.StepperTransport(){
            @Override public int position()throws IOException{return workshopByte(0xfb);}
            @Override public RoscoWorkshop.Safety sample()throws IOException{
                long start=Wire.now();byte[] raw=frame(0x80);
                return RoscoWorkshop.Safety.from80(raw,Wire.now()-start);
            }
            @Override public void step(boolean opening)throws IOException{workshopByte(opening?0xfd:0xfe);}
            @Override public boolean release()throws IOException{return releaseWorkshop();}
        };
    }
    /** One bounded Mode 4 reading, on the same exclusive serial owner. */
    public RoscoMode4Probe.Result probeMode4(BooleanSupplier stopped)throws IOException{
        if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
        rapidPhase1Firmware="";
        RoscoMode4Probe.Result result=RoscoMode4Probe.run(mems19,firmwareName,localEcho,mode4Transport(),stopped);
        trace.accept(result.description());
        if(result.uncertain())connected=false;
        return result;
    }
    /** Continuous injection capture, manually stopped; no unrelated polling. */
    public RoscoMode4Live.Result liveMode4(BooleanSupplier stopped,Consumer<RoscoMode4Probe.Reading> onRaw,Consumer<RoscoMode4Live.Sample> onSample)throws IOException{
        if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
        rapidPhase1Firmware="";
        RoscoMode4Live.Result result=RoscoMode4Live.run(mems19,firmwareName,localEcho,mode4Transport(),stopped,Wire::now,onRaw,onSample);
        trace.accept(result.description());
        if(result.uncertain())connected=false;
        return result;
    }
    /** Two explicit phases, bound to the exact D1 and this serial session. */
    public RoscoRapidInjection.Result rapidInjection(boolean phase2,BooleanSupplier stopped)throws IOException{
        if(!connected||closed||!haveSample)throw new IOException("Session diagnostic non établie");
        boolean eligible=!rapidPhase1Firmware.isEmpty()&&rapidPhase1Firmware.equals(firmwareName);
        rapidPhase1Firmware=""; // one use, even on a failed or canceled phase 2
        RoscoRapidInjection.Result result=RoscoRapidInjection.run(phase2,eligible,mems19,firmwareName,localEcho,mode4Transport(),stopped,Wire::now);
        if(result.phase1Ready)rapidPhase1Firmware=firmwareName;
        if(result.uncertain())connected=false;
        trace.accept(result.describe());
        return result;
    }
    public void invalidateRapidPhase(){rapidPhase1Firmware="";}
    private RoscoRapidInjection.Transport mode4Transport(){
        return new RoscoRapidInjection.Transport(){
            @Override public byte[] exchange(int cmd)throws IOException{return mode4Exchange(cmd);}
            @Override public boolean identityMatch()throws IOException{
                wire.sendWithin(Hex.bytes(0xd1),Wire.now()+400);
                Wire.Burst reply=wire.capture(350,900,2048);
                if(!reply.quiet||reply.overflow)throw new IOException("D1 de contrôle non délimité");
                if(reply.bytes.length<1||Hex.u(reply.bytes[0])!=0xd1||
                    (localEcho&&(reply.bytes.length<2||Hex.u(reply.bytes[1])!=0xd1)))return false;
                return !firmwareName.isEmpty()&&firmwareName.equals(RoscoIdentity.firmware(identity,reply.bytes,localEcho));
            }
            @Override public byte[] fastWord(int cmd,int exactLength)throws IOException{
                if(wire.bufferedInput())throw new IOException("Octets résiduels avant lecture rapide");
                long deadline=Wire.now()+120;
                wire.sendWithin(Hex.bytes(cmd),deadline);
                long remaining=deadline-Wire.now();if(remaining<=0)throw new IOException("Délai RAM rapide épuisé");
                byte[] result=wire.exact(exactLength,(int)remaining);
                if(wire.bufferedInput())throw new IOException("Octets supplémentaires après mot RAM");
                return result;
            }
            @Override public Integer normalRpm()throws IOException{
                long start=Wire.now();byte[] raw=frameWithin(0x80,start+RoscoWorkshop.MAX_SAMPLE_MS);
                if(raw.length<3||Hex.u(raw[0])!=raw.length||Wire.now()-start>RoscoWorkshop.MAX_SAMPLE_MS)return null;
                // ROSCO 80 engine speed word is big endian; Mode 4 RAM words
                // use little endian and are decoded separately.
                return (Hex.u(raw[1])<<8)|Hex.u(raw[2]);
            }
            @Override public boolean stationary()throws IOException{
                Integer rpm=normalRpm();return rpm!=null&&rpm==0;
            }
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
            @Override public boolean restore(boolean echo)throws IOException{
                return wire.withCleanup(()->{
                    Wire.Burst tail=wire.capture(120,600,512);
                    if(!tail.quiet||tail.overflow)return false;
                    byte[] mode=mode4Exchange(0xf0);
                    if(RoscoMode4Probe.mode(mode,0x50,echo))return true;
                    if(RoscoMode4Probe.mode(mode,0x1e,echo)){
                        mode4Exchange(0xf5);
                        if(!RoscoMode4Probe.mode(mode4Exchange(0xf0),0x14,echo))return false;
                    }else if(!RoscoMode4Probe.mode(mode,0x14,echo))return false;
                    mode4Exchange(0xf4);
                    return RoscoMode4Probe.mode(mode4Exchange(0xf0),0x50,echo);
                });
            }
        };
    }
    private byte[] mode4Exchange(int cmd)throws IOException{
        wire.sendWithin(Hex.bytes(cmd),Wire.now()+400);
        // Mode changes on the desktop permit up to 900 ms for a first byte.
        // On Android, USB scheduling can vary: qualify the complete burst,
        // never infer cable echo or accept a prefix as a complete reply.
        int first;
        try{first=wire.next(Wire.now()+900);}
        catch(java.net.SocketTimeoutException absent){return new byte[0];}
        Wire.Burst tail=wire.capture(65,400,63);
        if(!tail.quiet||tail.overflow)throw new IOException("Réception Mode 4 non délimitée");
        byte[] response=new byte[1+tail.bytes.length];response[0]=(byte)first;
        System.arraycopy(tail.bytes,0,response,1,tail.bytes.length);
        return response;
    }
    /** Distinct ordinary readback, without optional D1 or another CC. */
    public RoscoSample readAfterClear()throws IOException{return readPair();}
    private RoscoSample readPair() throws IOException {
        byte[] a=frame(0x80);
        try {
            byte[] b=frame(0x7D);
            RoscoSample sample=new RoscoSample(a,b,mems19,System.currentTimeMillis(),firmwareName,identity);
            haveSample=true;
            return sample;
        } catch(IOException e) {
            // A failed second exchange may leave the wire out of sync.
            // Retain the fully received packet; caller must close the link.
            throw new PartialReadException(new RoscoSample(a,null,mems19,System.currentTimeMillis(),firmwareName,identity),e);
        }
    }
    public static final class PartialReadException extends IOException {
        public final RoscoSample sample;
        PartialReadException(RoscoSample sample, IOException cause){super(cause.getMessage(),cause);this.sample=sample;}
    }
    @Override public void close() throws IOException {
        if(closed)return;
        closed=true;connected=false;
        // Never send an actuation or write command implicitly on closing.
        try { if(mems19)link.setBreak(false); } finally {link.close();}
    }
}
