package fr.ecumems.manager.core;

/** State of a guided, normal replacement. Never sends ECU commands.
 * ROM information is corroboration, not proof of a physical module or of compatibility.
 * All physical checks are explicit operator attestations. */
public final class Mems2jReplacement {
    public enum Stage { IDLE, ASSOCIATING, CHECK_REQUIRED, VERIFYING, SIGNAL_OBSERVED, COMPLETE, UNCONFIRMED }
    private Stage stage=Stage.IDLE;
    private long originalSession,verificationSession;
    private String originalRom="",reference="",compatibility="";
    private boolean learningObserved,signalObserved;
    public Stage stage(){return stage;}
    public String reference(){return reference;}
    public String compatibility(){return compatibility;}
    public boolean learningObserved(){return learningObserved;}
    public boolean signalObserved(){return signalObserved;}
    public boolean idle(){return stage==Stage.IDLE;}
    public boolean inFlight(){return stage==Stage.ASSOCIATING||stage==Stage.VERIFYING;}
    private static String clean(String s){return s==null?"":s.trim();}
    private static boolean validText(String s){return !s.isEmpty()&&s.length()<=80&&!s.chars().anyMatch(Character::isISOControl);}
    public boolean begin(long session,String rom,String reference,String compatibility,boolean authorized,boolean compatible,boolean remoteReady){
        String ref=clean(reference),proof=clean(compatibility);
        if(!idle()||session<=0||!validText(ref)||!validText(proof)||!authorized||!compatible||!remoteReady)return false;
        this.reference=ref;this.compatibility=proof;originalRom=clean(rom);originalSession=session;
        stage=Stage.ASSOCIATING;return true;
    }
    public void associationResult(long session,boolean observed){
        if(stage!=Stage.ASSOCIATING||session!=originalSession)return;
        learningObserved=observed;stage=Stage.CHECK_REQUIRED;
    }
    public boolean canVerify(long session,String rom){
        if(stage!=Stage.CHECK_REQUIRED||session<=originalSession)return false;
        // Never block ordinary communication by firmware. An available known ROM
        // must agree before it can corroborate this particular replacement.
        return originalRom.isEmpty()||originalRom.equals(clean(rom));
    }
    public boolean verify(long session,String rom,boolean cycleDone,boolean sameModules,boolean remoteReady){
        if(!canVerify(session,rom)||!cycleDone||!sameModules||!remoteReady)return false;
        verificationSession=session;stage=Stage.VERIFYING;return true;
    }
    public void signalResult(long session,boolean observed){
        if(stage!=Stage.VERIFYING||session!=verificationSession)return;
        signalObserved=observed;
        stage=observed&&learningObserved?Stage.SIGNAL_OBSERVED:Stage.UNCONFIRMED;
    }
    public void interrupted(){
        if(stage==Stage.ASSOCIATING){learningObserved=false;stage=Stage.CHECK_REQUIRED;}
        else if(stage==Stage.VERIFYING){signalObserved=false;stage=Stage.UNCONFIRMED;}
    }
    /** A reported physical check is separate from the electronic observation. */
    public boolean physicalResult(boolean normalStart,boolean normalProtection){
        if(stage!=Stage.SIGNAL_OBSERVED)return false;
        stage=normalStart&&normalProtection?Stage.COMPLETE:Stage.UNCONFIRMED;return true;
    }
    public boolean reset(){
        if(inFlight())return false;
        stage=Stage.IDLE;originalSession=verificationSession=0;
        originalRom=reference=compatibility="";learningObserved=signalObserved=false;return true;
    }
}
