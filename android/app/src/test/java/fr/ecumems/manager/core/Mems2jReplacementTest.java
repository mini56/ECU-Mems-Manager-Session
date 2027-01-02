package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class Mems2jReplacementTest {
    private Mems2jReplacement start(){
        Mems2jReplacement r=new Mems2jReplacement();
        assertTrue(r.begin(1,"ROM_A","ECU replacement","Catalogue constructeur",true,true,true));return r;
    }
    @Test public void fullProcedureRequiresSeparateSessionAndPhysicalCheck(){
        Mems2jReplacement r=start();assertFalse(r.reset());
        r.associationResult(1,true);
        assertFalse(r.canVerify(1,"ROM_A"));assertFalse(r.canVerify(2,"ROM_B"));assertFalse(r.canVerify(2,""));
        assertFalse(r.verify(2,"ROM_A",false,true,true));
        assertTrue(r.verify(2,"ROM_A",true,true,true)); r.signalResult(2,true);
        assertEquals(Mems2jReplacement.Stage.SIGNAL_OBSERVED,r.stage());
        assertTrue(r.physicalResult(true,true));assertEquals(Mems2jReplacement.Stage.COMPLETE,r.stage());
    }
    @Test public void noFalsePositiveOrAutomaticRetry(){
        Mems2jReplacement r=start();r.interrupted();
        assertFalse(r.begin(2,"ROM_A","ECU replacement","Catalogue",true,true,true));
        assertTrue(r.verify(2,"ROM_A",true,true,true));r.signalResult(2,true);
        assertTrue(r.signalObserved());assertFalse(r.learningObserved());assertEquals(Mems2jReplacement.Stage.UNCONFIRMED,r.stage());
        assertFalse(r.physicalResult(true,true));
    }
    @Test public void unknownFirmwareRequiresSamePhysicalModuleButDoesNotBlock(){
        Mems2jReplacement r=new Mems2jReplacement();
        assertFalse(r.begin(1,"","ECU","Catalogue",true,false,true));
        assertFalse(r.begin(1,"","ECU","Catalogue",true,true,false));
        assertTrue(r.begin(1,"","ECU","Catalogue",true,true,true));
        r.associationResult(1,true);assertFalse(r.verify(2,"",true,false,true));
        assertTrue(r.verify(2,"",true,true,true));r.interrupted();
        assertEquals(Mems2jReplacement.Stage.UNCONFIRMED,r.stage());
    }
    @Test public void physicalFailureRemainsUnconfirmed(){
        Mems2jReplacement r=start();r.associationResult(1,true);r.verify(2,"ROM_A",true,true,true);r.signalResult(2,true);
        assertTrue(r.physicalResult(true,false));assertEquals(Mems2jReplacement.Stage.UNCONFIRMED,r.stage());
    }
}
