package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.*;
import static org.junit.Assert.*;
public class Mems2jInitialCheckTest {
    @Test public void initialCheckUsesFourOrderedFreshResultsAndExplicitC8Confirmation(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.INITIAL_CHECK,0,0);
        List<Mems2jWorkshop.Action> seen=new ArrayList<>();long[] now={0};
        Mems2jWorkshop.Result r=Mems2jInitialCheck.run(request,one->{
            seen.add(one.action);Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(one);
            switch(one.action){
                case BATTERY:x.samples=3;x.observationMs=500;x.minMv=11000;x.maxMv=12000;break;
                case STOPPED_CHECK:x.engineStopped=true;x.samples=2;x.observationMs=500;break;
                case ROM_TEST:x.attempted=x.acknowledged=true;x.rawSelfTest=5;break;
                case FAULT_SUMMARY:x.faultComplete=true;x.detail="Défauts reçus";break;
                default:throw new AssertionError();
            }return x;
        },()->true,()->false,()->now[0],ms->now[0]+=ms,label->{
            Mems2jPulseSequence.Prompt p=request.pulseGate.pending();if(p!=null)request.pulseGate.respond(p.id,Mems2jPulseSequence.Choice.CONFIRM);
        },line->{});
        assertEquals(Arrays.asList(Mems2jWorkshop.Action.BATTERY,Mems2jWorkshop.Action.STOPPED_CHECK,Mems2jWorkshop.Action.ROM_TEST,Mems2jWorkshop.Action.FAULT_SUMMARY),seen);
        assertTrue(r.initialComplete);assertFalse(r.uncertain());assertTrue(r.detail.contains("BOTHFAULTS"));assertTrue(r.detail.contains("Aucun verdict global"));
    }
    @Test public void lowBatteryPreventsAllLaterStages(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.INITIAL_CHECK,0,0);
        int[] calls={0};long[] time={0};
        Mems2jWorkshop.Result r=Mems2jInitialCheck.run(request,one->{
            calls[0]++;Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(one);x.samples=3;x.observationMs=500;x.minMv=10999;return x;
        },()->true,()->false,()->time[0],ms->time[0]+=ms,x->{},x->{});
        assertEquals(1,calls[0]);assertFalse(r.initialComplete);assertFalse(r.uncertain());
    }
    @Test public void unknownSelfTestCodeIsNotQualifiedForInitialCheck(){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.ROM_TEST,0,0));
        r.acknowledged=true;r.attempted=true;r.rawSelfTest=7;assertFalse(Mems2jInitialCheck.selfTest(r));
        r.rawSelfTest=0;assertTrue(Mems2jInitialCheck.selfTest(r));r.failed=true;assertFalse(Mems2jInitialCheck.selfTest(r));
    }
}
