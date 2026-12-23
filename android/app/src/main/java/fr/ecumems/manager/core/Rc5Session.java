package fr.ecumems.manager.core;

import java.io.Closeable;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;

/** SRS RC5/EC5 read path, based on desktop rc5protocol.h. No actuator command. */
public final class Rc5Session implements Closeable {
    private final SerialLink link;
    private final Wire wire;
    private boolean ready,closed;
    private long lastReply=-1;
    public Rc5Session(SerialLink link,BooleanSupplier cancelled,Consumer<String> trace){
        this.link=link;wire=new Wire(link,cancelled,trace);
    }
    public static int packetLength(int header){
        if((header&0xc0)!=0x80&&(header&0xc0)!=0xc0)return -1;
        int n=(header&0x3f)+1;return n>=3&&n<=64?n:-1;
    }
    public static boolean valid(byte[] packet){
        if(packet.length<3||packetLength(Hex.u(packet[0]))!=packet.length)return false;
        int sum=0;for(byte b:packet)sum+=Hex.u(b);return (sum&255)==255;
    }
    public static byte[] request(int command){return Hex.bytes(0x82,command,(0xff-0x82-command)&255);}
    private static boolean reply(byte[] packet,int command){return valid(packet)&&(Hex.u(packet[0])&0xc0)==0xc0&&Hex.u(packet[1])==command;}
    private byte[] exchange(int command,int timeout)throws IOException{
        if(lastReply>=0)wire.waitUntil(lastReply+200);
        wire.discardInput();
        byte[] sent=request(command);wire.send(sent);
        long deadline=Wire.now()+timeout;
        byte[] buf=new byte[0];
        while(true){
            while(buf.length>0){
                if(KwpCodec.prefix(buf,sent)){buf=Arrays.copyOfRange(buf,sent.length,buf.length);continue;}
                if(buf.length<sent.length&&KwpCodec.prefix(sent,buf))break;
                int n=packetLength(Hex.u(buf[0]));
                if(n<0){buf=Arrays.copyOfRange(buf,1,buf.length);continue;}
                if(buf.length<n)break;
                byte[] p=Arrays.copyOf(buf,n);
                if(!valid(p)){buf=Arrays.copyOfRange(buf,1,buf.length);continue;}
                buf=Arrays.copyOfRange(buf,n,buf.length);
                if(reply(p,command)){lastReply=Wire.now();return p;}
            }
            int value=wire.next(deadline);
            if(buf.length>=64)throw new IOException("Trame RC5 trop longue");
            buf=Arrays.copyOf(buf,buf.length+1);buf[buf.length-1]=(byte)value;
        }
    }
    public String connect()throws IOException{
        if(closed||ready)throw new IllegalStateException("Session RC5 déjà utilisée");
        link.configure(2400,SerialLink.Parity.NONE);
        boolean[] levels={false,true,false,true,false,true,false};
        int[] times={2000,200,400,400,400,400,200};
        try{
            for(int i=0;i<levels.length;i++){wire.check();link.setBreak(levels[i]);wire.pause(times[i]);}
        }finally{link.setBreak(false);}
        byte[] wake=Hex.bytes(0x55,0x06,0x3b);
        long deadline=Wire.now()+1100;int pos=0;
        while(pos<wake.length){
            int b=wire.next(deadline);
            pos=b==Hex.u(wake[pos])?pos+1:b==Hex.u(wake[0])?1:0;
        }
        wire.pause(700);
        if(!Arrays.equals(exchange(0,1100),Hex.bytes(0xc2,0,0x3d)))throw new IOException("Ping RC5 non confirmé");
        ready=true;
        try{return identity(exchange(0xee,1300));}
        catch(java.net.SocketTimeoutException e){return "Session SRS confirmée ; identification non reçue";}
    }
    public static String identity(byte[] p){
        if(!reply(p,0xee))throw new IllegalArgumentException("Invalid RC5 ID");
        byte[] a=Arrays.copyOfRange(p,2,p.length-1);
        StringBuilder text=new StringBuilder("Identification : "+Hex.of(a));
        if(a.length>=8){
            int id=Hex.u(a[7]);
            text.append("\nType : ").append(id==0x12?"EC5":id==0x13||id==0x23?"RC5":"Non déterminé");
        }
        if(a.length>=9)text.append("\nConfiguration déclarée : ").append(Hex.of(new byte[]{a[8]}));
        if(a.length>=13)text.append("\nCode-barres : ").append(Hex.of(Arrays.copyOfRange(a,9,13)));
        return text.toString();
    }
    public String readFaults()throws IOException{
        if(!ready)throw new IOException("RC5 non connecté");
        byte[] p=exchange(0x33,1300);
        StringBuilder text=new StringBuilder("Défauts SRS :\n");
        int count=(p.length-3)/2;
        for(int i=0;i<count;i++){
            int offset=2+2*i;
            int id=KwpCodec.word(p,offset);
            text.append(String.format(java.util.Locale.ROOT,"%04X",id));
            text.append(id>=0x2000&&id<=0x2fff?" — historique":" — état à qualifier").append('\n');
        }
        boolean complete=(p.length-3)%2==0;
        if(!complete)text.append("Réponse partielle\n");
        else if(count==0)text.append("Aucun enregistrement DTC reçu\n");
        text.append("33 : ").append(Hex.of(p));
        if(complete&&count>0){
            try{
                byte[] extra=exchange(0x3c,1300);
                text.append("\n3C : ").append(Hex.of(extra));
                if((extra.length-3)%2!=0||(extra.length-3)/2!=count)text.append(" (non associé)");
            }catch(java.net.SocketTimeoutException e){text.append("\n3C : non reçu");}
        }
        return text.toString();
    }
    @Override public void close()throws IOException{
        if(closed)return;closed=true;ready=false;
        try{link.setBreak(false);}finally{link.close();}
    }
}
