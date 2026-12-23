package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.LinkedHashMap;
import java.util.Map;
import java.nio.charset.StandardCharsets;
import static org.junit.Assert.*;
public class Mems2jIdentityTest {
    private static byte[] packet(int id,String name){
        byte[] b=new byte[id==0x32?10:18];b[0]=0x61;b[1]=(byte)id;byte[] n=name.getBytes(StandardCharsets.US_ASCII);
        if(id==0x0e)for(int i=0;i<8;i++){b[2+2*i]=n[i];b[3+2*i]=n[i];}else System.arraycopy(n,0,b,id==0x33?10:2,8);
        return b;
    }
    @Test public void acceptsUnknownNameNotAWhitelist(){
        Mems2jIdentity.Result r=Mems2jIdentity.compare(packet(0x0e,"ABCDEFGH"),packet(0x32,"ABCDEFGH"),null);
        assertEquals("ABCDEFGH",r.consistent);assertEquals(2,r.candidates);
    }
    @Test public void disagreementDoesNotQualifyVariant(){
        Mems2jIdentity.Result r=Mems2jIdentity.compare(packet(0x0e,"KMJ7V001"),packet(0x32,"KMJ7V001"),packet(0x33,"KSJ3P010"));
        assertEquals("KMJ7V001",r.display);assertEquals("",r.consistent);
        Map<String,Double> v=new LinkedHashMap<>();v.put("lambda_other_correction_percent",1.0);Mems2jIdentity.lambda(r,v);assertFalse(v.containsKey("lambda_bank2_feedback_percent"));
    }
    @Test public void validLayoutQualifiesOnlyCurrentValues(){
        Mems2jIdentity.Result r=Mems2jIdentity.compare(null,packet(0x32,"KMJ7V001"),null);
        Map<String,Double> v=new LinkedHashMap<>();v.put("lambda_other_correction_percent",1.0);v.put("lambda_offset10_raw",65535.0);
        Mems2jIdentity.lambda(r,v);assertEquals(1.0,v.get("lambda_bank2_feedback_percent"),0);assertEquals(-0.001,v.get("lambda_bank2_voltage_v"),1e-9);assertFalse(v.containsKey("lambda_bank2_closed_loop"));
    }
    @Test public void mismatchedPairsRejected(){byte[] p=packet(0x0e,"ABCDEFGH");p[3]=0;assertEquals("",Mems2jIdentity.candidate(0x0e,p));}
}
