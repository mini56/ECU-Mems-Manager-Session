package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.ArrayList;
import java.util.List;

/** DDBC5921 HOTDBPOS: read-only comparison and explicit single-shot maintenance.
 * All numbers are raw counts; no persistent save is implied.
 */
public final class RoscoHotAdjustment {
    private RoscoHotAdjustment(){}
    static final int AUTO_MAX_COMMANDS=50;
    static final long AUTO_LIMIT_MS=15000,AUTO_EXCHANGE_RESERVE_MS=1400;
    public static final class Sample {
        public final Integer rpm,coolant,contact,hot,dtc0,dtc1,position;
        Sample(Integer rpm,Integer coolant,Integer contact,Integer hot,Integer dtc0,Integer dtc1,Integer position){
            this.rpm=rpm;this.coolant=coolant;this.contact=contact;this.hot=hot;this.dtc0=dtc0;this.dtc1=dtc1;this.position=position;
        }
        private static Integer octet(byte[] b,int at){return at<b.length?Hex.u(b[at]):null;}
        static Sample fromFrame(byte[] raw){
            if(raw==null||raw.length==0||raw.length>255||Hex.u(raw[0])!=raw.length)throw new IllegalArgumentException("Trame 80");
            Integer rpm=raw.length>2?(Hex.u(raw[1])<<8)|Hex.u(raw[2]):null;
            return new Sample(rpm,octet(raw,3),octet(raw,10),octet(raw,16),octet(raw,13),octet(raw,14),octet(raw,18));
        }
        public static Sample fromSample(RoscoSample s){
            return new Sample(value(s,"rpm"),value(s,"coolant_raw"),value(s,"idle_switch_raw"),value(s,"hot_idle_raw"),
                s.dtcBytes().get(0),s.dtcBytes().get(1),value(s,"idle_steps"));
        }
        private static Integer value(RoscoSample s,String key){Double n=s.values().get(key);return n==null?null:n.intValue();}
        public boolean safe(){
            return rpm!=null&&rpm>=500&&rpm<=1500&&coolant!=null&&coolant>=125&&coolant<=165
                &&contact!=null&&contact==0&&hot!=null&&hot>0&&hot<255&&dtc0!=null&&(dtc0&1)==0
                &&dtc1!=null&&(dtc1&0x80)==0;
        }
        public Integer gap(){return valid(hot)&&valid(position)?hot-position:null;}
        public String describe(){
            Integer gap=gap();
            String relation=gap==null?"écart non qualifié":gap< -3?"position chaude inférieure":gap>3?"position chaude supérieure":"écart dans ±3 (indicatif)";
            return "HOTDBPOS "+raw(hot)+" ; IAC "+raw(position)+" ; régime "+raw(rpm)+" tr/min ; liquide "+(coolant!=null&&coolant>0&&coolant<250?(coolant-55)+" °C":"--")
                +" ; écart chaud−IAC "+raw(gap)+" ; "+relation+" ; conditions de réglage "+(safe()?"reçues":"non confirmées");
        }
    }
    static boolean valid(Integer value){return value!=null&&value>=0&&value<=254;}
    private static String raw(Integer n){return n==null?"--":n.toString();}
    interface Transport{
        Sample read(long deadline)throws IOException;
        int command(int cmd,long deadline)throws IOException;
    }
    public static final class Result{
        public final RoscoWorkshop.Action action;
        public Sample before,after;
        public int reply=-1,attempts,target=-1,direction;
        public boolean autoReached,autoAlready;
        public final List<String> progression=new ArrayList<>();
        public boolean interrupted,lost,readback;
        public String detail="";
        Result(RoscoWorkshop.Action action){this.action=action;}
        public boolean uncertain(){return lost||(attempts>0&&!readback);}
        public String movement(){
            if(before==null||after==null)return "Comparaison avant/après indisponible.";
            StringBuilder b=new StringBuilder();
            if(valid(before.hot)&&valid(after.hot))b.append("Δ HOTDBPOS ").append(after.hot-before.hot).append(" ; ");
            if(valid(before.position)&&valid(after.position))b.append("Δ IAC ").append(after.position-before.position).append(" ; ");
            if(before.gap()!=null&&after.gap()!=null)b.append("Réduction écart absolu ").append(Math.abs(before.gap())-Math.abs(after.gap())).append(" ; ");
            if(reply>=0&&reply<=254&&valid(after.position))b.append("Réponse brute − IAC ").append(reply-after.position).append(" ; ");
            return b.length()==0?"Comparaison avant/après indisponible.":b.substring(0,b.length()-3);
        }
        public String description(){
            String outcome=action.hotAutomatic()?(autoAlready?"Écart initial ou cible bornée dans la bande indicative, aucun ordre":autoReached?"Cible bornée observée":attempts==0?"Aucun ordre émis":"Réglage arrêté sans cible confirmée"):
                action.hotReadOnly()?(before!=null?"Lecture seule effectuée":"Lecture non reçue"):(attempts==0?"Commande non exécutée":readback?"Réponse et relecture reçues":"État final non confirmé");
            return action.label+" : "+outcome
                +" · Ordres émis/tentés : "+attempts+(reply>=0?" · Retour brut "+reply:"")
                +(target>=0?" · Cible fixe "+target+(direction==0?"":" · Direction "+(direction==0x89?"89":"8A")):"")
                +(interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)
                +(before==null?"":"\nAvant : "+before.describe())+(after==null?"":"\nAprès : "+after.describe()+"\n"+movement())
                +(progression.isEmpty()?"":"\nProgression : "+TextJoin.join(" ; ",progression))
                +"\nComparaison indicative en comptes bruts ; aucun réglage constructeur ni écriture persistante certifiés. Aucune sauvegarde automatique."
                +(uncertain()?" · Arrêt du diagnostic, ne pas répéter automatiquement.":"");
        }
    }
    static Result run(RoscoWorkshop.Action action,Transport tx,BooleanSupplier stopped,LongSupplier clock){
        if(action==null||!action.hotMaintenance())throw new IllegalArgumentException("HOTDBPOS");
        if(action.hotAutomatic())return automatic(action,tx,stopped,clock);
        Result r=new Result(action);long deadline=clock.getAsLong()+3000;
        try{
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            r.before=tx.read(deadline);
            if(action.hotReadOnly()){r.readback=r.before!=null;return r;}
            if(r.before==null||!r.before.safe()||stopped.getAsBoolean()||clock.getAsLong()>=deadline){
                r.interrupted=true;r.detail="Conditions fraîches de réglage non confirmées";return r;
            }
            r.attempts=1;r.reply=tx.command(action.on,deadline);
            if(r.reply<0){r.lost=true;return r;}
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            r.after=tx.read(deadline);r.readback=r.after!=null;
            if(r.after==null||!r.after.safe()){r.interrupted=true;r.detail="Conditions après commande non confirmées";}
        }catch(IOException|RuntimeException e){r.lost=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stopped.getAsBoolean();}
        return r;
    }
    /** Fixed target/direction, from the documented desktop adaptation. */
    static final class Plan {
        final boolean valid;final int target,command;
        Plan(boolean valid,int target,int command){this.valid=valid;this.target=target;this.command=command;}
    }
    static Plan plan(Sample sample){
        if(sample==null||!sample.safe()||!valid(sample.position))return new Plan(false,-1,0);
        int target=Math.max(5,Math.min(50,sample.position));
        int initial=sample.position-sample.hot,bounded=target-sample.hot;
        if(Math.abs(initial)<=3||Math.abs(bounded)<=3)return new Plan(true,target,0);
        if((initial>0)!=(bounded>0))return new Plan(false,target,0);
        return new Plan(true,target,initial>0?0x89:0x8a);
    }
    enum Step { INVALID,CONTINUE,REACHED }
    static Step step(Plan plan,int previous,int reply,Sample after){
        if(!plan.valid||(plan.command!=0x89&&plan.command!=0x8a)||plan.target<5||plan.target>50||
            previous<0||previous>254||reply<=0||reply>254||after==null||!after.safe()||!valid(after.position)||reply!=after.hot)
            return Step.INVALID;
        int beforeError=plan.target-previous,afterError=plan.target-reply;
        if(Math.abs(afterError)>=Math.abs(beforeError)||(plan.command==0x89?reply<=previous:reply>=previous))return Step.INVALID;
        if(Math.abs(afterError)<=3)return Step.REACHED;
        if(plan.command==0x89?afterError<0:afterError>0)return Step.INVALID;
        return Step.CONTINUE;
    }
    private static Result automatic(RoscoWorkshop.Action action,Transport tx,BooleanSupplier stopped,LongSupplier clock){
        Result r=new Result(action);
        long deadline=clock.getAsLong()+AUTO_LIMIT_MS;
        try{
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            r.before=tx.read(deadline);
            Plan plan=plan(r.before);
            r.target=plan.target;r.direction=plan.command;
            if(!plan.valid){r.interrupted=true;r.detail="Conditions initiales, position ou direction non qualifiées";return r;}
            if(stopped.getAsBoolean()){r.interrupted=true;return r;}
            if(plan.command==0){r.autoAlready=true;r.readback=true;return r;}
            int previous=r.before.hot;
            while(r.attempts<AUTO_MAX_COMMANDS&&!stopped.getAsBoolean()){
                // Keep a full command/readback window inside the host bound.
                if(deadline-clock.getAsLong()<AUTO_EXCHANGE_RESERVE_MS){r.detail="Fenêtre restante insuffisante pour un échange et sa relecture";break;}
                r.after=null;r.readback=false;r.reply=-1;
                r.attempts++;
                r.reply=tx.command(plan.command,deadline);
                if(r.reply<0){r.lost=true;r.detail="Réponse absente";break;}
                if(stopped.getAsBoolean()){r.interrupted=true;break;}
                r.after=tx.read(deadline);r.readback=r.after!=null;
                Step next=step(plan,previous,r.reply,r.after);
                r.progression.add("#"+r.attempts+" "+previous+" → "+(r.after==null?"--":raw(r.after.hot))+" (retour "+r.reply+" ; "+(next==Step.REACHED?"cible atteinte":next==Step.CONTINUE?"progression reçue":"non qualifié")+")");
                if(next==Step.REACHED){r.autoReached=true;break;}
                if(next==Step.INVALID){r.detail="Réponse, conditions ou progression non qualifiées";break;}
                previous=r.after.hot;
            }
            if(!r.autoReached){
                r.interrupted=true;
                if(r.detail.isEmpty())r.detail=r.attempts>=AUTO_MAX_COMMANDS?"Limite de 50 commandes atteinte":"Arrêt demandé";
            }
        }catch(IOException|RuntimeException e){r.lost=true;r.interrupted=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stopped.getAsBoolean();}
        return r;
    }

}
