package fr.ecumems.manager.core;

import org.junit.Test;
import java.io.IOException;
import java.util.EnumMap;
import static org.junit.Assert.*;

public class Lucas5AsConfigurationTest {
    @Test public void decodesNamedSettingsAndCount()throws IOException{
        Lucas5AsConfiguration result=Lucas5AsConfiguration.readVerified(field->{
            switch(field){case ALARM_INDICATORS:return 0;case LOW_BATTERY:return 12;
                case BONNET:return 1;case LED_DISARMED:return 0;case LED_ARMED:return 128;
                case REMOTE_COUNT:return 3;case NO_IGNITION_TIMER:return 4;case IGNITION_ONLY_TIMER:return 5;
                case IGNITION_AND_DOOR_TIMER:return 6;case SUPERLOCKING_SECOND:return 4;default:throw new AssertionError();}
        });
        assertTrue(result.flashHazards);assertTrue(result.lowBatteryLed);assertTrue(result.lowBatteryDoublePress);
        assertTrue(result.bonnetGroundedWhenOpen);assertEquals(3,result.registeredRemoteCount);assertEquals(4,result.noIgnitionSeconds);
        assertEquals(40,result.ignitionOnlySeconds);assertEquals(6,result.ignitionAndDoorSeconds);
        assertEquals(Boolean.TRUE,result.complementarySuperlockingFields);
        String snapshot=result.namedSettingsSnapshot();assertTrue(snapshot.contains("\"format\":\"lucas5as-named-settings\""));
        assertTrue(snapshot.contains("\"ledPatternArmed\":128"));assertFalse(snapshot.contains("registeredRemoteCount"));
        assertEquals(0,Lucas5AsConfiguration.ledTiming(result.disarmedPattern).onMs);
        assertEquals(1024,Lucas5AsConfiguration.ledTiming(result.armedPattern).onMs);
    }
    @Test(expected=IOException.class) public void rejectsDisagreement()throws IOException{
        EnumMap<Lucas5AsConfiguration.Field,Integer> reads=new EnumMap<>(Lucas5AsConfiguration.Field.class);
        Lucas5AsConfiguration.readVerified(field->{int n=reads.getOrDefault(field,0);reads.put(field,n+1);return n;});
    }
    @Test public void uncertainCountIsNotZero()throws IOException{
        Lucas5AsConfiguration result=Lucas5AsConfiguration.readVerified(field->0);
        assertEquals(-1,result.registeredRemoteCount);
        assertTrue(result.describe().contains("Non confirmé"));
    }
    @Test public void optionalFailurePreservesVerifiedSettings()throws IOException{
        Lucas5AsConfiguration result=Lucas5AsConfiguration.readVerified(field->{
            if(field==Lucas5AsConfiguration.Field.NO_IGNITION_TIMER)throw new IOException("Timeout");
            return field==Lucas5AsConfiguration.Field.REMOTE_COUNT?2:0;
        });
        assertTrue(result.flashHazards);assertEquals(2,result.registeredRemoteCount);
        assertEquals(-1,result.noIgnitionSeconds);assertNull(result.complementarySuperlockingFields);
    }
    @Test public void alternatingMask() {
        Lucas5AsConfiguration.LedTiming timing=Lucas5AsConfiguration.ledTiming(129);
        assertEquals(512,timing.onMs);assertEquals(512,timing.offMs);assertEquals(64,timing.pulses);
    }
}
