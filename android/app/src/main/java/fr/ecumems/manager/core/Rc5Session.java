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
    private final BooleanSupplier cancelled;
    private boolean ready,closed;
    private long lastReply=-1;
    private int variant;
    private Rc5Identification identification;
    public Rc5Session(SerialLink link,BooleanSupplier cancelled,Consumer<String> trace){
        this.link=link;this.cancelled=cancelled;wire=new Wire(link,cancelled,trace);
    }
    public static int packetLength(int header){
        if((header&0xc0)!=0x80&&(header&0xc0)!=0xc0)return -1;
        int n=(header&0x3f)+1;return n>=3&&n<=64?n:-1;
    }
    public static boolean valid(byte[] packet){
        if(packet==null||packet.length<3||packetLength(Hex.u(packet[0]))!=packet.length)return false;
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
        wire.discardInput();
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
        if(!pingExchange())throw new IOException("Ping RC5 non confirmé");
        ready=true;
        try{return readIdentification().describe();}
        catch(java.net.SocketTimeoutException e){return "Session SRS confirmée ; identification non reçue";}
    }
    private boolean pingExchange()throws IOException {
        return Arrays.equals(exchange(0,1100),Hex.bytes(0xc2,0,0x3d));
    }
    /** The PC monitors a connected controller with 00, not continuous DTC queries. */
    public boolean ping()throws IOException{
        if(!ready||closed)throw new IOException("RC5 non connecté");
        try{return pingExchange();}catch(java.net.SocketTimeoutException e){return false;}
    }
    public Rc5Identification readIdentification()throws IOException{
        if(!ready||closed)throw new IOException("RC5 non connecté");
        identification=null;variant=0;
        Rc5Identification id=Rc5Identification.decode(exchange(0xee,1300));
        variant=id.variant;identification=id;
        return id;
    }
    public Rc5Identification identification(){return identification;}
    public static String identity(byte[] p){return Rc5Identification.decode(p).describe();}
    public Rc5Diagnostic.Report readReport()throws IOException{
        if(!ready||closed)throw new IOException("RC5 non connecté");
        byte[] p=exchange(0x33,1300),extra=null;
        if((p.length-3)%2==0&&p.length>3){
            try{extra=exchange(0x3c,1300);}
            catch(java.net.SocketTimeoutException e){/* missing supplement is not a missing primary fault */}
        }
        return Rc5Diagnostic.decode(p,extra,variant);
    }
    public String readFaults()throws IOException{return readReport().describe();}
    public Rc5Clear.Result clearFaults()throws IOException{
        if(!ready||closed)throw new IOException("RC5 non connecté");
        return Rc5Clear.run(new Rc5Clear.Transport(){public Rc5Diagnostic.Report read()throws IOException{return readReport();}
            public byte[] clear()throws IOException{return exchange(0xc3,1300);}},cancelled);
    }
    @Override public void close()throws IOException{
        if(closed)return;closed=true;ready=false;
        try{link.setBreak(false);}finally{link.close();}
    }
}
