package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoReceptionObservationTest{
    static RoscoSample pair(int rpm,int battery,int coolant,int dtc,int idle,boolean full){
        byte[] a=new byte[28];a[0]=28;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;a[3]=(byte)coolant;a[8]=(byte)battery;a[10]=(byte)idle;a[13]=(byte)dtc;
        byte[] b=full?new byte[33]:null;if(b!=null)b[0]=33;return new RoscoSample(a,b,false,0);
    }
    @Test public void precheckConsecutive(){
        RoscoReceptionObservation o=new RoscoReceptionObservation(RoscoReceptionObservation.Kind.PRECHECK,0);
        o.add(pair(0,120,100,0,0,true),100);
        o.add(pair(0,109,100,0,0,true),350);assertFalse(o.ready(350));
        o.add(pair(0,110,100,0,0,true),600);o.add(pair(0,160,100,0,0,true),850);o.add(pair(0,120,100,0,0,true),1100);assertTrue(o.ready(1100));
    }
    @Test public void gaugeFaultAndPartial(){
        assertFalse(RoscoReceptionObservation.eligible(RoscoReceptionObservation.Kind.GAUGE,pair(0,120,100,1,0,true)));
        assertFalse(RoscoReceptionObservation.eligible(RoscoReceptionObservation.Kind.LINK,pair(0,120,100,0,0,false)));
        RoscoReceptionObservation o=new RoscoReceptionObservation(RoscoReceptionObservation.Kind.LINK,0);
        for(int n=1;n<=3;n++)o.add(pair(0,120,100,0,0,true),n*250);
        assertTrue(o.ready(750));o.terminalPartial();assertFalse(o.ready(750));
    }
}
