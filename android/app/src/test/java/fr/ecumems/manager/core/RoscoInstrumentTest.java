package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
import java.util.List;

public class RoscoInstrumentTest {
    private static class Fake implements RoscoWorkshop.InstrumentTransport {
        int safetyCount,reply=0,unsafeAfter=999;long now;boolean stopped,releaseOk=true;
        List<Integer> commands=new ArrayList<>();
        @Override public boolean safe(long budgetMs){return ++safetyCount<unsafeAfter;}
        @Override public int start(RoscoWorkshop.Action action){commands.add(action.on);return reply;}
        @Override public boolean release(){commands.add(0xf4);return releaseOk;}
        @Override public void pause(int millis){now+=millis;}
        RoscoWorkshop.InstrumentResult run(RoscoWorkshop.Action action,boolean mems19){return RoscoWorkshop.instrument(action,mems19,this,()->stopped,()->now);}
    }
    @Test public void actualTransportDeterminesInstrumentCompatibility(){
        Fake f=new Fake();assertTrue(f.run(RoscoWorkshop.Action.GAUGE_MIN,false).complete());
        assertEquals(java.util.Arrays.asList(0,0xf4),f.commands);assertEquals(1500,f.now);
        f=new Fake();assertFalse(f.run(RoscoWorkshop.Action.TACHOMETER,false).attempted);assertTrue(f.commands.isEmpty());
        f=new Fake();assertTrue(f.run(RoscoWorkshop.Action.TACHOMETER,true).complete());
        assertEquals(java.util.Arrays.asList(0x6b,0xf4),f.commands);
    }
    @Test public void continuedSafetyFailureReleasesAndStops(){
        Fake f=new Fake();f.unsafeAfter=2;RoscoWorkshop.InstrumentResult r=f.run(RoscoWorkshop.Action.GAUGE_MAX,false);
        assertTrue(r.interrupted);assertTrue(r.released);assertFalse(r.complete());assertEquals(2,f.commands.size());
        f=new Fake();f.reply=1;r=f.run(RoscoWorkshop.Action.GAUGE_MAX,false);
        assertFalse(r.accepted);assertTrue(r.uncertain());assertEquals(2,f.commands.size());
    }
    @Test public void requiresActualContactAndCrankAndFreshness(){
        byte[] a=new byte[28],b=new byte[2];a[0]=28;b[0]=2;b[1]=64;
        assertTrue(RoscoWorkshop.instrumentSafe(a,b,300,true,false));
        assertFalse(RoscoWorkshop.instrumentSafe(a,b,300,false,false));
        a[27]=1;assertFalse(RoscoWorkshop.instrumentSafe(a,b,300,true,false));
        b[1]=1;assertFalse(RoscoWorkshop.instrumentSafe(a,b,300,false,true));
        a[27]=0;assertTrue(RoscoWorkshop.instrumentSafe(a,b,300,false,true));
        a[25]=1;assertFalse(RoscoWorkshop.instrumentSafe(a,b,300,false,true));
        a[25]=0;assertFalse(RoscoWorkshop.instrumentSafe(a,b,401,false,true));
    }
}
