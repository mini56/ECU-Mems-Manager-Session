package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import static fr.ecumems.manager.core.RoscoCurrentMeasurement.*;
public class RoscoCurrentMeasurementTest {
    @Test public void standardsAndXdevAreDifferent(){
        assertEquals(5000,range(Output.FAN1,Reference.STANDARD).low);
        assertEquals(10000,range(Output.FAN1,Reference.XDEV).low);
        assertEquals(400,range(Output.BOOST,Reference.XDEV).low);
        assertEquals(3000,range(Output.FUEL,Reference.XDEV).low);
        assertEquals(2000,range(Output.FAN1,Reference.SERIES).low);
        assertEquals(6500,range(Output.FAN2,Reference.PARALLEL).low);
        assertEquals(6500,range(Output.BOTH_FANS,Reference.PARALLEL).low);
        assertFalse(applicable(Output.FAN2,Reference.SERIES));assertFalse(applicable(Output.BOTH_FANS,Reference.XDEV));
    }
    @Test public void rangesCompareBatteryDifference(){
        assertEquals(Comparison.WITHIN,compare(Output.PURGE,Reference.STANDARD,1200,1300).comparison);
        assertEquals(Comparison.ABOVE,compare(Output.PURGE,Reference.STANDARD,1200,2300).comparison);
        assertEquals(Comparison.BELOW,compare(Output.PURGE,Reference.STANDARD,1200,1299).comparison);
        assertEquals(Comparison.FREE,compare(Output.FUEL,Reference.FREE,0,500).comparison);
        assertEquals(Comparison.INVALID,compare(Output.FUEL,Reference.FREE,-200,500).comparison);
        assertEquals(Comparison.INVALID,compare(Output.FUEL,Reference.FREE,500,200).comparison);
    }
    @Test public void parseExactMilliamps(){
        assertEquals(1234,parse("1,234"));assertEquals(-2000,parse("-2"));assertEquals(0,parse("0"));
        for(String invalid:new String[]{"","1.0001","NaN","501","2e2"})try{parse(invalid);fail(invalid);}catch(IllegalArgumentException expected){}
    }
}
