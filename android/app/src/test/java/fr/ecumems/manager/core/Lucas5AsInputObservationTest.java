package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Lucas5AsInputObservationTest {
    private Lucas5AsStatusSample sample(int byte14){
        byte[] response=new byte[16];response[0]=16;response[14]=(byte)byte14;
        return new Lucas5AsStatusSample(response,0);
    }
    @Test public void gapNeverCreatesTransition(){
        Lucas5AsInputObservation observation=new Lucas5AsInputObservation(Lucas5AsStatusSample.Input.IGNITION,0);
        observation.observe(sample(0),100);observation.observe(new Lucas5AsStatusSample(new byte[]{2,0},0),200);
        observation.observe(sample(1),300);observation.observe(sample(0),400);
        observation.observe(sample(1),15000);
        String result=observation.describe("terminé");
        assertTrue(result.contains("Bas (0) : 2 ; haut (1) : 1 ; absents : 1"));
        assertTrue(result.contains("exploitables : 1"));assertTrue(result.contains("Les deux niveaux"));
        assertTrue(observation.expired(15000));
    }
}
