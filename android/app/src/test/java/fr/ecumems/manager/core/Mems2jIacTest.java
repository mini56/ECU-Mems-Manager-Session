package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;
public class Mems2jIacTest {
    @Test public void calibrationBoundaries(){
        assertEquals(0x100026,Mems2jIac.calibrationAddress(0x100000,0x26));
        assertEquals(-1,Mems2jIac.calibrationAddress(0x100001,0x26));
        assertEquals(-1,Mems2jIac.calibrationAddress(0x11fff0,0x26));
        assertArrayEquals(Hex.bytes(0x23,0x10,0,0x26,2),Mems2jIac.ramRequest(0x100026,2));
    }
    @Test public void b2EncodingUsesLongRelease(){
        assertArrayEquals(Hex.bytes(0x30,0xb2,0xff,0,80),Mems2jIac.force(80,100));
        assertArrayEquals(Hex.bytes(0x30,0xb2,0,0,0),Mems2jIac.longRelease());
        assertEquals(-1,Mems2jIac.target(new Mems2jIac.Observation(),2));
    }
    private static final class Fake implements Mems2jIac.Transport{
        final Mems2jIac.Layout l=Mems2jIac.layout("ADJMP002");boolean miss,started,released;int target;
        public byte[] read(byte[] cmd,byte[] expected,int timeout){
            int id=Hex.u(cmd[1]);return id==0x18?Hex.bytes(0x61,id,3):Hex.bytes(0x61,id,0,id==0x12?20:0);
        }
        public byte[] ram(int address,int count,boolean cleanup){
            byte[] p=new byte[count+1];p[0]=0x63;
            if(address==l.ptr){p[2]=0x10;return p;}
            if(address==l.selected){p[2]=20;p[6]=20;}
            if(address==l.demanded)p[2]=20;
            if(address==l.state)p[1]=1;
            if(address==0x100000+l.course)p[2]=100;
            if(address==0x100000+l.speed)p[2]=50;
            if(address==0x100000+l.force){p[1]=(byte)255;p[2]=(byte)255;}
            if(address==0x100000+l.timeout)p[2]=100;
            return p;
        }
        public boolean unresolved(){return false;}
        public void prepare(){}
        public byte[] active(byte[] cmd,byte[] expected,long deadline){
            if(Hex.u(cmd[0])==0x30){started=true;target=KwpCodec.word(cmd,3);return miss?null:Hex.bytes(0x70,0xb2);}
            return Hex.bytes(0x61,Hex.u(cmd[1]),0,Hex.u(cmd[1])==0x12?target:0);
        }
        public byte[] release(byte[] cmd,byte[] expected){assertArrayEquals(Mems2jIac.longRelease(),cmd);released=true;return expected;}
        public boolean releaseAmbiguous(){return false;}
    }
    @Test public void qualifiedMoveAndAmbiguousStartStillRelease(){
        Mems2jWorkshop.Request request=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IAC_MOVE,0,2);
        for(boolean miss:new boolean[]{false,true}){
            Fake f=new Fake();f.miss=miss;Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(request);
            Mems2jIac.move(r,f,"ADJMP002",()->false,()->0);
            assertTrue(f.started);assertEquals(22,f.target);assertTrue(f.released);assertEquals(miss,r.uncertain());
        }
    }
    @Test public void calibratedAbsoluteAndQuarterAreNotRelative(){
        Mems2jIac.Observation o=new Mems2jIac.Observation();
        o.stoppedBefore=o.stoppedAfter=o.firstPosition=o.lastPosition=o.stable=true;
        o.before=new Mems2jIac.State();o.after=new Mems2jIac.State();
        o.course=101;o.initial=o.finalPosition=o.selected=o.commanded=o.demanded=20;
        o.speed=50;o.force=65535;o.timeout=100;o.timerState=1;
        assertEquals(51,Mems2jIac.target(o,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IAC_QUARTER,0,2)));
        assertEquals(100,Mems2jIac.target(o,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IAC_ABSOLUTE,0,100)));
        assertEquals(-1,Mems2jIac.target(o,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IAC_ABSOLUTE,0,102)));
        assertEquals(-1,Mems2jIac.target(o,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.IAC_ABSOLUTE,0,20)));
    }
    @Test public void unknownMapDoesNotInventAddresses(){assertNull(Mems2jIac.layout("UNKNOWN"));}
    @Test public void controlStateUsesIndependentBits(){
        Mems2jIac.Layout l=Mems2jIac.layout("KSJ3P010");
        byte[] p=new byte[l.maskAddress+4-l.flags+1];p[0]=0x63;
        assertTrue(Mems2jIac.decodeState(l,p).normal());
        p[1+l.forceOffset]=0x20;p[1+l.maskAddress-l.flags+1]=4;
        assertTrue(Mems2jIac.decodeState(l,p).exclusive());
        p[2+l.forceOffset]=0x40;assertFalse(Mems2jIac.decodeState(l,p).exclusive());
    }
}
