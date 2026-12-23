package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;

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
}
