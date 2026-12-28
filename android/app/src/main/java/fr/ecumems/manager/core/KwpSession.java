package fr.ecumems.manager.core;

import java.io.Closeable;
import java.io.IOException;
import java.net.SocketTimeoutException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;

/** Initial mobile read path for the existing 2J and 3 protocols.
 * Bounded, serial transactions; a missing optional reply is not a firmware restriction.
 */
public final class KwpSession implements Closeable {
    private final SerialLink link;
    private final Wire wire;
    private final Consumer<String> trace;
    private final boolean mems3;
    private final BooleanSupplier cancelled;
    private BooleanSupplier restartStop=()->false;
    private boolean ready,closed,identityAttempted;
    private Mems2jIdentity.Result identity2j;
    private String mems3VinReport="";
    private Mems2jSelfTest.Snapshot startupSnapshot;
    private long startupSequence;
    private final java.util.Set<String> refusedRamWindows=new java.util.HashSet<>();
    public KwpSession(SerialLink link,boolean mems3,BooleanSupplier cancelled,Consumer<String> trace){
        this.link=link;this.mems3=mems3;this.trace=trace;this.cancelled=cancelled;this.wire=new Wire(link,()->cancelled.getAsBoolean()||restartStop.getAsBoolean(),trace);
    }
    private static byte[] tail(byte[] src,int n){return Arrays.copyOfRange(src,n,src.length);}
    private static boolean partialPrefix(byte[] buf,byte[] sent){return buf.length<sent.length&&KwpCodec.prefix(sent,buf);}
    private byte[] receive(byte[] sent,byte[] cmd,byte[] expected,int timeout) throws IOException{return receive(sent,cmd,expected,timeout,false);}
    private byte[] receive(byte[] sent,byte[] cmd,byte[] expected,int timeout,boolean explicitPending) throws IOException{
        return receive(sent,cmd,expected,timeout,explicitPending,false);
    }
    private byte[] receive(byte[] sent,byte[] cmd,byte[] expected,int timeout,boolean explicitPending,boolean hard)throws IOException{
        return receive(sent,cmd,expected,timeout,explicitPending,hard,null);
    }
    private byte[] receive(byte[] sent,byte[] cmd,byte[] expected,int timeout,boolean explicitPending,boolean hard,Consumer<byte[]> unmatched)throws IOException{
        long deadline=Wire.now()+timeout;
        boolean pending=false;long pendingCeiling=-1;
        byte[] buffer=new byte[0];
        while(true){
            while(buffer.length>0){
                if(KwpCodec.prefix(buffer,sent)){buffer=tail(buffer,sent.length);continue;}
                if(partialPrefix(buffer,sent))break;
                if(mems3&&Arrays.equals(cmd,Hex.bytes(0x1a,0x9a))){
                    byte[] raw=Hex.bytes(0x1a,0x9a);
                    if(KwpCodec.prefix(buffer,raw)){buffer=tail(buffer,raw.length);continue;}
                    if(partialPrefix(buffer,raw))break;
                }
                int header=mems3?4:1;
                if(buffer.length<header)break;
                int n=Hex.u(buffer[header-1]);
                if(n==0){buffer=tail(buffer,1);continue;}
                int size=header+n+1;
                if(buffer.length<size)break;
                byte[] candidate=Arrays.copyOf(buffer,size);
                byte[] payload=KwpCodec.decode(candidate,mems3);
                if(payload==null){buffer=tail(buffer,1);continue;}
                buffer=tail(buffer,size);
                if(expected!=null&&KwpCodec.prefix(payload,expected))return payload;
                if(payload.length>=3&&Hex.u(payload[0])==0x7f&&payload[1]==cmd[0]){
                    if(Hex.u(payload[2])==0x78){
                        if(hard){pending=true;continue;}
                        if(explicitPending){
                            long now=Wire.now();if(pendingCeiling<0)pendingCeiling=now+65535;
                            int window=payload.length>=5?KwpCodec.word(payload,3):10000;
                            deadline=Math.min(pendingCeiling,now+window);pending=true;
                        }else if(!pending){pending=true;deadline+=timeout;}
                        continue;
                    }
                    return payload;
                }
                if(unmatched!=null)unmatched.accept(payload.clone());
            }
            try{
                int value=wire.next(deadline);
                if(buffer.length>=260)throw new IOException("Trame KWP trop longue");
                buffer=Arrays.copyOf(buffer,buffer.length+1);buffer[buffer.length-1]=(byte)value;
            }catch(SocketTimeoutException e){
                if(pending)throw new IOException("ECU en attente : délai étendu dépassé",e);
                return null;
            }
        }
    }
    private byte[] exchange(byte[] cmd,byte[] expected,int timeout)throws IOException{return exchange(cmd,expected,timeout,false);}
    private byte[] exchange(byte[] cmd,byte[] expected,int timeout,boolean explicitPending)throws IOException{
        byte[] sent=KwpCodec.encode(cmd,mems3);
        wire.send(sent);
        byte[] result=receive(sent,cmd,expected,timeout,explicitPending);
        wire.pause(50);
        return result;
    }
    private byte[] require(byte[] cmd,byte[] expected,int timeout)throws IOException{
        byte[] result=exchange(cmd,expected,timeout);
        if(result==null||!KwpCodec.prefix(result,expected))throw new IOException("Initialisation non confirmée pour "+Hex.of(cmd));
        return result;
    }
    public String connect()throws IOException{return connect(true);}
    public String connectInteractive(boolean secure)throws IOException{if(mems3)throw new IOException("MEMS 2J only");return connect(secure);}
    private String connect(boolean authenticate)throws IOException{
        if(closed||ready)throw new IllegalStateException("Session déjà utilisée");
        link.configure(mems3?9600:10400,mems3?SerialLink.Parity.EVEN:SerialLink.Parity.NONE);
        String identity;
        if(mems3){
            byte[] id=require(Hex.bytes(0x1a,0x9a),Hex.bytes(0x5a,0x9a),1100);
            identity=Hex.of(id);
        }else{
            link.setBreak(false);wire.pause(2000);
            trace.accept("FAST INIT 25/25");
            link.setBreak(true);
            try{wire.pause(25);}finally{link.setBreak(false);}
            wire.pause(25);
            byte[] wake=Hex.bytes(0x81,0x13,0xF7,0x81,0x0C);
            wire.send(wake);
            byte[] reply=receive(wake,Hex.bytes(0x81),Hex.bytes(0xc1,0xd5,0x8f),1200);
            if(reply==null||!KwpCodec.prefix(reply,Hex.bytes(0xc1,0xd5,0x8f)))throw new IOException("Réveil MEMS 2J non confirmé");
            wire.pause(100);
            identity="Session confirmée ; identification détaillée à porter";
        }
        require(Hex.bytes(0x10,0xa0),Hex.bytes(0x50),900);
        if(authenticate){
        byte[] seedReply=require(Hex.bytes(0x27,0x01),Hex.bytes(0x67,0x01),900);
        if(seedReply.length<4)throw new IOException("Réponse session incomplète");
        int seed=KwpCodec.word(seedReply,2);
        if(!mems3||seed!=0){
            int key=KwpCodec.key(seed);
            require(Hex.bytes(0x27,0x02,key>>>8,key&255),Hex.bytes(0x67,0x02),900);
        }
        }
        if(mems3){byte[] ping=exchange(Hex.bytes(0x3e),Hex.bytes(0x7e),350);trace.accept("MEMS3 ping facultatif "+(ping==null?"absent":Hex.of(ping)));}
        ready=true;
        return identity;
    }
    public KwpSample readSample()throws IOException{return readSample(Mems2jMeasurements.Group.BASIC);}
    public KwpSample readSample(Mems2jMeasurements.Group group)throws IOException{return readSample(group,false);}
    public KwpSample readSample(Mems2jMeasurements.Group group,boolean overview)throws IOException{return readSample(group,overview,false,false);}
    public KwpSample readSample(Mems2jMeasurements.Group group,boolean overview,boolean injectionPage,boolean settingsPage)throws IOException{
        if(!ready)throw new IOException("ECU non connecté");
        KwpSample result=new KwpSample(mems3);
        int responses=0;
        int[] ids=mems3?new int[]{0x00,0x06,0x0a,0x0b,0x21}:new int[]{0x00,0x06,0x0a,0x0b,0x10,0x19};
        for(int id:ids)if(readBlock(result,id))responses++;
        if(mems3){
            byte[] cmd=Hex.bytes(0x18,0,0,0);
            byte[] p=exchange(cmd,Hex.bytes(0x58),450);
            result.receipt(cmd,p);if(p!=null)responses++;
        }else{
            if(!result.values().containsKey("coolant_c")&&readBlock(result,0x01))responses++;
            if(!result.values().containsKey("intake_c")&&readBlock(result,0x03))responses++;
            if(!result.values().containsKey("map_kpa")&&readBlock(result,0x07))responses++;
            if(!result.values().containsKey("throttle_deg")&&readBlock(result,0x08))responses++;
            if(!result.values().containsKey("rpm")&&readBlock(result,0x09))responses++;
            // The Windows overview needs calculated injection 1 and stepper position.
            // Reuse the same established read-only blocks, serially, only for this page.
            if(overview&&group==Mems2jMeasurements.Group.BASIC){
                if(readBlock(result,0x0c))responses++;
                if(readBlock(result,0x12))responses++;
            }
            if(injectionPage||settingsPage){
                // Only page-relevant, established 21 blocks; never parallelize with RAM.
                for(int id:injectionPage?new int[]{0x0c,0x0d}:new int[]{0x11,0x12,0x13,0x21,0x3a})if(readBlock(result,id))responses++;
            }else if(group!=null)for(int id:group.requests())if(readBlock(result,id))responses++;
        }
        if(responses==0)throw new IOException("Aucune réponse ECU pendant le cycle");
        if(mems3){
            if(!identityAttempted){
                identityAttempted=true;
                byte[] request=Hex.bytes(0x1a,0x87),reply=exchange(request,Hex.bytes(0x5a,0x87),600);
                result.receipt(request,reply);mems3VinReport=Mems3Identity.description(reply);trace.accept("MEMS3 "+mems3VinReport);
            }
            result.mems3VinReport(mems3VinReport);
        }else{
            if(!identityAttempted){
                identityAttempted=true;byte[][] p=new byte[3][];int[] idsIdentity={0x0e,0x32,0x33};
                for(int i=0;i<idsIdentity.length;i++){
                    int id=idsIdentity[i];byte[] command=Hex.bytes(0x21,id);
                    p[i]=exchange(command,Hex.bytes(0x61,id),450);result.receipt(command,p[i]);
                    trace.accept("IDENTITE 2J "+Hex.of(command)+" → "+(p[i]==null?"absent":Hex.of(p[i])));
                }
                identity2j=Mems2jIdentity.compare(p[0],p[1],p[2]);trace.accept(identity2j.description());
            }
            result.apply2jIdentity(identity2j);
            if(injectionPage||settingsPage){
                readRamGroup(result,Mems2jMeasurements.Group.RAM_POWERTRAIN,injectionPage?new String[]{"injection_base1_ms","injection_transient_percent","injection_transient_state","injection_async_count"}:new String[]{"ignition_advance_deg"});
                if(settingsPage)readRamGroup(result,Mems2jMeasurements.Group.RAM_IDLE,new String[]{"idle_learned_base_steps"});
            }
            else if(group!=null&&group.ram())readRamGroup(result,group);
        }
        return result;
    }
    private void readRamGroup(KwpSample sample,Mems2jMeasurements.Group group)throws IOException{readRamGroup(sample,group,null);}
    private void readRamGroup(KwpSample sample,Mems2jMeasurements.Group group,String[] selectedFields)throws IOException{
        String rom=identity2j==null?"":identity2j.consistent;
        java.util.List<Mems2jRamMeasurements.Window> windows=Mems2jRamMeasurements.windows(rom,group);
        if(selectedFields!=null)windows.removeIf(w->{for(Mems2jRamMeasurements.Field f:w.fields)for(String selected:selectedFields)if(selected.equals(f.key))return false;return true;});
        if(windows.isEmpty()){sample.ramStatus(group,"Disposition mémoire non corroborée : aucune demande 23. Le dialogue normal reste disponible.");return;}
        Mems2jIac.Transport ram=iacTransport();int received=0,refused=0;
        if(group==Mems2jMeasurements.Group.RAM_STRATEGIES)startupSnapshot=null;
        for(Mems2jRamMeasurements.Window w:windows){
            String key=Hex.of(w.request());
            if(refusedRamWindows.contains(key)){refused++;continue;}
            byte[] reply=ram.ram(w.address,w.count,false);
            if(sample.ramReceipt(w,reply)){
                received++;if(group==Mems2jMeasurements.Group.RAM_STRATEGIES){
                    Mems2jSelfTest.Snapshot candidate=Mems2jSelfTest.snapshot(rom,++startupSequence,Wire.now(),w.decode(reply));
                    if(candidate!=null)startupSnapshot=candidate;
                }continue;
            }
            if(Mems2jLearnedSettings.refused(reply,0x23)){refusedRamWindows.add(key);refused++;continue;}
            // 63 has no address. Never repeat or issue another 23 when
            // this reply cannot be assigned; close before any further exchange.
            throw new IOException("Lecture mémoire 23 non résolue ("+key+") ; reconnexion nécessaire");
        }
        sample.ramStatus(group,"ROM "+rom+" · "+received+"/"+windows.size()+" fenêtres fraîches"+(refused>0?" · "+refused+" refusée(s), non répétées dans cette session":""));
    }
    private void explicit2jReady()throws IOException{
        if(!ready||closed||mems3)throw new IOException("Session MEMS 2J requise");
        Wire.Burst idle=wire.capture(50,150,512);
        if(!idle.quiet||idle.overflow||idle.bytes.length!=0)throw new IOException("Trafic résiduel avant commande atelier ; reconnexion nécessaire");
    }
    private byte[] explicit2jExchange(byte[] cmd,byte[] expected,int timeout,boolean pending)throws IOException{
        explicit2jReady();byte[] response=exchange(cmd,expected,timeout,pending);
        trace.accept("ATELIER 2J "+Hex.of(cmd)+" → "+(response==null?"absent":Hex.of(response)));
        return response;
    }
    public Mems2jWorkshop.Result workshop(Mems2jWorkshop.Request request,BooleanSupplier localStop){
        return workshop(request,localStop,()->false,x->{});
    }
    public Mems2jWorkshop.Result workshop(Mems2jWorkshop.Request request,BooleanSupplier localStop,BooleanSupplier finish,Consumer<String> progress){
        BooleanSupplier stop=()->cancelled.getAsBoolean()||localStop.getAsBoolean();
        if(request.action.security()&&request.valid()){
            Mems2jWorkshop.Result result=new Mems2jWorkshop.Result(request);
            result.securityResult=Mems2jSecurity.run(request.action==Mems2jWorkshop.Action.SECURITY_ASSOCIATE,request.channel,new Mems2jSecurity.Transport(){
                @Override public byte[] request(byte[] command,byte[] expected,long deadline)throws IOException{
                    if(!ready||closed||mems3)throw new IOException("Session MEMS 2J requise");
                    long left=deadline-Wire.now();if(left<=55)throw new IOException("Fenêtre de lecture épuisée");
                    Wire.Burst idle=wire.capture(50,(int)Math.min(150,left),512);
                    if(!idle.quiet||idle.overflow||idle.bytes.length!=0)throw new IOException("Trafic résiduel avant lecture 5AS");
                    if(stop.getAsBoolean())throw new IOException("Observation annulée");
                    byte[] sent=KwpCodec.encode(command,false);
                    wire.sendWithin(sent,Math.min(deadline,Wire.now()+400));
                    left=deadline-Wire.now();if(left<=0)return null;
                    byte[] reply=receive(sent,command,expected,(int)Math.min(400,left),false,true);
                    trace.accept("ATELIER 5AS / 2J "+Hex.of(command)+" → "+(reply==null?"absent":Hex.of(reply)));
                    return reply;
                }
                @Override public void pause(int millis)throws IOException{wire.pause(millis);}
            },stop,Wire::now,progress);
            result.interrupted=result.securityResult.interrupted;return result;
        }
        if(request.action==Mems2jWorkshop.Action.SCHEDULER_K){
            return Mems2jSchedulerK.run(request,one->workshop(one,localStop,()->false,progress),stop,progress,trace);
        }
        if(request.action==Mems2jWorkshop.Action.WARM_GUIDED){
            Mems2jPulseSequence.Single single=one->workshop(one,localStop,one.action==Mems2jWorkshop.Action.IDLE_B5?finish:()->false,progress);
            Mems2jPulseSequence.Monitor monitor=()->Mems2jWarmGuided.thermalAndRunning(this::explicit2jExchange,stop,request.topology);
            return Mems2jWarmGuided.run(request,single,monitor,stop,Wire::now,wire::pause,progress,trace);
        }
        if(request.action.valveSequence()||request.action.pulseSequence()||request.action==Mems2jWorkshop.Action.INITIAL_CHECK||request.action==Mems2jWorkshop.Action.CURRENT_GUIDED){
            Mems2jPulseSequence.Single single=one->workshop(one,localStop,()->false,progress);
            Mems2jPulseSequence.Monitor monitor=()->{
                if(stop.getAsBoolean())return false;
                byte[] level=explicit2jExchange(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
                if(!Mems2jWorkshop.sessionGranted(level)||stop.getAsBoolean())return false;
                return Mems2jWorkshop.engineStopped(explicit2jExchange(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400,false));
            };
            if(request.action.valveSequence())return Mems2jValveSequence.run(request,single,monitor,stop,Wire::now,wire::pause,progress,trace);
            if(request.action==Mems2jWorkshop.Action.CURRENT_GUIDED)return Mems2jCurrentGuided.run(request,single,monitor,stop,Wire::now,wire::pause,progress,trace);
            if(request.action==Mems2jWorkshop.Action.INITIAL_CHECK)return Mems2jInitialCheck.run(request,single,monitor,stop,Wire::now,wire::pause,progress,trace);
            return Mems2jPulseSequence.run(request,single,monitor,stop,Wire::now,wire::pause,progress,trace);
        }
        if(request.action.restartLink()&&request.valid()){
            Mems2jWorkshop.Result result=new Mems2jWorkshop.Result(request);
            Mems2jLinkRestart.run(result,new Mems2jLinkRestart.Transport(){
                @Override public byte[] read(byte[] cmd,byte[] expected,int timeout)throws IOException{return explicit2jExchange(cmd,expected,timeout,false);}
                @Override public void suspend()throws IOException{
                    if(!ready||closed||mems3)throw new IOException("Session MEMS 2J requise");
                    ready=false;identityAttempted=false;identity2j=null;startupSnapshot=null;startupSequence=0;refusedRamWindows.clear();
                    link.setBreak(false);link.suspendForRestart();trace.accept("2J PORT USB SUSPENDU");
                }
                @Override public void resume(BooleanSupplier local)throws IOException{
                    restartStop=local;
                    try{
                        if(local.getAsBoolean())throw new IOException("Reprise annulée");
                        link.resumeAfterRestart();wire.discardInput();trace.accept("2J PORT USB ROUVERT");
                        connect();if(local.getAsBoolean())throw new IOException("Reprise annulée");
                    }finally{restartStop=()->false;}
                }
                @Override public void pause(int ms)throws IOException{wire.pause(ms);}
            },stop,Wire::now,progress);return result;
        }
        if(request.action.idleActive()&&request.valid()){
            Mems2jWorkshop.Result result=new Mems2jWorkshop.Result(request);
            String rom=identity2j==null?"":identity2j.consistent;
            Mems2jWorkshop.Pause pause=ms->wire.withCleanup(()->{wire.pause(ms);return null;});
            if(request.action==Mems2jWorkshop.Action.IDLE_STEPPER)Mems2jIdleActive.runStepper(result,iacTransport(),rom,stop,Wire::now,pause,progress);
            else Mems2jIdleActive.runB5(result,iacTransport(),rom,stop,finish,Wire::now,pause,progress);
            return result;
        }
        if((request.action==Mems2jWorkshop.Action.IAC_OBSERVE||request.action.iacMove())&&request.valid()){
            Mems2jWorkshop.Result result=new Mems2jWorkshop.Result(request);
            String rom=identity2j==null?"":identity2j.consistent;
            if(request.action.iacMove())Mems2jIac.move(result,iacTransport(),rom,stop,Wire::now,progress);
            else Mems2jIac.observeResult(result,iacTransport(),rom,stop);return result;
        }
        if(!request.action.timed()||!request.valid()){
            String rom=identity2j==null?"":identity2j.consistent;
            Mems2jSelfTest.Snapshot before=request.action==Mems2jWorkshop.Action.ROM_TEST&&startupSnapshot!=null&&startupSnapshot.fresh(rom,Wire.now())?startupSnapshot:null;
            Mems2jWorkshop.Result result=Mems2jWorkshop.run(request,this::explicit2jExchange,stop,Wire::now,wire::pause,finish,progress);
            if(request.action==Mems2jWorkshop.Action.ROM_TEST&&result.acknowledged&&result.rawSelfTest>=0&&!result.uncertain()&&!stop.getAsBoolean()){
                Mems2jSelfTest.Snapshot after=null;
                Mems2jRamMeasurements.Window window=Mems2jSelfTest.window(rom);
                if(window!=null&&!refusedRamWindows.contains(Hex.of(window.request()))){
                    try{
                        byte[] reply=iacTransport().ram(window.address,window.count,false);
                        trace.accept("C8 RAM "+Hex.of(window.request())+" → "+(reply==null?"absent":Hex.of(reply)));
                        if(Mems2jLearnedSettings.refused(reply,0x23))refusedRamWindows.add(Hex.of(window.request()));
                        else{
                            after=Mems2jSelfTest.snapshot(rom,++startupSequence,Wire.now(),window.decode(reply));
                            if(after==null)result.failed=true;
                        }
                    }catch(IOException e){result.failed=true;trace.accept("C8 RAM non résolue : "+e.getMessage());}
                }
                startupSnapshot=after;
                result.startupDetail=Mems2jSelfTest.describe(before,after);
                result.interrupted|=stop.getAsBoolean();
            }
            if(request.action==Mems2jWorkshop.Action.IGNITION&&result.acknowledged&&!result.uncertain()&&!stop.getAsBoolean()){
                int address=Mems2jRamMeasurements.coilResultAddress(identity2j==null?"":identity2j.consistent);
                if(address<0)result.coilRamState="disposition non corroborée";
                else {
                    try{
                        byte[] reply=iacTransport().ram(address,2,false);
                        trace.accept("C1 RAM "+Hex.of(Mems2jIac.ramRequest(address,2))+" → "+(reply==null?"absent":Hex.of(reply)));
                        if(stop.getAsBoolean())result.interrupted=true;
                        else if(reply!=null&&reply.length==3&&Hex.u(reply[0])==0x63)result.coilRamChargeRaw=(int)(short)KwpCodec.word(reply,1);
                        else if(Mems2jLearnedSettings.refused(reply,0x23))result.coilRamState="refusée";
                        else {result.coilRamState="non résolue";result.failed=true;}
                    }catch(IOException e){result.failed=true;result.coilRamState="échange interrompu : "+e.getMessage();}
                }
            }
            return result;
        }
        Mems2jWorkshop.Result result=new Mems2jWorkshop.Result(request);
        Mems2jTimedOutput.Transport outputTransport=outputTransport();
        result.timedResult=request.action==Mems2jWorkshop.Action.CURRENT_TEST?Mems2jTimedOutput.run(request.channel,1,outputTransport,stop,Wire::now):request.action.instrument()?Mems2jTimedOutput.runCycle(request.action.id,request.channel,outputTransport,stop,Wire::now):Mems2jTimedOutput.run(request.action.id,request.channel,outputTransport,stop,Wire::now);
        return result;
    }
    private Mems2jTimedOutput.Transport outputTransport(){
        int address=Mems2jTimedOutput.maskAddress(identity2j==null?"":identity2j.consistent);
        return new Mems2jTimedOutput.Transport(){
            private boolean unresolved;
            @Override public byte[] read(byte[] cmd,byte[] expected,int timeout)throws IOException{return explicit2jExchange(cmd,expected,timeout,false);}
            @Override public void prepare()throws IOException{explicit2jReady();}
            @Override public byte[] start(byte[] cmd,byte[] expected)throws IOException{return exchange(cmd,expected,400);}
            @Override public byte[] release(byte[] cmd,byte[] expected)throws IOException{
                return wire.withCleanup(()->{
                    Wire.Burst tail=wire.capture(40,120,512);
                    if(tail.bytes.length>0)trace.accept("AVANT LIBERATION 2J "+Hex.of(tail.bytes));
                    // Even if a late frame exists, attempt the one explicit release.
                    byte[] response=exchange(cmd,expected,400);
                    return tail.quiet&&!tail.overflow&&tail.bytes.length==0?response:null;
                });
            }
            @Override public Mems2jTimedOutput.State logical(int id,boolean cleanup)throws IOException{
                if(address<0||unresolved)return Mems2jTimedOutput.State.UNKNOWN;
                Wire.Cleanup<Mems2jTimedOutput.State> task=()->{
                    explicit2jReady();
                    unresolved=true; // 63 has no address: never reissue if response missing.
                    byte[] response=exchange(Hex.bytes(0x23,0,address>>>8,address&255,8),Hex.bytes(0x63),400);
                    if(response!=null&&(response.length==9&&Hex.u(response[0])==0x63||Mems2jLearnedSettings.refused(response,0x23)))unresolved=false;
                    return Mems2jTimedOutput.state(id,response);
                };
                return cleanup?wire.withCleanup(task):task.run();
            }
            @Override public boolean unresolved(){return unresolved;}
            @Override public void pause(int ms)throws IOException{wire.pause(ms);}
        };
    }
    private byte[] iacBounded(byte[] cmd,byte[] expected,long deadline)throws IOException{
        if(deadline<=Wire.now())return null;
        byte[] sent=KwpCodec.encode(cmd,false);wire.sendWithin(sent,deadline);
        long left=deadline-Wire.now();if(left<=0)return null;
        byte[] response=receive(sent,cmd,expected,(int)left,false,true);
        long remaining=deadline-Wire.now();if(remaining>0)wire.pause((int)Math.min(50,remaining));
        return response;
    }
    private Mems2jIac.Transport iacTransport(){
        return new Mems2jIac.Transport(){
            private boolean unresolved,ambiguous;
            @Override public byte[] read(byte[] cmd,byte[] expected,int timeout)throws IOException{return explicit2jExchange(cmd,expected,timeout,false);}
            @Override public byte[] ram(int address,int count,boolean cleanup)throws IOException{
                if(unresolved)throw new IOException("Lecture 23 antérieure non résolue");
                Wire.Cleanup<byte[]> task=()->{
                    explicit2jReady();byte[] cmd=Mems2jIac.ramRequest(address,count);unresolved=true;
                    byte[] response=exchange(cmd,Hex.bytes(0x63),400);
                    if(response!=null&&(response.length==count+1&&Hex.u(response[0])==0x63||Mems2jLearnedSettings.refused(response,0x23)))unresolved=false;
                    return response;
                };
                return cleanup?wire.withCleanup(task):task.run();
            }
            @Override public boolean prepareBounded(long deadline)throws IOException{
                if(unresolved)throw new IOException("Lecture RAM antérieure non résolue");
                if(!ready||closed||mems3)throw new IOException("Session MEMS 2J requise");
                long left=deadline-Wire.now();if(left<55)return false;
                Wire.Burst idle=wire.capture(40,(int)Math.min(100,left),512);
                if(!idle.quiet||idle.overflow||idle.bytes.length!=0)throw new IOException("Trafic résiduel avant maintien B2");
                return Wire.now()<deadline;
            }
            @Override public byte[] ramBounded(int address,int count,long deadline)throws IOException{
                if(!prepareBounded(deadline))return null;
                byte[] cmd=Mems2jIac.ramRequest(address,count);unresolved=true;
                byte[] response=iacBounded(cmd,Hex.bytes(0x63),Math.min(deadline,Wire.now()+400));
                if(response!=null&&(response.length==count+1&&Hex.u(response[0])==0x63||Mems2jLearnedSettings.refused(response,0x23)))unresolved=false;
                return response;
            }
            @Override public boolean unresolved(){return unresolved;}
            @Override public void prepare()throws IOException{if(unresolved)throw new IOException("Lecture RAM non résolue");explicit2jReady();}
            @Override public byte[] active(byte[] cmd,byte[] expected,long deadline)throws IOException{return iacBounded(cmd,expected,deadline);}
            @Override public byte[] release(byte[] cmd,byte[] expected)throws IOException{
                return wire.withCleanup(()->{
                    Wire.Burst tail=wire.capture(40,120,512);ambiguous=!tail.quiet||tail.overflow||tail.bytes.length!=0;
                    if(tail.bytes.length>0)trace.accept("AVANT LIBERATION IAC "+Hex.of(tail.bytes));
                    return iacBounded(cmd,expected,Wire.now()+500);
                });
            }
            @Override public boolean releaseAmbiguous(){return ambiguous;}
        };
    }
    public Interactive2j.Result interactive(Interactive2j.Request request){
        byte[] cmd=request.payload();
        try{
            explicit2jReady();
            if(!Interactive2j.maintenance(request.kind))return interactiveRaw(request,cmd);
            if(!request.secure)return new Interactive2j.Result(Interactive2j.Status.NOT_SENT,null,null,false,"Secure session required");
            if(request.kind==Interactive2j.Kind.OUTPUT||request.kind==Interactive2j.Kind.RELEASE_OUTPUT||request.kind==Interactive2j.Kind.IAC||request.kind==Interactive2j.Kind.IAC_RELEASE){
                if(!identityAttempted){
                    identityAttempted=true;byte[][] p=new byte[3][];int[] ids={0x0e,0x32,0x33};
                    for(int i=0;i<ids.length;i++)p[i]=explicit2jExchange(Hex.bytes(0x21,ids[i]),Hex.bytes(0x61,ids[i]),400,false);
                    identity2j=Mems2jIdentity.compare(p[0],p[1],p[2]);
                }
            }
            if(request.kind==Interactive2j.Kind.OUTPUT){
                int id=Hex.u(cmd[1]),value=id==0xb1?KwpCodec.word(cmd,3):Hex.u(cmd[2])==255?1:0;
                Mems2jTimedOutput.Result r=Mems2jTimedOutput.run(id,value,outputTransport(),cancelled,Wire::now);
                return maintenanceResult(cmd,r.response,r.cleanupResponse,r.attempted,r.uncertain(),r.description());
            }
            if(request.kind==Interactive2j.Kind.RELEASE_OUTPUT||request.kind==Interactive2j.Kind.IAC_RELEASE)return interactiveRelease(cmd,request.kind==Interactive2j.Kind.IAC_RELEASE);
            if(request.kind==Interactive2j.Kind.RESET){
                Mems2jLearnedSettings.Result r=learnedSettings(Mems2jLearnedSettings.Action.RESET);
                return maintenanceResult(cmd,r.ack,null,r.attempted,r.uncertain(),r.description());
            }
            if(request.kind==Interactive2j.Kind.CLEAR){
                byte[] before=explicit2jExchange(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19),400,false);
                if(before==null)throw new IOException("Initial fault read unresolved");
                Mems2jFaultClear.Result r=clearMems2jFaults(before);return maintenanceResult(cmd,r.ack,null,r.attempted,r.uncertain(),r.description());
            }
            Mems2jWorkshop.Action action=request.kind==Interactive2j.Kind.IAC?Mems2jWorkshop.Action.IAC_ABSOLUTE:request.kind==Interactive2j.Kind.ROM?Mems2jWorkshop.Action.ROM_TEST:request.kind==Interactive2j.Kind.END?Mems2jWorkshop.Action.RELEASE:Hex.u(cmd[1])==0xc1?Mems2jWorkshop.Action.IGNITION:Mems2jWorkshop.Action.INJECTION;
            int channel=request.kind==Interactive2j.Kind.IAC?KwpCodec.word(cmd,3):request.kind==Interactive2j.Kind.PULSE?Hex.u(cmd[2]):0;
            Mems2jWorkshop.Result r=workshop(new Mems2jWorkshop.Request(action,request.topology,channel),cancelled);
            return maintenanceResult(cmd,r.ack,r.cleanupReply,r.attempted,r.uncertain()||r.mustClose(),r.description());
        }catch(IOException|RuntimeException e){return new Interactive2j.Result(Interactive2j.Status.NOT_SENT,null,null,true,String.valueOf(e.getMessage()));}
    }
    private Interactive2j.Result maintenanceResult(byte[] cmd,byte[] reply,byte[] cleanup,boolean attempted,boolean reconnect,String detail){
        byte[] expected=Hex.u(cmd[0])==0x20?Hex.bytes(0x60):Hex.bytes(Hex.u(cmd[0])+0x40,Hex.u(cmd[1]));
        Interactive2j.Status status=!attempted?Interactive2j.Status.NOT_SENT:Interactive2j.status(reply,cmd,expected);
        if(status==Interactive2j.Status.POSITIVE&&!Arrays.equals(reply,expected))status=Interactive2j.Status.UNCLASSIFIED;
        return new Interactive2j.Result(status,reply,cleanup,reconnect||attempted&&(status==Interactive2j.Status.NO_RESPONSE||status==Interactive2j.Status.UNCLASSIFIED),detail);
    }
    private Interactive2j.Result interactiveRelease(byte[] cmd,boolean iac)throws IOException{
        byte[] level=explicit2jExchange(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
        if(!Mems2jWorkshop.sessionGranted(level))return new Interactive2j.Result(Interactive2j.Status.NOT_SENT,null,null,level==null,"Session level 3 not confirmed");
        byte[] expected=Hex.bytes(0x70,Hex.u(cmd[1])),reply=null;boolean attempted=false;
        try{
            explicit2jReady();attempted=true;reply=exchange(cmd,expected,400);
            if(Interactive2j.negative(reply,cmd))return maintenanceResult(cmd,reply,null,true,false,"");
            if(!Arrays.equals(reply,expected))return maintenanceResult(cmd,reply,null,true,true,"");
            boolean verified;
            if(iac){
                Mems2jIac.Layout layout=Mems2jIac.layout(identity2j==null?"":identity2j.consistent);Mems2jIac.Transport tx=iacTransport();
                Mems2jIac.State state=layout==null?null:Mems2jIac.state(tx,layout,cancelled);verified=state!=null&&state.normal()&&!tx.unresolved();
            }else{
                Mems2jTimedOutput.Transport tx=outputTransport();verified=tx.logical(Hex.u(cmd[1]),false)==Mems2jTimedOutput.State.NORMAL&&!tx.unresolved();
            }
            return maintenanceResult(cmd,reply,null,true,!verified,verified?"Logical release confirmed":"Logical release not confirmed");
        }catch(IOException|RuntimeException e){return maintenanceResult(cmd,reply,null,attempted,true,String.valueOf(e.getMessage()));}
    }
    private Interactive2j.Result interactiveRaw(Interactive2j.Request request,byte[] cmd){
        byte[] expected=request.kind==Interactive2j.Kind.EXPERIMENTAL?Interactive2j.experimentalPrefix(cmd):Interactive2j.readPrefix(cmd);
        byte[][] unmatched={null};byte[] received=null;boolean attempted=false;
        try{
            byte[] frame=KwpCodec.encode(cmd,false);wire.check();attempted=true;wire.send(frame);
            received=receive(frame,cmd,expected,900,true,false,p->unmatched[0]=p);if(received==null)received=unmatched[0];
            Interactive2j.Status status=Interactive2j.status(received,cmd,expected);
            boolean reconnect=status==Interactive2j.Status.NO_RESPONSE||status==Interactive2j.Status.UNCLASSIFIED||unmatched[0]!=null||request.kind==Interactive2j.Kind.EXPERIMENTAL&&status!=Interactive2j.Status.NEGATIVE;
            trace.accept("INTERACTIVE 2J "+status+" "+Hex.of(cmd)+" -> "+(received==null?"--":Hex.of(received)));
            wire.pause(50);return new Interactive2j.Result(status,received,null,reconnect,"");
        }catch(IOException|RuntimeException e){return new Interactive2j.Result(attempted?(received!=null||unmatched[0]!=null?Interactive2j.Status.UNCLASSIFIED:Interactive2j.Status.NO_RESPONSE):Interactive2j.Status.NOT_SENT,received!=null?received:unmatched[0],null,true,String.valueOf(e.getMessage()));}
    }
    public Mems2jLearnedSettings.Result learnedSettings(Mems2jLearnedSettings.Action action){
        return Mems2jLearnedSettings.run(action,this::explicit2jExchange,cancelled);
    }
    public Mems3Workshop.Result workshop3(Mems3Workshop.Mode mode,BooleanSupplier localStop,BooleanSupplier finish,Consumer<Mems3Workshop.Progress> progress)throws IOException{
        if(!ready||closed||!mems3)throw new IOException("Session MEMS 3 requise");
        return Mems3Workshop.run(mode,new Mems3Workshop.Transport(){
            @Override public byte[] read(int id)throws IOException{
                byte[] command=Hex.bytes(0x21,id),p=exchange(command,Hex.bytes(0x61,id),450);
                trace.accept("MEMS3 ATELIER "+Hex.of(command)+" → "+(p==null?"absent":Hex.of(p)));return p;
            }
            @Override public void pause(int millis)throws IOException{wire.pause(millis);}
        },()->cancelled.getAsBoolean()||localStop.getAsBoolean(),finish,Wire::now,progress);
    }
    public Mems3FaultClear.Result clearMems3Faults()throws IOException{
        if(!ready||closed||!mems3)throw new IOException("Session MEMS 3 requise");
        return Mems3FaultClear.run((cmd,expected,timeout)->{
            byte[] result=exchange(cmd,expected,timeout);
            trace.accept("MEMS3 DTC "+Hex.of(cmd)+" → "+(result==null?"absent":Hex.of(result)));
            return result;
        },cancelled);
    }
    public Mems2jFaultClear.Result clearMems2jFaults(byte[] before)throws IOException{
        if(!ready||closed||mems3)throw new IOException("Session MEMS 2J requise");
        trace.accept("CB BEFORE 61 19 "+(before==null?"absent":Hex.of(before)));
        return Mems2jFaultClear.run(before,(cmd,expected,timeout,pending)->{
            byte[] result=explicit2jExchange(cmd,expected,timeout,pending);
            trace.accept("CB "+Hex.of(cmd)+" → "+(result==null?"absent":Hex.of(result)));
            return result;
        },cancelled);
    }
    private boolean readBlock(KwpSample sample,int id)throws IOException{
        byte[] command=Hex.bytes(0x21,id);
        byte[] p=exchange(command,Hex.bytes(0x61,id),450);
        sample.receipt(command,p);
        return p!=null;
    }
    @Override public void close()throws IOException{
        if(closed)return;closed=true;ready=false;
        try{if(!mems3)link.setBreak(false);}finally{link.close();}
    }
}
