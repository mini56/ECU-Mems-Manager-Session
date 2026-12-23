package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIacMaintenanceTest {
    @Test public void budgetChargesElapsedTimeAndReadDuration(){
        assertEquals(350,Mems2jIacMaintenance.remaining(100,50,1000,1200,1340));
        assertEquals(0,Mems2jIacMaintenance.remaining(100,50,1000,1200,1700));
        assertEquals(0,Mems2jIacMaintenance.remaining(100,101,1000,1200,1340));
        assertEquals(0,Mems2jIacMaintenance.remaining(100,10,1200,1100,1340));
    }
    @Test public void reloadMustExceedPriorCounterUpperBound(){
        assertFalse(Mems2jIacMaintenance.reloaded(100,50,1000,1030,48));
        assertTrue(Mems2jIacMaintenance.reloaded(100,50,1000,1030,49));
        assertFalse(Mems2jIacMaintenance.reloaded(100,50,1000,999,99));
        assertFalse(Mems2jIacMaintenance.reloaded(100,50,1000,1030,101));
    }
    @Test public void shortRenewalRequiresFreshProgressBeforeTarget(){
        Mems2jIac.State s=new Mems2jIac.State();s.mask=1L<<18;s.forcing=true;s.moving=true;
        assertTrue(Mems2jIacMaintenance.firstAllowed(20,100,50,30,s,true,true,false,0,500,200));
        assertFalse(Mems2jIacMaintenance.firstAllowed(20,100,50,50,s,true,true,false,0,500,200));
        assertFalse(Mems2jIacMaintenance.firstAllowed(20,100,50,30,s,true,true,false,1,500,200));
        assertFalse(Mems2jIacMaintenance.firstAllowed(20,100,50,30,s,true,true,false,0,900,200));
        s.moving=false;assertFalse(Mems2jIacMaintenance.firstAllowed(20,100,50,30,s,true,true,false,0,500,200));
    }
    @Test public void movementOrTargetAndExclusiveMaskNecessary(){
        Mems2jIac.State state=new Mems2jIac.State();state.mask=1L<<18;state.forcing=true;state.moving=true;
        assertTrue(Mems2jIacMaintenance.allowed(20,100,50,20,30,state,true,true,false,0,500,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,30,30,state,true,true,false,0,500,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,30,29,state,true,true,false,0,500,200));
        state.moving=false;
        assertTrue(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,false,7,500,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,false,8,500,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,false,7,2900,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,false,7,500,100));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,false,true,false,7,500,200));
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,true,7,500,200));
        state.mask|=1;
        assertFalse(Mems2jIacMaintenance.allowed(20,100,50,50,50,state,true,true,false,7,500,200));
    }
}
