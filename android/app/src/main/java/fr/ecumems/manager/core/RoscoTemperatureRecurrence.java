package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** DAVP0011: retain pre-clear evidence, one CC with receipt 00, then fresh 80 frames. */
public final class RoscoTemperatureRecurrence {
    private RoscoTemperatureRecurrence(){}
    static final int[] MASKS={1,2,0x10,0x20};
    static final long OBSERVATION_MS=10000,MAX_MS=30000;
    interface Transport {
        byte[] read(boolean baseline,long deadline)throws IOException;
        int clear(long deadline)throws IOException;
        void pause(int millis)throws IOException;
    }
    public static final class Result {
        public int before=-1,after=-1,seen=0,samples=0,reply=-1;
        public long lastMs=-1;
        public final int[] hits=new int[4];
        public final long[] firstMs={-1,-1,-1,-1};
        public boolean attempted,interrupted,communicationLost;
        public String detail="";
        boolean add(int value,long elapsed){
            if(before<0||value<0||value>255||elapsed<0||elapsed<=lastMs)return false;
            after=value;seen|=value;samples++;lastMs=elapsed;
            for(int i=0;i<MASKS.length;i++)if((value&MASKS[i])!=0){
                hits[i]++;if(firstMs[i]<0)firstMs[i]=elapsed;
            }
            return true;
        }
        public boolean complete(){return attempted&&reply==0&&samples>=2&&lastMs>=OBSERVATION_MS&&!interrupted&&!communicationLost;}
        public boolean uncertain(){return communicationLost||(attempted&&reply!=0);}
        public String description(){
            StringBuilder b=new StringBuilder("DAVP0011 — ");
            b.append(complete()?"Observation terminée":attempted?"Observation incomplète":"Non exécuté");
            if(before>=0)b.append(" · DTC0 avant ").append(hex(before));
            if(attempted)b.append(" · CC ").append(reply<0?"sans réponse":hex(reply));
            if(samples>0){
                b.append(" · Dernier DTC0 ").append(hex(after)).append(" · Union observée ").append(hex(seen))
                    .append(" · ").append(samples).append(" trames / ").append(lastMs).append(" ms");
                for(int i=0;i<MASKS.length;i++)b.append("\nMasque ").append(hex(MASKS[i])).append(" : avant ")
                    .append((before&MASKS[i])!=0?"présent":"absent").append(", dernière lecture ")
                    .append((after&MASKS[i])!=0?"présent":"absent").append(", ").append(hits[i]).append(" occurrence(s)")
                    .append(firstMs[i]<0?"":" ; première réception à "+firstMs[i]+" ms");
            }
            if(interrupted)b.append(" · Interrompu");
            if(!detail.isEmpty())b.append(" · ").append(detail);
            if(attempted)b.append(" · L’historique effacé ne peut pas être restauré par ce test.");
            b.append(" · Masques bruts ; les circuits dépendent du profil. Temps de réception, pas de détection interne.");
            return b.toString();
        }
        private String hex(int x){return String.format(java.util.Locale.ROOT,"%02X",x);}
    }
    static Result run(Transport transport,BooleanSupplier stop,LongSupplier clock){
        Result r=new Result();long end=clock.getAsLong()+MAX_MS;
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            long start=clock.getAsLong();byte[] before=transport.read(true,end);
            if(!RoscoWorkshop.Safety.from80(before,clock.getAsLong()-start).stationary||stop.getAsBoolean()){
                r.interrupted=true;r.detail="Moteur arrêté et mesure récente requis";return r;
            }
            r.before=Hex.u(before[13]);r.attempted=true;r.reply=transport.clear(end);
            if(r.reply!=0){r.detail="Acquittement 00 non reçu ; aucune répétition";return r;}
            long origin=clock.getAsLong();
            while(!stop.getAsBoolean()&&clock.getAsLong()<end){
                boolean finalSample=clock.getAsLong()-origin>=OBSERVATION_MS;
                start=clock.getAsLong();byte[] raw=transport.read(false,end);
                if(!RoscoWorkshop.Safety.from80(raw,clock.getAsLong()-start).stationary||stop.getAsBoolean()||clock.getAsLong()>end){
                    r.interrupted=true;r.detail="Moteur/contact ou fraîcheur non confirmé";break;
                }
                r.add(Hex.u(raw[13]),clock.getAsLong()-origin);
                if(finalSample&&r.samples>=2)break;
                transport.pause(100);
            }
            if(r.samples<2||r.lastMs<OBSERVATION_MS)r.interrupted=true;
        }catch(IOException|RuntimeException e){r.communicationLost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
