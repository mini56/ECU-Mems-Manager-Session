package fr.ecumems.manager.core;

import org.junit.Test;
import java.util.Map;
import java.util.HashMap;
import static org.junit.Assert.*;

public class OverviewGaugeTest {
    @Test public void originalCardOrderAndMems3Exclusions(){
        assertEquals(12,OverviewGauge.visible(0).size());
        assertEquals(OverviewGauge.RPM,OverviewGauge.visible(0).get(0));
        assertEquals(OverviewGauge.SYSTEM,OverviewGauge.visible(2).get(11));
        assertEquals(8,OverviewGauge.visible(3).size());
        assertFalse(OverviewGauge.visible(3).contains(OverviewGauge.ADVANCE));
        assertFalse(OverviewGauge.visible(3).contains(OverviewGauge.DWELL));
    }
    @Test public void twoJAcquiredMapAndEstimatedLambdaNeverUseFallback(){
        Map<String,Double> values=new HashMap<>();
        values.put("map_kpa",55d);
        assertNull(OverviewGauge.MAP.read(2,values));
        values.put("map_acquired_kpa",32d);assertEquals(32,OverviewGauge.MAP.read(2,values),0);
        values.put("lambda_mv",2250d);assertNull(OverviewGauge.LAMBDA.read(2,values));
        values.put("lambda_o2_raw",2250d);assertEquals(500,OverviewGauge.LAMBDA.read(2,values),0.0001);
        assertNull(OverviewGauge.ADVANCE.read(2,values));
        values.put("injection_calculated1_ms",3.25);assertEquals(3.25,OverviewGauge.ADVANCE.read(2,values),0);
        values.put("injection_calculated1_ms",-1d);assertNull(OverviewGauge.ADVANCE.read(2,values));
    }
    @Test public void roscoScalesAndMems2jStepsRemainDistinct(){
        Map<String,Double> values=new HashMap<>();
        values.put("throttle_mv",2500d);values.put("idle_steps",90d);
        values.put("coil_us",3200d);values.put("ignition_advance_deg",12.5);
        assertEquals(50,OverviewGauge.THROTTLE.read(0,values),0);
        assertEquals(50,OverviewGauge.IAC.read(1,values),0);
        assertEquals(90,OverviewGauge.IAC.read(2,values),0);
        assertEquals(3.2,OverviewGauge.DWELL.read(0,values),.0001);
        assertEquals(12.5,OverviewGauge.ADVANCE.read(0,values),0);
        assertEquals(212,OverviewGauge.COOLANT.display(100,true),0);
        assertNull(OverviewGauge.RPM.read(0,values));
        values.put("rpm",0d);assertEquals(0,OverviewGauge.RPM.read(0,values),0);
        values.put("rpm",Double.NaN);assertNull(OverviewGauge.RPM.read(0,values));
    }
}
