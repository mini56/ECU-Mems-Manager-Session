package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;

/** Configuration session on the same USB port, never a generic memory interface. */
final class Lucas5AsConfigTransport {
    private final SerialLink link;
    private final Wire wire;
    Lucas5AsConfigTransport(SerialLink link,BooleanSupplier cancelled){
        this.link=link;wire=new Wire(link,cancelled,ignored->{});
    }
    static boolean slowBitHigh(int i){
        if(i==0)return false;if(i==9)return true;
        if(i<1||i>8)throw new IllegalArgumentException("bit");
        return ((0x9d>>(i-1))&1)!=0;
    }
    void enter()throws IOException{
        link.configure(9600,SerialLink.Parity.NONE);link.setBreak(false);wire.discardInput();wire.pause(300);
        long start=Wire.now();
        try{for(int i=0;i<10;i++){wire.check();link.setBreak(!slowBitHigh(i));wire.waitUntil(start+(i+1)*200L);}}
        finally{link.setBreak(false);}
        if(!Arrays.equals(reply(3,2200),Hex.bytes(0x55,0x83,0xf7)))throw new IOException("Réveil configuration 5AS non reconnu");
    }
    private byte[] reply(int count,int timeout)throws IOException{
        byte[] response=wire.exact(count,timeout);
        assertQuiet();return response;
    }
    private void assertQuiet()throws IOException{
        Wire.Burst extra=wire.capture(10,30,1);
        if(extra.bytes.length!=0||extra.overflow||!extra.quiet)throw new IOException("Octets inattendus en configuration 5AS");
    }
    int read(Lucas5AsConfiguration.Field field)throws IOException{
        final int address;
        switch(field){
            case ALARM_INDICATORS:address=0x136;break;
            case LOW_BATTERY:address=0x138;break;
            case BONNET:address=0x13e;break;
            case LED_DISARMED:address=0x189;break;
            case LED_ARMED:address=0x190;break;
            case REMOTE_COUNT:address=0x153;break;
            case NO_IGNITION_TIMER:address=0x121;break;
            case IGNITION_ONLY_TIMER:address=0x1ad;break;
            case IGNITION_AND_DOOR_TIMER:address=0x120;break;
            case SUPERLOCKING_SECOND:address=0x19a;break;
            default:throw new IOException("Champ 5AS non documenté");
        }
        byte[] request=Hex.bytes(0x40|(address&1),address>>1,0,0xaa);
        for(int i=0;i<request.length;i++){
            assertQuiet();wire.send(new byte[]{request[i]});byte[] received=reply(i==3?2:1,500);
            if(received[0]!=request[i])throw new IOException("Écho configuration 5AS incorrect");
            if(i==3)return Hex.u(received[1]);
        }
        throw new IOException("Échange configuration incomplet");
    }
}
