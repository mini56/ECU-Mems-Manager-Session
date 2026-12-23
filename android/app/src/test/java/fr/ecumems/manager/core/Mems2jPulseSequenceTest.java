package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jPulseSequenceTest {
    @Test public void allCoilsRequireNewConfirmationAndUseConstructorOrder(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.COIL_SEQUENCE,6,0);
        java.util.List<Integer> sent=new java.util.ArrayList<>();
        long[] time={0};
        Mems2jWorkshop.Result r=Mems2jPulseSequence.run(request,one->{
            sent.add(one.channel);Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(one);
            x.attempted=x.acknowledged=true;x.coilOpaque=1;x.coilChargeUs=1800;return x;
        },()->true,()->false,()->time[0],ms->time[0]+=ms,label->{
            Mems2jPulseSequence.Prompt p=request.pulseGate.pending();
            assertNotNull(p);assertTrue(request.pulseGate.respond(p.id,p.stage==Mems2jPulseSequence.Stage.CONFIRM?Mems2jPulseSequence.Choice.CONFIRM:Mems2jPulseSequence.Choice.FINISH));
        },line->{});
        assertEquals(java.util.Arrays.asList(3,1,2),sent);assertFalse(r.uncertain());assertTrue(r.detail.contains("Parcours terminé"));
    }
    @Test public void repeatInjectorOnlyAfterNewConfirmationAndAudibleObservation(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.INJECTOR_SEQUENCE,4,2);
        int[] sent={0},repeat={0};long[] time={0};
        Mems2jWorkshop.Result r=Mems2jPulseSequence.run(request,one->{
            sent[0]++;assertEquals(2,one.channel);Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(one);x.attempted=x.acknowledged=true;return x;
        },()->true,()->false,()->time[0],ms->time[0]+=ms,label->{
            Mems2jPulseSequence.Prompt p=request.pulseGate.pending();
            Mems2jPulseSequence.Choice choice=p.stage==Mems2jPulseSequence.Stage.CONFIRM?Mems2jPulseSequence.Choice.CONFIRM:p.stage==Mems2jPulseSequence.Stage.AUDIBLE?Mems2jPulseSequence.Choice.NOT_HEARD:repeat[0]++==0?Mems2jPulseSequence.Choice.REPEAT:Mems2jPulseSequence.Choice.FINISH;
            assertTrue(request.pulseGate.respond(p.id,choice));
        },line->{});
        assertEquals(2,sent[0]);assertFalse(r.uncertain());assertTrue(r.detail.contains("2 non confirmé(s)"));
    }
    @Test public void ambiguousPulseStopsBeforeAnotherPrompt(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.COIL_SEQUENCE,4,0);
        int[] sent={0},prompts={0};long[] time={0};
        Mems2jWorkshop.Result r=Mems2jPulseSequence.run(request,one->{sent[0]++;Mems2jWorkshop.Result x=new Mems2jWorkshop.Result(one);x.attempted=true;return x;},
            ()->true,()->false,()->time[0],ms->time[0]+=ms,label->{prompts[0]++;Mems2jPulseSequence.Prompt p=request.pulseGate.pending();request.pulseGate.respond(p.id,Mems2jPulseSequence.Choice.CONFIRM);},line->{});
        assertEquals(1,sent[0]);assertEquals(1,prompts[0]);assertTrue(r.uncertain());
    }
    @Test public void noConfirmationNoPulseAndNoAutomaticRetry(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.INJECTOR_SEQUENCE,4,0);
        long[] time={0};int[] sent={0};
        Mems2jWorkshop.Result r=Mems2jPulseSequence.run(request,one->{sent[0]++;throw new AssertionError("Unexpected pulse");},()->true,()->false,()->time[0],ms->time[0]+=ms,label->{},line->{});
        assertEquals(0,sent[0]);assertTrue(r.interrupted);assertFalse(r.uncertain());
    }
    @Test public void actualConstructorOrderAndSelection(){
        assertArrayEquals(new int[]{1,2},Mems2jPulseSequence.channels(true,4,0));
        assertArrayEquals(new int[]{3,1,2},Mems2jPulseSequence.channels(true,6,0));
        assertArrayEquals(new int[]{1,2,3,4,5,6},Mems2jPulseSequence.channels(false,6,0));
        assertArrayEquals(new int[]{3},Mems2jPulseSequence.channels(false,4,3));
        assertEquals(0,Mems2jPulseSequence.channels(false,4,5).length);
        assertEquals(0,Mems2jPulseSequence.channels(true,8,0).length);
        assertEquals(0,Mems2jPulseSequence.channels(true,6,1).length);
    }
    @Test public void limitUsesReturnedChargeNotLiveDwell(){
        assertFalse(Mems2jPulseSequence.chargeWithin(1299));assertTrue(Mems2jPulseSequence.chargeWithin(1300));
        assertTrue(Mems2jPulseSequence.chargeWithin(8400));assertFalse(Mems2jPulseSequence.chargeWithin(8401));
        assertFalse(Mems2jPulseSequence.chargeWithin(-1));
        assertTrue(Mems2jPulseSequence.chargeDescription(2000).contains("âge inconnu"));
    }
    @Test public void eachPromptCanAuthorizeOnlyOneStage(){
        Mems2jPulseSequence.Gate gate=new Mems2jPulseSequence.Gate();
        Mems2jPulseSequence.Prompt first=gate.open(Mems2jPulseSequence.Stage.CONFIRM,3,false,"");
        assertFalse(gate.respond(first.id,Mems2jPulseSequence.Choice.NEXT));
        assertTrue(gate.respond(first.id,Mems2jPulseSequence.Choice.CONFIRM));
        assertFalse(gate.respond(first.id,Mems2jPulseSequence.Choice.CONFIRM));
        assertEquals(Mems2jPulseSequence.Choice.CONFIRM,gate.take(first.id));
        Mems2jPulseSequence.Prompt next=gate.open(Mems2jPulseSequence.Stage.AUDIBLE,3,false,"");
        assertFalse(gate.respond(first.id,Mems2jPulseSequence.Choice.CONFIRM));
        assertTrue(gate.respond(next.id,Mems2jPulseSequence.Choice.NOT_HEARD));assertEquals(Mems2jPulseSequence.Choice.NOT_HEARD,gate.take(next.id));
        gate.close();assertNull(gate.pending());assertFalse(gate.respond(next.id,Mems2jPulseSequence.Choice.HEARD));
    }
}
