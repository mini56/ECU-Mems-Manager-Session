package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** Exclusive fresh TestBook sensor acquisitions; no actuator commands. */
public final class Mems2jSensors {
    private Mems2jSensors(){}
    public static final String[] MAP_PROFILES={"Mini ≤500 mi (32–48 kPa)","Mini >500 mi (29–44 kPa)","R3/R8 (34–44 kPa)","R17 KV6 (30–50 kPa)","PR3/MGF <100 mi (34–44 kPa)","PR3/MGF 100–500 mi (32–42 kPa)","PR3/MGF >500 mi (30–40 kPa)"};
    private static final int[] LOW={32,29,34,30,34,32,30},HIGH={48,44,44,50,44,42,40};
    static byte[] read(Mems2jFaultClear.Exchange tx,int id,int length)throws IOException{
        byte[] response=tx.request(Hex.bytes(0x21,id),Hex.bytes(0x61,id),400,false);
        if(response==null||response.length<length||!KwpCodec.prefix(response,Hex.bytes(0x61,id)))throw new IOException("61/"+Integer.toHexString(id)+" absente ou incomplète");
        return response;
    }
    static boolean fault(byte[] p,boolean map){
        if(!Mems2jFaultClear.complete(p))throw new IllegalArgumentException("Défauts non qualifiés");
        return (Hex.u(p[13])&(map?1:4))!=0||(Hex.u(p[23])&(map?8:16))!=0;
    }
    static final class Series{
        int count,min,max,previous,openingMax;long first,last,sum;boolean opening,release;
        void add(int v,long now)throws IOException{
            if(count>0&&(now<last||now-last>3000))throw new IOException("Discontinuité des mesures");
            if(count==0){min=max=v;first=now;}
            else{if(v>previous){opening=true;openingMax=Math.max(openingMax,v);release=false;}else if(v<previous&&opening)release=true;
                min=Math.min(min,v);max=Math.max(max,v);}
            previous=v;last=now;sum+=v;count++;
        }
        double mean(){return count==0?Double.NaN:sum/(100.0*count);}
        boolean current(long now){return count>=2&&now>=last&&now-last<=3000;}
        String summary(String unit){return count==0?"Aucune mesure":count+" mesures · min "+min/100.0+" · max "+max/100.0+" "+unit+" · "+(last-first)+" ms";}
    }
    static String mapVerdict(Series s,int profile,long now){
        if(profile<0||profile>=LOW.length||!s.current(now)||s.last-s.first<10000)return "Observation non concluante";
        return s.mean()>=LOW[profile]&&s.mean()<=HIGH[profile]?"Moyenne dans la référence":"Moyenne hors référence";
    }
    static String throttleVerdict(Series s,boolean finished,long now){
        if(!finished||!s.current(now))return "Observation non concluante";
        if(s.min==s.max)return "Aucun mouvement observé — vérifier le circuit et la mécanique";
        if(!s.opening||!s.release||s.max>=8500&&s.openingMax<8500)return "Cycle non observé intégralement";
        return s.openingMax>=8500?"Ouverture dans la référence (≥85°)":"Ouverture observée inférieure à 85°";
    }
    static void throttle(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        Series s=new Series();long begin=clock.getAsLong();
        try{
            while(!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()-begin<30000){
                if(fault(read(tx,0x19,28),false)){r.detail="Défaut TPS présent : consulter les défauts";return;}
                if(KwpCodec.word(read(tx,0x09,4),2)!=0){r.detail="Moteur non arrêté";return;}
                int angle=KwpCodec.word(read(tx,0x08,4),2);
                if(stop.getAsBoolean())return;
                s.add(angle,clock.getAsLong());
                progress.accept("TPS "+angle/100.0+"° · "+s.summary("°")+" · Enfoncer lentement puis relâcher complètement.");
                if(finish.getAsBoolean())break;
                pause.pause(50);
            }
            r.detail=throttleVerdict(s,!stop.getAsBoolean()&&finish.getAsBoolean(),clock.getAsLong());
        }finally{r.detail+=(r.detail.isEmpty()?"":" · ")+s.summary("°")+" · Ouverture observée "+s.openingMax/100.0+"° ; pas un contrôle mécanique indépendant.";}
    }
    static final class Crank {
        int count,rotating,synchronizedCount,unsynchronized,zeroCranking,maxRpm,constructorSamples,minimum4051=1,first4052=-1,previousLog=-1;
        boolean startedObserved,previousSync,lostSync,logged,loggedTransition;
        void add(int engine,int rpm,int sync){
            boolean cranking=(engine&8)!=0,started=(engine&16)!=0,primary=(sync&1)==0;int log=(sync&4)!=0?1:0;
            if(!cranking&&!started){previousSync=false;previousLog=log;return;}
            count++;maxRpm=Math.max(maxRpm,rpm);
            if(cranking&&constructorSamples<4){constructorSamples++;minimum4051=Math.min(minimum4051,(sync&2)!=0?1:0);}
            if(started){startedObserved=true;if(first4052<0)first4052=log;}
            if(log==1){logged=true;if(previousLog==0)loggedTransition=true;}previousLog=log;
            if(rpm==0){if(cranking)zeroCranking++;previousSync=false;return;}
            rotating++;if(primary)synchronizedCount++;else{unsynchronized++;if(previousSync)lostSync=true;}previousSync=primary;
        }
        String constructor(boolean confirmed){
            if(!confirmed||count==0)return "Branche constructeur non concluante";
            if(startedObserved)return first4052<0?"Branche constructeur non concluante":first4052==1?"CRANKPASSED":"INTFAULT";
            if(constructorSamples<4)return "Branche constructeur non concluante";
            return minimum4051==1?"CRANKPASSED":"CRANKFAILED";
        }
        String observation(boolean confirmed){
            if(!confirmed||count==0)return "Observation non concluante";
            if(lostSync||loggedTransition)return "Perte de synchronisation observée ou nouveau signalement";
            if(rotating==0)return zeroCranking>=2?"Rotation confirmée, régime nul répété : vérifier capteur et cible":"Observation non concluante";
            if(synchronizedCount==0)return unsynchronized>=2?"Régime détecté, absence répétée de synchronisation primaire":"Régime détecté, synchronisation insuffisamment observée";
            return "Régime et synchronisation primaire observés ; panne intermittente non exclue";
        }
        String summary(){return "n="+count+" · régime max "+maxRpm+" tr/min · sync+ "+synchronizedCount+" · sync− "+unsynchronized+" · 0 tr/min au démarrage "+zeroCranking+" · log 61/11 "+(logged?1:0)+" · 4051 min "+(constructorSamples==0?"—":minimum4051)+" ("+constructorSamples+"/4) · 4052 "+(first4052<0?"—":first4052);}
    }
    static void crank(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        Crank s=new Crank();long begin=clock.getAsLong(),last=-1;
        try{
            while(!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()-begin<30000){
                // Consecutive receipts: status 14, speed 09, synchronization 11.
                int engine=Hex.u(read(tx,0x14,3)[2]);
                int rpm=KwpCodec.word(read(tx,0x09,4),2);
                int sync=Hex.u(read(tx,0x11,3)[2]);
                if(stop.getAsBoolean())return;
                long now=clock.getAsLong();if(last>=0&&now-last>3000)throw new IOException("Discontinuité des mesures");last=now;
                s.add(engine,rpm,sync);
                progress.accept("Vilebrequin · "+rpm+" tr/min · "+s.summary()+" · Effectuer le démarrage puis confirmer la rotation réelle.");
                if(finish.getAsBoolean())break;
                pause.pause(20);
            }
            boolean confirmed=!stop.getAsBoolean()&&finish.getAsBoolean()&&last>=0&&clock.getAsLong()-last<=3000;
            r.detail=s.observation(confirmed)+" · "+s.constructor(confirmed);
        }finally{r.detail+=(r.detail.isEmpty()?"":" · ")+s.summary()+" · Aucun ordre de démarreur ni preuve de bon état physique.";}
    }
    static void map(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause)throws IOException{
        Series s=new Series();long begin=clock.getAsLong();
        try{
            while(!stop.getAsBoolean()&&clock.getAsLong()-begin<30000){
                // Local switch states and RPM are fresh, not cached GUI values.
                byte[] sw=read(tx,0x0f,3);
                if((Hex.u(sw[2])&9)!=0){r.detail="Papillon ouvert ou climatisation demandée";return;}
                if(fault(read(tx,0x19,28),true)){r.detail="Défaut MAP présent : consulter les défauts";return;}
                if(KwpCodec.word(read(tx,0x09,4),2)==0){r.detail="Moteur non tournant";return;}
                int raw=KwpCodec.word(read(tx,0x07,4),2);
                if(stop.getAsBoolean())return;
                s.add(raw,clock.getAsLong());
                if(s.last-s.first>=10000){
                    r.detail=mapVerdict(s,r.request.channel,clock.getAsLong())+" · "+MAP_PROFILES[r.request.channel]+" · moyenne "+String.format(java.util.Locale.FRANCE,"%.2f",s.mean())+" kPa";return;
                }
                pause.pause(50);
            }
            r.detail="Observation interrompue ou durée insuffisante";
        }finally{r.detail+=(r.detail.isEmpty()?"":" · ")+s.summary("kPa")+" · Pression lue par l’ECU, pas une mesure indépendante.";}
    }
}
