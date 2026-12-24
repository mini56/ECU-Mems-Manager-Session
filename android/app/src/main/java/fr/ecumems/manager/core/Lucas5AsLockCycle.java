package fr.ecumems.manager.core;
import java.io.IOException;

/** Manual, non-timed motor-output tests from Lucas5AsProtocol::LockOutputCycle.
 * No assumed energisation duration. Retain the output if START/STOP is uncertain.
 */
public final class Lucas5AsLockCycle {
    public enum Output {
        UNLOCK(1,"Déverrouillage des portes"),LOCK(3,"Verrouillage des portes"),SUPERLOCK(7,"Superverrouillage");
        final int code;final String label;
        Output(int code,String label){this.code=code;this.label=label;}
        int start(){return 0x30|code;}int stop(){return 0x20|code;}
        @Override public String toString(){return label;}
    }
    interface Send{void send(int command)throws IOException;}
    private Output active;
    public Output possiblyActive(){return active;}
    public boolean begin(Output output,Send send){
        if(active!=null||output==null)return false;
        active=output;
        try{send.send(output.start());return true;}catch(IOException e){return false;}
    }
    public boolean finish(Send send){
        if(active==null)return false;
        try{send.send(active.stop());active=null;return true;}catch(IOException e){return false;}
    }
}
