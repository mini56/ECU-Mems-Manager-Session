package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems3WorkshopTest {
    @Test public void partialTemperatureDoesNotInventValues(){
        long[] time={0};Mems3Workshop.Result r=Mems3Workshop.run(Mems3Workshop.Mode.TEMPERATURE,new Mems3Workshop.Transport(){
            public byte[] read(int id){return Hex.bytes(0x61,id,0x0b,0xb8);}
            public void pause(int n){time[0]+=n;}
        },()->false,()->false,()->time[0],p->{});
        assertTrue(r.complete);assertEquals(4,r.packets());assertEquals(0,r.samples(1));assertEquals(0,r.samples(2));
    }
    @Test public void tpsRefusesRunningAndNeedsOperator(){
        long[] time={0};Mems3Workshop.Result r=Mems3Workshop.run(Mems3Workshop.Mode.TPS,new Mems3Workshop.Transport(){
            public byte[] read(int id){return Hex.bytes(0x61,id,0,1,0,0,0,0,0,1,0,1);}
            public void pause(int n){time[0]+=n;}
        },()->false,()->false,()->time[0],p->{});
        assertFalse(r.complete);assertTrue(r.interrupted);
    }
}
