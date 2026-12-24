package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
import java.util.ArrayList;
public class Mems2jIdleCorrectionTest{
    @Test public void limits(){assertTrue(Mems2jIdleCorrection.valid(0,200));assertTrue(Mems2jIdleCorrection.valid(1,50));assertFalse(Mems2jIdleCorrection.valid(1,75));assertFalse(Mems2jIdleCorrection.valid(0,26));assertFalse(Mems2jIdleCorrection.valid(0,-25));}
    @Test public void absoluteNotIncrement(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_CORRECTION,0,100);
        ArrayList<String> cmd=new ArrayList<>();
        Mems2jWorkshop.Result r=Mems2jWorkshop.run(q,(a,b,c,d)->{cmd.add(Hex.of(a));
            if(cmd.size()==1)return Hex.bytes(0x61,0x3a,0,0,0,25,0,0);
            if(cmd.size()==2){assertArrayEquals(Hex.bytes(0x31,0xc6,0,100),a);return Hex.bytes(0x71,0xc6);}
            assertArrayEquals(Hex.bytes(0x21,0x3a),a);return Hex.bytes(0x61,0x3a,0,0,0,100,0,0);
        },()->false);
        assertEquals(3,cmd.size());assertTrue(r.settingReadback);assertFalse(r.uncertain());
    }
    @Test public void refusalNoRepeat(){
        Mems2jWorkshop.Request q=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IDLE_CORRECTION,1,25);
        int[] n={0};Mems2jWorkshop.Result r=Mems2jWorkshop.run(q,(a,b,c,d)->{n[0]++;return n[0]==1?Hex.bytes(0x61,0x3a,0,0,0,0,0,0):Hex.bytes(0x7f,0x31,0x22);},()->false);
        assertEquals(2,n[0]);assertTrue(r.refused);assertFalse(r.settingReadback);
    }
}
