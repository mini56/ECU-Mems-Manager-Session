package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;
import java.util.function.LongSupplier;

/** Continuous Mode 4 read-only injection observation on the exclusive ROSCO worker.
 * Mirrors the Windows dynamic loop: actual session D1, periodic mode checks,
 * same-cycle RAM RPM if known, otherwise controlled returns to normal for new 80.
 */
public final class RoscoMode4Live {
    private RoscoMode4Live(){}
    static final long RPM_REFRESH_MS=2000;
    interface Transport extends RoscoMode4Probe.Transport{
        Integer normalRpm()throws IOException;
        void pause(int millis)throws IOException;
    }
    public static final class Sample{
        public final long receivedAtMs;
        public final String firmware;
        public final Integer rpm,base,source,state;
        public final RoscoInjectionCalculation.Values calculated;
        public final List<RoscoMode4Probe.Reading> raw;
        Sample(String firmware,Integer rpm,Integer base,Integer source,Integer state,RoscoInjectionCalculation.Values calculated,List<RoscoMode4Probe.Reading> raw){
            this.firmware=firmware;this.rpm=rpm;this.base=base;this.source=source;this.state=state;
            this.calculated=calculated;this.raw=Collections.unmodifiableList(new ArrayList<>(raw));
            receivedAtMs=System.currentTimeMillis();
        }
        public Map<String,Double> values(){
            Map<String,Double> values=new LinkedHashMap<>();
            if(rpm!=null)values.put("mode4_rpm",(double)rpm);
            if(calculated!=null){
                values.put("mode4_injection_final_ms",calculated.finalMs);
                values.put("mode4_injection_base_ms",calculated.baseMs);
                if(calculated.transientMs!=null)values.put("mode4_injection_transient_ms",calculated.transientMs);
                if(calculated.transientActive!=null)values.put("mode4_transient_active",calculated.transientActive?1.0:0.0);
            }
            return values;
        }
        private static String ms(Double value){return value==null?"--":String.format(Locale.ROOT,"%.3f ms",value);}
        public String describe(){
            StringBuilder b=new StringBuilder("Injection RAM Mode 4 — ").append(firmware.isEmpty()?"firmware non identifié":firmware);
            b.append("\nRégime qualifié : ").append(rpm==null?"--":rpm+" tr/min");
            b.append("\nDurée finale calculée : ").append(ms(calculated==null?null:calculated.finalMs));
            b.append("\nDurée de base calculée : ").append(ms(calculated==null?null:calculated.baseMs));
            b.append("\nCorrection / injection asynchrone : ").append(ms(calculated==null?null:calculated.transientMs));
            if(calculated==null)b.append("\nValeurs brutes uniquement (régime ou profil non qualifié).");
            for(RoscoMode4Probe.Reading reading:raw)b.append('\n').append(reading.describe());
            return b.toString();
        }
    }
    public static final class Result{
        public boolean modeChecked,attempted,normalConfirmed,linkFault,interrupted;
        public long cycles,calculatedCycles,rawReads;public String detail="";
        public boolean uncertain(){return linkFault||(modeChecked&&!normalConfirmed);}
        public String description(){
            return "Injection RAM Mode 4 : "+cycles+" acquisitions, "+calculatedCycles+" calculées, "+rawReads+" lectures brutes"
                +(interrupted?" · Arrêt demandé":"")+(detail.isEmpty()?"":" · "+detail)
                +(modeChecked?(normalConfirmed?" · Retour F0 50 confirmé":" · Mode normal NON CONFIRMÉ"):"")
                +(uncertain()?" · Reconnexion manuelle nécessaire":"");
        }
    }
    private static void require(boolean valid,String detail)throws IOException{if(!valid)throw new IOException(detail);}
    private static boolean stop(BooleanSupplier stopped,Result result){if(stopped.getAsBoolean()){result.interrupted=true;return true;}return false;}
    private static int field(RoscoMode4Probe.Reader reader,int address,boolean byteValue,List<RoscoMode4Probe.Reading> received,Consumer<RoscoMode4Probe.Reading> onRaw,Result result)throws IOException{
        RoscoMode4Probe.Reading reading=reader.field(address,byteValue);
        received.add(reading);result.rawReads++;onRaw.accept(reading);return reading.value;
    }
    static Result run(boolean mems19,String firmware,boolean echo,Transport transport,BooleanSupplier stopped,LongSupplier clock,Consumer<RoscoMode4Probe.Reading> onRaw,Consumer<Sample> onSample){
        String id=firmware==null?"":firmware;
        RoscoMode4Map.Map map=RoscoMode4Map.find(mems19,id);
        Result result=new Result();
        if(stop(stopped,result))return result;
        try{
            result.modeChecked=true;
            require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x50,echo),"Mode initial F0 50 non confirmé");
            result.normalConfirmed=true;
            while(!stop(stopped,result)){
                // Normal RPM is read only BEFORE mode entry. Unknown profile
                // can read raw 0000 entirely in Mode 4 without an RPM detour.
                Integer rpm=map==null?null:transport.normalRpm();
                long rpmAt=clock.getAsLong();
                if(stop(stopped,result))break;
                boolean refresh=false;
                result.attempted=true;result.normalConfirmed=false;
                try{
                    transport.exchange(0xf5);
                    require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x14,echo),"Mode 3 F0 14 non confirmé");
                    if(stop(stopped,result))break;
                    transport.exchange(0xc4);
                    require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x1e,echo),"Mode 4 F0 1E non confirmé");
                    long lastMode=clock.getAsLong();
                    Integer previous=null;
                    boolean sampled=false;
                    while(!stop(stopped,result)){
                        long now=clock.getAsLong();
                        if(sampled&&map!=null&&map.rpm==0&&now-rpmAt>=RPM_REFRESH_MS){refresh=true;break;}
                        if(now-lastMode>=RPM_REFRESH_MS){
                            require(RoscoMode4Probe.mode(transport.exchange(0xf0),0x1e,echo),"Mode 4 perdu");
                            lastMode=clock.getAsLong();
                        }
                        List<RoscoMode4Probe.Reading> raw=new ArrayList<>(4);
                        RoscoMode4Probe.Reader reader=new RoscoMode4Probe.Reader(transport,echo,stopped);
                        Integer base=null,source=null,state=null;
                        if(map==null){
                            field(reader,0,false,raw,onRaw,result);
                        }else{
                            if(map.state!=0)state=field(reader,map.state,!map.stateWord,raw,onRaw,result);
                            Boolean active=RoscoInjectionCalculation.active(map,state,previous);
                            if(map.source!=0&&(map.kind==RoscoMode4Map.Kind.SCHEDULED_19||Boolean.TRUE.equals(active)))
                                source=field(reader,map.source,false,raw,onRaw,result);
                            base=field(reader,map.base,false,raw,onRaw,result);
                            if(map.rpm!=0){
                                rpm=field(reader,map.rpm,false,raw,onRaw,result);
                                rpmAt=clock.getAsLong();
                            }
                        }
                        if(stop(stopped,result))break;
                        Integer qualifiedRpm=rpm!=null&&clock.getAsLong()-rpmAt<RPM_REFRESH_MS?rpm:null;
                        RoscoInjectionCalculation.Values calculated=base==null?null:RoscoInjectionCalculation.compute(map,base,source,state,previous,qualifiedRpm);
                        if(map!=null&&map.increment)previous=state;
                        result.cycles++;sampled=true;
                        if(calculated!=null)result.calculatedCycles++;
                        onSample.accept(new Sample(id,qualifiedRpm,base,source,state,calculated,raw));
                        transport.pause(map==null?100:8);
                    }
                }catch(IOException e){
                    result.interrupted=stopped.getAsBoolean();
                    result.detail=e.getMessage()==null?"Lecture Mode 4 interrompue":e.getMessage();
                }finally{
                    // Always attempt the same bounded recovery, including
                    // cancellation or an error after partly changing mode.
                    try{result.normalConfirmed=transport.restore(echo);}
                    catch(IOException e){result.normalConfirmed=false;}
                }
                if(!result.normalConfirmed||!result.detail.isEmpty()||!refresh)break;
                // With no validated RPM address, enter a NEW Mode 4
                // acquisition only after an exact normal-mode confirmation.
            }
        }catch(IOException e){
            result.interrupted=stopped.getAsBoolean();
            result.detail=e.getMessage()==null?"Lecture normale interrompue":e.getMessage();
            result.linkFault=true;
        }
        return result;
    }
}
