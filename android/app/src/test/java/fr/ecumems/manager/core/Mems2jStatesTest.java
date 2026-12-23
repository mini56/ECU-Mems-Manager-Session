package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jStatesTest{
    @Test public void zeroSpeedDoesNotOverrideCrankingFlag(){
        assertFalse(Mems2jStates.stopped(8,0));assertFalse(Mems2jStates.stopped(16,0));
        assertTrue(Mems2jStates.stopped(32,0));assertFalse(Mems2jStates.stopped(32,20));
    }
    @Test public void synchronizationUsesRaw4050AndEngineState(){
        assertEquals("Synchronisation indiquée par l’ECU",Mems2jStates.synchronization(16,800,0));
        assertEquals("Absence de synchronisation indiquée par l’ECU",Mems2jStates.synchronization(16,800,1));
        assertEquals("Observation non concluante",Mems2jStates.synchronization(0,800,0));
    }
    @Test public void acRequiresTwoExplicitPhases(){
        assertEquals("Les deux états demandés sont reçus",Mems2jStates.acVerdict(1,0));
        assertEquals("Deux phases non qualifiées",Mems2jStates.acVerdict(1,-1));
        assertTrue(Mems2jStates.acVerdict(1,1).startsWith("État incorrect"));
    }
}
