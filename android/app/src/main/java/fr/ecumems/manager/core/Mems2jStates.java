package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** Specific passive workshop observations. A received flag is not an
 * electrical measurement of a circuit or mechanical feedback. */
public final class Mems2jStates {
    private Mems2jStates(){}
    static int bit(int x,int mask){return (x&mask)!=0?1:0;}
    static boolean stopped(int engine,int rpm){return rpm==0&&(engine&0x18)==0;}
    static String synchronization(int engine,int rpm,int sync){
        if((engine&16)==0||rpm<600)return "Observation non concluante";
        return (sync&1)==0?"Synchronisation indiquée par l’ECU":"Absence de synchronisation indiquée par l’ECU";
    }
    static String acVerdict(int first,int second){
        if(first<0||second<0)return "Deux phases non qualifiées";
        return first==1&&second==0?"Les deux états demandés sont reçus":"État incorrect : contrôler commutateur, câblage et entrée ECM";
    }
    static void run(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,BooleanSupplier finish,LongSupplier clock,Mems2jWorkshop.Pause pause,Consumer<String> progress)throws IOException{
        long start=clock.getAsLong();
        switch(r.request.action){
            case FAULT_SUMMARY:{
                byte[] p=Mems2jThermal.read(tx,stop,0x19,28);
                r.faultComplete=Mems2jFaultClear.complete(p);r.detail=KwpDtc.mems2j(p).text+" · Synthèse des défauts reçus à cet instant, sans effacement.";return;
            }
            case MAIN_RELAY:{
                int raw=KwpCodec.word(Mems2jThermal.read(tx,stop,0x15,4),2);
                r.detail="Demande de prolongation alimentation : "+(bit(raw,1)==1?"active":"inactive")+" · Information ECU seule ; ni tension réelle ni coupure relais confirmées.";return;
            }
            case FAN_REQUEST:{
                int raw=Hex.u(Mems2jThermal.read(tx,stop,0x0f,3)[2]);
                r.detail=(bit(raw,2)==0?"Contact mis non confirmé":"État électrique reçu : "+bit(raw,4))+" · Ni vitesse réelle ni fonctionnement pressostat confirmé.";return;
            }
            case CAM_CHECK:{
                int engine=Hex.u(Mems2jThermal.read(tx,stop,0x14,3)[2]);
                int rpm=(short)KwpCodec.word(Mems2jThermal.read(tx,stop,0x09,4),2);
                int sync=Hex.u(Mems2jThermal.read(tx,stop,0x11,3)[2]);
                r.camSynchronized=!stop.getAsBoolean()&&(engine&16)!=0&&rpm>=600&&(sync&1)==0;
                r.detail=synchronization(engine,rpm,sync)+" · 4050="+bit(sync,1)+" · "+rpm+" tr/min · Aucun verdict physique du capteur.";return;
            }
            case STOPPED_CHECK:{
                int samples=0;long first=-1,last=-1;
                while(!stop.getAsBoolean()&&clock.getAsLong()-start<15000){
                    int engine=Hex.u(Mems2jThermal.read(tx,stop,0x14,3)[2]);
                    int rpm=(short)KwpCodec.word(Mems2jThermal.read(tx,stop,0x09,4),2);
                    long now=clock.getAsLong();
                    if(!stopped(engine,rpm)){samples=0;first=last=-1;}
                    else{
                        if(last>=0&&now-last>3000){samples=0;first=-1;}
                        if(samples==0)first=now;last=now;samples++;
                        if(samples>=2&&last-first>=500){r.engineStopped=true;r.samples=samples;r.observationMs=last-first;r.detail="Moteur non démarré et régime nul confirmés par "+samples+" réceptions ECU sur "+(last-first)+" ms";return;}
                    }
                    progress.accept("Régime "+rpm+" tr/min · "+samples+" échantillons qualifiés");pause.pause(100);
                }
                r.detail="Arrêt moteur non confirmé";return;
            }
            case DRIVE_SWITCH:{
                int n=0,seen=0;long previous=-1;
                while(!stop.getAsBoolean()&&clock.getAsLong()-start<15000){
                    int rpm=(short)KwpCodec.word(Mems2jThermal.read(tx,stop,0x09,4),2),raw=Hex.u(Mems2jThermal.read(tx,stop,0x0f,3)[2]);
                    if(rpm!=0||bit(raw,2)==0){r.detail="Conditions moteur arrêté/contact mis perdues";return;}
                    long now=clock.getAsLong();if(previous>=0&&now-previous>3000){r.detail="Discontinuité des mesures";return;}previous=now;
                    int state=bit(raw,16);seen|=1<<state;n++;
                    progress.accept("Contacteur : "+state+" · "+n+" mesures · Revenir en P après la manœuvre.");
                    if(seen==3){r.detail="Les deux états électriques ont été reçus · "+n+" mesures · Polarité P/N/D non déduite ; revenir en P. Aucun verdict mécanique.";return;}
                    pause.pause(50);
                }
                r.detail="Variation non confirmée · "+n+" mesures · Revenir en P ; résultat non concluant.";return;
            }
            case AC_SWITCH:{
                int first=bit(Hex.u(Mems2jThermal.read(tx,stop,0x0f,3)[2]),8),second=-1;
                // Phase 1 is the actual receipt after the user's ON confirmation.
                // Keep the link awake with passive observations while the user
                // changes the switch; do not overwrite that original receipt.
                while(!stop.getAsBoolean()&&!finish.getAsBoolean()&&clock.getAsLong()-start<30000){
                    progress.accept("Climatisation phase ON reçue : "+first+" · Couper climatisation et soufflerie, puis confirmer.");
                    pause.pause(100);
                    if(!finish.getAsBoolean()&&!stop.getAsBoolean())Mems2jThermal.read(tx,stop,0x0f,3);
                }
                if(!stop.getAsBoolean()&&finish.getAsBoolean()&&clock.getAsLong()-start<30000)
                    second=bit(Hex.u(Mems2jThermal.read(tx,stop,0x0f,3)[2]),8);
                r.detail=acVerdict(first,second)+" · ON : "+first+" · OFF : "+(second<0?"—":second)+" · Aucun état physique du relais ou du compresseur certifié.";return;
            }
            default:throw new IllegalArgumentException("Observation inconnue");
        }
    }
}
