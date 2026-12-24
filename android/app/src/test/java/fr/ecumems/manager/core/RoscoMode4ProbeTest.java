package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.IOException;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.concurrent.atomic.AtomicBoolean;
import static org.junit.Assert.*;

public final class RoscoMode4ProbeTest {
    private static final class Exchange {
        final int command;final byte[] reply;
        Exchange(int command,int... reply){this.command=command;this.reply=Hex.bytes(reply);}
    }
    private static final class Script implements RoscoMode4Probe.Transport {
        final ArrayDeque<Exchange> exchanges=new ArrayDeque<>();
        final List<Integer> commands=new ArrayList<>();
        boolean stationary=true,recovered=true,restoreCalled=false;int stationaryReads;
        Runnable onMode4=()->{};
        Script add(int command,int... reply){exchanges.add(new Exchange(command,reply));return this;}
        @Override public byte[] exchange(int command)throws IOException{
            commands.add(command);
            assertFalse("Unexpected request",exchanges.isEmpty());
            Exchange e=exchanges.remove();assertEquals(e.command,command);
            if(command==0xf0&&Hex.u(e.reply[e.reply.length-1])==0x1e)onMode4.run();
            return e.reply;
        }
        @Override public boolean stationary(){stationaryReads++;return stationary;}
        @Override public boolean restore(boolean echo){restoreCalled=true;return recovered;}
    }
    private static Script entry(boolean echo){
        Script s=new Script();
        if(echo)return s.add(0xf0,0xf0,0xf0,0x50).add(0xf5,0xf5,0xf5)
                .add(0xf0,0xf0,0xf0,0x14).add(0xc4,0xc4,0xc4).add(0xf0,0xf0,0xf0,0x1e);
        return s.add(0xf0,0xf0,0x50).add(0xf5,0xf5)
                .add(0xf0,0xf0,0x14).add(0xc4,0xc4).add(0xf0,0xf0,0x1e);
    }
    @Test public void desktopRawMapExactFamily(){
        assertNull(RoscoMode4Map.find(false,"ACNMP"));
        assertNull(RoscoMode4Map.find(false,"acnmp001"));
        assertNull(RoscoMode4Map.find(true,"ACNMP001"));
        RoscoMode4Map.Map a=RoscoMode4Map.find(false,"ACNMP001");
        assertNotNull(a);assertEquals(0x03c8,a.base);assertEquals(0x0270,a.source);assertEquals(0xec,a.state);
        RoscoMode4Map.Map b=RoscoMode4Map.find(false,"KBE6R003");
        assertNotNull(b);assertEquals(0xc100,b.source);assertTrue(b.stateWord);
        RoscoMode4Map.Map c=RoscoMode4Map.find(true,"TBP7F015");
        assertNotNull(c);assertEquals(0x56,c.base);assertEquals(0x40,c.source);assertEquals(0,c.state);
    }
    @Test public void unknownFirmwareUsesExactlyOneRawWordAndReturn(){
        Script s=entry(true).add(0xdc,0xdc,0xdc).add(0,0,0).add(0,0,0,0x00,0x80);
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(true,"",true,s,()->false);
        assertTrue(r.complete);assertTrue(r.normalConfirmed);assertFalse(r.mapped);assertFalse(r.uncertain());
        assertEquals(1,r.readings().size());assertEquals(0x8000,r.readings().get(0).value);
        assertTrue(s.restoreCalled);assertTrue(s.exchanges.isEmpty());assertEquals(1,s.stationaryReads);
    }
    @Test public void exactMapSelectsBlocksAndReadsLittleEndianCounterByte(){
        // ABNMF032 state at odd 0x0283: select high byte of aligned 0x0282.
        Script s=entry(false).add(0xdc,0xdc).add(3,3).add(0x64,0x64,0x11,0x22)
                .add(0xdc,0xdc).add(2,2).add(0x38,0x38,0x33,0x44).add(0x41,0x41,0x55,0x66);
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(false,"ABNMF032",false,s,()->false);
        assertTrue(r.complete);assertTrue(r.mapped);assertEquals(3,r.readings().size());
        assertEquals(0x2211,r.readings().get(0).value);
        assertEquals(0x4433,r.readings().get(1).value);
        assertEquals(0x66,r.readings().get(2).value);assertTrue(r.readings().get(2).byteValue);
        assertTrue(s.exchanges.isEmpty());
    }
    @Test public void echoAloneCannotSelectBlock(){
        Script s=entry(true).add(0xdc,0xdc);
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(true,"",true,s,()->false);
        assertFalse(r.complete);assertTrue(r.normalConfirmed);assertTrue(r.readings().isEmpty());
        assertTrue(s.restoreCalled);assertTrue(s.exchanges.isEmpty());
    }
    @Test public void modeUnknownStopsWithoutChangingSession(){
        Script s=new Script().add(0xf0,0xf0,0x14);
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(false,"",false,s,()->false);
        assertTrue(r.uncertain());assertFalse(r.attempted);
        assertEquals(0,s.stationaryReads);assertFalse(s.restoreCalled);
    }
    @Test public void engineNotStationaryDoesNotEnterMode3(){
        Script s=new Script().add(0xf0,0xf0,0x50);s.stationary=false;
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(false,"",false,s,()->false);
        assertFalse(r.attempted);assertFalse(r.uncertain());assertEquals(Arrays.asList(0xf0),s.commands);
    }
    @Test public void cancellationAfterTransitionStillRestores(){
        Script s=entry(false);AtomicBoolean stop=new AtomicBoolean();
        s.onMode4=()->stop.set(true);
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(false,"",false,s,stop::get);
        assertTrue(r.interrupted);assertFalse(r.complete);assertTrue(r.normalConfirmed);
        assertTrue(s.restoreCalled);assertTrue(s.exchanges.isEmpty());
    }
    @Test public void uncertainRecoveryStopsOrdinaryPolling(){
        Script s=entry(false).add(0xdc,0xdc).add(0,0).add(0,0,0x05,0x06);s.recovered=false;
        RoscoMode4Probe.Result r=RoscoMode4Probe.run(false,"",false,s,()->false);
        assertTrue(r.uncertain());assertFalse(r.normalConfirmed);assertEquals(1,r.readings().size());
    }
    @Test public void extraBytesAndShiftedEchoAreRejected()throws Exception{
        assertEquals(0xf000,RoscoMode4Probe.word(Hex.bytes(0xf0,0,0xf0),0xf0,false));
        try{RoscoMode4Probe.word(Hex.bytes(0,0,0,0),0,false);fail();}catch(IOException expected){}
        assertFalse(RoscoMode4Probe.mode(Hex.bytes(0xf0,0xf0,0x50),0x50,false));
    }
}
