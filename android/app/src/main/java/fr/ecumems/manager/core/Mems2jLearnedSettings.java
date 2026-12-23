package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
/** 2J learned-page maintenance: exact receipt and independent readback. */
public final class Mems2jLearnedSettings {
    private Mems2jLearnedSettings(){}
    public enum Action {
        RESET("Réinitialiser les adaptations et historiques (C9)",0,0),
        RICHER("Plus riche",0xdb,1),LEANER("Plus pauvre",0xdb,-1),
        RPM_UP("Augmenter la correction de régime",0xc6,1),RPM_DOWN("Diminuer la correction de régime",0xc6,-1),
        ADVANCE_UP("Augmenter la correction d’avance",0xc5,1),ADVANCE_DOWN("Diminuer la correction d’avance",0xc5,-1),
        SAVE("Sauvegarder les corrections",0xc5,0),RESET_CORRECTIONS("Remettre toutes les corrections à zéro",0,0);
        public final String label;final int id,direction;
        Action(String label,int id,int direction){this.label=label;this.id=id;this.direction=direction;}
        public boolean affectsFaults(){return this==RESET;}
        public String precautions(){
            String base="Immobiliser le véhicule selon la procédure atelier et maintenir une alimentation stable. ";
            if(this==RESET)return base+"C9 réinitialise adaptations et historiques ; les anciennes valeurs ne peuvent pas être restaurées par ce test. Une seule demande, puis relecture 61/19 et 61/3A.";
            if(this==SAVE)return base+"Demande de mémorisation par réécriture C5 de la valeur existante ; une relecture identique ne garantit pas la persistance.";
            if(this==RESET_CORRECTIONS)return base+"Remettre à zéro toutes les corrections, y compris les deux bancs si présents : C5, C6, DB seulement si nécessaire. Relecture entre chaque commande. Cette opération est distincte de C9.";
            return base+"Une seule modification d’une unité brute, après lecture fraîche 61/3A, suivie d’une relecture. DB agit sur tous les bancs ; le réglage individuel de richesse n’est envoyé que pour le format à un banc. Aucune répétition automatique.";
        }
        @Override public String toString(){return label;}
    }
    static boolean full(byte[] p){return p!=null&&(p.length==8||p.length==10)&&KwpCodec.prefix(p,Hex.bytes(0x61,0x3a));}
    static boolean defaults(byte[] p){if(!full(p))return false;for(int i=2;i<p.length;i++)if(p[i]!=0)return false;return true;}
    static boolean refused(byte[] p,int service){return p!=null&&p.length==3&&Hex.u(p[0])==0x7f&&Hex.u(p[1])==service&&Hex.u(p[2])!=0x78;}
    public static final class Result {
        public final Action action;
        public boolean attempted,acknowledged,interrupted,failed;
        public int sessionLevel=-1,target,commands;
        public boolean settingConfirmed;
        public byte[] before,ack,afterFaults,afterAdaptations;
        public String detail="";
        Result(Action action){this.action=action;}
        public boolean complete(){return !interrupted&&!failed&&(action!=Action.RESET?settingConfirmed:acknowledged&&defaults(afterAdaptations)&&Mems2jFaultClear.readback(afterFaults)==Mems2jFaultClear.Readback.CLEARED);}
        public boolean uncertain(){return failed||(attempted&&!acknowledged&&!refused(ack,0x31))||(attempted&&interrupted);}
        public String description(){
            if(action!=Action.RESET){
                String state=complete()?(action==Action.SAVE?"Demande de sauvegarde acquittée, valeurs relues identiques":"Valeur(s) relue(s) conforme(s)"):
                    !attempted?"Commande non envoyée":refused(ack,0x31)?"Refus ECU, opération éventuellement partielle":"État final non confirmé";
                return action.label+" : "+state+" · "+commands+" commande(s)"+(action.direction!=0&&attempted?" · Cible brute "+target:"")+(detail.isEmpty()?"":" · "+detail)+" · Aucune preuve de persistance.";
            }
            return action.label+" : "+(!attempted?"Commande non envoyée":!acknowledged?(refused(ack,0x31)?"Refus ECU":"Acquittement non confirmé"):
                complete()?"Acquittement 71 C9 et relectures conformes":"Acquitté ; relecture incomplète ou valeurs restantes")+
                (sessionLevel<0?"":" · Niveau de session reçu "+sessionLevel)+
                (acknowledged?" · Adaptations "+(defaults(afterAdaptations)?"à zéro":full(afterAdaptations)?"non nulles":"non confirmées")+" · Historiques "+Mems2jFaultClear.readback(afterFaults):"")+
                (interrupted?" · Interrompu":"")+(detail.isEmpty()?"":" · "+detail)+" · Aucune preuve de persistance ni d’effacement des défauts présents.";
        }
    }
    private static int offset(int id){return id==0xc5?2:id==0xc6?4:id==0xdb?6:-1;}
    private static int signed(byte[] p,int offset){return (short)KwpCodec.word(p,offset);}
    private static Result settings(Action action,Mems2jFaultClear.Exchange tx,BooleanSupplier stop){
        Result r=new Result(action);
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            byte[] request=Hex.bytes(0x21,0x3a),expected=Hex.bytes(0x61,0x3a);
            r.before=tx.request(request,expected,400,false);
            if(!full(r.before)){r.failed=r.before==null;r.detail="Lecture initiale 61/3A non qualifiée";return r;}
            r.afterAdaptations=r.before.clone();
            if(action.id==0xdb&&action.direction!=0&&r.before.length!=8){r.detail="Deux bancs : commande DB collective ; réglage individuel non applicable";return r;}
            int[] ids=action==Action.RESET_CORRECTIONS?new int[]{0xc5,0xc6,0xdb}:new int[]{action.id};
            for(int id:ids){
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                int offset=offset(id);if(offset<0)return r;
                int current=signed(r.afterAdaptations,offset);
                boolean both=id==0xdb&&r.afterAdaptations.length==10;
                if(action==Action.RESET_CORRECTIONS&&current==0&&(!both||signed(r.afterAdaptations,8)==0))continue;
                r.target=action==Action.RESET_CORRECTIONS?0:current+action.direction;
                if(r.target<-32768||r.target>32767){r.detail="Limite de représentation signée atteinte";return r;}
                byte[] command=Hex.bytes(0x31,id,(r.target>>>8)&255,r.target&255);
                byte[] positive=Hex.bytes(0x71,id);
                r.attempted=true;r.commands++;r.acknowledged=false;r.ack=null;
                // The old values cannot serve as verification once a write is attempted.
                r.afterAdaptations=null;
                r.ack=tx.request(command,positive,1000,false);
                r.acknowledged=Arrays.equals(r.ack,positive);
                if(!r.acknowledged){r.detail="Modification non acquittée ; aucune répétition";return r;}
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                byte[] after=tx.request(request,expected,400,false);
                r.afterAdaptations=after;
                if(!full(after)||after.length!=r.before.length){r.failed=after==null;r.detail="Relecture non qualifiée";return r;}
                if(signed(after,offset)!=r.target||(both&&signed(after,8)!=r.target)){
                    r.detail="Valeur demandée non relue ; aucune autre commande";return r;
                }
                if(action==Action.SAVE&&!Arrays.equals(after,r.before)){r.detail="Les corrections relues diffèrent de l’état initial";return r;}
            }
            r.settingConfirmed=action!=Action.RESET_CORRECTIONS||defaults(r.afterAdaptations);
        }catch(IOException|RuntimeException e){r.failed=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
    static Result run(Action action,Mems2jFaultClear.Exchange tx,BooleanSupplier stop){
        if(action!=Action.RESET)return settings(action,tx,stop);
        Result r=new Result(action);
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            // Observe 61/18; it is not an authorization or firmware gate for C9.
            byte[] level=tx.request(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
            if(level==null){r.failed=true;r.detail="Lecture du niveau de session sans réponse";return r;}
            if(level.length>=3&&KwpCodec.prefix(level,Hex.bytes(0x61,0x18)))r.sessionLevel=Hex.u(level[2]);
            else if(!refused(level,0x21)){r.failed=true;r.detail="Réponse de session non qualifiée";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.attempted=true;r.ack=tx.request(Hex.bytes(0x31,0xc9),Hex.bytes(0x71,0xc9),1000,false);
            r.acknowledged=Arrays.equals(r.ack,Hex.bytes(0x71,0xc9));
            if(!r.acknowledged)return r;
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.afterFaults=tx.request(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19),400,false);
            if(r.afterFaults==null){r.failed=true;r.detail="Relecture défauts interrompue";return r;}
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.afterAdaptations=tx.request(Hex.bytes(0x21,0x3a),Hex.bytes(0x61,0x3a),400,false);
            if(r.afterAdaptations==null){r.failed=true;r.detail="Relecture adaptations interrompue";}
        }catch(IOException|RuntimeException e){r.failed=true;r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
