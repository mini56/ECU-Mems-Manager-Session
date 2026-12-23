package fr.ecumems.manager.core;

/** Admission rules from mems2jprotocol.h. Nominal 10 ms ECU counter;
 * budgets are conservative host estimates, not physical timing guarantees. */
final class Mems2jIacMaintenance {
    static final int HOLD_MS=3000,MAX_RENEWALS=8,MARGIN_MS=100;
    private Mems2jIacMaintenance(){}
    static long remaining(int calibration,int counter,long lastTx,long readStart,long now){
        if(calibration<=0||calibration>32767||counter<=0||counter>calibration||lastTx<0||readStart<lastTx||now<readStart)return 0;
        return Math.max(0,Math.min((calibration-1L)*10-(now-lastTx),(counter-1L)*10-(now-readStart)));
    }
    static boolean reloaded(int calibration,int previous,long previousReadEnd,long tx,int after){
        if(calibration<=0||calibration>32767||previous<=0||previous>calibration||after<=0||after>calibration||previousReadEnd<0||tx<previousReadEnd)return false;
        long upper=Math.max(0,previous+1L-(tx-previousReadEnd)/10);
        return after>upper;
    }
    static boolean progress(int initial,int course,int target,int previous,int observed){
        if(course<=0||initial<0||initial>course||target<0||target>course||target==initial||previous<0||previous>course||observed<0||observed>course)return false;
        return target>initial?previous>=initial&&observed>previous&&observed<=target:previous<=initial&&observed<previous&&observed>=target;
    }
    static boolean firstAllowed(int initial,int course,int target,int observed,Mems2jIac.State state,boolean stopped,boolean priorAck,boolean cancelled,int count,long elapsed,long remaining){
        return state!=null&&state.exclusive()&&state.moving&&stopped&&priorAck&&!cancelled&&count==0&&observed!=target&&progress(initial,course,target,initial,observed)&&elapsed>=0&&elapsed<900&&remaining>MARGIN_MS;
    }
    static boolean allowed(int initial,int course,int target,int previous,int observed,Mems2jIac.State state,
                           boolean stopped,boolean priorAck,boolean cancelled,int count,long elapsed,long remaining){
        if(course<=0||initial<0||initial>course||target<0||target>course||target==initial||previous<0||previous>course||observed<0||observed>course||
           !priorAck||state==null||!state.exclusive()||!stopped||cancelled||count<0||count>=MAX_RENEWALS||elapsed<0||elapsed>=HOLD_MS-MARGIN_MS||remaining<=MARGIN_MS)return false;
        boolean movingToward=progress(initial,course,target,previous,observed);
        return observed==target?(previous==observed||movingToward):state.moving&&movingToward;
    }
}
