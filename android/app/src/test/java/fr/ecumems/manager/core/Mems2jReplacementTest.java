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
    @Test public void persistedPendingAssociationNeverResumes()throws Exception{
        Mems2jReplacement r=start();
        Mems2jReplacement saved=Mems2jReplacement.restore(r.snapshot());
        assertEquals(Mems2jReplacement.Stage.CHECK_REQUIRED,saved.stage());
        assertFalse(saved.learningObserved());assertFalse(saved.inFlight());
        assertEquals(1,saved.lastSession());assertFalse(saved.canVerify(1,"ROM_A"));
        assertTrue(saved.canVerify(2,"ROM_A"));assertFalse(saved.begin(2,"ROM_A","ECU","Catalogue",true,true,true));
    }
    @Test public void savedElectronicAndPhysicalResultsRemainDistinct()throws Exception{
        Mems2jReplacement r=start();r.associationResult(1,true);
        r=Mems2jReplacement.restore(r.snapshot());
        assertTrue(r.learningObserved());assertFalse(r.signalObserved());assertFalse(r.physicalReported());
        assertTrue(r.verify(2,"ROM_A",true,true,true));
        r.signalResult(2,true);r=Mems2jReplacement.restore(r.snapshot());
        assertEquals(Mems2jReplacement.Stage.SIGNAL_OBSERVED,r.stage());assertFalse(r.physicalReported());
        assertTrue(r.physicalResult(true,false));r=Mems2jReplacement.restore(r.snapshot());
        assertEquals(Mems2jReplacement.Stage.UNCONFIRMED,r.stage());
        assertTrue(r.physicalReported());assertTrue(r.normalStart());assertFalse(r.normalProtection());
    }
    @Test public void interruptedVerificationNeverClaimsSuccess()throws Exception{
        Mems2jReplacement r=start();r.associationResult(1,true);assertTrue(r.verify(2,"ROM_A",true,true,true));
        r=Mems2jReplacement.restore(r.snapshot());
        assertEquals(Mems2jReplacement.Stage.UNCONFIRMED,r.stage());assertFalse(r.signalObserved());assertEquals(2,r.lastSession());
    }
    @Test public void invalidRecordRejected()throws Exception{
        byte[] good=start().snapshot();byte[] extra=java.util.Arrays.copyOf(good,good.length+1);
        for(byte[] b:new byte[][]{new byte[0],new byte[2049],extra,java.util.Arrays.copyOf(good,good.length-1)}){
            try{Mems2jReplacement.restore(b);fail("Invalid record accepted");}catch(java.io.IOException expected){}
        }
        byte[] bad=good.clone();bad[3]=3;
        try{Mems2jReplacement.restore(bad);fail("Unknown schema accepted");}catch(java.io.IOException expected){}
        bad=good.clone();bad[bad.length-1]=2;
        try{Mems2jReplacement.restore(bad);fail("Invalid flag accepted");}catch(java.io.IOException expected){}
    }
    @Test public void completedAndResetSnapshotsRoundTrip()throws Exception{
        Mems2jReplacement r=start();r.associationResult(1,true);r.verify(2,"ROM_A",true,true,true);r.signalResult(2,true);r.physicalResult(true,true);
        r=Mems2jReplacement.restore(r.snapshot());assertEquals(Mems2jReplacement.Stage.COMPLETE,r.stage());assertTrue(r.physicalReported());assertTrue(r.normalProtection());
        assertTrue(r.reset());assertTrue(Mems2jReplacement.restore(r.snapshot()).idle());
    }
}
