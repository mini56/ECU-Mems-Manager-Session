package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class AndroidHelpTest {
    @Test public void allMenusHaveOfflineContent(){
        for(AndroidHelp.Topic t:AndroidHelp.Topic.values())assertTrue(AndroidHelp.topic(t).length()>60);
        for(RoscoWorkshop.Action a:RoscoWorkshop.Action.values())assertTrue(a.label,AndroidHelp.action(a).length()>60);
        for(RoscoSensorObservation.Mode m:RoscoSensorObservation.Mode.values())assertTrue(m.label,AndroidHelp.observation(m).length()>60);
    }
    @Test public void irreversibleOperationsExplicit(){
        assertTrue(AndroidHelp.action(RoscoWorkshop.Action.TEMP_RECURRENCE).contains("efface"));
        assertTrue(AndroidHelp.action(RoscoWorkshop.Action.TRIM_EXERCISE).contains("restauration peut échouer"));
        assertTrue(AndroidHelp.action(RoscoWorkshop.Action.RESTART_ECU).contains("reconnecter manuellement"));
        assertTrue(AndroidHelp.topic(AndroidHelp.Topic.USB).contains("Aucun Wi-Fi ni Bluetooth"));
    }
}
