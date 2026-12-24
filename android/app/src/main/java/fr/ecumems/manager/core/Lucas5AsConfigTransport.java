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
    private static int address(Lucas5AsConfiguration.Field field)throws IOException{
        switch(field){
            case ALARM_INDICATORS:return 0x136;
            case LOW_BATTERY:return 0x138;
            case BONNET:return 0x13e;
            case LED_DISARMED:return 0x189;
            case LED_ARMED:return 0x190;
            case REMOTE_COUNT:return 0x153;
            case NO_IGNITION_TIMER:return 0x121;
            case IGNITION_ONLY_TIMER:return 0x1ad;
            case IGNITION_AND_DOOR_TIMER:return 0x120;
            case SUPERLOCKING_SECOND:return 0x19a;
            default:throw new IOException("Champ 5AS non documenté");
        }
    }
    int read(Lucas5AsConfiguration.Field field)throws IOException{
        int address=address(field);
        byte[] request=Hex.bytes(0x40|(address&1),address>>1,0,0xaa);
        for(int i=0;i<request.length;i++){
            assertQuiet();wire.send(new byte[]{request[i]});byte[] received=reply(i==3?2:1,500);
            if(received[0]!=request[i])throw new IOException("Écho configuration 5AS incorrect");
            if(i==3)return Hex.u(received[1]);
        }
        throw new IOException("Échange configuration incomplet");
    }
    /** Fixed five named fields only; reject all diagnostic fields. Echo is not a verified write. */
    void writeNamed(Lucas5AsConfiguration.Field field,int value)throws IOException{
        if(value<0||value>255)throw new IOException("Valeur nommée invalide");
        switch(field){
            case ALARM_INDICATORS:case LOW_BATTERY:case BONNET:case LED_DISARMED:case LED_ARMED:break;
            default:throw new IOException("Champ informatif non modifiable");
        }
        int address=address(field);
        byte[] request=Hex.bytes(0x60|(address&1),address>>1,value,0xaa);
        for(byte octet:request){
            assertQuiet();wire.send(new byte[]{octet});
            if(reply(1,500)[0]!=octet)throw new IOException("Écho écriture 5AS incorrect");
        }
    }

}
