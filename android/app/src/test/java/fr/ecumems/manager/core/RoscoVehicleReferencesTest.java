package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoVehicleReferencesTest {
    @Test public void extremeProfilesAndUnknown(){
        assertTrue(RoscoVehicleReferences.describe(1,1).contains("MAP min/max : 37/52"));
        assertTrue(RoscoVehicleReferences.describe(1,1).contains("IAC min/nom/max : 30/40/60"));
        assertTrue(RoscoVehicleReferences.describe(15,3).contains("HotIdleSpeed: 800"));
        assertTrue(RoscoVehicleReferences.describe(15,3).contains("MAP min/max : 33/40"));
        assertTrue(RoscoVehicleReferences.describe(11,0).contains("ThrotPotRange: 130"));
        assertTrue(RoscoVehicleReferences.describe(11,0).contains("tranche non établie"));
        assertFalse(RoscoVehicleReferences.describe(0,0).contains("HotIdleSpeed"));
    }
}
