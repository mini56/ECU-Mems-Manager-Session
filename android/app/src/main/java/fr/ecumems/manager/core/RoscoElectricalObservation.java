package fr.ecumems.manager.core;

import java.util.Locale;

/** Passive DDBC5301 temperature observation and DDBC3907 battery reference.
 * Use actual received octets, separate optional equipment and DTC evidence.
 */
public final class RoscoElectricalObservation {
    private RoscoElectricalObservation(){}
    public static final class Temperature {
        private final TemperatureChannel coolant=new TemperatureChannel("Liquide de refroidissement"),air=new TemperatureChannel("Air admission"),
            ambient=new TemperatureChannel("Air ambiant"),fuel=new TemperatureChannel("Carburant");
        private int receipts;
        private long first=-1,last=-1;
        public void add(RoscoSample s,long at){
            if(at<=last)return;
            if(receipts++==0)first=at;
            last=at;
            Integer dtc=s.dtcBytes().get(0);
            boolean fuelDtc=s.profile!=null&&s.profile.fuelTemperature&&(s.profile.dtc0Mask&0x20)!=0;
            coolant.add(s,"coolant_raw","coolant_c",false,dtc,1);
            air.add(s,"intake_raw","intake_c",false,dtc,2);
            boolean ambientUnused=s.profile!=null||RoscoFacts.unusedAmbient(s.firmwareName);
            boolean fuelUnused=s.profile!=null?!s.profile.fuelTemperature:RoscoFacts.unusedFuel(s.firmwareName);
            ambient.add(s,"ambient_raw","ambient_c",ambientUnused,null,0);
            fuel.add(s,"fuel_temp_raw","fuel_temp_c",fuelUnused,fuelDtc?dtc:null,0x20);
        }
        public boolean ready(long now){return receipts>=3&&last-first>=500&&now>=last&&now-last<=3000;}
        public String details(){return coolant.details()+"\n"+air.details()+"\n"+ambient.details()+"\n"+fuel.details();}
        public String result(long now){
            return (ready(now)?"Mesures et historiques reçus":"Observations insuffisantes")+" · "+receipts+" lectures\n"+details()
                +"\nContrôle passif : une valeur plausible ne certifie pas le circuit. Aucun effacement de défauts.";
        }
    }
    private static final class TemperatureChannel {
        private final String label;
        private final RoscoSensorObservation.Range raw=new RoscoSensorObservation.Range(),physical=new RoscoSensorObservation.Range();
        private int missing,invalid,unused,unqualified,dtcKnown;
        private boolean stored;
        TemperatureChannel(String label){this.label=label;}
        void add(RoscoSample s,String rawKey,String physicalKey,boolean documentedUnused,Integer dtc,int mask){
            if(dtc!=null){dtcKnown++;stored|=(dtc&mask)!=0;}
            Integer r=RoscoSensorObservation.value(s,rawKey),v=RoscoSensorObservation.value(s,physicalKey);
            if(r==null){missing++;return;}
            raw.add(r);
            if(documentedUnused){
                if(r==255)unused++;else unqualified++;
            }else if(r<=0||r>=250)invalid++;
            else if(v==null)unqualified++;
            else physical.add(v);
        }
        String details(){
            int receipts=missing+invalid+unused+unqualified+physical.count;
            String dtc=stored?"défaut mémorisé reçu":dtcKnown==0?"non qualifié":dtcKnown<receipts?"partiel, aucun défaut reçu":"aucun défaut mémorisé reçu";
            return label+" : "+physical.describe("°C")+" ; brut "+raw.describe("")+" ; absentes "+missing+" ; non plausibles "+invalid
                +" ; non utilisées "+unused+" ; non qualifiées "+unqualified+" ; DTC "+dtc;
        }
    }
    public static final class Battery {
        private final RoscoSensorObservation.Range raw=new RoscoSensorObservation.Range();
        private long total,first=-1,last=-1;
        static boolean eligible(RoscoSample s){
            Integer rpm=RoscoSensorObservation.value(s,"rpm"),signal=RoscoSensorObservation.value(s,"crank_signal"),value=RoscoSensorObservation.value(s,"battery_raw");
            return rpm!=null&&rpm==0&&(signal==null||signal==0)&&value!=null&&value>=0&&value<=255;
        }
        public boolean add(RoscoSample s,long at){
            if(at<=last)return true;
            if(!eligible(s)||raw.count>=1000000)return false;
            Integer value=RoscoSensorObservation.value(s,"battery_raw");
            if(raw.count==0)first=at;
            raw.add(value);total+=value;last=at;return true;
        }
        public boolean ready(long now){return raw.count>=3&&last-first>=500&&now>=last&&now-last<=3000;}
        private double mean(){return (double)total/(10.0*raw.count);}
        public String details(){
            if(raw.count==0)return "Tension : --";
            return String.format(Locale.FRANCE,"Tension : %.1f–%.1f V ; moyenne %.2f V ; %d lectures",raw.low/10.0,raw.high/10.0,mean(),raw.count);
        }
        public String result(long now){
            String state=!ready(now)?"Observations insuffisantes":total<110L*raw.count?"Moyenne inférieure à 11 V":total>160L*raw.count?"Moyenne supérieure à 16 V":"Moyenne dans la référence 11–16 V";
            return state+" · "+details()+" · Moteur arrêté. Référence indicative ; ne certifie pas la batterie ni le circuit de charge.";
        }
    }
}
