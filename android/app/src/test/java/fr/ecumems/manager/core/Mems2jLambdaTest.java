package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jLambdaTest{
    @Test public void strictThresholdsAndIndependentFeedback(){
        Mems2jLambda.Bank b=new Mems2jLambda.Bank();b.observe(false,1,300,800,1400,0);b.observe(false,1,300,800,2200,100);
        assertEquals(0,b.transitions);b.observe(false,1,300,800,1399,200);b.observe(false,1,300,800,2201,300);
        assertEquals(1,b.transitions);assertTrue(b.verdict(300,true).contains("Commutation observée"));
        b.observe(false,0,300,800,1400,400);assertEquals(0,b.transitions);assertTrue(b.verdict(400,true).contains("inactive"));
    }
    @Test public void noTransitionAcrossInvalidTemperatureOrGap(){
        Mems2jLambda.Bank b=new Mems2jLambda.Bank();b.observe(true,1,300,800,1574,0);
        b.observe(true,1,200,800,2026,100);b.observe(true,1,300,800,2026,200);assertEquals(0,b.transitions);
        b.observe(true,1,300,800,1574,4000);assertEquals(0,b.transitions);
    }
    @Test public void currentClampsNotHistorical(){
        byte[] p=new byte[28];p[0]=0x61;p[1]=0x19;p[27]=0x30;assertEquals(0,Mems2jLambda.clamped(p));
        p[26]=0x20;assertEquals(2,Mems2jLambda.clamped(p));p[26]=0x30;assertEquals(1,Mems2jLambda.clamped(p));
    }
}
