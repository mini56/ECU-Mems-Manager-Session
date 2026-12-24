package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import static org.junit.Assert.*;
public class Lucas5AsLearningCycleTest {
    @Test public void failedStartDoesNotPermitAnotherStartAndStopRemainsPossible(){
        Lucas5AsLearningCycle cycle=new Lucas5AsLearningCycle();List<Integer> sent=new ArrayList<>();
        assertFalse(cycle.begin(command->{sent.add(command);throw new IOException("timeout");}));
        assertEquals(Lucas5AsLearningCycle.Phase.UNCERTAIN,cycle.phase());assertTrue(cycle.possiblyActive());
        assertFalse(cycle.begin(sent::add));assertTrue(cycle.finish(sent::add));
        assertEquals(Arrays.asList(0x5f,0x6f),sent);assertFalse(cycle.possiblyActive());
    }
    @Test public void failedStopRemainsUncertainUntilExplicitRetry(){
        Lucas5AsLearningCycle cycle=new Lucas5AsLearningCycle();assertTrue(cycle.begin(command->{}));
        assertFalse(cycle.finish(command->{throw new IOException("timeout");}));
        assertTrue(cycle.possiblyActive());assertTrue(cycle.finish(command->{}));assertFalse(cycle.finish(command->{}));
    }
}
