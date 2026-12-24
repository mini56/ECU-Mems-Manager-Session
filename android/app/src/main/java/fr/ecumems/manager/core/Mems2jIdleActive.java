package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** Running-engine workshop observations and bounded B5 override. Deliberately
 * separate from stopped-engine B2 and normal polling. */
final class Mems2jIdleActive {
    private Mems2jIdleActive(){}
    static final int B5=0xb5;
    static final long B5_MASK=1L<<21;
    static final long ACTIVE_MS=15000;
    static final int ACTIVE_LIMIT=60;
    static final class Snapshot{
        int rpm,position,switches,outputs,engine,error,correction;
        boolean complete,settings;
        boolean safe(int min,int max){return complete&&rpm>=min&&rpm<=max&&position>=0&&(switches&9)==0&&(outputs&0x0238)==0;}
        boolean closedLoop(){return settings&&(engine&1)!=0;}
        boolean zeroCorrection(){return settings&&correction==0;}
        String summary(){return rpm+" tr/min, position estimée "+position/2.0+" pas"+(settings?", correction "+correction+" tr/min, écart "+error+" tr/min":"");}
    }
    static final class ForceMask{
        final long mask,value;
        ForceMask(long mask,long value){this.mask=mask;this.value=value;}
        boolean b5(){return mask==B5_MASK&&(value&B5_MASK)!=0;}
        boolean normal(){return mask==0;}
    }
    static ForceMask decodeMask(byte[] p){return p!=null&&p.length==9&&Hex.u(p[0])==0x63?new ForceMask(Mems2jIac.u32(p,1),Mems2jIac.u32(p,5)):null;}
    static byte[] read(Mems2jIac.Transport tx,int id,int length,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        if(stop.getAsBoolean()||clock.getAsLong()>=deadline)throw new IOException("Observation ralenti interrompue");
        byte[] p=tx.active(Hex.bytes(0x21,id),Hex.bytes(0x61,id),Math.min(deadline,clock.getAsLong()+400));
        if(p==null||p.length<length||!KwpCodec.prefix(p,Hex.bytes(0x61,id)))throw new IOException("Réponse ralenti 61/"+Integer.toHexString(id)+" non qualifiée");
        return p;
    }
    static Snapshot snapshot(Mems2jIac.Transport tx,boolean settings,boolean positionFirst,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        Snapshot s=new Snapshot();
        if(positionFirst)s.position=(short)KwpCodec.word(read(tx,0x12,4,deadline,stop,clock),2);
        s.rpm=(short)KwpCodec.word(read(tx,0x09,4,deadline,stop,clock),2);
        s.switches=Hex.u(read(tx,0x0f,3,deadline,stop,clock)[2]);
        s.outputs=KwpCodec.word(read(tx,0x15,4,deadline,stop,clock),2);
        if(!positionFirst)s.position=(short)KwpCodec.word(read(tx,0x12,4,deadline,stop,clock),2);
        if(settings){
            s.engine=Hex.u(read(tx,0x14,3,deadline,stop,clock)[2]);
            s.error=(short)KwpCodec.word(read(tx,0x21,4,deadline,stop,clock),2);
            byte[] p=read(tx,0x3a,8,deadline,stop,clock);
            if(!Mems2jLearnedSettings.full(p))throw new IOException("Corrections non qualifiées");
            s.correction=(short)KwpCodec.word(p,4);s.settings=true;
        }
        s.complete=!stop.getAsBoolean()&&clock.getAsLong()<=deadline;return s;
    }
    static ForceMask mask(Mems2jIac.Transport tx,Mems2jIac.Layout l,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        if(l==null||stop.getAsBoolean()||clock.getAsLong()>=deadline)return null;
        return decodeMask(tx.ramBounded(l.maskAddress,8,deadline));
    }
    static boolean stepLimit(int n){return n==13||n==25||n==50;}
    static int availableSteps(int first,int course,int requested){
        return stepLimit(requested)&&course>0&&course<=32767&&first>=0&&first+2<=course?Math.min(requested,(course-first)/2):0;
    }
    static boolean validStepSample(int first,int previous,int observed,int target){
        return first>=0&&previous>=first&&observed>=previous&&observed<=target;
    }
    static boolean riseReached(double baseline,int rpm,int first,int observed){return observed>first&&rpm-baseline>=200;}
    static boolean finalMeanRestored(double baseline,double mean,Snapshot last){
        return last!=null&&mean>=0&&mean<=1000&&Math.abs(mean-baseline)<=50&&last.safe(500,1000)&&last.closedLoop()&&last.zeroCorrection()&&Math.abs(last.rpm-baseline)<=50;
    }
    private static byte[] qualifiedRam(Mems2jIac.Transport tx,int address,int n,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        if(stop.getAsBoolean()||clock.getAsLong()>=deadline)throw new IOException("Observation RAM interrompue");
        byte[] p=tx.ramBounded(address,n,deadline);
        if(p==null||p.length!=n+1||Hex.u(p[0])!=0x63)throw new IOException("Fenêtre RAM non qualifiée");
        return p;
    }
    private static Mems2jIac.State state(Mems2jIac.Transport tx,Mems2jIac.Layout l,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        return Mems2jIac.decodeState(l,qualifiedRam(tx,l.flags,l.maskAddress+4-l.flags,deadline,stop,clock));
    }
    private static Mems2jIac.State cleanupState(Mems2jIac.Transport tx,Mems2jIac.Layout l)throws IOException{
        return Mems2jIac.decodeState(l,tx.ram(l.flags,l.maskAddress+4-l.flags,true));
    }
    private static boolean normal(Mems2jIac.State s){return s!=null&&s.normal()&&s.mask==0;}
    private static void waitInterval(Mems2jWorkshop.Pause pause,long intervalStart,int ms,long deadline,BooleanSupplier stop,LongSupplier clock)throws IOException{
        while(!stop.getAsBoolean()&&clock.getAsLong()<deadline&&clock.getAsLong()-intervalStart<ms){
            long left=Math.min(deadline-clock.getAsLong(),ms-(clock.getAsLong()-intervalStart));
            if(left<=0)break;pause.pause((int)Math.min(25,left));
        }
    }
    static void runStepper(Mems2jWorkshop.Result r,Mems2jIac.Transport tx,String rom,BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress){
        Mems2jIac.Layout l=Mems2jIac.layout(rom);
        boolean possibleForce=false,ambiguous=false,released=false,restored=false,rise=false,limitObserved=false,sawExclusive=false;
        int samples=0,finalCount=0,first=-1,lastPosition=-1,limit=0,course=0,timeout=0;
        double baseline=Double.NaN,peak=Double.NaN,finalMean=Double.NaN;
        String reason="Conditions initiales non confirmées";byte[] expected=Hex.bytes(0x70,0xb2);Snapshot last=null;
        try{
            int requested=r.request.channel;
            if(!stepLimit(requested)||l==null){reason="Limite de pas ou disposition mémoire non corroborée";return;}
            long preflight=clock.getAsLong()+6000;
            if(stop.getAsBoolean()||!tx.prepareBounded(preflight))return;
            Snapshot initial=snapshot(tx,true,false,preflight,stop,clock);
            if(!initial.safe(500,1000)||!initial.closedLoop()||!initial.zeroCorrection())return;
            long base=Mems2jIac.u32(qualifiedRam(tx,l.ptr,4,preflight,stop,clock),1);
            int ca=Mems2jIac.calibrationAddress(base,l.course),fo=Mems2jIac.calibrationAddress(base,l.force),to=Mems2jIac.calibrationAddress(base,l.timeout);
            if(ca<0||fo<0||to<0){reason="Pointeur calibration non qualifié";return;}
            course=KwpCodec.word(qualifiedRam(tx,ca,2,preflight,stop,clock),1);
            int force=KwpCodec.word(qualifiedRam(tx,fo,2,preflight,stop,clock),1);
            timeout=KwpCodec.word(qualifiedRam(tx,to,2,preflight,stop,clock),1);
            if(base!=Mems2jIac.u32(qualifiedRam(tx,l.ptr,4,preflight,stop,clock),1)||course<=0||course>32767||force!=65535||timeout<30||timeout>100){
                reason="Calibration active ou temporisateur natif non qualifiés";return;
            }
            long baselineDeadline=clock.getAsLong()+8000;
            int sum=0,low=32767,high=0;
            for(int n=0;n<10;n++){
                long sampleStart=clock.getAsLong();initial=snapshot(tx,false,false,baselineDeadline,stop,clock);
                if(!initial.safe(500,1000)){reason="Conditions de référence perdues";return;}
                sum+=initial.rpm;low=Math.min(low,initial.rpm);high=Math.max(high,initial.rpm);
                if(n<9)waitInterval(pause,sampleStart,200,baselineDeadline,stop,clock);
            }
            if(stop.getAsBoolean()||clock.getAsLong()>=baselineDeadline||high-low>50){reason="Référence ralenti instable";return;}
            baseline=sum/10.0;peak=baseline;
            long verify=clock.getAsLong()+5000;
            r.sessionGranted=Mems2jWorkshop.sessionGranted(read(tx,0x18,3,verify,stop,clock));
            if(!r.sessionGranted){reason="Niveau de session 3 non reçu";return;}
            ForceMask before=mask(tx,l,verify,stop,clock);Mems2jIac.State control=state(tx,l,verify,stop,clock);
            initial=snapshot(tx,true,false,verify,stop,clock);
            // Revalidate the calibration pointer at the mutation boundary.
            if(before==null||!before.normal()||!normal(control)||!initial.safe(500,1000)||!initial.closedLoop()||!initial.zeroCorrection()||
               Math.abs(initial.rpm-baseline)>50||base!=Mems2jIac.u32(qualifiedRam(tx,l.ptr,4,verify,stop,clock),1)){
                reason="État initial ou calibration modifiés";return;
            }
            first=initial.position;lastPosition=first;limit=availableSteps(first,course,requested);
            if(limit==0){reason="Pas d’ouverture disponible dans la course calibrée";return;}
            if(stop.getAsBoolean()||!tx.prepareBounded(verify)||stop.getAsBoolean())return;
            long deadline=clock.getAsLong()+ACTIVE_MS,previousExpiry=deadline;
            reason="Limite de durée ou de course";
            for(int n=1;n<=limit&&!stop.getAsBoolean()&&clock.getAsLong()<deadline;n++){
                // No new command after the native timer budget from the previous TX.
                if(clock.getAsLong()>=previousExpiry||!tx.prepareBounded(previousExpiry)||stop.getAsBoolean()||clock.getAsLong()>=previousExpiry){
                    reason="Marge native expirée avant nouveau pas";break;
                }
                int target=first+2*n;long sent=clock.getAsLong();
                long nativeExpiry=Math.min(deadline,sent+timeout*10L-100);
                long commandDeadline=Math.min(previousExpiry,Math.min(nativeExpiry,sent+400));
                if(sent>=commandDeadline){reason="Marge native insuffisante";break;}
                boolean prior=possibleForce;r.attempted=true;possibleForce=true;ambiguous=true;
                byte[] ack=tx.active(Mems2jIac.force(target,course),expected,commandDeadline);
                r.ack=ack;boolean accepted=Arrays.equals(ack,expected),refused=Mems2jLearnedSettings.refused(ack,0x30);
                r.acknowledged|=accepted;r.refused=!prior&&refused;ambiguous=!accepted&&!refused;
                if(refused)possibleForce=prior;
                if(!accepted){reason=refused?"B2 refusé":"Acquittement B2 non confirmé";break;}
                if(n==limit)waitInterval(pause,sent,150,nativeExpiry,stop,clock);
                if(stop.getAsBoolean()||clock.getAsLong()>=nativeExpiry){reason="Budget natif expiré";break;}
                // RPM follows position in the same contiguous observation.
                last=snapshot(tx,false,true,nativeExpiry,stop,clock);
                if(!last.safe(500,1300)){reason="Conditions de ralenti ou régime maximal perdus";break;}
                Mems2jIac.State during=state(tx,l,nativeExpiry,stop,clock);
                if(during==null||!during.exclusive()){reason="Forçage B2 exclusif non confirmé";break;}
                sawExclusive=true;
                if(!validStepSample(first,lastPosition,last.position,target)){reason="Position estimée non progressive ou hors cible";break;}
                lastPosition=last.position;peak=Math.max(peak,last.rpm);samples++;
                progress.accept("DDBR5201 actif · "+samples+" pas observé(s) · "+last.summary()+" · hausse "+(last.rpm-baseline)+" tr/min");
                if(riseReached(baseline,last.rpm,first,lastPosition)){rise=true;reason="Hausse de 200 tr/min reçue";break;}
                if(n==limit){limitObserved=lastPosition==target&&limit==requested;reason=limitObserved?"Limite de pas constructeur observée":"Cible ou limite constructeur non atteinte";break;}
                waitInterval(pause,sent,150,nativeExpiry,stop,clock);
                if(clock.getAsLong()>=nativeExpiry||lastPosition!=target){reason="Marge native ou arrivée cible non confirmée";break;}
                previousExpiry=nativeExpiry;
            }
        }catch(IOException|RuntimeException e){reason="Observation interrompue : "+e.getMessage();r.failed=!stop.getAsBoolean();}
        finally{
            if(possibleForce){
                try{
                    // Natural expiration is accepted only after an observed active
                    // exclusive B2 and a new normal state, never on a delay alone.
                    if(!ambiguous&&sawExclusive&&!tx.unresolved())released=normal(cleanupState(tx,l));
                }catch(IOException|RuntimeException e){reason+=" · État avant libération non reçu";}
                if(!released){
                    try{
                        boolean releaseAck=Arrays.equals(tx.release(Mems2jIac.longRelease(),expected),expected)&&!tx.releaseAmbiguous();
                        if(!tx.unresolved())released=!ambiguous&&releaseAck&&normal(cleanupState(tx,l));
                    }catch(IOException|RuntimeException e){reason+=" · Libération non vérifiée";}
                }
                r.failed|=!released||ambiguous||tx.unresolved();
                if(released&&!stop.getAsBoolean()){
                    try{
                        pause.pause(2000);long finalDeadline=clock.getAsLong()+8000;int finalSum=0;
                        if(tx.prepareBounded(finalDeadline)){
                            for(int n=0;n<10&&!stop.getAsBoolean()&&clock.getAsLong()<finalDeadline;n++){
                                long start=clock.getAsLong();last=snapshot(tx,n==9,false,finalDeadline,stop,clock);
                                if(!last.safe(500,1000))break;
                                finalSum+=last.rpm;finalCount++;
                                if(n<9)waitInterval(pause,start,200,finalDeadline,stop,clock);
                            }
                        }
                        if(finalCount==10&&!stop.getAsBoolean()&&clock.getAsLong()<=finalDeadline){
                            finalMean=finalSum/10.0;restored=finalMeanRestored(baseline,finalMean,last);
                        }
                    }catch(IOException|RuntimeException e){reason+=" · Échantillons finaux interrompus";}
                }
            }
            r.failed|=tx.unresolved();r.interrupted=stop.getAsBoolean();
            boolean complete=released&&restored&&(rise||limitObserved)&&!r.failed&&!r.interrupted;
            r.idleAdvice=Mems2jIdleFollowUp.stepper(complete,r.attempted,released,rise,r.interrupted,r.failed);
            r.detail=reason+" · "+samples+" échantillon(s) actifs, limite "+limit+"/"+r.request.channel+" pas"+
                (Double.isNaN(baseline)?"":" · régime moyen initial "+baseline+" tr/min, pic "+peak+", hausse "+(peak-baseline))+
                (lastPosition<0?"":" · dernière position active estimée "+lastPosition/2.0+" pas")+
                (possibleForce?" · libération "+(released?"vérifiée":"NON CONFIRMÉE"):" · Aucun forçage confirmé")+
                " · retour final "+finalCount+"/10"+(Double.isNaN(finalMean)?"":" · moyenne "+finalMean+" tr/min")+
                " · "+(complete?(rise?"Hausse et retour observés":"Limite de pas sans hausse de 200 tr/min, retour observé"):"Parcours non concluant")+
                " · "+Mems2jVehicleReferences.initialPosition(r.request.topology,first,complete)+" · Le logiciel n’atteste pas le mouvement mécanique.";
        }
    }
    static void runB5(Mems2jWorkshop.Result r,Mems2jIac.Transport tx,String rom,BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress){runB5(r,tx,rom,stop,()->false,clock,pause,progress);}
    static void runB5(Mems2jWorkshop.Result r,Mems2jIac.Transport tx,String rom,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress){
        Mems2jIac.Layout l=Mems2jIac.layout(rom);
        boolean possibleForce=false,ambiguous=false,released=false,restored=false,lostIdleConditions=false;
        int samples=0,stableTarget=0,qualifiedPosition=-1;Snapshot initial=null,last=null,finalState=null;String reason="Conditions initiales non confirmées";byte[] expected=Hex.bytes(0x70,B5);
        try{
            if(l==null){reason="Disposition du masque de forçage non corroborée ; lecture normale disponible";return;}
            long preflight=clock.getAsLong()+5000;
            if(stop.getAsBoolean()||!tx.prepareBounded(preflight))return;
            initial=snapshot(tx,true,false,preflight,stop,clock);
            if(!initial.safe(501,1000)||!initial.zeroCorrection())return;
            r.sessionGranted=Mems2jWorkshop.sessionGranted(read(tx,0x18,3,preflight,stop,clock));if(!r.sessionGranted){reason="Niveau 3 non reçu";return;}
            ForceMask before=mask(tx,l,preflight,stop,clock);
            if(before==null||!before.normal()){reason="Masque initial non nul ou absent";return;}
            long deadline=clock.getAsLong()+ACTIVE_MS;
            reason="Limite de temps ou échantillons";
            for(int n=0;n<ACTIVE_LIMIT&&!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()<deadline;n++){
                last=snapshot(tx,false,false,deadline,stop,clock);
                if(!last.safe(501,1000)){lostIdleConditions=true;reason="Conditions de ralenti perdues";break;}
                if(possibleForce){
                    ForceMask still=mask(tx,l,deadline,stop,clock);
                    if(still==null||!still.b5()){reason="Forçage B5 exclusif perdu ; aucun redémarrage";break;}
                }
                if(stop.getAsBoolean()||finish.getAsBoolean()||!tx.prepareBounded(deadline)||stop.getAsBoolean()||finish.getAsBoolean())break;
                r.attempted=true;boolean beforePossible=possibleForce;possibleForce=true;ambiguous=true;
                byte[] ack=tx.active(Hex.bytes(0x30,B5,0xff),expected,Math.min(deadline,clock.getAsLong()+400));
                r.ack=ack;boolean accepted=Arrays.equals(ack,expected),refused=Mems2jLearnedSettings.refused(ack,0x30);
                r.acknowledged|=accepted;r.refused=!beforePossible&&refused;ambiguous=!accepted&&!refused;
                if(refused)possibleForce=beforePossible;
                if(!accepted){reason=refused?"B5 refusé":"Acquittement B5 non confirmé";break;}
                if(stop.getAsBoolean()||clock.getAsLong()>=deadline)break;
                last=snapshot(tx,false,false,deadline,stop,clock);
                if(!last.safe(501,1000)){lostIdleConditions=true;reason="Conditions perdues après demande B5";break;}
                ForceMask active=mask(tx,l,deadline,stop,clock);
                if(active==null||!active.b5()){reason="Masque B5 exclusif non confirmé";break;}
                samples++;qualifiedPosition=last.position;stableTarget=Mems2jVehicleReferences.stopPosition(r.request.topology,qualifiedPosition)==0?stableTarget+1:0;
                progress.accept("DDBR5203 · "+samples+" mesure(s) qualifiée(s) · "+last.summary()+" · "+Mems2jVehicleReferences.stopDescription(r.request.topology,qualifiedPosition)+" · Dans la cible : "+stableTarget+" mesure(s) consécutive(s)");
                if(!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()+25<deadline)pause.pause(25);
            }
            if(finish.getAsBoolean()&&!stop.getAsBoolean()&&reason.equals("Limite de temps ou échantillons"))reason="Fin demandée par l’opérateur";
        }catch(IOException|RuntimeException e){reason="Observation interrompue : "+e.getMessage();r.failed=!stop.getAsBoolean();}
        finally{
            if(possibleForce){
                try{
                    byte[] release=tx.release(Hex.bytes(0x30,B5,0),expected);
                    boolean releaseAck=Arrays.equals(release,expected)&&!tx.releaseAmbiguous();
                    // B5/00 can be refused. A fresh zero mask, not the delay or ACK,
                    // is the release witness after the native expiry interval.
                    pause.pause(1000);
                    if(!tx.unresolved()){
                        ForceMask end=decodeMask(tx.ram(l.maskAddress,8,true));
                        released=end!=null&&end.normal();
                    }
                    reason+=" · Libération B5 "+(releaseAck?"acquittée":"non acquittée")+" · masque final "+(released?"nul reçu":"non confirmé");
                }catch(IOException|RuntimeException e){reason+=" · Libération non vérifiée : "+e.getMessage();}
                r.failed|=!released||ambiguous||tx.unresolved();
                if(released&&!ambiguous){
                    try{
                        pause.pause(2000);long finalDeadline=clock.getAsLong()+6000;
                        if(tx.prepareBounded(finalDeadline)){
                            // Local operator stop ends forcing, not the read-only return check.
                            finalState=snapshot(tx,true,false,finalDeadline,()->false,clock);
                            restored=finalState.safe(501,1000)&&finalState.closedLoop()&&finalState.zeroCorrection();
                        }
                    }catch(IOException|RuntimeException e){reason+=" · Ralenti final non observé";}
                }
            }
            r.failed|=tx.unresolved();r.interrupted=stop.getAsBoolean();
            boolean targetFinished=stableTarget>=2&&released&&restored&&!r.failed&&!r.interrupted&&reason.startsWith("Fin demandée par l’opérateur");
            r.idleAdvice=Mems2jIdleFollowUp.throttle(lostIdleConditions,last!=null&&last.complete,last!=null&&(last.switches&1)==0,possibleForce,released,targetFinished,r.interrupted,r.failed);
            r.detail=reason+" · "+samples+" échantillon(s) sous forçage logique confirmé"+
                (initial==null?"":" · Initial : "+initial.summary())+(last==null?"":" · Dernier : "+last.summary())+
                (finalState==null?"":" · Final : "+finalState.summary())+
                (possibleForce?" · Retour ralenti "+(restored?"observé":"non confirmé"):" · Aucun forçage confirmé")+
                " · "+Mems2jVehicleReferences.stopDescription(r.request.topology,qualifiedPosition)+(targetFinished?" · Cible observée à la dernière série, fin manuelle et retour logique observés":" · Cible ou retour non qualifié")+
                " · Contrôle mécanique distinct ; pas de réglage de la mémoire d’apprentissage.";
        }
    }
}
