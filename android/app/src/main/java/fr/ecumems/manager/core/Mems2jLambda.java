package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** DDBR5405 internal ECM voltage observation, not sensor-terminal voltage. */
public final class Mems2jLambda {
    private Mems2jLambda(){}
    static int clamped(byte[] p){
        if(!Mems2jFaultClear.complete(p))return -1;
        if((Hex.u(p[26])&0x10)!=0)return 1;
        if((Hex.u(p[26])&0x20)!=0)return 2;
        return 0;
    }
    static final class Bank{
        int feedback=-1,n,min,max,extreme,transitions;long last=-1,feedbackAt=-1;
        void reset(){n=0;extreme=0;transitions=0;last=-1;}
        void observe(boolean six,int active,int coolant,int rpm,int mv,long now){
            feedback=active;feedbackAt=now;
            if(active!=1||coolant<=200||rpm<=0||mv<0){reset();return;}
            if(last>=0&&(now<last||now-last>3000))reset();
            if(n++==0){min=max=mv;}else{min=Math.min(min,mv);max=Math.max(max,mv);}
            last=now;int next=mv<(six?1575:1400)?-1:mv>(six?2025:2200)?1:0;
            if(next!=0){if(extreme!=0&&next!=extreme)transitions++;extreme=next;}
        }
        boolean fresh(long now){return n>=2&&last>=0&&now>=last&&now-last<=3000;}
        String series(){return n==0?"—":min/1000.0+"–"+max/1000.0+" V · n="+n+" · transitions="+transitions;}
        String verdict(long now,boolean finished){
            if(!finished||feedbackAt<0||now<feedbackAt||now-feedbackAt>3000)return "Observation non concluante";
            if(feedback==0)return "Régulation inactive · aucun verdict sur la sonde";
            if(feedback!=1||!fresh(now))return "Conditions ou mesures insuffisantes";
            if(transitions>0)return "Commutation observée dans la plage constructeur";
            if(min==max&&min>=1800&&min<=2200)return "Valeurs constantes 1,8–2,2 V : suspicion de circuit ouvert, à confirmer au multimètre ou à l’oscilloscope";
            return "Commutation complète non observée : vérifier circuit et cadence de lecture ; pas de panne certaine";
        }
    }
    static void run(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        boolean six=r.request.topology==6;int count=six?2:1;
        int clamp=clamped(Mems2jThermal.read(tx,stop,0x19,28));
        if(clamp!=0){r.detail=clamp<0?"Défauts non qualifiés":"Banc "+clamp+" : régulation de richesse bloquée en butée ; diagnostiquer avant le test lambda";return;}
        Bank[] banks={new Bank(),new Bank()};long start=clock.getAsLong();
        String thresholds=six?"<1,575 V / >2,025 V":"<1,4 V / >2,2 V";
        try{
            while(!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()-start<30000){
                int coolant=Mems2jThermal.temperature(Mems2jThermal.read(tx,stop,0x01,4));
                int rpm=(short)KwpCodec.word(Mems2jThermal.read(tx,stop,0x09,4),2);
                // Short 0A variants never fabricate bank 2.
                byte[] voltages=Mems2jThermal.read(tx,stop,0x0a,six?12:6);
                int active=Hex.u(Mems2jThermal.read(tx,stop,0x13,3)[2]);
                if(stop.getAsBoolean())return;
                long now=clock.getAsLong();
                for(int i=0;i<count;i++)banks[i].observe(six,(active>>i)&1,coolant,rpm,(short)KwpCodec.word(voltages,i==0?4:10),now);
                progress.accept("LDR "+coolant/10.0+"°C · "+rpm+" tr/min · B1 "+banks[0].series()+(six?" · B2 "+banks[1].series():"")+" · "+thresholds);
                if(finish.getAsBoolean())break;
                pause.pause(30);
            }
        }finally{
            boolean complete=!stop.getAsBoolean()&&finish.getAsBoolean();
            long now=clock.getAsLong();
            r.detail="";
            for(int i=0;i<count;i++){if(i>0)r.detail+=" · ";r.detail+="B"+(i+1)+" : "+banks[i].verdict(now,complete)+" ("+banks[i].series()+")";}
            r.detail+=" · Seuils "+thresholds+" · Tension interne ECM, pas la tension aux bornes de la sonde.";
        }
    }
}
