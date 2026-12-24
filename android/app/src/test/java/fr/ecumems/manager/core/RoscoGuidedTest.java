package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoGuidedTest {
    @Test public void menuMatchesDesktop(){
        int[] actual=java.util.Arrays.stream(RoscoGuided.values()).mapToInt(g->g.desktopIndex).toArray();
        assertArrayEquals(new int[]{11,19,14,3,18,4,10,12,21,22,23,24,25,26},actual);
        assertEquals(8,RoscoGuided.OUTPUT.actions().length);
        assertEquals(4,RoscoGuided.INJECTORS.actions().length);
        assertEquals(RoscoSensorObservation.Mode.CONTACT,RoscoGuided.CONTACT.mode);
        assertNull(RoscoGuided.REFERENCES.mode);
    }
}
