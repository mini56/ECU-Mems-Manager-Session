package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import static org.junit.Assert.*;

public class Mems2jSecurityTest {
    private static byte[] b(int... values){return Hex.bytes(values);}
    private static final class Fake implements Mems2jSecurity.Transport{
        final List<byte[]> replies,commands=new ArrayList<>();
        long now;
        boolean repeatPending;
        Fake(byte[]... responses){replies=new ArrayList<>(Arrays.asList(responses));}
        public byte[] request(byte[] command,byte[] expected,long deadline)throws IOException{
            assertTrue(deadline>now);
            commands.add(command.clone());now+=20;
            if(replies.isEmpty()&&repeatPending){now+=550;return b(0x73,0xc0,7);}
            assertFalse("Unexpected request",replies.isEmpty());return replies.remove(0);
        }
        public void pause(int ms){now+=ms;}
        Mems2jSecurity.Result run(boolean associate,int remote){
            return Mems2jSecurity.run(associate,remote,this,()->false,()->now,x->{});
        }
        void commands(byte[]... expected){
            assertEquals(expected.length,commands.size());
            for(int i=0;i<expected.length;i++)assertArrayEquals(expected[i],commands.get(i));
            assertTrue(replies.isEmpty());
        }
    }
    @Test public void observationDistinguishesPendingAndTerminal(){
        Fake f=new Fake(b(0x61,0x24,2),b(0x61,0x0f,0x20),b(0x71,0xc0),b(0x73,0xc0,7),b(0x7f,0x33,0x10),b(0x73,0xc0,3));
        Mems2jSecurity.Result r=f.run(false,1);
        assertTrue(r.protectionObserved()); assertFalse(r.associationObserved()); assertTrue(r.pendingSeen);
        f.commands(b(0x21,0x24),b(0x21,0x0f),b(0x31,0xc0),b(0x33,0xc0),b(0x33,0xc0),b(0x33,0xc0));
    }
    @Test public void contactMustBeKnownAndOffForObservation(){
        for(byte[] input:new byte[][]{b(0x61,0x0f,0x22),b(0x61,0x0f)}){
            Fake f=new Fake(b(0x61,0x24,2),input);
            Mems2jSecurity.Result r=f.run(false,0); assertFalse(r.attempted);assertFalse(r.protectionObserved());
            f.commands(b(0x21,0x24),b(0x21,0x0f));
        }
    }
    @Test public void missingReplyDoesNotEstablishProtection(){
        Fake f=new Fake(b(0x61,0x24,2),b(0x61,0x0f,0),b(0x71,0xc0),null);
        Mems2jSecurity.Result r=f.run(false,2);
        assertTrue(r.recoveryRequired);assertFalse(r.protectionObserved());
        f.commands(b(0x21,0x24),b(0x21,0x0f),b(0x31,0xc0),b(0x33,0xc0));
    }
    @Test public void unknownResultIsNotTerminalSuccess(){
        Fake f=new Fake(b(0x61,0x24,2),b(0x61,0x0f,0),b(0x71,0xc0),b(0x73,0xc0,8));
        Mems2jSecurity.Result r=f.run(false,0);
        assertFalse(r.protectionObserved());assertEquals("résultat inconnu",r.state);
        f.commands(b(0x21,0x24),b(0x21,0x0f),b(0x31,0xc0),b(0x33,0xc0));
    }
    @Test public void authorizedReplacementRequiresFreshReadback(){
        Fake f=new Fake(b(0x61,0x09,0,0),b(0x61,0x0f,2),b(0x71,0xd1),b(0x73,0xc0,3),b(0x61,0x24,2));
        Mems2jSecurity.Result r=f.run(true,0);
        assertTrue(r.associationObserved());assertTrue(r.engineStopped);assertFalse(r.protectionObserved());
        f.commands(b(0x21,0x09),b(0x21,0x0f),b(0x31,0xd1),b(0x33,0xc0),b(0x21,0x24));
    }
    @Test public void replacementRequiresStationaryEngine(){
        Fake f=new Fake(b(0x61,0x09,0,1));
        assertFalse(f.run(true,0).attempted);f.commands(b(0x21,0x09));
    }
    @Test public void terminalRefusalIsNeverRetried(){
        Fake f=new Fake(b(0x61,0x09,0,0),b(0x61,0x0f,2),b(0x7f,0x31,0x12));
        Mems2jSecurity.Result r=f.run(true,0);
        assertTrue(r.refused);assertFalse(r.recoveryRequired);assertFalse(r.associationObserved());
        f.commands(b(0x21,0x09),b(0x21,0x0f),b(0x31,0xd1));
    }
    @Test public void pendingWindowExpiresWithoutStartingAgain(){
        Fake f=new Fake(b(0x61,0x09,0,0),b(0x61,0x0f,2),b(0x71,0xd1));
        f.repeatPending=true;Mems2jSecurity.Result r=f.run(true,0);
        assertTrue(r.pendingSeen);assertTrue(r.recoveryRequired);assertFalse(r.associationObserved());
        assertTrue(f.now<6000);assertTrue(f.commands.size()>3);
        for(int i=3;i<f.commands.size();i++)assertArrayEquals(b(0x33,0xc0),f.commands.get(i));
    }
}
