package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.Arrays;
import java.util.Locale;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** Normal 5AS/engine workshop observation and replacement-module pairing.
 * Based only on Mems2JProtocol::readImmobiliserStatus/associateImmobiliser.
 * No security disable, code entry, memory write, identity gate or automatic retry.
 */
public final class Mems2jSecurity {
    private Mems2jSecurity(){}
    static final int WINDOW_MS=5000, GAP_MS=50;
    static final String[] SIGNAL={"Signal incohérent reçu","Niveau haut permanent","Niveau bas permanent","Code correct reçu","Code incorrect reçu","Code de test reçu","Code réservé reçu"};
    interface Transport{
        byte[] request(byte[] command,byte[] expected,long deadline)throws IOException;
        void pause(int ms)throws IOException;
    }
    public static final class Result{
        public final boolean association;
        public final int remoteOperation; // 0=plain, 1=after paired remote arm, 2=after paired remote disarm
        public Integer securityRaw,signalRaw,nrc;
        public Boolean ignitionOn,inputHigh;
        public boolean engineStopped,attempted,acknowledged,refused,pendingSeen,interrupted,recoveryRequired;
        public String state="non effectué";
        Result(boolean association,int remoteOperation){this.association=association;this.remoteOperation=remoteOperation;}
        public boolean protectionObserved(){
            return !association&&!interrupted&&!recoveryRequired&&Integer.valueOf(2).equals(securityRaw)&&Boolean.FALSE.equals(ignitionOn)&&acknowledged&&"terminé".equals(state)&&Integer.valueOf(3).equals(signalRaw);
        }
        public boolean associationObserved(){
            return association&&!interrupted&&!recoveryRequired&&Integer.valueOf(2).equals(securityRaw)&&acknowledged&&"terminé".equals(state)&&Integer.valueOf(3).equals(signalRaw);
        }
        public String describe(){
            String security=securityRaw==null?"non disponible":securityRaw==0?"indéterminé":securityRaw==1?"non sécurisé":securityRaw==2?"sécurisé":"valeur non reconnue";
            String signal=signalRaw!=null&&"terminé".equals(state)&&signalRaw>=0&&signalRaw<SIGNAL.length&&!interrupted?SIGNAL[signalRaw]:"non établi";
            return (association?"Association 5AS / MEMS 2J":remoteOperation==1?"Contrôle après armement":remoteOperation==2?"Contrôle après désarmement":"Contrôle signal 5AS")+
                "\nÉtat sécurité ECU : "+(interrupted?"non disponible":security)+(securityRaw==null?"":" (brut "+String.format(Locale.ROOT,"%02X",securityRaw)+")")+
                "\nContact : "+(ignitionOn==null||interrupted?"non disponible":ignitionOn?"mis":"coupé")+
                "\nNiveau de ligne : "+(inputHigh==null||interrupted?"non disponible":inputHigh?"haut":"bas")+
                "\nSignal temporisé : "+signal+" · "+state+(signalRaw==null?"":" · brut "+signalRaw)+(nrc==null?"":" · refus "+String.format(Locale.ROOT,"%02X",nrc))+
                (pendingSeen?" · attente reçue":"")+(acknowledged?" · départ acquitté":"")+
                (association?(associationObserved()?"\nAssociation observée à cet instant.":"\nAssociation non confirmée."):(protectionObserved()?"\nProtection observée à cet instant.":"\nÉtat de protection complet non établi."))+
                "\nNe démontre ni la persistance après cycle de contact ni le fonctionnement physique."+
                (recoveryRequired?" Reconnexion manuelle requise.":"");
        }
    }
    private static boolean terminalNegative(byte[] reply,int service){
        return reply!=null&&reply.length==3&&Hex.u(reply[0])==0x7f&&Hex.u(reply[1])==service&&Hex.u(reply[2])!=0x78;
    }
    private static boolean framed(byte[] reply,byte[] expected){return reply!=null&&KwpCodec.prefix(reply,expected);}
    private static boolean inputs(Result r,byte[] reply){
        if(!framed(reply,Hex.bytes(0x61,0x0f))||reply.length<3)return false;
        int value=Hex.u(reply[2]);r.ignitionOn=(value&2)!=0;r.inputHigh=(value&0x20)!=0;return true;
    }
    private static boolean status(Result r,byte[] reply){
        if(!framed(reply,Hex.bytes(0x61,0x24))||reply.length!=3)return false;
        r.securityRaw=Hex.u(reply[2]);return true;
    }
    private static byte[] read(Transport tx,LongSupplier clock,byte[] request,byte[] expected)throws IOException{
        return tx.request(request,expected,clock.getAsLong()+800);
    }
    private static boolean stopNow(Result r,BooleanSupplier stop){
        if(!stop.getAsBoolean())return false;
        r.interrupted=true;r.state="interrompu";return true;
    }
    private static boolean unresolved(Result r,byte[] reply,byte[] expected,int service){
        if(framed(reply,expected)||terminalNegative(reply,service))return false;
        r.state="échange non confirmé";r.recoveryRequired=true;return true;
    }
    static Result run(boolean association,int remoteOperation,Transport tx,BooleanSupplier stop,LongSupplier clock,Consumer<String> progress){
        Result r=new Result(association,remoteOperation);
        try{
            if(stopNow(r,stop))return r;
            if(association){
                byte[] speed=read(tx,clock,Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09));
                if(unresolved(r,speed,Hex.bytes(0x61,0x09),0x21)||stopNow(r,stop))return r;
                r.engineStopped=Mems2jWorkshop.engineStopped(speed);
                if(!r.engineStopped){r.state="régime nul non confirmé";return r;}
            }else{
                byte[] security=read(tx,clock,Hex.bytes(0x21,0x24),Hex.bytes(0x61,0x24));
                if(unresolved(r,security,Hex.bytes(0x61,0x24),0x21)||stopNow(r,stop))return r;
                status(r,security);
            }
            byte[] input=read(tx,clock,Hex.bytes(0x21,0x0f),Hex.bytes(0x61,0x0f));
            if(unresolved(r,input,Hex.bytes(0x61,0x0f),0x21)||stopNow(r,stop))return r;
            inputs(r,input);
            if(r.ignitionOn==null){r.state="état du contact non confirmé";return r;}
            if(Boolean.valueOf(!association).equals(r.ignitionOn)){
                r.state=association?"contact coupé — apprentissage non demandé":"contact mis — signal temporisé non demandé";return r;
            }
            if(stopNow(r,stop))return r;
            int routine=association?0xd1:0xc0;
            progress.accept(association?"Association normale demandée — ne pas couper le contact":"Contrôle du signal 5AS — observation exclusive");
            r.attempted=true;byte[] start=read(tx,clock,Hex.bytes(0x31,routine),Hex.bytes(0x71,routine));
            if(terminalNegative(start,0x31)){
                r.refused=true;r.nrc=Hex.u(start[2]);r.state="départ refusé";return r;
            }
            if(!Arrays.equals(start,Hex.bytes(0x71,routine))){
                r.state="départ non confirmé";r.recoveryRequired=true;return r;
            }
            r.acknowledged=true;
            long deadline=clock.getAsLong()+WINDOW_MS;
            while(!stopNow(r,stop)){
                long left=deadline-clock.getAsLong();
                // Reserve the quiet preflight, inter-request gap and bounded serial exchange.
                if(left<=650){r.state="fenêtre écoulée";break;}
                tx.pause(GAP_MS);if(stopNow(r,stop))break;
                r.signalRaw=null;r.nrc=null;
                byte[] response=tx.request(Hex.bytes(0x33,0xc0),Hex.bytes(0x73,0xc0),Math.min(deadline,clock.getAsLong()+800));
                if(terminalNegative(response,0x33)){
                    r.nrc=Hex.u(response[2]);
                    if(r.nrc==0x10||(association&&r.nrc==0x21)){r.pendingSeen=true;continue;}
                    r.state="lecture refusée";break;
                }
                if(response==null){r.state="réponse absente";r.recoveryRequired=true;break;}
                if(!framed(response,Hex.bytes(0x73,0xc0))||response.length!=3){r.state="réponse non qualifiée";r.recoveryRequired=true;break;}
                int raw=Hex.u(response[2]);r.signalRaw=raw;
                if(stopNow(r,stop))break;
                if(raw==7){r.pendingSeen=true;continue;}
                if(raw>7){r.state="résultat inconnu";break;}
                r.state="terminé";break;
            }
            if(association){
                if(!"terminé".equals(r.state)||stopNow(r,stop)){r.recoveryRequired=true;return r;}
                byte[] security=read(tx,clock,Hex.bytes(0x21,0x24),Hex.bytes(0x61,0x24));
                if(unresolved(r,security,Hex.bytes(0x61,0x24),0x21)||stopNow(r,stop))return r;
                status(r,security);
            }
        }catch(IOException|RuntimeException ex){r.state="échange interrompu : "+ex.getMessage();r.recoveryRequired=true;}
        finally{
            r.interrupted|=stop.getAsBoolean();
            if(r.interrupted&&r.attempted&&!r.refused)r.recoveryRequired=true;
            if(association&&r.attempted&&!r.refused&&!"terminé".equals(r.state))r.recoveryRequired=true;
        }
        return r;
    }
}
