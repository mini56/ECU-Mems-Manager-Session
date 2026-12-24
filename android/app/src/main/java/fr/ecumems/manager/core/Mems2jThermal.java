package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** DDBR4301 and passive DDBR5201, on one serial owner. Temperatures
 * and control states are ECU observations, never independent feedback. */
public final class Mems2jThermal {
    private Mems2jThermal(){}
    public static final String[] PROFILES={"Mini (LDR 85°C, huile 88°C)","PR3/R3-R8 (LDR 88°C, huile 70°C)","R17 KV6 (LDR 85°C, huile 80°C)"};
    static final int[] ECT={850,880,850},OIL={880,700,800}; // tenths C
    static byte[] read(Mems2jFaultClear.Exchange tx,BooleanSupplier stop,int id,int length)throws IOException{
        if(stop.getAsBoolean())throw new IOException("Observation interrompue");
        return Mems2jSensors.read(tx,id,length);
    }
    static int temperature(byte[] p)throws IOException{
        int raw=(short)KwpCodec.word(p,2);
        if(raw<0)throw new IOException("Température brute invalide");
        return raw-2732;
    }
    static final class Warmup{
        boolean coolantReached;
        long oilReadAfter=-1;
        boolean observe(int profile,int coolant,int oil,long elapsed){
            if(coolant>=ECT[profile])coolantReached=true;
            if(!coolantReached)return false;
            if(oilReadAfter<0&&oil<OIL[profile]){oilReadAfter=elapsed+240000;return false;}
            if(oilReadAfter>=0&&elapsed<oilReadAfter)return false;
            return coolant>=ECT[profile]&&oil>=OIL[profile];
        }
    }
    static String temperatures(int profile,int coolant,int oil){
        return "LDR "+coolant/10.0+" / "+ECT[profile]/10.0+" °C · Huile "+oil/10.0+" / "+OIL[profile]/10.0+" °C";
    }
    static void warmup(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        int profile=r.request.channel;Warmup state=new Warmup();long start=clock.getAsLong(),last=start;String report="Aucune mesure qualifiée";
        try{
            while(!stop.getAsBoolean()){
                // Consecutive positive receipts; a stopped engine does not
                // qualify a completed thermal stage.
                int engine=Hex.u(read(tx,stop,0x14,3)[2]);
                int rpm=(short)KwpCodec.word(read(tx,stop,0x09,4),2);
                if((engine&16)==0||rpm<600){r.detail="Moteur démarré/régime ≥600 non confirmé";return;}
                int coolant=temperature(read(tx,stop,0x01,4)),oil=temperature(read(tx,stop,0x02,4));
                long now=clock.getAsLong(),elapsed=now-start;
                if(stop.getAsBoolean())return;
                if(now-last>15000){r.detail="Données thermiques non fraîches";return;}last=now;
                report=temperatures(profile,coolant,oil)+" · "+rpm+" tr/min";
                boolean reached=state.observe(profile,coolant,oil,elapsed);
                long remaining=state.oilReadAfter<0?0:Math.max(0,state.oilReadAfter-elapsed);
                progress.accept(report+(remaining>0?" · Attente huile "+((remaining+999)/1000)+" s":"")+" · Surveiller le moteur et arrêter en cas d’anomalie");
                if(reached){r.warmReached=true;r.detail="Cibles ECU atteintes";return;}
                pause.pause(250);
            }
        }finally{if(r.detail.isEmpty())r.detail="Observation interrompue";r.detail+=" · "+report+" · Observation seule, sans commande ni diagnostic des sondes.";}
    }
    static String idleVerdict(int profile,int coolant,int oil,byte[] faults,int rpm,int switches,int outputs,int position,int engine,int error,int correction){
        if(!Mems2jFaultClear.complete(faults)||(Hex.u(faults[12])&0x14)!=0||(Hex.u(faults[23])&5)!=0)
            return "Défauts thermiques présents ou non qualifiés";
        if(coolant<ECT[profile]||oil<OIL[profile])return "Températures cibles non atteintes";
        if(rpm<=0||(switches&9)!=0||(outputs&0x0238)!=0||position<0||(engine&1)==0||correction!=0)return "Conditions du ralenti non réunies";
        return error>=-50&&error<=50?"Écart de ralenti dans la plage ±50 tr/min":"Écart de ralenti hors plage ±50 tr/min";
    }
    static void idle(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop)throws IOException{
        int profile=r.request.channel;
        int rpm=(short)KwpCodec.word(read(tx,stop,0x09,4),2),switches=Hex.u(read(tx,stop,0x0f,3)[2]);
        int outputs=KwpCodec.word(read(tx,stop,0x15,4),2),position=(short)KwpCodec.word(read(tx,stop,0x12,4),2);
        int engine=Hex.u(read(tx,stop,0x14,3)[2]),error=(short)KwpCodec.word(read(tx,stop,0x21,4),2);
        byte[] settings=read(tx,stop,0x3a,8);if(!Mems2jLearnedSettings.full(settings)){r.detail="Lecture des corrections non qualifiée";return;}
        int correction=(short)KwpCodec.word(settings,4);
        int coolant=temperature(read(tx,stop,0x01,4)),oil=temperature(read(tx,stop,0x02,4));
        byte[] faults=read(tx,stop,0x19,28);
        if(stop.getAsBoolean()){r.detail="Observation interrompue";return;}
        r.detail=idleVerdict(profile,coolant,oil,faults,rpm,switches,outputs,position,engine,error,correction)+
            " · "+temperatures(profile,coolant,oil)+" · régime "+rpm+" tr/min · écart "+error+" tr/min · correction "+correction+" tr/min · position estimée "+position/2.0+" pas · Aucun forçage, test actif distinct.";
    }
}
