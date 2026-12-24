package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;

/** Desktop two-phase rapid NA transient capture (injectionramtest.cpp).
 * Read only. Counter block selected once; no normal polling or sleep in capture.
 * Special MEMS 1.3 word-state profiles use the separate live reader.
 */
public final class RoscoRapidInjection {
    private RoscoRapidInjection(){}
    interface Transport extends RoscoMode4Live.Transport{
        boolean identityMatch()throws IOException;
        byte[] fastWord(int command,int exactLength)throws IOException;
    }
    public static boolean supported(RoscoMode4Map.Map map){
        return map!=null&&map.base!=0&&map.source!=0&&map.state!=0&&!map.stateWord&&
                (map.base&1)==0&&(map.source&1)==0&&
                (map.kind==RoscoMode4Map.Kind.ADDITIVE||map.kind==RoscoMode4Map.Kind.ASYNC);
    }
    public static final class Result{
        public final boolean phase2;
        public boolean modeChecked,attempted,normalConfirmed,linkFault,interrupted,phase1Ready,event;
        public Integer rpmBefore,rpmAfter,base,source;public int reads,maxCounter,neighborMin=255,neighborMax,lastPair,eventCounter,eventNeighbor;
        public long elapsedMs,eventAtMs=-1;public String detail="";
        public Double baseMs,transientMs,additiveMs;
        private final ArrayList<RoscoMode4Probe.Reading> raw=new ArrayList<>();
        Result(boolean phase2){this.phase2=phase2;}
        public List<RoscoMode4Probe.Reading> readings(){return Collections.unmodifiableList(raw);}
        public boolean uncertain(){return linkFault||(modeChecked&&!normalConfirmed);}
        public String describe(){
            double rate=elapsedMs>0?reads*1000.0/elapsedMs:0;
            StringBuilder b=new StringBuilder(phase2?"Phase 2 — capture rapide":"Phase 1 — contrôle rapide au ralenti");
            b.append(String.format(Locale.ROOT,"\nLectures complètes : %d ; durée : %d ms ; cadence : %.1f/s",reads,elapsedMs,rate));
            if(reads>0)b.append(String.format(Locale.ROOT,"\nCompteur max : %d ; octet voisin %d–%d ; dernière paire 0x%04X",maxCounter,neighborMin,neighborMax,lastPair));
            if(event)b.append("\nÉvénement compteur à ").append(eventAtMs).append(" ms : ").append(eventCounter).append(" ; voisin : ").append(eventNeighbor);
            else if(phase2&&reads>0)b.append("\nAucun transitoire capturé");
            if(baseMs!=null)b.append(String.format(Locale.ROOT,"\nBase : %.3f ms ; transitoire : %.3f ms",baseMs,transientMs));
            if(additiveMs!=null)b.append(String.format(Locale.ROOT,"\nCandidat additif : %.3f ms",additiveMs));
            else if(baseMs!=null)b.append("\nImpulsion asynchrone distincte, non additionnée.");
            if(rpmBefore!=null)b.append("\nRégime avant : ").append(rpmBefore).append(" tr/min");
            if(rpmAfter!=null)b.append(" ; après : ").append(rpmAfter).append(" tr/min");
            if(phase1Ready)b.append("\nPhase 1 acquise — phase 2 disponible dans cette session.");
            if(interrupted)b.append("\nArrêt demandé.");
            if(!detail.isEmpty())b.append("\n").append(detail);
            if(modeChecked)b.append(normalConfirmed?"\nRetour F0 50 confirmé":"\nMode normal NON CONFIRMÉ");
            if(uncertain())b.append(" — reconnecter manuellement.");
            return b.toString();
        }
    }
    private static void require(boolean valid,String message)throws IOException{if(!valid)throw new IOException(message);}
    private static void check(BooleanSupplier stopped)throws IOException{if(stopped.getAsBoolean())throw new IOException("Arrêt demandé");}
    private static final class FastReader{
        final Transport transport;final boolean echo;final BooleanSupplier stopped;final Result result;
        int selected=-1;
        FastReader(Transport transport,boolean echo,BooleanSupplier stopped,Result result){this.transport=transport;this.echo=echo;this.stopped=stopped;this.result=result;}
        void select(int address)throws IOException{
            check(stopped);int block=address>>8;
            if(block==selected)return;
            require(RoscoMode4Probe.acknowledged(transport.exchange(0xdc),0xdc,echo),"Sélection DC non confirmée");
            require(RoscoMode4Probe.acknowledged(transport.exchange(block),block,echo),"Bloc RAM non confirmé");
            selected=block;
        }
        int word(int address)throws IOException{
            check(stopped);require((address&1)==0,"Mot RAM non aligné");select(address);
            int cmd=(address&0xfe)>>1;
            int value=RoscoMode4Probe.word(transport.fastWord(cmd,echo?4:3),cmd,echo);
            result.raw.add(new RoscoMode4Probe.Reading(address,value,false));return value;
        }
    }
    static Result run(boolean phase2,boolean phase1Ready,boolean mems19,String firmware,boolean echo,Transport transport,BooleanSupplier stopped,LongSupplier clock){
        Result r=new Result(phase2);RoscoMode4Map.Map map=RoscoMode4Map.find(mems19,firmware);
        if(mems19||!supported(map)){r.detail="Adresses du test rapide à compteur octet non établies pour ce calculateur ; diagnostic normal et lecture RAM restent disponibles.";return r;}
        if(phase2&&!phase1Ready){r.detail="Phase 1 à réaliser dans cette session.";return r;}
        if(stopped.getAsBoolean()){r.interrupted=true;return r;}
        try{
            r.modeChecked=true;
            require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x50,echo),"Mode initial F0 50 non confirmé");
            r.normalConfirmed=true;
            check(stopped);
            if(!transport.identityMatch()){r.detail="Identité D1 nouvelle non concordante ; Mode 4 non demandé.";return r;}
            r.rpmBefore=transport.normalRpm();
            if(r.rpmBefore==null){r.detail="Régime initial non reçu";return r;}
            if(!phase2&&(r.rpmBefore<500||r.rpmBefore>1500)){r.detail="Phase 1 : régime initial hors fenêtre PC 500–1500 tr/min";return r;}
            check(stopped);r.attempted=true;r.normalConfirmed=false;
            try{
                transport.exchange(0xf5);
                require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x14,echo),"Mode 3 F0 14 non confirmé");
                check(stopped);transport.exchange(0xc4);
                require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x1e,echo),"Mode 4 F0 1E non confirmé");
                FastReader reader=new FastReader(transport,echo,stopped,r);
                int pairAddress=map.state&0xfffe;reader.select(pairAddress);
                long started=clock.getAsLong(),duration=phase2?8000:1500;Integer previous=null;
                try{
                    while(clock.getAsLong()-started<duration){
                        check(stopped);
                        if(r.reads>=10000)throw new IOException("Limite de tampon de capture atteinte");
                        int pair=reader.word(pairAddress);
                        int counter=(pair>>((map.state&1)*8))&255;
                        int neighbor=(pair>>((map.state&1)==0?8:0))&255;
                        r.reads++;r.lastPair=pair;r.maxCounter=Math.max(r.maxCounter,counter);r.neighborMin=Math.min(r.neighborMin,neighbor);r.neighborMax=Math.max(r.neighborMax,neighbor);
                        if(Boolean.TRUE.equals(RoscoInjectionCalculation.active(map,counter,previous))){
                            r.event=true;r.eventAtMs=clock.getAsLong()-started;r.eventCounter=counter;r.eventNeighbor=neighbor;break;
                        }
                        previous=counter;
                    }
                }finally{r.elapsedMs=Math.max(0,clock.getAsLong()-started);}
                if(phase2&&r.event){
                    r.source=reader.word(map.source);r.base=reader.word(map.base);
                    r.baseMs=r.base*map.baseScale;
                    r.transientMs=(map.kind==RoscoMode4Map.Kind.ADDITIVE?((r.source*0xc001L)>>>16):r.source)*map.sourceScale;
                    if(map.kind==RoscoMode4Map.Kind.ADDITIVE)r.additiveMs=r.baseMs+r.transientMs;
                }
            }catch(IOException e){r.interrupted=stopped.getAsBoolean();r.detail=e.getMessage()==null?"Lecture rapide non confirmée":e.getMessage();}
            finally{
                try{r.normalConfirmed=transport.restore(echo);}
                catch(IOException e){r.normalConfirmed=false;}
            }
            if(stopped.getAsBoolean())r.interrupted=true;
            if(r.normalConfirmed&&!r.interrupted&&r.detail.isEmpty()){
                r.rpmAfter=transport.normalRpm();
                if(r.rpmAfter==null)r.detail="Contrôle final du régime non reçu";
                else if(!phase2&&r.reads>0)r.phase1Ready=true;
            }
        }catch(IOException e){r.interrupted=stopped.getAsBoolean();r.linkFault=true;r.detail=e.getMessage()==null?"Échange normal non confirmé":e.getMessage();}
        return r;
    }
}
