package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jPulseSequenceTest {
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
