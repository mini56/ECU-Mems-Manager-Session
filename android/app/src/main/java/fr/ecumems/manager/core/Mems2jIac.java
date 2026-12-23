package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
/** Stopped-engine IAC observation. ROM layouts qualify address interpretation
 * only; 21/12 remains available regardless of identification. */
public final class Mems2jIac {
    private Mems2jIac(){}
    static final class Layout {
        final int ptr,course,speed,force,timeout,counter,command,state,selected,demanded,flags,forceOffset,lockOffset,forceMask,lockMask,maskAddress;
        Layout(int ptr,int course,int speed,int force,int timeout,int counter,int command,int state,int selected,int demanded,int flags,int forceOffset,int lockOffset,int forceMask,int lockMask,int maskAddress){
            this.ptr=ptr;this.course=course;this.speed=speed;this.force=force;this.timeout=timeout;this.counter=counter;this.command=command;this.state=state;this.selected=selected;this.demanded=demanded;this.flags=flags;this.forceOffset=forceOffset;this.lockOffset=lockOffset;this.forceMask=forceMask;this.lockMask=lockMask;this.maskAddress=maskAddress;
        }
    }
    static Layout layout(String rom){
        if(rom==null)return null;
        switch(rom){
            case "ADJMP002":return new Layout(0x28,0x22,0x18,0xd8,0x22e,0x148,0x1f0,0x50c,0xcc,0xe8,0x21e,4,8,4,4,0x230);
            case "ADJMP003":return new Layout(0x28,0x22,0x18,0xd8,0x234,0x148,0x1f0,0x516,0xcc,0xe8,0x21e,4,8,4,4,0x230);
            case "KMJ7P003":return new Layout(0x30,0x26,0x1c,0xf0,0x256,0x17a,0x267,0x5d6,0xe8,0x104,0x29b,5,10,8,4,0x2b0);
            case "KMJ7V001":return new Layout(0x30,0x26,0x1c,0xf8,0x25c,0x17a,0x269,0x5e2,0xe8,0x104,0x29e,5,10,8,4,0x2ac);
            case "KSJBI009":return new Layout(0x7c,0x26,0x1c,0xda,0x230,0x19c,0x24b,0x570,0x11e,0x13a,0x27b,4,8,0x20,0x40,0x290);
            case "KSJBP005":case "KSJBP007":return new Layout(0x28,0x26,0x1c,0xda,0x230,0x14a,0x1f9,0x51c,0xcc,0xe8,0x229,4,8,0x20,0x40,0x23c);
            case "KSJ3P008":return new Layout(0x28,0x26,0x1c,0xe0,0x246,0x14a,0x1ff,0x530,0xcc,0xe8,0x232,4,8,0x20,0x40,0x240);
            case "KSJ3P010":return new Layout(0x28,0x26,0x1c,0xdc,0x244,0x14a,0x1ff,0x52e,0xcc,0xe8,0x232,4,8,0x20,0x40,0x248);
            default:return null;
        }
    }
    static int calibrationAddress(long base,int offset){
        long address=base+offset;
        return base>=0x100000&&base<=0x11ffff&&(base&1)==0&&(address&1)==0&&address>=base&&address+1<=0x11ffff?(int)address:-1;
    }
    static byte[] ramRequest(int address,int count){
        long last=(long)address+count-1;
        if(count<1||count>34||address<0||!(last<=0xffff||address>=0x100000&&last<=0x11ffff))throw new IllegalArgumentException("Fenêtre RAM/calibration non qualifiée");
        return Hex.bytes(0x23,address>>>16,address>>>8&255,address&255,count);
    }
    interface Transport{
        byte[] read(byte[] command,byte[] expected,int timeout)throws IOException;
        byte[] ram(int address,int count,boolean cleanup)throws IOException;
        boolean unresolved();
    }
    static byte[] ram(Transport tx,int address,int count,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())throw new IOException("Observation interrompue");
        byte[] reply=tx.ram(address,count,false);
        if(reply==null||reply.length!=count+1||Hex.u(reply[0])!=0x63)throw new IOException("Lecture mémoire non qualifiée");
        return reply;
    }
    static int word(Transport tx,int address,BooleanSupplier stop)throws IOException{return KwpCodec.word(ram(tx,address,2,stop),1);}
    static long u32(byte[] p,int i){return ((long)KwpCodec.word(p,i)<<16)|KwpCodec.word(p,i+2);}
    static final class State{
        long mask;boolean forcing,locked,referencing,moving,calibrationForced;
        boolean normal(){return (mask&(1L<<18))==0&&!forcing&&!locked&&!referencing&&!calibrationForced;}
        boolean exclusive(){return mask==(1L<<18)&&forcing&&!locked&&!referencing&&!calibrationForced;}
    }
    static State decodeState(Layout l,byte[] p){
        int size=l.maskAddress+4-l.flags;
        if(p==null||p.length!=size+1||Hex.u(p[0])!=0x63)return null;
        State s=new State();s.mask=u32(p,1+l.maskAddress-l.flags);
        boolean kmj=l.forceMask==8;
        s.forcing=(Hex.u(p[1+l.forceOffset])&l.forceMask)!=0;
        s.locked=(Hex.u(p[1+l.lockOffset])&l.lockMask)!=0;
        s.referencing=(Hex.u(p[2+l.forceOffset])&(l.forceMask==4?4:0x40))!=0;
        s.moving=(Hex.u(p[1])&(kmj?0x20:8))!=0;
        s.calibrationForced=(Hex.u(p[1])&(kmj?0x40:0x10))!=0;
        return s;
    }
    static State state(Transport tx,Layout l,BooleanSupplier stop)throws IOException{
        return decodeState(l,ram(tx,l.flags,l.maskAddress+4-l.flags,stop));
    }
    static int position(Transport tx)throws IOException{
        byte[] p=tx.read(Hex.bytes(0x21,0x12),Hex.bytes(0x61,0x12),400);
        if(p==null||p.length<4||!KwpCodec.prefix(p,Hex.bytes(0x61,0x12)))throw new IOException("Position estimée non reçue");
        return (short)KwpCodec.word(p,2);
    }
    static boolean stopped(Transport tx)throws IOException{return Mems2jWorkshop.engineStopped(tx.read(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400));}
    static final class Observation{
        int initial,finalPosition,course=-1,speed,force,timeout,counter,timerCommand,timerState,selected,commanded,demanded;
        boolean firstPosition,lastPosition,stoppedBefore,stoppedAfter,stable;
        State before,after;
        boolean eligible(){return stoppedBefore&&stoppedAfter&&firstPosition&&lastPosition&&stable&&before!=null&&after!=null&&before.normal()&&after.normal()&&before.mask==0&&after.mask==0&&!before.moving&&!after.moving&&course>0&&course<=32767&&initial>=0&&initial<=course&&initial==finalPosition&&selected==initial&&commanded==initial&&demanded==initial&&speed>0&&speed<=32767&&force==65535&&timeout>0&&timeout<=32767&&counter==0&&timerCommand==0&&timerState==1;}
        String summary(){return "Position estimée "+(firstPosition?initial/2.0+" pas":"—")+" ; après "+(lastPosition?finalPosition/2.0+" pas":"—")+" · course calibrée "+(course>0&&stable?course/2.0+" pas":"non confirmée")+" · état normal "+(after==null?"non disponible":after.normal()?"observé":"non observé")+" · préconditions mouvement "+(eligible()?"confirmées":"non réunies")+" · Aucune mesure mécanique indépendante.";}
    }
    static void observe(Observation o,Transport tx,Layout l,BooleanSupplier stop)throws IOException{
        if(stop.getAsBoolean())return;
        o.stoppedBefore=stopped(tx);if(!o.stoppedBefore)return;
        o.initial=position(tx);o.firstPosition=true;
        if(l!=null){
            o.before=state(tx,l,stop);
            o.counter=word(tx,l.counter,stop);o.timerCommand=Hex.u(ram(tx,l.command,1,stop)[1]);o.timerState=Hex.u(ram(tx,l.state,1,stop)[1]);
            byte[] positions=ram(tx,l.selected,6,stop);o.selected=(short)KwpCodec.word(positions,1);o.commanded=(short)KwpCodec.word(positions,5);
            o.demanded=(short)word(tx,l.demanded,stop);
            long base=u32(ram(tx,l.ptr,4,stop),1);
            int ca=calibrationAddress(base,l.course),sp=calibrationAddress(base,l.speed),fo=calibrationAddress(base,l.force),to=calibrationAddress(base,l.timeout);
            if(ca>=0&&sp>=0&&fo>=0&&to>=0){
                o.course=word(tx,ca,stop);o.speed=word(tx,sp,stop);o.force=word(tx,fo,stop);o.timeout=word(tx,to,stop);
                o.stable=base==u32(ram(tx,l.ptr,4,stop),1);
            }
            o.after=state(tx,l,stop);
        }
        if(stop.getAsBoolean())return;
        o.finalPosition=position(tx);o.lastPosition=true;o.stoppedAfter=stopped(tx);
    }
    static void observeResult(Mems2jWorkshop.Result r,Transport tx,String rom,BooleanSupplier stop){
        Observation o=new Observation();
        try{observe(o,tx,layout(rom),stop);}
        catch(IOException|RuntimeException e){r.detail=e.getMessage();r.failed=!stop.getAsBoolean();}
        finally{r.interrupted=stop.getAsBoolean();r.failed|=tx.unresolved();r.detail=(r.detail.isEmpty()?"":r.detail+" · ")+o.summary();}
    }
}
