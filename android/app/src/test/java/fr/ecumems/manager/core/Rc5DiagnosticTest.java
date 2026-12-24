package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Rc5DiagnosticTest {
    private byte[] packet(int cmd,int... values){
        byte[] p=new byte[values.length+3];p[0]=(byte)(0xc0|p.length-1);p[1]=(byte)cmd;
        int sum=Hex.u(p[0])+cmd;for(int i=0;i<values.length;i++){p[i+2]=(byte)values[i];sum+=values[i];}p[p.length-1]=(byte)(0xff-sum);return p;
    }
    @Test public void variantAndAssociatedSupplement(){
        Rc5Diagnostic.Report result=Rc5Diagnostic.decode(packet(0x33,0x21,0x0b,0x15,0x0a),packet(0x3c,0,9,0,7),2);
        assertTrue(result.complete);assertTrue(result.associated);assertEquals("Historique",result.faults.get(0).state());assertEquals(297763121,result.faults.get(0).key);
        assertEquals(Integer.valueOf(9),result.faults.get(0).supplementary);
        assertTrue(Rc5Diagnostic.configuration(0xe1).contains("Airbag conducteur"));
    }
    @Test public void mismatchedSupplementDoesNotRemovePrimary(){
        Rc5Diagnostic.Report r=Rc5Diagnostic.decode(packet(0x33,0x15,0x0a),packet(0x3c,0,1,0,2),1);
        assertFalse(r.associated);assertEquals(1,r.faults.size());assertNull(r.faults.get(0).supplementary);
    }
}
