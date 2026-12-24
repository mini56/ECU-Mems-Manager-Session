package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Locale;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** Read-only MEMS 3 catalog: the selected 61 block, no borrowed 2J fields. */
public final class Mems3Workshop {
    private Mems3Workshop(){}
    public enum Mode {
        TPS("Balayage papillon — 61/06",0x06,new Field("Tension papillon",8,1,0,"mV",0)),
        TEMPERATURE("Températures — 61/00",0x00,new Field("Liquide",2,.1,-273,"°C",1),new Field("Huile",6,.1,-273,"°C",1),new Field("Air",10,.1,-273,"°C",1)),
        MAP("Pression MAP — 61/06",0x06,new Field("MAP",2,.01,0,"kPa",2),new Field("Papillon",8,1,0,"mV",0),new Field("Régime",10,1,0,"tr/min",0)),
        LAMBDA("Mesures lambda — 61/0A",0x0a,new Field("Correction lambda",2,.01,0,"%",2),new Field("Tension lambda",4,1,0,"mV",0)),
        COILS("Durées de charge bobines — 61/0B",0x0b,new Field("Bobine 1",2,1,0,"µs",0),new Field("Bobine 2",4,1,0,"µs",0)),
        IDLE_DEVIATION("Écart de régime — 61/21",0x21,new Field("Mot brut (signe/unité non établis)",2,1,0,"brut",0));
        public final String label;final int id;final Field[] fields;
        Mode(String label,int id,Field... fields){this.label=label;this.id=id;this.fields=fields;}
        @Override public String toString(){return label;}
    }
    private static final class Field {
        final String label,unit;final int offset,precision;final double factor,bias;
        Field(String label,int offset,double factor,double bias,String unit,int precision){this.label=label;this.offset=offset;this.factor=factor;this.bias=bias;this.unit=unit;this.precision=precision;}
        String value(int raw){return String.format(Locale.FRANCE,"%."+precision+"f",raw*factor+bias);}
    }
    private static final class Range {
        int count,low,high,last,first;
        long from=-1,to=-1;
        boolean rise,fall;
        void add(int v,long at){
            if(count==0){low=high=first=v;from=at;}else{rise|=v>last;fall|=v<last;low=Math.min(low,v);high=Math.max(high,v);}
            count++;last=v;to=at;
        }
        boolean ready(long now){return count>=3&&to-from>=500&&now>=to&&now-to<=3000;}
    }
    public static final class Progress {
        public final String text;public final boolean canFinish;
        Progress(String text,boolean canFinish){this.text=text;this.canFinish=canFinish;}
    }
    public static final class Result {
        public final Mode mode;private final Range[] ranges;private final Range receipts=new Range();
        public boolean complete,interrupted,lost,operatorConfirmed;
        public String detail="";
        Result(Mode mode){this.mode=mode;ranges=new Range[mode.fields.length];for(int i=0;i<ranges.length;i++)ranges[i]=new Range();}
        public int packets(){return receipts.count;}
        public int samples(int field){return ranges[field].count;}
        boolean ready(long now){return receipts.ready(now)&&(mode!=Mode.TPS&&mode!=Mode.IDLE_DEVIATION||ranges[0].ready(now));}
        boolean record(byte[] p,long at){
            if(p==null||p.length<4||!KwpCodec.prefix(p,Hex.bytes(0x61,mode.id)))return mode!=Mode.TPS||ranges[0].count==0;
            if(receipts.count>0&&(at<=receipts.to||at-receipts.to>3000)){detail="Réception périmée ou non distincte";return false;}
            if(mode==Mode.TPS&&(p.length<12||KwpCodec.word(p,10)!=0)){detail="Régime nul et papillon issus de la même réponse requis";return false;}
            receipts.add(0,at);
            for(int i=0;i<ranges.length;i++){Field field=mode.fields[i];if(p.length>=field.offset+2)ranges[i].add(KwpCodec.word(p,field.offset),at);}
            return true;
        }
        String report(){
            StringBuilder b=new StringBuilder(mode.label+" · "+packets()+" réception(s)\n");
            for(int i=0;i<ranges.length;i++){
                Field f=mode.fields[i];Range r=ranges[i];
                b.append(f.label).append(" : ").append(r.count==0?"—":f.value(r.low)+" à "+f.value(r.high)+" "+f.unit).append(" (").append(r.count).append('/').append(packets()).append(")\n");
            }
            return b.toString();
        }
        public String description(){
            Range tps=ranges[0];
            String outcome=complete?(mode!=Mode.TPS?"Acquisition terminée, sans verdict constructeur":tps.low==tps.high?"Aucune variation reçue pendant le cycle confirmé":tps.rise&&tps.fall?"Variation aller-retour mesurée ; régularité complète non certifiée":"Cycle non concluant : deux sens non observés"):"Observation non concluante";
            return outcome+"\n"+report()+(detail.isEmpty()?"":"\n"+detail)+"\nAucun actionneur commandé, aucune valeur absente remplacée."+(mode==Mode.TPS?" Seuil constructeur en mV non établi.":"");
        }
    }
    interface Transport {byte[] read(int id)throws IOException;void pause(int millis)throws IOException;}
    static Result run(Mode mode,Transport tx,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Consumer<Progress> progress){
        Result r=new Result(mode);long start=clock.getAsLong(),deadline=start+(mode==Mode.TPS?60000:15000);
        try{
            while(!stop.getAsBoolean()&&clock.getAsLong()<deadline){
                long now=clock.getAsLong();
                if(now-(r.receipts.count==0?start:r.receipts.to)>3000){r.detail="Aucune réception qualifiée depuis 3 s";break;}
                if(mode==Mode.TPS&&finish.getAsBoolean()&&r.ready(now)){r.operatorConfirmed=true;r.complete=true;break;}
                byte[] p=tx.read(mode.id);now=clock.getAsLong();
                if(stop.getAsBoolean()||now>deadline){r.interrupted=true;break;}
                if(!r.record(p,now)){r.interrupted=true;break;}
                boolean ready=r.ready(now);progress.accept(new Progress(r.report(),mode==Mode.TPS&&ready));
                if(mode!=Mode.TPS&&ready){r.complete=true;break;}
                tx.pause(200);
            }
        }catch(IOException|RuntimeException ex){r.lost=true;r.detail="Échange interrompu : "+ex.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();if(r.interrupted||r.lost)r.complete=false;}
        return r;
    }
}
