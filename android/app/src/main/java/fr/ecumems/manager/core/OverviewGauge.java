package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Map;

/** Presentation only: matching the original Windows overview order and semantic sources.
 * No acquisition, command, calibration or invented reading. */
public enum OverviewGauge {
    RPM, COOLANT, MAP, THROTTLE, BATTERY, TRIM, LAMBDA, DWELL, AIR, IAC, ADVANCE, SYSTEM;

    public static List<OverviewGauge> visible(int family){
        List<OverviewGauge> ordered=new ArrayList<>();
        for(OverviewGauge g:values()){
            // Same exclusions as the Windows MEMS 3 presentation.
            if(family==3&&(g==BATTERY||g==DWELL||g==IAC||g==ADVANCE))continue;
            ordered.add(g);
        }
        return Collections.unmodifiableList(ordered);
    }
    public static final class Spec {
        public final String unit;
        public final double min,max;
        public final int decimals;
        Spec(String unit,double min,double max,int decimals){this.unit=unit;this.min=min;this.max=max;this.decimals=decimals;}
    }
    public Spec spec(int family,boolean fahrenheit){
        switch(this){
            case RPM:return new Spec("tr/min",0,8000,0);
            case COOLANT:return fahrenheit?new Spec("°F",0,280,0):new Spec("°C",0,120,0);
            case MAP:return new Spec("kPa",0,100,0);
            case THROTTLE:return family==2?new Spec("°",0,90,1):family==3?new Spec("mV",0,5000,0):new Spec("%",0,100,0);
            case BATTERY:return new Spec("V",12,16,1);
            case TRIM:return family>=2?new Spec("%",0,200,1):new Spec("%",-20,20,0);
            case LAMBDA:return new Spec("mV",0,family==2?1000:900,0);
            case DWELL:return new Spec("ms",0,20,1);
            case AIR:return fahrenheit?new Spec("°F",0,200,0):new Spec("°C",-20,80,0);
            case IAC:return family==2?new Spec("pas",0,200,1):new Spec("%",0,100,0);
            case ADVANCE:return family==2?new Spec("ms",0,20,2):new Spec("°",0,40,1);
            default:return new Spec("",0,1,0);
        }
    }
    /** A parked needle is geometry only, never a measurement. While connected,
     * retain the existing absence of a needle for an unavailable reading. */
    public static Double needleFraction(Double reading,boolean connected,double min,double max){
        if(!Double.isFinite(min)||!Double.isFinite(max)||max<=min)return null;
        if(connected&&(reading==null||!Double.isFinite(reading)))return null;
        double position=connected?reading:0d; // zero when in range, otherwise the nearest scale stop
        return Math.max(0d,Math.min(1d,(position-min)/(max-min)));
    }
    private static Double get(Map<String,Double> values,String key){
        Double x=values==null?null:values.get(key);return x!=null&&Double.isFinite(x)?x:null;
    }
    private static Double scale(Double x,double factor){return x==null?null:x*factor;}
    public Double read(int family,Map<String,Double> v){
        Double x;
        switch(this){
            case RPM:return get(v,"rpm");
            case COOLANT:return get(v,"coolant_c");
            case MAP:return get(v,family==2?"map_acquired_kpa":"map_kpa");
            case THROTTLE:
                if(family==2)return get(v,"throttle_deg");
                if(family==3)return get(v,"throttle_mv");
                x=get(v,"throttle_mv");return x==null?null:Math.round(Math.min(100,x/50.0))*1.0;
            case BATTERY:return family==3?null:get(v,"battery_v");
            case TRIM:return get(v,"lambda_feedback_percent");
            case LAMBDA:
                // 61/0A internal mV divided by 4.5, as in the Windows 2J display.
                if(family==2){x=get(v,"lambda_mv");return get(v,"lambda_o2_raw")==null?null:scale(x,1.0/4.5);}
                return get(v,"lambda_mv");
            case DWELL:return family==2?get(v,"coil1_ms"):family==3?null:scale(get(v,"coil_us"),.001);
            case AIR:return get(v,"intake_c");
            case IAC:
                x=get(v,"idle_steps");
                if(family==2)return x;
                if(family==3||x==null)return null;
                // ROSCO Windows IAC_MAXIMUM=0xB4; this is the display convention, not a physical stroke test.
                return Math.round(Math.min(180,x)*100.0/180.0)*1.0;
            case ADVANCE:
                if(family==2){x=get(v,"injection_calculated1_ms");return x!=null&&x>=0?x:null;}
                return family==3?null:get(v,"ignition_advance_deg");
            default:return null;
        }
    }
    public double display(double value,boolean fahrenheit){
        return fahrenheit&&(this==COOLANT||this==AIR)?value*1.8+32.0:value;
    }
}
