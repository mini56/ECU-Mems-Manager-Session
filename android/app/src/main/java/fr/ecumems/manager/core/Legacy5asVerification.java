package fr.ecumems.manager.core;
import java.io.*;

/** Local diagnostic evidence only. No ECU operations and no inference of physical authorization. */
public final class Legacy5asVerification {
    private Legacy5asVerification(){}
    public enum Match { NO_BASELINE, DIFFERENT_JOB, SAME_SESSION, INCONCLUSIVE, COMPARABLE }
    public static final class Evidence {
        public final int family;
        public final String job,session;
        public final RoscoSignalObservation.ObservedState state;
        public Evidence(int family,String job,String session,RoscoSignalObservation.ObservedState state){
            if(family<0||family>1||!validJob(job)||session==null||!session.matches("[A-Za-z0-9_-]{1,120}")||state==null)
                throw new IllegalArgumentException("Invalid diagnostic evidence");
            this.family=family;this.job=job.trim();this.session=session;this.state=state;
        }
        public boolean terminal(){return state!=RoscoSignalObservation.ObservedState.PENDING&&state!=RoscoSignalObservation.ObservedState.UNAVAILABLE;}
        public byte[] snapshot()throws IOException{
            ByteArrayOutputStream bytes=new ByteArrayOutputStream();
            try(DataOutputStream out=new DataOutputStream(bytes)){out.writeInt(1);out.writeInt(family);out.writeUTF(job);out.writeUTF(session);out.writeUTF(state.name());}
            return bytes.toByteArray();
        }
        public static Evidence restore(byte[] data)throws IOException{
            if(data==null||data.length==0||data.length>1200)throw new IOException("Invalid diagnostic evidence");
            try(DataInputStream in=new DataInputStream(new ByteArrayInputStream(data))){
                if(in.readInt()!=1)throw new IOException("Unsupported evidence");
                Evidence e=new Evidence(in.readInt(),in.readUTF(),in.readUTF(),RoscoSignalObservation.ObservedState.valueOf(in.readUTF()));
                if(in.read()!=-1||!e.terminal())throw new IOException("Invalid reference observation");
                return e;
            }catch(IllegalArgumentException ex){throw new IOException("Invalid evidence",ex);}
        }
    }
    public static boolean validJob(String text){
        return text!=null&&!text.trim().isEmpty()&&text.trim().length()<=80&&!text.chars().anyMatch(Character::isISOControl);
    }
    public static Match compare(Evidence before,Evidence after){
        if(before==null)return Match.NO_BASELINE;
        if(after==null)return Match.INCONCLUSIVE;
        if(before.family!=after.family||!before.job.equals(after.job))return Match.DIFFERENT_JOB;
        if(before.session.equals(after.session))return Match.SAME_SESSION;
        if(!before.terminal()||!after.terminal())return Match.INCONCLUSIVE;
        return Match.COMPARABLE;
    }
}
