package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.nio.charset.StandardCharsets;
public class RoscoIdentityTest {
    private static byte[] record(String name,byte[] id,int repeats,boolean echo){
        byte[] out=new byte[(echo?2:1)+12*repeats];int offset=echo?2:1;
        out[0]=(byte)0xd1;if(echo)out[1]=(byte)0xd1;
        for(int i=0;i<repeats;i++){
            System.arraycopy(name.getBytes(StandardCharsets.US_ASCII),0,out,offset+i*12,8);
            System.arraycopy(id,0,out,offset+i*12+8,4);
        }
        return out;
    }
    @Test public void acceptsUnknownFirmwareAndIndependentCableEcho(){
        byte[] id=Hex.bytes(0x99,0,0x42,0x77);
        assertEquals("TEST0042",RoscoIdentity.firmware(id,record("TEST0042",id,1,false),false));
        assertEquals("TEST0042",RoscoIdentity.firmware(id,record("TEST0042",id,3,true),true));
    }
    @Test public void rejectsConflictingRepeatedOrDifferentD0(){
        byte[] id=Hex.bytes(0x90,0,9,0);
        byte[] r=record("KBHBG009",id,2,false);
        r[13]='X';assertEquals("",RoscoIdentity.firmware(id,r,false));
        assertEquals("",RoscoIdentity.firmware(Hex.bytes(0,0,0,0),record("KBHBG009",id,1,false),false));
    }
    @Test public void missingTruncatedAndOnlyCableEchoAreNotIdentities(){
        byte[] id=Hex.bytes(0,1,2,3);
        assertEquals("",RoscoIdentity.firmware(id,null,false));
        assertEquals("",RoscoIdentity.firmware(id,Hex.bytes(0xd1,0xd1),true));
        byte[] partial=java.util.Arrays.copyOf(record("TEST0042",id,1,false),12);
        assertEquals("",RoscoIdentity.firmware(id,partial,false));
    }
}
