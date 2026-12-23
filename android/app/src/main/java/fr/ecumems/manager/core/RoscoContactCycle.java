package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;
import java.util.UUID;

/** DDBC4702 observation across two normal USB diagnostic sessions.
 * An observed dialogue loss is not evidence that the ECU is physically off.
 */
public final class RoscoContactCycle {
    public enum Phase{IDLE,BEFORE,AWAIT_LOSS,AWAIT_OFF,AWAIT_RECONNECT,AFTER,COMPLETE,FAILED}
    private Phase phase=Phase.IDLE;
    private String currentKey,currentId,key,id,cycleId="";
    private int currentFamily=-1,currentDevice=-1,family=-1,device=-1;
    private long started=-1,last=-1,latestAt=-1,reconnectedAt=-1;
    private RoscoSample latest;
    private RoscoContactObservation before,after;
    private String status="Contrôle du cycle de contact non démarré";
    private final List<String> notes=new ArrayList<>();
    public synchronized Phase phase(){return phase;}
    public synchronized boolean active(){return phase!=Phase.IDLE&&phase!=Phase.COMPLETE&&phase!=Phase.FAILED;}
    public synchronized String status(){return status;}
    public synchronized boolean sameDevice(int candidate){return active()&&device==candidate;}
    public synchronized boolean matches(int family,String key){return this.family==family&&key!=null&&key.equals(this.key);}
    public synchronized int family(){return family;}
    public synchronized boolean canStart(long now){
        return !active()&&currentFamily>=0&&currentFamily<=1&&currentKey!=null&&currentId!=null&&!currentId.isEmpty()&&latest!=null
            &&now>=latestAt&&now-latestAt<=1500&&RoscoInputObservation.stopped(latest);
    }
    private void report(String text){status=text;notes.add("DDBC4702 "+cycleId+" · "+text);}
    public synchronized boolean start(long now){
        if(!canStart(now))return false;
        cycleId=UUID.randomUUID().toString();family=currentFamily;device=currentDevice;key=currentKey;id=currentId;
        started=now;last=-1;before=new RoscoContactObservation();after=new RoscoContactObservation();phase=Phase.BEFORE;
        report("Acquisition avant coupure · D0 "+id+" · aucun ordre EEPROM.");return true;
    }
    public synchronized void connected(int family,int device,String key,String id,long now){
        currentFamily=family;currentDevice=device;currentKey=key;currentId=id;latest=null;latestAt=-1;
        if(!active())return;
        if(expire(now))return;
        if(phase!=Phase.AWAIT_RECONNECT||!matches(family,key)||!this.id.equals(id)){
            fail("Reconnexion non concordante (famille, port ou D0)");return;
        }
        phase=Phase.AFTER;last=-1;reconnectedAt=now;
        report("Reconnexion sur le même port, D0 concordant. Acquisition après remise du contact.");
    }
    public synchronized void receipt(RoscoSample sample,long now){
        if(now<=latestAt)return;
        latest=sample;latestAt=now;
        if(!active()||expire(now))return;
        if(phase!=Phase.BEFORE&&phase!=Phase.AFTER&&phase!=Phase.AWAIT_LOSS)return;
        long baseline=phase==Phase.AFTER?reconnectedAt:started;
        if(now<=baseline||now<=last)return;
        if(now-(last<0?baseline:last)>3000){fail("Réceptions périmées");return;}
        last=now;
        if(!RoscoInputObservation.stopped(sample)){fail("Moteur non arrêté ou régime absent");return;}
        if(phase==Phase.AWAIT_LOSS)return;
        RoscoContactObservation target=phase==Phase.BEFORE?before:after;
        if(!target.add(sample,now)){fail("Mesure non qualifiée");return;}
        status=(phase==Phase.BEFORE?"Avant coupure":"Après reconnexion")+"\n"+target.details();
        if(target.ready(now)){
            if(phase==Phase.BEFORE){
                phase=Phase.AWAIT_LOSS;
                report("Mesures avant coupure conservées. Couper le contact selon la procédure du véhicule et attendre la perte du dialogue.\n"+before.details());
            }else{
                phase=Phase.COMPLETE;
                report("Perte de dialogue, extinction déclarée et nouvelles réponses ECM reçues ; D0 concordant (ne constitue pas un identifiant unique).\nAvant : "+before.details()+"\nAprès : "+after.details()+"\nCorrection brute 7D/0B : "+before.compareTrim(after,true)+". Aucun autotest mémoire ni intégrité EEPROM certifiés.");
            }
        }
    }
    public synchronized void closed(boolean ioLoss,long now){
        currentKey=currentId=null;currentFamily=currentDevice=-1;latest=null;latestAt=-1;
        if(!active()||expire(now))return;
        if(phase==Phase.AWAIT_LOSS&&ioLoss){phase=Phase.AWAIT_OFF;report("Perte du dialogue observée. Attendre l’extinction physique suivant la procédure du véhicule, puis la confirmer. Garder le même ECU et câble.");}
        else fail("Session interrompue hors de la coupure attendue");
    }
    public synchronized boolean confirmOff(long now){
        if(phase!=Phase.AWAIT_OFF||expire(now))return false;
        phase=Phase.AWAIT_RECONNECT;report("Extinction physique déclarée. Remettre le contact II sans démarrer, puis appuyer sur Reconnecter pour le contrôle suivant.");return true;
    }
    public synchronized boolean expire(long now){
        if(active()&&(now<started||now-started>=60000)){fail("Délai hôte de 60 s dépassé");return true;}
        return false;
    }
    public synchronized void cancel(String reason){if(active())fail(reason);}
    private void fail(String reason){phase=Phase.FAILED;report("Cycle incomplet : "+reason);}
    public synchronized List<String> drainNotes(){List<String> copy=new ArrayList<>(notes);notes.clear();return copy;}
}
