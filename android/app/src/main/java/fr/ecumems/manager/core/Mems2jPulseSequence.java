package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** TestBook DDBR5913/DDBR4101: exact order, per-pulse confirmation,
 * and distinct reported/physical observations. No autonomous repetition. */
public final class Mems2jPulseSequence {
    private Mems2jPulseSequence(){}
    public enum Stage { CONFIRM, AUDIBLE, INJECTOR_NEXT, COIL_REPEAT }
    public enum Choice { CONFIRM, HEARD, NOT_HEARD, REPEAT, NEXT, FINISH, CANCEL }
    public static final class Prompt {
        public final long id;
        public final Stage stage;
        public final int channel;
        public final boolean last;
        public final String detail;
        Prompt(long id,Stage stage,int channel,boolean last,String detail){
            this.id=id;this.stage=stage;this.channel=channel;this.last=last;this.detail=detail;
        }
        public boolean accepts(Choice choice){
            if(choice==Choice.CANCEL)return true;
            if(stage==Stage.CONFIRM)return choice==Choice.CONFIRM;
            if(stage==Stage.AUDIBLE)return choice==Choice.HEARD||choice==Choice.NOT_HEARD;
            if(stage==Stage.INJECTOR_NEXT)return choice==Choice.REPEAT||choice==(last?Choice.FINISH:Choice.NEXT);
            return stage==Stage.COIL_REPEAT&&(choice==Choice.REPEAT||choice==Choice.FINISH);
        }
    }
    /** Each prompt can be answered once. A dialog from an earlier step
     * cannot authorize a different channel or a new connection. */
    public static final class Gate {
        private long sequence;
        private Prompt pending;
        private Choice response;
        private boolean closed;
        public synchronized Prompt open(Stage stage,int channel,boolean last,String detail){
            if(closed||pending!=null)throw new IllegalStateException("Question déjà ouverte ou séquence terminée");
            pending=new Prompt(++sequence,stage,channel,last,detail);response=null;return pending;
        }
        public synchronized Prompt pending(){return response==null?pending:null;}
        public synchronized boolean respond(long id,Choice choice){
            if(closed||pending==null||pending.id!=id||response!=null||choice==null||!pending.accepts(choice))return false;
            response=choice;return true;
        }
        synchronized Choice take(long id){
            if(pending==null||pending.id!=id||response==null)return null;
            Choice out=response;pending=null;response=null;return out;
        }
        synchronized void close(){closed=true;pending=null;response=null;}
    }
    public static int[] channels(boolean coil,int topology,int selected){
        if(topology!=4&&topology!=6)return new int[0];
        if(coil)return selected!=0?new int[0]:topology==4?new int[]{1,2}:new int[]{3,1,2};
        if(selected<0||selected>topology)return new int[0];
        if(selected>0)return new int[]{selected};
        int[] all=new int[topology];for(int i=0;i<topology;i++)all[i]=i+1;return all;
    }
    public static boolean chargeWithin(int microseconds){return microseconds>=1300&&microseconds<=8400;}
    static String chargeDescription(int signedMicroseconds){
        return signedMicroseconds+" µs — valeur reçue "+(chargeWithin(signedMicroseconds)?"dans la plage 1300–8400 µs":"hors plage 1300–8400 µs")+" ; âge inconnu, aucune étincelle certifiée";
    }
    static final class Evidence {
        final List<String> entries=new ArrayList<>();
        int impulses,heard,unheard,coils;
        void addCoil(int channel,int charge){coils++;entries.add("Bobine logique "+channel+" : "+chargeDescription(charge));}
        void addInject(int channel,boolean audible){if(audible)heard++;else unheard++;entries.add("Injecteur logique "+channel+" : "+(audible?"clic déclaré entendu":"clic non confirmé"));}
        String text(){return entries.isEmpty()?"Aucune observation complète":String.join("\n",entries);}
    }
    interface Single {Mems2jWorkshop.Result execute(Mems2jWorkshop.Request request);}
    interface Monitor {boolean safe()throws IOException;}
    private static Choice ask(Gate gate,Stage stage,int channel,boolean last,String detail,Monitor monitor,
                              BooleanSupplier stop,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        if(stop.getAsBoolean())return Choice.CANCEL;
        Prompt prompt=gate.open(stage,channel,last,detail);
        progress.accept(detail);
        long deadline=clock.getAsLong()+60000,nextRead=clock.getAsLong()+1000;
        while(!stop.getAsBoolean()&&clock.getAsLong()<deadline){
            Choice c=gate.take(prompt.id);if(c!=null)return c;
            if(clock.getAsLong()>=nextRead){
                if(!monitor.safe())throw new IOException("Conditions ou session perdues pendant la confirmation");
                nextRead=clock.getAsLong()+1000;
            }
            pause.pause(50);
        }
        return Choice.CANCEL;
    }
    static Mems2jWorkshop.Result run(Mems2jWorkshop.Request request,Single single,Monitor monitor,BooleanSupplier stop,
                                     LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress,Consumer<String> trace){
        Mems2jWorkshop.Result r=new Mems2jWorkshop.Result(request);Gate gate=request.pulseGate;Evidence e=new Evidence();
        boolean coil=request.action==Mems2jWorkshop.Action.COIL_SEQUENCE,complete=false;
        int[] order=channels(coil,request.topology,request.channel);
        String reason="Parcours non terminé";
        try{
            if(!request.valid()||order.length==0){reason="Topologie/voies non confirmées";return r;}
            boolean repeat;
            do{
                repeat=false;
                for(int pos=0;pos<order.length;pos++){
                    int channel=order[pos];boolean last=pos==order.length-1,repeatChannel;
                    do{
                        repeatChannel=false;
                        Choice confirm=ask(gate,Stage.CONFIRM,channel,last,"Attente de confirmation — "+(coil?"bobine":"injecteur")+" logique "+channel,monitor,stop,clock,pause,progress);
                        if(confirm!=Choice.CONFIRM||stop.getAsBoolean()){r.interrupted=true;reason="Arrêt avant une nouvelle impulsion";return r;}
                        Mems2jWorkshop.Request one=new Mems2jWorkshop.Request(coil?Mems2jWorkshop.Action.IGNITION:Mems2jWorkshop.Action.INJECTION,request.topology,channel);
                        Mems2jWorkshop.Result current=single.execute(one);
                        trace.accept((coil?"DDBR5913":"DDBR4101")+" voie "+channel+" : "+current.description());
                        r.attempted|=current.attempted;r.acknowledged|=current.acknowledged;
                        if(current.attempted)e.impulses++;
                        if(current.uncertain()||current.interrupted){r.failed|=current.uncertain();r.interrupted|=current.interrupted;reason="Échange non résolu ou interrompu, aucune nouvelle impulsion";return r;}
                        if(!current.acknowledged){reason=current.refused?"Demande refusée par ECU":"Session ou régime nul non confirmé";return r;}
                        if(coil){
                            if(current.coilOpaque<0){reason="Résultat constructeur de charge non reçu";return r;}
                            e.addCoil(channel,current.coilChargeUs);
                            trace.accept(e.entries.get(e.entries.size()-1));
                        }else{
                            Choice audible=ask(gate,Stage.AUDIBLE,channel,last,"Voie "+channel+" acquittée : clic réellement entendu ?",monitor,stop,clock,pause,progress);
                            if(audible!=Choice.HEARD&&audible!=Choice.NOT_HEARD){r.interrupted=true;reason="Observation de clic inconnue";trace.accept("DDBR4101 voie "+channel+" : clic inconnu");return r;}
                            e.addInject(channel,audible==Choice.HEARD);trace.accept(e.entries.get(e.entries.size()-1));
                            Choice next=ask(gate,Stage.INJECTOR_NEXT,channel,last,e.entries.get(e.entries.size()-1),monitor,stop,clock,pause,progress);
                            if(next==Choice.CANCEL){r.interrupted=true;reason="Arrêt après observation";return r;}
                            repeatChannel=next==Choice.REPEAT;
                        }
                    }while(repeatChannel&&!stop.getAsBoolean());
                    if(stop.getAsBoolean()){r.interrupted=true;return r;}
                }
                if(coil){
                    Choice again=ask(gate,Stage.COIL_REPEAT,0,true,e.text(),monitor,stop,clock,pause,progress);
                    if(again==Choice.CANCEL){r.interrupted=true;reason="Arrêt après résultats reçus";return r;}
                    repeat=again==Choice.REPEAT;
                }
            }while(repeat&&!stop.getAsBoolean());
            complete=!stop.getAsBoolean();reason=complete?"Parcours terminé":"Parcours interrompu";
        }catch(IOException|RuntimeException ex){r.failed=!stop.getAsBoolean();reason="Parcours interrompu : "+ex.getMessage();}
        finally{
            gate.close();r.interrupted|=stop.getAsBoolean();
            r.detail=reason+" · "+e.impulses+" demande(s) individuelle(s)\n"+e.text()+
                (coil?"\nComparaison des valeurs reçues uniquement ; âge inconnu.":"\nClics rapportés : "+e.heard+" entendu(s), "+e.unheard+" non confirmé(s) ; l'acquittement n'atteste pas l'injection.")+
                (complete?"":"\nRésultats partiels, aucune conclusion globale.");
        }
        return r;
    }
}
