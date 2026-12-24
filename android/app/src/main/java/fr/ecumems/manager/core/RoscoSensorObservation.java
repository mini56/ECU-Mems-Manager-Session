package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;

/** Session-scoped, synchronized observations of distinct ordinary ROSCO receipts.
 * Only the serial worker supplies frames and drains the journal; no writes to ECU.
 */
public final class RoscoSensorObservation {
    public enum Mode {
        TPS("Potentiomètre papillon (TPS)"),CRANK("Signal vilebrequin"),MAP("Pression collecteur (MAP)"),TEMPERATURE("Sondes de température"),BATTERY("Tension alimentation"),LAMBDA("Signal sonde lambda"),LAMBDA_REGULATION("Régulation lambda (fréquence / rapport cyclique)"),IDLE("Ralenti chaud et position pas à pas"),PN("Entrée sélecteur P/N (boîte automatique)"),AC("Entrée demande climatisation"),CONTACT("Contact et réponse ECM"),MIL("Voyant MIL — observation visuelle"),WARMUP("Montée en température moteur"),RUNNING("Observation moteur tournant DDBC3906"),LINK("Réceptions diagnostic DDBC3904"),GAUGE("Observation jauge température DDBC5901"),PRECHECK("Précontrôle moteur arrêté et tension DDBC3903"),IDLE_CONDITIONS("Conditions de ralenti DDBC4701");
        public final String label;
        Mode(String label){this.label=label;}
        @Override public String toString(){return label;}
    }
    public static final String[] TPS_REFERENCES={
        "Référence non établie",
        "DDBC2906 / DDBC3902 — 100",
        "DDBW3902 — R8GMPI1416 / 1616 / 1616CVT / 1816 — 130",
        "DDBF3902 — R6TBI11_8 / 14_8 / 14_8CVT / 14_16 — 100 (indicatif)",
        "DDBG3902 — R6MPC14_16 / R6MPB14_16 — 100 (indicatif)",
        "DDBK3902 — SYNCHRO_T2PS — 100 (indicatif)"
    };
    public static final class Range {
        int count,first,last,low,high;
        void add(int v){if(count==0)first=low=high=v;else{low=Math.min(low,v);high=Math.max(high,v);}last=v;count++;}
        public boolean changed(){return count>=2&&high>low;}
        public String describe(String unit){return count==0?"--":low+" à "+high+" "+unit+" ("+count+" lectures)";}
    }
    private RoscoSample latest;
    private long latestAt=-1,startedAt=-1,first=-1,last=-1;
    private Mode mode;
    private int reference;
    private RoscoMapObservation map;
    private RoscoElectricalObservation.Temperature temperature;
    private RoscoElectricalObservation.Battery battery;
    private RoscoLambdaObservation lambda;
    private RoscoIdleObservation idle;
    private RoscoInputObservation input;
    private RoscoContactObservation contact;
    private RoscoWarmupObservation warmup;
    private RoscoReceptionObservation reception;
    public static RoscoReceptionObservation.Kind receptionKind(Mode mode){if(mode==null)return null;switch(mode){case RUNNING:return RoscoReceptionObservation.Kind.RUNNING;case LINK:return RoscoReceptionObservation.Kind.LINK;case GAUGE:return RoscoReceptionObservation.Kind.GAUGE;case PRECHECK:return RoscoReceptionObservation.Kind.PRECHECK;case IDLE_CONDITIONS:return RoscoReceptionObservation.Kind.IDLE_CONDITIONS;default:return null;}}
    private Range tps=new Range(),rpm=new Range(),signal=new Range();
    private int receipts,paired,positivePair;
    private boolean rising,falling,tpsFault,tpsFaultUnknown;
    private String status="Sélectionner un test";
    private final List<String> notes=new ArrayList<>();
    private boolean closed;
    static Integer value(RoscoSample s,String key){
        if(s==null)return null;Double d=s.values().get(key);return d==null?null:d.intValue();
    }
    public synchronized boolean active(){return mode!=null;}
    public synchronized String status(){return status;}
    public synchronized boolean canStart(Mode selected,long now){
        if(closed||mode!=null||latest==null||now<latestAt||now-latestAt>1500)return false;
        if(receptionKind(selected)!=null)return true;
        if(selected==Mode.TEMPERATURE)return !latest.frame80.isEmpty();
        if(selected==Mode.BATTERY)return RoscoElectricalObservation.Battery.eligible(latest);
        if(selected==Mode.IDLE)return RoscoIdleObservation.eligible(latest);
        if(selected==Mode.PN||selected==Mode.AC||selected==Mode.CONTACT||selected==Mode.MIL)return RoscoInputObservation.stopped(latest);
        if(selected==Mode.LAMBDA||selected==Mode.LAMBDA_REGULATION||selected==Mode.WARMUP){Integer speed=value(latest,"rpm");return speed!=null&&speed>0;}
        Integer speed=value(latest,"rpm"),rotation=value(latest,"crank_signal"),pot=value(latest,"throttle_pot_raw");
        if(selected==Mode.MAP){
            Integer pressure=value(latest,"map_kpa"),closed=value(latest,"throttle_closed");
            return speed!=null&&speed>0&&pressure!=null&&closed!=null&&closed==1;
        }
        return speed!=null&&speed==0&&(rotation==null||rotation==0)
            &&(selected!=Mode.TPS||(pot!=null&&pot>=0&&pot<=254));
    }
    public synchronized boolean start(Mode selected,int ref,long now){return start(selected,ref,0,now);}
    public synchronized boolean start(Mode selected,int ref,int transientRef,long now){
        if(selected==null||!canStart(selected,now))return false;
        if(selected==Mode.TPS&&(ref<0||ref>=TPS_REFERENCES.length))return false;
        if(selected==Mode.MAP&&!RoscoMapObservation.validReferences(ref,transientRef))return false;
        if(selected==Mode.IDLE&&!RoscoIdleObservation.validReferences(ref,transientRef))return false;
        idle=selected==Mode.IDLE?new RoscoIdleObservation(ref,transientRef):null;
        input=selected==Mode.PN||selected==Mode.AC?new RoscoInputObservation(selected==Mode.AC,now):null;
        contact=selected==Mode.CONTACT||selected==Mode.MIL?new RoscoContactObservation():null;
        if(selected==Mode.WARMUP&&!RoscoWarmupObservation.validReference(ref))return false;
        warmup=selected==Mode.WARMUP?new RoscoWarmupObservation(ref,now):null;
        reception=receptionKind(selected)==null?null:new RoscoReceptionObservation(receptionKind(selected),now);
        map=selected==Mode.MAP?new RoscoMapObservation(ref,transientRef):null;
        temperature=selected==Mode.TEMPERATURE?new RoscoElectricalObservation.Temperature():null;
        battery=selected==Mode.BATTERY?new RoscoElectricalObservation.Battery():null;
        lambda=selected==Mode.LAMBDA||selected==Mode.LAMBDA_REGULATION?new RoscoLambdaObservation(selected==Mode.LAMBDA_REGULATION):null;
        mode=selected;reference=ref;startedAt=now;first=last=-1;receipts=paired=positivePair=0;
        tps=new Range();rpm=new Range();signal=new Range();rising=falling=tpsFault=tpsFaultUnknown=false;
        status=selected.label+" : "+(input!=null?input.details():"acquisition démarrée, attendre une lecture.");
        return true;
    }
    /** Invalidate an old baseline after a command or after a new session. */
    public synchronized void invalidate(){latest=null;latestAt=-1;if(mode!=null)interrupt("autre commande atelier");}
    public synchronized void record(RoscoSample sample,long at){
        if(closed||sample==null||at<=latestAt)return;
        latest=sample;latestAt=at;
        if(mode==null||at<=startedAt||at<=last)return;
        if(at-(last<0?startedAt:last)>3000){interrupt("rupture de fraîcheur");return;}
        Integer speed=value(sample,"rpm"),rot=value(sample,"crank_signal_raw");
        if(reception!=null){
            if(!reception.add(sample,at)){interrupt(reception.error());return;}
        }else if(mode==Mode.WARMUP){
            if(!warmup.add(sample,at)){interrupt(warmup.error());return;}
        }else if(mode==Mode.CONTACT||mode==Mode.MIL){
            if(at-startedAt>30000){interrupt("durée maximale d’acquisition atteinte");return;}
            if(!contact.add(sample,at)){interrupt("moteur non arrêté ou régime absent");return;}
        }else if(mode==Mode.PN||mode==Mode.AC){
            if(!input.add(sample,at)){interrupt(input.error());return;}
        }else if(mode==Mode.IDLE){
            if(at-startedAt>15000){interrupt("durée maximale d’acquisition atteinte");return;}
            if(!idle.add(sample,at)){interrupt("régime absent/nul ou contact ralenti ouvert");return;}
        }else if(mode==Mode.LAMBDA||mode==Mode.LAMBDA_REGULATION){
            if(!lambda.add(sample,at)){interrupt("régime absent ou moteur arrêté");return;}
        }else if(mode==Mode.TEMPERATURE){
            temperature.add(sample,at);
        }else if(mode==Mode.BATTERY){
            if(!battery.add(sample,at)){interrupt("moteur non arrêté ou tension non reçue");return;}
        }else if(mode==Mode.MAP){
            if(!map.add(sample,at)){interrupt("régime, MAP ou état papillon non exploitable");return;}
        }else if(mode==Mode.TPS){
            Integer pot=value(sample,"throttle_pot_raw");
            if(speed==null||speed!=0||(rot!=null&&rot!=0)||pot==null||pot<0||pot>254){interrupt("moteur non arrêté ou TPS non exploitable");return;}
            if(tps.count>0){rising|=pot>tps.last;falling|=pot<tps.last;}
            tps.add(pot);
            Integer dtc=sample.dtcBytes().get(1);
            if(dtc==null)tpsFaultUnknown=true;else tpsFault|=(dtc&0x80)!=0;
        }else{
            if(speed==null&&rot==null){interrupt("régime et signal non reçus");return;}
            if(speed!=null)rpm.add(speed);
            if(rot!=null)signal.add(rot);
            if(speed!=null&&rot!=null){paired++;if(speed>0&&rot>0)positivePair++;}
        }
        if(receipts++==0)first=at;
        last=at;status=mode.label+" : "+details();
        if(reception!=null&&reception.ready(at))finish(at);
        else if(mode==Mode.WARMUP&&warmup.reached(at))finish(at);
        else if(mode==Mode.IDLE&&idle.ready(at))finish(at);
        else if((mode==Mode.PN||mode==Mode.AC)&&input.done())finish(at);
    }
    public synchronized void terminalPartial(){if(mode!=null&&reception!=null){reception.terminalPartial();interrupt("réception partielle terminale");}}
    private boolean fresh(long now){return last>=0&&now>=last&&now-last<=3000;}
    private String details(){
        if(reception!=null)return reception.details();
        if(mode==Mode.WARMUP)return warmup.details();
        if(mode==Mode.CONTACT||mode==Mode.MIL)return contact.details();
        if(mode==Mode.PN||mode==Mode.AC)return input.details();
        if(mode==Mode.IDLE)return idle.details();
        if(mode==Mode.LAMBDA||mode==Mode.LAMBDA_REGULATION)return lambda.details();
        if(mode==Mode.TEMPERATURE)return temperature.details();
        if(mode==Mode.BATTERY)return battery.details();
        if(mode==Mode.MAP)return map.details();
        if(mode==Mode.TPS)
            return "TPS "+tps.describe("brut")+(tps.count>0?" ; amplitude "+(tps.high-tps.low):"")
                +" ; défaut mémorisé "+(tpsFault?"reçu":tpsFaultUnknown?"inconnu":"non reçu");
        return "Régime "+rpm.describe("tr/min")+" ; signal "+signal.describe("brut")+" ; paires "+paired+" ; paires positives "+positivePair;
    }
    public synchronized boolean ready(long now){
        return mode!=null&&fresh(now)&&(reception!=null?reception.ready(now):mode==Mode.WARMUP?warmup.ready(now):mode==Mode.CONTACT||mode==Mode.MIL?contact.ready(now):mode==Mode.PN||mode==Mode.AC?input.done():mode==Mode.IDLE?idle.ready(now):mode==Mode.LAMBDA||mode==Mode.LAMBDA_REGULATION?lambda.ready(now):mode==Mode.TEMPERATURE?temperature.ready(now):mode==Mode.BATTERY?battery.ready(now):mode==Mode.MAP?map.canFinish(now):mode==Mode.TPS?receipts>=3&&last-first>=500:receipts>=2);
    }
    public synchronized boolean canAdvance(long now){
        if(mode==Mode.PN||mode==Mode.AC)return latestAt>=0&&now>=latestAt&&now-latestAt<=1500&&RoscoInputObservation.stopped(latest)&&input.canMeasure(now);
        return mode==Mode.MAP&&map.canAdvance(now);
    }
    public synchronized String advanceLabel(){return (mode==Mode.PN||mode==Mode.AC)?input.advanceLabel():"Démarrer la mesure transitoire MAP";}
    public synchronized boolean advance(long now){
        if(!canAdvance(now))return false;
        if(mode==Mode.PN||mode==Mode.AC){if(!input.begin(now))return false;status=mode.label+" : "+input.details();return true;}
        if(!map.advance(now))return false;
        status=mode.label+" : acquisition transitoire démarrée · "+details();return true;
    }
    public synchronized boolean finishLamp(long now,int visual){
        if(mode!=Mode.MIL||!ready(now)||visual<0||visual>=RoscoContactObservation.LAMP_STATES.length)return false;
        complete(mode.label+" : "+contact.result(now,visual));return true;
    }
    public synchronized boolean note(String detail){if(closed)return false;notes.add(detail);return true;}
    public synchronized String finish(long now){
        if(mode==null)return status;
        if(reception!=null)return complete(mode.label+" : "+reception.result(now));
        if(mode==Mode.WARMUP)return complete(mode.label+" : "+warmup.result(now));
        if(mode==Mode.CONTACT||mode==Mode.MIL)return complete(mode.label+" : "+contact.result(now,mode==Mode.MIL?0:-1));
        if(mode==Mode.PN||mode==Mode.AC)return complete(mode.label+" : "+input.result());
        if(mode==Mode.IDLE)return complete(mode.label+" : "+idle.result(now));
        if(mode==Mode.LAMBDA||mode==Mode.LAMBDA_REGULATION)return complete(mode.label+" : "+lambda.result(now));
        if(mode==Mode.TEMPERATURE)return complete(mode.label+" : "+temperature.result(now));
        if(mode==Mode.BATTERY)return complete(mode.label+" : "+battery.result(now));
        if(mode==Mode.MAP)return complete(mode.label+" : "+map.result(now));
        String verdict="Observations insuffisantes";
        if(ready(now)){
            if(mode==Mode.TPS){
                verdict=!tps.changed()?"Pas de variation reçue":rising&&falling?"Progression aller-retour observée":"Aller-retour non confirmé";
                if(reference>0&&rising&&falling){
                    int threshold=reference==2?130:100,delta=tps.high-tps.low;
                    verdict+=" ; amplitude "+(delta<threshold?"inférieure":delta>threshold?"supérieure":"égale")+" à la référence "+threshold;
                }
            }else{
                if(positivePair>0)verdict="Rotation et signal reçus ensemble";
                else if(rpm.count>0&&rpm.high>0&&(signal.count==0||signal.high==0))verdict="Rotation reçue seule";
                else if(signal.count>0&&signal.high>0&&(rpm.count==0||rpm.high==0))verdict="Signal reçu seul";
                else if(paired>=2&&rpm.high==0&&signal.high==0)verdict="Ni rotation ni signal observés";
            }
        }
        String report=mode.label+" : "+verdict+" · "+details()
            +(mode==Mode.TPS?" · "+TPS_REFERENCES[reference]+" · La course mécanique et les extrema non transmis ne sont pas certifiés.":" · Ce constat ne certifie pas l’état du capteur.");
        return complete(report);
    }
    private String complete(String report){status=report;notes.add(report);mode=null;reception=null;return report;}
    public synchronized String interrupt(String reason){
        if(mode==null)return status;
        return complete(mode.label+" : test incomplet ("+reason+") · "+details());
    }
    public synchronized void close(){interrupt("fin de session");closed=true;latest=null;}
    public synchronized List<String> drainNotes(){List<String> copy=new ArrayList<>(notes);notes.clear();return copy;}
}
