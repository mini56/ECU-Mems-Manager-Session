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
    static void runB5(Mems2jWorkshop.Result r,Mems2jIac.Transport tx,String rom,BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress){
        Mems2jIac.Layout l=Mems2jIac.layout(rom);
        boolean possibleForce=false,ambiguous=false,released=false,restored=false;
        int samples=0;Snapshot initial=null,last=null,finalState=null;String reason="Conditions initiales non confirmées";byte[] expected=Hex.bytes(0x70,B5);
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
            for(int n=0;n<ACTIVE_LIMIT&&!stop.getAsBoolean()&&clock.getAsLong()<deadline;n++){
                last=snapshot(tx,false,false,deadline,stop,clock);
                if(!last.safe(501,1000)){reason="Conditions de ralenti perdues";break;}
                if(possibleForce){
                    ForceMask still=mask(tx,l,deadline,stop,clock);
                    if(still==null||!still.b5()){reason="Forçage B5 exclusif perdu ; aucun redémarrage";break;}
                }
                if(stop.getAsBoolean()||!tx.prepareBounded(deadline)||stop.getAsBoolean())break;
                r.attempted=true;boolean beforePossible=possibleForce;possibleForce=true;ambiguous=true;
                byte[] ack=tx.active(Hex.bytes(0x30,B5,0xff),expected,Math.min(deadline,clock.getAsLong()+400));
                r.ack=ack;boolean accepted=Arrays.equals(ack,expected),refused=Mems2jLearnedSettings.refused(ack,0x30);
                r.acknowledged|=accepted;r.refused=!beforePossible&&refused;ambiguous=!accepted&&!refused;
                if(refused)possibleForce=beforePossible;
                if(!accepted){reason=refused?"B5 refusé":"Acquittement B5 non confirmé";break;}
                if(stop.getAsBoolean()||clock.getAsLong()>=deadline)break;
                last=snapshot(tx,false,false,deadline,stop,clock);
                if(!last.safe(501,1000)){reason="Conditions perdues après demande B5";break;}
                ForceMask active=mask(tx,l,deadline,stop,clock);
                if(active==null||!active.b5()){reason="Masque B5 exclusif non confirmé";break;}
                samples++;progress.accept("DDBR5203 · "+samples+" mesure(s) qualifiée(s) · "+last.summary());
                if(!stop.getAsBoolean()&&clock.getAsLong()+25<deadline)pause.pause(25);
            }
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
            r.detail=reason+" · "+samples+" échantillon(s) sous forçage logique confirmé"+
                (initial==null?"":" · Initial : "+initial.summary())+(last==null?"":" · Dernier : "+last.summary())+
                (finalState==null?"":" · Final : "+finalState.summary())+
                (possibleForce?" · Retour ralenti "+(restored?"observé":"non confirmé"):" · Aucun forçage confirmé")+
                " · Contrôle mécanique distinct ; pas de réglage de la mémoire d’apprentissage.";
        }
    }
}
