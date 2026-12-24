package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class RoscoSignalObservationTest {
    private RoscoSignalObservation.Receipt read(boolean echo,int... values){
        return RoscoSignalObservation.decode(Hex.bytes(values),echo,true);
    }
    @Test public void terminalCodes(){
        for(int i=0;i<7;i++){assertEquals(RoscoSignalObservation.Kind.TERMINAL,read(false,0xd2,2,i).kind);assertEquals(i,read(false,0xd2,2,i).code);}
    }
    @Test public void echoExplicit(){
        assertEquals(6,read(true,0xd2,0xd2,2,6).code);
        assertEquals(RoscoSignalObservation.Kind.MALFORMED,read(true,0xd2,2,6).kind);
        assertEquals(RoscoSignalObservation.Kind.MALFORMED,read(false,0xd2,0xd2,2,6).kind);
    }
    @Test public void pendingIsNotTerminal(){assertEquals(RoscoSignalObservation.Kind.PENDING,read(false,0xd2,2,7).kind);assertEquals(-1,read(false,0xd2,2,7).code);}
    @Test public void missingAndTruncated(){
        assertEquals(RoscoSignalObservation.Kind.MISSING,read(false).kind);
        assertEquals(RoscoSignalObservation.Kind.MISSING,read(true,0xd2).kind);
        assertEquals(RoscoSignalObservation.Kind.MALFORMED,read(false,0xd2,2).kind);
    }
    @Test public void rejectsUnknownOrTrailing(){
        assertEquals(RoscoSignalObservation.Kind.UNKNOWN,read(false,0xd2,3,1).kind);
        assertEquals(RoscoSignalObservation.Kind.UNKNOWN,read(false,0xd2,2,8).kind);
        assertEquals(RoscoSignalObservation.Kind.MALFORMED,read(false,0xd2,2,1,0).kind);
    }
    @Test public void rejectsUnbounded(){assertEquals(RoscoSignalObservation.Kind.MALFORMED,RoscoSignalObservation.decode(Hex.bytes(0xd2,2,1),false,false).kind);}
}
