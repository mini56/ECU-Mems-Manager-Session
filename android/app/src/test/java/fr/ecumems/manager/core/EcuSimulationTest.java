package fr.ecumems.manager.core;
import org.junit.Test;
import java.util.Map;
import static org.junit.Assert.*;

public class EcuSimulationTest {
    @Test public void allVisibleGaugesReceiveFiniteFictionalMeasurements(){
        for(int family=0;family<4;family++)for(long t=0;t<=64_000;t+=1375){
            Map<String,Double> sample=EcuSimulation.sample(family,t);
            for(OverviewGauge g:OverviewGauge.visible(family)){
                if(g==OverviewGauge.SYSTEM)continue;
                Double reading=g.read(family,sample);
                assertNotNull(g.name(),reading);
                assertTrue(Double.isFinite(reading));
                OverviewGauge.Spec spec=g.spec(family,false);
                assertTrue(g.name(),reading>=spec.min&&reading<=spec.max);
            }
        }
    }
    @Test public void accelerationAndIdleAreRepeatableAndMems3HasNoExtraGauges(){
        Map<String,Double> idle=EcuSimulation.sample(0,0),accelerating=EcuSimulation.sample(0,9500);
        assertTrue(accelerating.get("rpm")>idle.get("rpm")+1000);
        assertTrue(accelerating.get("map_kpa")>idle.get("map_kpa"));
        assertTrue(accelerating.get("throttle_mv")>idle.get("throttle_mv"));
        assertEquals(accelerating,EcuSimulation.sample(0,9500));
        assertNull(EcuSimulation.sample(3,0).get("battery_v"));
        assertNull(EcuSimulation.sample(3,0).get("idle_steps"));
        assertFalse(EcuSimulation.exampleFault(0));
        assertTrue(EcuSimulation.exampleFault(24_000));
        assertFalse(EcuSimulation.exampleFault(28_000));
    }
}
