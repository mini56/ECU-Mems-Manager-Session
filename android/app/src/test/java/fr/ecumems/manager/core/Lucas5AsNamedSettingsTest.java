package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import java.util.EnumMap;
import static org.junit.Assert.*;

public class Lucas5AsNamedSettingsTest {
    private static class Fake {
        final EnumMap<Lucas5AsConfiguration.Field,Integer> data=new EnumMap<>(Lucas5AsConfiguration.Field.class);
        int writes;
        Fake(){
            data.put(Lucas5AsConfiguration.Field.ALARM_INDICATORS,0xff);
            data.put(Lucas5AsConfiguration.Field.LOW_BATTERY,0xf3);
            data.put(Lucas5AsConfiguration.Field.BONNET,0xfe);
            data.put(Lucas5AsConfiguration.Field.LED_DISARMED,0);
            data.put(Lucas5AsConfiguration.Field.LED_ARMED,128);
        }
        int read(Lucas5AsConfiguration.Field f)throws IOException{Integer i=data.get(f);if(i==null)throw new IOException("Unsupported field");return i;}
        void write(Lucas5AsConfiguration.Field f,int value){writes++;data.put(f,value);}
    }
    private final Lucas5AsNamedSettings before=new Lucas5AsNamedSettings(false,false,false,false,0,128);
    private final Lucas5AsNamedSettings desired=new Lucas5AsNamedSettings(true,true,false,true,0,128);
    @Test public void preservesAllUnrelatedBitsAndWritesOnlyDifferences(){
        Fake f=new Fake();Lucas5AsNamedSettings.Result result=Lucas5AsNamedSettings.apply(before,desired,f::read,f::write);
        assertEquals(Lucas5AsNamedSettings.State.VERIFIED,result.state);assertTrue(result.writeAttempted);assertEquals(3,f.writes);
        assertEquals(Integer.valueOf(0xfd),f.data.get(Lucas5AsConfiguration.Field.ALARM_INDICATORS));
        assertEquals(Integer.valueOf(0xf7),f.data.get(Lucas5AsConfiguration.Field.LOW_BATTERY));
        assertEquals(Integer.valueOf(0xff),f.data.get(Lucas5AsConfiguration.Field.BONNET));
    }
    @Test public void staleReferenceAndUnchangedNeverWrite(){
        Fake f=new Fake();
        assertEquals(Lucas5AsNamedSettings.State.ORIGINAL_MISMATCH,Lucas5AsNamedSettings.apply(desired,before,f::read,f::write).state);
        assertEquals(Lucas5AsNamedSettings.State.UNCHANGED,Lucas5AsNamedSettings.apply(before,before,f::read,f::write).state);
        assertEquals(0,f.writes);
    }
    @Test public void uncertainWriteNotRetried(){
        Fake f=new Fake();
        Lucas5AsNamedSettings.Result result=Lucas5AsNamedSettings.apply(before,desired,f::read,(field,value)->{f.write(field,value);throw new IOException("lost echo");});
        assertEquals(Lucas5AsNamedSettings.State.UNVERIFIED,result.state);assertTrue(result.writeAttempted);assertEquals(1,f.writes);assertFalse(result.confirmed());
    }
    @Test public void verifiedReadbackRequiredEvenWithEcho(){
        Fake f=new Fake();Lucas5AsNamedSettings.Result result=Lucas5AsNamedSettings.apply(before,desired,f::read,(field,value)->f.writes++);
        assertEquals(Lucas5AsNamedSettings.State.UNVERIFIED,result.state);assertEquals(1,f.writes);
    }
    @Test public void unexpectedChangeBeforeFirstWritePreventsEmission(){
        Fake f=new Fake();int[] reads={0};
        Lucas5AsNamedSettings.Result result=Lucas5AsNamedSettings.apply(before,desired,field->{
            if(++reads[0]>10&&field==Lucas5AsConfiguration.Field.ALARM_INDICATORS)return 0x7f;return f.read(field);
        },f::write);
        assertEquals(Lucas5AsNamedSettings.State.UNAVAILABLE,result.state);assertEquals(0,f.writes);
    }
}
