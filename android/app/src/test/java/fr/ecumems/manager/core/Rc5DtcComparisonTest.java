package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Rc5DtcComparisonTest {
    private Rc5Diagnostic.Report report(boolean partial,int... codes){
        byte[] p=new byte[3+codes.length*2+(partial?1:0)];p[0]=(byte)(0xc0+p.length-1);p[1]=0x33;
        for(int i=0;i<codes.length;i++){p[2+i*2]=(byte)(codes[i]>>>8);p[3+i*2]=(byte)codes[i];}
        int sum=0;for(int i=0;i<p.length-1;i++)sum+=p[i]&255;p[p.length-1]=(byte)(255-sum);
        return Rc5Diagnostic.decode(p,null,2);
    }
    @Test public void exactCountsAndStateChange(){
        var r=Rc5DtcComparison.compare(report(false,0x150a,0x150a,0x1909),report(false,0x150a,0x250a,0x7777));
        assertTrue(r.complete);assertEquals(3,r.beforeCount);assertEquals(3,r.afterCount);
        assertEquals(1,r.retained);assertEquals(2,r.noLongerReceived);assertEquals(2,r.newlyReceived);
        assertEquals(4,r.entries.size());assertEquals(0x150a,r.entries.get(0).code);assertEquals(2,r.entries.get(0).before);
    }
    @Test public void partialOrMissingDoesNotProduceDelta(){
        var r=Rc5DtcComparison.compare(report(false,0x150a),report(true,0x150a));
        assertFalse(r.complete);assertTrue(r.entries.isEmpty());
        assertFalse(Rc5DtcComparison.compare(null,report(false)).complete);
        var empty=Rc5DtcComparison.compare(report(false,0x150a),report(false));
        assertTrue(empty.complete);assertEquals(1,empty.noLongerReceived);assertEquals(0,empty.afterCount);
    }
}
