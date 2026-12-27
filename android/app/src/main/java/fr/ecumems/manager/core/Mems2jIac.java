package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
import java.util.Arrays;
/** Stopped-engine IAC observation. ROM layouts qualify address interpretation
 * only; 21/12 remains available regardless of identification. */
public final class Mems2jIac {
    private Mems2jIac(){}
    static final class Layout {
        final int ptr,course,speed,force,timeout,counter,command,state,selected,demanded,flags,forceOffset,lockOffset,forceMask,lockMask,maskAddress;
        Layout(int ptr,int course,int speed,int force,int timeout,int counter,int command,int state,int selected,int demanded,int flags,int forceOffset,int lockOffset,int forceMask,int lockMask,int maskAddress){
            this.ptr=ptr;this.course=course;this.speed=speed;this.force=force;this.timeout=timeout;this.counter=counter;this.command=command;this.state=state;this.selected=selected;this.demanded=demanded;this.flags=flags;this.forceOffset=forceOffset;this.lockOffset=lockOffset;this.forceMask=forceMask;this.lockMask=lockMask;this.maskAddress=maskAddress;
        }
    }
    static Layout layout(String rom){
        if(rom==null)return null;
        switch(rom){
            case "ADJMP002":return new Layout(0x28,0x22,0x18,0xd8,0x22e,0x148,0x1f0,0x50c,0xcc,0xe8,0x21e,4,8,4,4,0x230);
            case "ADJMP003":return new Layout(0x28,0x22,0x18,0xd8,0x234,0x148,0x1f0,0x516,0xcc,0xe8,0x21e,4,8,4,4,0x230);
            case "KMJ7P003":return new Layout(0x30,0x26,0x1c,0xf0,0x256,0x17a,0x267,0x5d6,0xe8,0x104,0x29b,5,10,8,4,0x2b0);
            case "KMJ7V001":return new Layout(0x30,0x26,0x1c,0xf8,0x25c,0x17a,0x269,0x5e2,0xe8,0x104,0x29e,5,10,8,4,0x2ac);
            case "KSJBI009":return new Layout(0x7c,0x26,0x1c,0xda,0x230,0x19c,0x24b,0x570,0x11e,0x13a,0x27b,4,8,0x20,0x40,0x290);
            case "KSJBP005":case "KSJBP007":return new Layout(0x28,0x26,0x1c,0xda,0x230,0x14a,0x1f9,0x51c,0xcc,0xe8,0x229,4,8,0x20,0x40,0x23c);
            case "KSJ3P008":return new Layout(0x28,0x26,0x1c,0xe0,0x246,0x14a,0x1ff,0x530,0xcc,0xe8,0x232,4,8,0x20,0x40,0x240);
            case "KSJ3P010":return new Layout(0x28,0x26,0x1c,0xdc,0x244,0x14a,0x1ff,0x52e,0xcc,0xe8,0x232,4,8,0x20,0x40,0x248);
            default:return null;
        }
    }
    static int calibrationAddress(long base,int offset){
        long address=base+offset;
        return base>=0x100000&&base<=0x11ffff&&(base&1)==0&&(address&1)==0&&address>=base&&address+1<=0x11ffff?(int)address:-1;
    }
    static byte[] ramRequest(int address,int count){
        long last=(long)address+count-1;
        if(count<1||count>34||address<0||!(last<=0xffff||address>=0x100000&&last<=0x11ffff))throw new IllegalArgumentException("Fenêtre RAM/calibration non qualifiée");
        return Hex.bytes(0x23,address>>>16,address>>>8&255,address&255,count);
    }
    interface Transport{
        byte[] read(byte[] command,byte[] expected,int timeout)throws IOException;
        byte[] ram(int address,int count,boolean cleanup)throws IOException;
        default byte[] ramBounded(int address,int count,long deadline)throws IOException{throw new IOException("Lecture RAM bornée non disponible");}
        default boolean prepareBounded(long deadline)throws IOException{return false;}
        boolean unresolved();
        void prepare()throws IOException;
        byte[] active(byte[] command,byte[] expected,long deadline)throws IOException;
        byte[] release(byte[] command,byte[] expected)throws IOException;
        boolean releaseAmbiguous();
    }
    static byte[] ram(Transport tx,int address,int count,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())throw new IOException("Observation interrompue");
        byte[] reply=tx.ram(address,count,false);
        if(reply==null||reply.length!=count+1||Hex.u(reply[0])!=0x63)throw new IOException("Lecture mémoire non qualifiée");
        return reply;
    }
    static int word(Transport tx,int address,BooleanSupplier stop)throws IOException{return KwpCodec.word(ram(tx,address,2,stop),1);}
    static long u32(byte[] p,int i){return ((long)KwpCodec.word(p,i)<<16)|KwpCodec.word(p,i+2);}
    static final class State{
        long mask;boolean forcing,locked,referencing,moving,calibrationForced;
        boolean normal(){return (mask&(1L<<18))==0&&!forcing&&!locked&&!referencing&&!calibrationForced;}
        boolean exclusive(){return mask==(1L<<18)&&forcing&&!locked&&!referencing&&!calibrationForced;}
    }
    static State decodeState(Layout l,byte[] p){
        int size=l.maskAddress+4-l.flags;
        if(p==null||p.length!=size+1||Hex.u(p[0])!=0x63)return null;
        State s=new State();s.mask=u32(p,1+l.maskAddress-l.flags);
        boolean kmj=l.forceMask==8;
        s.forcing=(Hex.u(p[1+l.forceOffset])&l.forceMask)!=0;
        s.locked=(Hex.u(p[1+l.lockOffset])&l.lockMask)!=0;
        s.referencing=(Hex.u(p[2+l.forceOffset])&(l.forceMask==4?4:0x40))!=0;
        s.moving=(Hex.u(p[1])&(kmj?0x20:8))!=0;
        s.calibrationForced=(Hex.u(p[1])&(kmj?0x40:0x10))!=0;
        return s;
    }
    static State state(Transport tx,Layout l,BooleanSupplier stop)throws IOException{
        return decodeState(l,ram(tx,l.flags,l.maskAddress+4-l.flags,stop));
    }
    static int position(Transport tx)throws IOException{
        byte[] p=tx.read(Hex.bytes(0x21,0x12),Hex.bytes(0x61,0x12),400);
        if(p==null||p.length<4||!KwpCodec.prefix(p,Hex.bytes(0x61,0x12)))throw new IOException("Position estimée non reçue");
        return (short)KwpCodec.word(p,2);
    }
    static boolean stopped(Transport tx)throws IOException{return Mems2jWorkshop.engineStopped(tx.read(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400));}
    static final class Observation{
        int initial,finalPosition,course=-1,speed,force,timeout,counter,timerCommand,timerState,selected,commanded,demanded;
        boolean firstPosition,lastPosition,stoppedBefore,stoppedAfter,stable;
        State before,after;
        boolean eligible(){return stoppedBefore&&stoppedAfter&&firstPosition&&lastPosition&&stable&&before!=null&&after!=null&&before.normal()&&after.normal()&&before.mask==0&&after.mask==0&&!before.moving&&!after.moving&&course>0&&course<=32767&&initial>=0&&initial<=course&&initial==finalPosition&&selected==initial&&commanded==initial&&demanded==initial&&speed>0&&speed<=32767&&force==65535&&timeout>0&&timeout<=32767&&counter==0&&timerCommand==0&&timerState==1;}
        String summary(){return "Position estimée "+(firstPosition?initial/2.0+" pas":"—")+" ; après "+(lastPosition?finalPosition/2.0+" pas":"—")+" · course calibrée "+(course>0&&stable?course/2.0+" pas":"non confirmée")+" · état normal "+(after==null?"non disponible":after.normal()?"observé":"non observé")+" · préconditions mouvement "+(eligible()?"confirmées":"non réunies")+" · Aucune mesure mécanique indépendante.";}
    }
    static void observe(Observation o,Transport tx,Layout l,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())return;
        o.stoppedBefore=stopped(tx);if(!o.stoppedBefore)return;
        o.initial=position(tx);o.firstPosition=true;
        if(l!=null){
            o.before=state(tx,l,stop);
            o.counter=word(tx,l.counter,stop);o.timerCommand=Hex.u(ram(tx,l.command,1,stop)[1]);o.timerState=Hex.u(ram(tx,l.state,1,stop)[1]);
            byte[] positions=ram(tx,l.selected,6,stop);o.selected=(short)KwpCodec.word(positions,1);o.commanded=(short)KwpCodec.word(positions,5);
            o.demanded=(short)word(tx,l.demanded,stop);
            long base=u32(ram(tx,l.ptr,4,stop),1);
            int ca=calibrationAddress(base,l.course),sp=calibrationAddress(base,l.speed),fo=calibrationAddress(base,l.force),to=calibrationAddress(base,l.timeout);
            if(ca>=0&&sp>=0&&fo>=0&&to>=0){
                o.course=word(tx,ca,stop);o.speed=word(tx,sp,stop);o.force=word(tx,fo,stop);o.timeout=word(tx,to,stop);
                o.stable=base==u32(ram(tx,l.ptr,4,stop),1);
            }
            o.after=state(tx,l,stop);
        }
        if(stop.getAsBoolean())return;
        o.finalPosition=position(tx);o.lastPosition=true;o.stoppedAfter=stopped(tx);
    }
    static int target(Observation o,int delta){
        if(!o.eligible()||delta==0||Math.abs((long)delta)>10)return -1;
        int target=o.initial+delta;return target>=0&&target<=o.course?target:-1;
    }
    static int target(Observation o,Mems2jWorkshop.Request request){
        if(!o.eligible()||!request.valid())return -1;
        if(request.action==Mems2jWorkshop.Action.IAC_MOVE||request.action==Mems2jWorkshop.Action.IAC_RENEW_RELATIVE)return target(o,request.channel);
        int target;
        if(request.action==Mems2jWorkshop.Action.IAC_ABSOLUTE||request.action==Mems2jWorkshop.Action.IAC_RENEW_ABSOLUTE)target=request.channel;
        else if(request.action==Mems2jWorkshop.Action.IAC_QUARTER||request.action==Mems2jWorkshop.Action.IAC_MAINTAIN)target=(o.course*request.channel+2)/4;
        else return -1;
        return target>=0&&target<=o.course&&target!=o.initial?target:-1;
    }
    static byte[] force(int target,int course){
        if(course<=0||course>32767||target<0||target>course)throw new IllegalArgumentException("Course IAC");
        return Hex.bytes(0x30,0xb2,0xff,target>>>8,target&255);
    }
    static byte[] longRelease(){return Hex.bytes(0x30,0xb2,0,0,0);}
    static final class MaintenanceEvidence{
        int attempts,reloads,observed=-1,limit=8;boolean positionReceived,ambiguous,naturalRelease;
        long firstTarget=-1,lastTarget=-1;
        String reason="maintien non démarré";StringBuilder history=new StringBuilder();
        void sample(int position,int target,long elapsed){
            observed=position;positionReceived=true;
            if(position==target){if(firstTarget<0)firstTarget=elapsed;lastTarget=elapsed;}
        }
        String summary(){
            return " · Renouvellements "+attempts+"/"+limit+
                ", remontées compteur "+reloads+" · "+reason+(firstTarget<0?"":" · cible estimée observée à "+firstTarget+"…"+lastTarget+" ms")+
                (history.length()==0?"":" · "+history);
        }
    }
    private static byte[] boundedRam(Transport tx,int address,int n,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        if(stop.getAsBoolean()||clock.getAsLong()>=deadline)throw new IOException("Observation bornée interrompue");
        byte[] p=tx.ramBounded(address,n,deadline);
        if(p==null||p.length!=n+1||Hex.u(p[0])!=0x63)throw new IOException("Réponse RAM bornée non qualifiée");
        return p;
    }
    private static byte[] boundedRead(Transport tx,int id,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        if(stop.getAsBoolean()||clock.getAsLong()>=deadline)throw new IOException("Observation bornée interrompue");
        byte[] p=tx.active(Hex.bytes(0x21,id),Hex.bytes(0x61,id),Math.min(deadline,clock.getAsLong()+400));
        if(p==null||p.length<4||!KwpCodec.prefix(p,Hex.bytes(0x61,id)))throw new IOException("Réponse 61/"+Integer.toHexString(id)+" non qualifiée");
        return p;
    }
    private static boolean mayRenew(MaintenanceEvidence e,Observation o,int target,int previous,int observed,State state,boolean stopped,boolean cancelled,long elapsed,long budget){
        return e.limit==1?Mems2jIacMaintenance.firstAllowed(o.initial,o.course,target,observed,state,stopped,true,cancelled,e.attempts,elapsed,budget):Mems2jIacMaintenance.allowed(o.initial,o.course,target,previous,observed,state,stopped,true,cancelled,e.attempts,elapsed,budget);
    }
    private static void maintain(MaintenanceEvidence e,Observation o,int target,Layout l,Transport tx,BooleanSupplier stop,LongSupplier clock,long start,long deadline,Consumer<String> progress)throws IOException{
        int previous=o.initial,counter=0;long lastTx=start,readStart=0,readEnd=0;
        State state=decodeState(l,boundedRam(tx,l.flags,l.maskAddress+4-l.flags,deadline,stop,clock));
        if(state==null||!state.exclusive()){e.reason="Forçage exclusif non confirmé";return;}
        int observed=(short)KwpCodec.word(boundedRead(tx,0x12,deadline,stop,clock),2);
        e.sample(observed,target,clock.getAsLong()-start);
        progress.accept("B2 · position estimée "+observed/2.0+" / "+target/2.0+" pas");
        boolean stopped=Mems2jWorkshop.engineStopped(boundedRead(tx,0x09,deadline,stop,clock));
        if(!stopped){e.reason="Régime nul non confirmé";return;}
        readStart=clock.getAsLong();
        counter=KwpCodec.word(boundedRam(tx,l.counter,2,deadline,stop,clock),1);
        readEnd=clock.getAsLong();
        while(!stop.getAsBoolean()){
            long now=clock.getAsLong(),budget=Mems2jIacMaintenance.remaining(o.timeout,counter,lastTx,readStart,now);
            if(!mayRenew(e,o,target,previous,observed,state,stopped,stop.getAsBoolean(),now-start,budget)){
                e.reason="Marge, état ou limite de maintien atteints";break;
            }
            // Preflight consumes the original timer budget; never extend it on ACK.
            long expiry=Math.min(deadline,now+budget-10);
            if(!tx.prepareBounded(expiry)){e.reason="Préparation bornée indisponible";break;}
            now=clock.getAsLong();budget=Mems2jIacMaintenance.remaining(o.timeout,counter,lastTx,readStart,now);
            if(!mayRenew(e,o,target,previous,observed,state,stopped,stop.getAsBoolean(),now-start,budget)){
                e.reason="Marge consommée avant renouvellement";break;
            }
            expiry=Math.min(expiry,now+budget-10);
            if(now>=expiry)break;
            long txAt=now;int before=counter;long priorEnd=readEnd;e.attempts++;
            e.ambiguous=true; // until exact ACK or terminal refusal
            byte[] reply=tx.active(force(target,o.course),Hex.bytes(0x70,0xb2),Math.min(expiry,now+400));
            boolean ack=Arrays.equals(reply,Hex.bytes(0x70,0xb2)),refused=Mems2jLearnedSettings.refused(reply,0x30);
            e.history.append("#").append(e.attempts).append(" à ").append(txAt-start).append("ms, compteur ").append(before).append(", marge ").append(budget).append("ms : ").append(ack?"ACK":refused?"refus":"indéterminé").append("; ");
            e.ambiguous=!ack&&!refused;
            if(!ack){e.reason="Renouvellement non acquitté";break;}
            if(stop.getAsBoolean()||clock.getAsLong()>=deadline){e.reason="Arrêt après acquittement";break;}
            long afterStart=clock.getAsLong();
            int after=KwpCodec.word(boundedRam(tx,l.counter,2,deadline,stop,clock),1);
            long afterEnd=clock.getAsLong();
            if(!Mems2jIacMaintenance.reloaded(o.timeout,before,priorEnd,txAt,after)){
                e.reason="Remontée compteur non démontrée";break;
            }
            e.reloads++;progress.accept("B2 · renouvellement "+e.attempts+"/"+e.limit+" · remontée compteur observée");e.history.append("relecture ").append(after).append("; ");
            lastTx=txAt;counter=after;readStart=afterStart;readEnd=afterEnd;
            long nextBudget=Mems2jIacMaintenance.remaining(o.timeout,counter,lastTx,readStart,clock.getAsLong());
            if(stop.getAsBoolean()||nextBudget<=Mems2jIacMaintenance.MARGIN_MS||e.attempts>=e.limit){e.reason="Limite de maintien atteinte";break;}
            long nextExpiry=Math.min(deadline,clock.getAsLong()+nextBudget);
            stopped=Mems2jWorkshop.engineStopped(boundedRead(tx,0x09,nextExpiry,stop,clock));
            if(!stopped){e.reason="Régime nul perdu";break;}
            state=decodeState(l,boundedRam(tx,l.flags,l.maskAddress+4-l.flags,nextExpiry,stop,clock));
            if(state==null||!state.exclusive()){
                // A fresh normal mask after a previously observed exclusive
                // force is evidence of natural release. No B2 stop needed.
                e.naturalRelease=state!=null&&state.normal()&&state.mask==0&&!e.ambiguous;
                e.reason=e.naturalRelease?"Retour normal spontané observé":"Forçage exclusif perdu";break;
            }
            previous=observed;observed=(short)KwpCodec.word(boundedRead(tx,0x12,nextExpiry,stop,clock),2);
            e.sample(observed,target,clock.getAsLong()-start);
        }
    }
    static void move(Mems2jWorkshop.Result r,Transport tx,String rom,BooleanSupplier stop,LongSupplier clock){move(r,tx,rom,stop,clock,x->{});}
    static void move(Mems2jWorkshop.Result r,Transport tx,String rom,BooleanSupplier stop,LongSupplier clock,Consumer<String> progress){
        Observation o=new Observation();Layout l=layout(rom);int wanted=-1,observed=-1;boolean positionReceived=false,releaseAck=false,normal=false;
        boolean maintained=r.request.action==Mems2jWorkshop.Action.IAC_MAINTAIN;
        boolean renewable=maintained||r.request.action==Mems2jWorkshop.Action.IAC_RENEW_RELATIVE||r.request.action==Mems2jWorkshop.Action.IAC_RENEW_ABSOLUTE;
        MaintenanceEvidence evidence=new MaintenanceEvidence();evidence.limit=maintained?Mems2jIacMaintenance.MAX_RENEWALS:1;
        try{
            if(stop.getAsBoolean())return;
            if(!Mems2jWorkshop.sessionGranted(tx.read(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400))){r.detail="Niveau de session 3 non confirmé";return;}
            observe(o,tx,l,stop);
            wanted=target(o,r.request);
            if(wanted<0||l==null){r.detail="Course, état stable ou cible calibrée non confirmés ; aucun déplacement demandé";return;}
            if(stop.getAsBoolean())return;
            State check=state(tx,l,stop);
            if(check==null||!check.normal()||check.mask!=0||check.moving||position(tx)!=o.initial||!stopped(tx)){
                r.detail="État initial modifié ; aucune commande";return;
            }
            tx.prepare();if(stop.getAsBoolean())return;
            long start=clock.getAsLong(),deadline=start+(maintained?Mems2jIacMaintenance.HOLD_MS:1000);
            r.attempted=true;byte[] expected=Hex.bytes(0x70,0xb2);
            r.ack=tx.active(force(wanted,o.course),expected,Math.min(deadline,clock.getAsLong()+500));
            r.acknowledged=Arrays.equals(r.ack,expected);r.refused=Mems2jLearnedSettings.refused(r.ack,0x30);
            if(!r.acknowledged||stop.getAsBoolean())return;
            if(renewable){
                maintain(evidence,o,wanted,l,tx,stop,clock,start,deadline,progress);
                return;
            }
            // Do not renew B2. During this brief hold use only addressed 61
            // replies; 23 has no echoed address and is avoided until release.
            while(!stop.getAsBoolean()&&clock.getAsLong()+100<deadline){
                byte[] rpm=tx.active(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),Math.min(deadline,clock.getAsLong()+250));
                if(!Mems2jWorkshop.engineStopped(rpm)||stop.getAsBoolean()||clock.getAsLong()+100>=deadline)break;
                byte[] pos=tx.active(Hex.bytes(0x21,0x12),Hex.bytes(0x61,0x12),Math.min(deadline,clock.getAsLong()+250));
                if(pos==null||pos.length<4||!KwpCodec.prefix(pos,Hex.bytes(0x61,0x12)))break;
                int next=(short)KwpCodec.word(pos,2);
                // No claim of target if the estimated position strays or reverses.
                int prior=positionReceived?observed:o.initial;
                if(wanted>o.initial?(next<prior||next>wanted):(next>prior||next<wanted))break;
                observed=next;positionReceived=true;if(next==wanted)break;
            }
        }catch(IOException|RuntimeException e){r.detail="Échange IAC interrompu : "+e.getMessage();r.failed=!stop.getAsBoolean();}
        finally{
            boolean natural=renewable&&evidence.naturalRelease&&r.acknowledged&&!evidence.ambiguous&&!tx.unresolved();
            if(natural){normal=true;}
            else if(r.attempted&&!r.refused){
                try{r.cleanupReply=tx.release(longRelease(),Hex.bytes(0x70,0xb2));releaseAck=Arrays.equals(r.cleanupReply,Hex.bytes(0x70,0xb2))&&!tx.releaseAmbiguous()&&!evidence.ambiguous;}
                catch(IOException|RuntimeException e){r.detail+=" · Libération non reçue";}
                if(!tx.unresolved()&&l!=null)try{
                    State end=decodeState(l,tx.ram(l.flags,l.maskAddress+4-l.flags,true));normal=end!=null&&end.normal()&&end.mask==0;
                }catch(IOException|RuntimeException e){r.detail+=" · Relecture logique finale absente";}
                // Two B2 acknowledgements have identical payload; missing start
                // ACK cannot be converted into a confirmed release.
                r.failed|=!r.acknowledged||!releaseAck||!normal||tx.unresolved();
            }
            r.failed|=tx.unresolved()||evidence.ambiguous;r.interrupted=stop.getAsBoolean();
            if(renewable){positionReceived=evidence.positionReceived;observed=evidence.observed;}
            r.detail+=(r.detail.isEmpty()?"":" · ")+(!r.attempted?"B2 non envoyé":r.refused?"B2 refusé":r.acknowledged?"B2 acquitté":"Départ non confirmé")+
                (wanted<0?"":" · cible "+wanted/2.0+" pas")+(positionReceived?" · position estimée observée "+observed/2.0+" pas"+(observed==wanted?" · cible estimée atteinte":" · cible estimée non atteinte"):" · déplacement non observé")+
                (natural?" · libération naturelle vérifiée, aucune demande de libération supplémentaire":r.attempted&&!r.refused?" · libération "+(releaseAck?"acquittée":"NON CONFIRMÉE")+" · retour logique "+(normal?"observé":"NON CONFIRMÉ"):"")+
                (renewable?evidence.summary()+" · Fenêtre hôte maximale "+(maintained?"3 s":"1 s")+", sans réarmement du délai.":" · Aucun renouvellement")+" · Aucune preuve de mouvement physique.";
        }
    }
    static void observeResult(Mems2jWorkshop.Result r,Transport tx,String rom,BooleanSupplier stop){
        Observation o=new Observation();
        try{observe(o,tx,layout(rom),stop);}
        catch(IOException|RuntimeException e){r.detail=String.valueOf(e.getMessage());r.failed=!stop.getAsBoolean();}
        finally{r.interrupted=stop.getAsBoolean();r.failed|=tx.unresolved();r.detail=(r.detail.isEmpty()?"":r.detail+" · ")+o.summary();}
    }
}
