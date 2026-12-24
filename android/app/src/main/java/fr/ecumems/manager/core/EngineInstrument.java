package fr.ecumems.manager.core;

import java.util.Map;

/** Visual display ranges, not diagnostic limits or vehicle-specific danger thresholds. */
public enum EngineInstrument {
    RPM("rpm","Régime","tr/min",0,8000,0),
    COOLANT("coolant_c","Liquide moteur","°C",-20,140,0),
    MAP("map_kpa","Pression MAP","kPa",0,120,0),
    BATTERY("battery_v","Batterie","V",0,20,1),
    THROTTLE("throttle_deg","Papillon","°",0,100,1),
    LAMBDA("lambda_mv","Lambda","mV",0,1300,0);
    public final String key,label,unit;
    public final double minimum,maximum;
    public final int decimals;
    EngineInstrument(String key,String label,String unit,double minimum,double maximum,int decimals){
        this.key=key;this.label=label;this.unit=unit;this.minimum=minimum;this.maximum=maximum;this.decimals=decimals;
    }
    public Reading reading(Map<String,Double> sample){
        Double received=sample==null?null:sample.get(key);
        if(received==null||!Double.isFinite(received))return new Reading(false,0,0,false);
        double fraction=(received-minimum)/(maximum-minimum);
        return new Reading(true,received,Math.max(0,Math.min(1,fraction)),received<minimum||received>maximum);
    }
    public static final class Reading {
        public final boolean present,outsideDisplayRange;
        public final double value,fraction;
        Reading(boolean present,double value,double fraction,boolean outside){this.present=present;this.value=value;this.fraction=fraction;outsideDisplayRange=outside;}
    }
}
