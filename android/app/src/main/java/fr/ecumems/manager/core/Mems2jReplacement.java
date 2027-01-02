package fr.ecumems.manager.core;

import java.io.*;

/** State of a guided, normal replacement. Never sends ECU commands.
 * ROM information is corroboration, not proof of a physical module or of compatibility.
 * All physical checks are explicit operator attestations. */
public final class Mems2jReplacement {
    public enum Stage { IDLE, ASSOCIATING, CHECK_REQUIRED, VERIFYING, SIGNAL_OBSERVED, COMPLETE, UNCONFIRMED }
    private Stage stage=Stage.IDLE;
    private long originalSession,verificationSession;
    private String originalRom="",reference="",compatibility="";
    private boolean learningObserved,signalObserved,physicalReported,normalStart,normalProtection;
    private long updatedAt;
    private static final int SNAPSHOT_VERSION=1,MAX_BYTES=2048;
    public Stage stage(){return stage;}
    public String reference(){return reference;}
    public String compatibility(){return compatibility;}
    public boolean learningObserved(){return learningObserved;}
    public boolean signalObserved(){return signalObserved;}
    public boolean physicalReported(){return physicalReported;}
    public boolean normalStart(){return normalStart;}
    public boolean normalProtection(){return normalProtection;}
    public long lastSession(){return Math.max(originalSession,verificationSession);}
    public long updatedAt(){return updatedAt;}
    private void touch(){updatedAt=System.currentTimeMillis();}
    public boolean idle(){return stage==Stage.IDLE;}
    public boolean inFlight(){return stage==Stage.ASSOCIATING||stage==Stage.VERIFYING;}
    private static String clean(String s){return s==null?"":s.trim();}
    private static boolean validText(String s){return !s.isEmpty()&&s.length()<=80&&!s.chars().anyMatch(Character::isISOControl);}
    public boolean begin(long session,String rom,String reference,String compatibility,boolean authorized,boolean compatible,boolean remoteReady){
        String ref=clean(reference),proof=clean(compatibility),romValue=clean(rom);
        if(!idle()||session<=0||session>=Long.MAX_VALUE||!validText(ref)||!validText(proof)||(!romValue.isEmpty()&&!validText(romValue))||!authorized||!compatible||!remoteReady)return false;
        this.reference=ref;this.compatibility=proof;originalRom=romValue;originalSession=session;
        stage=Stage.ASSOCIATING;touch();return true;
    }
    public void associationResult(long session,boolean observed){
        if(stage!=Stage.ASSOCIATING||session!=originalSession)return;
        learningObserved=observed;stage=Stage.CHECK_REQUIRED;touch();
    }
    public boolean canVerify(long session,String rom){
        if(stage!=Stage.CHECK_REQUIRED||session<=originalSession||session>=Long.MAX_VALUE)return false;
        // Never block ordinary communication by firmware. An available known ROM
        // must agree before it can corroborate this particular replacement.
        return originalRom.isEmpty()||originalRom.equals(clean(rom));
    }
    public boolean verify(long session,String rom,boolean cycleDone,boolean sameModules,boolean remoteReady){
        if(!canVerify(session,rom)||!cycleDone||!sameModules||!remoteReady)return false;
        verificationSession=session;stage=Stage.VERIFYING;touch();return true;
    }
    public void signalResult(long session,boolean observed){
        if(stage!=Stage.VERIFYING||session!=verificationSession)return;
        signalObserved=observed;
        stage=observed&&learningObserved?Stage.SIGNAL_OBSERVED:Stage.UNCONFIRMED;touch();
    }
    public void interrupted(){
        if(stage==Stage.ASSOCIATING){learningObserved=false;stage=Stage.CHECK_REQUIRED;touch();}
        else if(stage==Stage.VERIFYING){signalObserved=false;stage=Stage.UNCONFIRMED;touch();}
    }
    /** A reported physical check is separate from the electronic observation. */
    public boolean physicalResult(boolean normalStart,boolean normalProtection){
        if(stage!=Stage.SIGNAL_OBSERVED)return false;
        physicalReported=true;this.normalStart=normalStart;this.normalProtection=normalProtection;
        stage=normalStart&&normalProtection?Stage.COMPLETE:Stage.UNCONFIRMED;touch();return true;
    }
    public boolean reset(){
        if(inFlight())return false;
        stage=Stage.IDLE;originalSession=verificationSession=0;
        originalRom=reference=compatibility="";learningObserved=signalObserved=physicalReported=normalStart=normalProtection=false;updatedAt=0;return true;
    }
    /** Bounded local tracking record, not ECU memory or a command file. */
    public byte[] snapshot()throws IOException{
        ByteArrayOutputStream bytes=new ByteArrayOutputStream();
        try(DataOutputStream out=new DataOutputStream(bytes)){
            out.writeInt(SNAPSHOT_VERSION);out.writeUTF(stage.name());
            out.writeLong(originalSession);out.writeLong(verificationSession);out.writeLong(updatedAt);
            out.writeUTF(originalRom);out.writeUTF(reference);out.writeUTF(compatibility);
            out.writeBoolean(learningObserved);out.writeBoolean(signalObserved);out.writeBoolean(physicalReported);
            out.writeBoolean(normalStart);out.writeBoolean(normalProtection);
        }
        byte[] data=bytes.toByteArray();if(data.length>MAX_BYTES)throw new IOException("Replacement record too large");return data;
    }
    private static boolean bool(DataInputStream in)throws IOException{
        int b=in.readUnsignedByte();if(b>1)throw new IOException("Invalid flag");return b==1;
    }
    private boolean validSnapshot(){
        if(stage==Stage.IDLE)return originalSession==0&&verificationSession==0&&updatedAt==0&&originalRom.isEmpty()&&reference.isEmpty()&&compatibility.isEmpty()&&!learningObserved&&!signalObserved&&!physicalReported&&!normalStart&&!normalProtection;
        if(originalSession<=0||originalSession>=Long.MAX_VALUE||updatedAt<=0||!validText(reference)||!validText(compatibility)||(!originalRom.isEmpty()&&!validText(originalRom)))return false;
        if(!physicalReported&&(normalStart||normalProtection))return false;
        switch(stage){
            case ASSOCIATING:return verificationSession==0&&!learningObserved&&!signalObserved&&!physicalReported;
            case CHECK_REQUIRED:return verificationSession==0&&!signalObserved&&!physicalReported;
            default:if(verificationSession<=originalSession||verificationSession>=Long.MAX_VALUE)return false;
        }
        switch(stage){
            case VERIFYING:return !signalObserved&&!physicalReported;
            case SIGNAL_OBSERVED:return learningObserved&&signalObserved&&!physicalReported;
            case COMPLETE:return learningObserved&&signalObserved&&physicalReported&&normalStart&&normalProtection;
            case UNCONFIRMED:return physicalReported?learningObserved&&signalObserved&&!(normalStart&&normalProtection):!(learningObserved&&signalObserved);
            default:return false;
        }
    }
    /** An in-flight record is never resumed automatically. Only the diagnostic
     * path remains after interrupted pairing; interrupted verification is unconfirmed. */
    public static Mems2jReplacement restore(byte[] data)throws IOException{
        if(data==null||data.length==0||data.length>MAX_BYTES)throw new IOException("Invalid replacement record size");
        Mems2jReplacement r=new Mems2jReplacement();
        try(DataInputStream in=new DataInputStream(new ByteArrayInputStream(data))){
            if(in.readInt()!=SNAPSHOT_VERSION)throw new IOException("Unsupported replacement record");
            try{r.stage=Stage.valueOf(in.readUTF());}catch(IllegalArgumentException ex){throw new IOException("Unknown replacement stage",ex);}
            r.originalSession=in.readLong();r.verificationSession=in.readLong();r.updatedAt=in.readLong();
            r.originalRom=in.readUTF();r.reference=in.readUTF();r.compatibility=in.readUTF();
            r.learningObserved=bool(in);r.signalObserved=bool(in);r.physicalReported=bool(in);r.normalStart=bool(in);r.normalProtection=bool(in);
            if(in.read()!=-1||!r.validSnapshot())throw new IOException("Inconsistent replacement record");
        }
        r.interrupted();return r;
    }
}
