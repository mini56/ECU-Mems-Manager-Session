package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.IOException;
import static org.junit.Assert.*;
public class RoscoRestartTest {
    static final class Fake implements RoscoRestart.Transport {
        boolean moving,fail;int sends,reply;long deadline;
        @Override public RoscoWorkshop.Safety read(){byte[] a=new byte[26];a[0]=26;if(moving)a[1]=1;return RoscoWorkshop.Safety.from80(a,1);}
        @Override public int restart(long deadline)throws IOException{this.deadline=deadline;sends++;if(fail)throw new IOException("no answer");return reply;}
    }
    @Test public void receiptIsNotReboot(){Fake f=new Fake();RoscoRestart.Result r=RoscoRestart.run(f,()->false,()->10);assertTrue(r.acknowledged());assertTrue(r.attempted);assertEquals(1,f.sends);assertEquals(710,f.deadline);assertTrue(r.description().contains("non vérifié"));}
    @Test public void noRepeatOnMissingOrNegativeReceipt(){Fake f=new Fake();f.fail=true;RoscoRestart.Result r=RoscoRestart.run(f,()->false,()->10);assertTrue(r.uncertain());assertEquals(1,f.sends);f.fail=false;f.reply=1;r=RoscoRestart.run(f,()->false,()->10);assertTrue(r.uncertain());assertFalse(r.acknowledged());assertEquals(2,f.sends);}
    @Test public void blockedWhileRunning(){Fake f=new Fake();f.moving=true;RoscoRestart.Result r=RoscoRestart.run(f,()->false,()->10);assertFalse(r.attempted);assertEquals(0,f.sends);}
}
