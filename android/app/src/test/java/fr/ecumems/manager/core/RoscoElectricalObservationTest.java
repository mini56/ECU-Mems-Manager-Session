package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class RoscoElectricalObservationTest {
    private static RoscoSample frame(int raw,int rpm,int coolant,int intake,int ambient,int fuel,int dtc,String firmware,byte[] id){
        byte[] a=new byte[26];a[0]=26;a[1]=(byte)(rpm>>8);a[2]=(byte)rpm;a[3]=(byte)coolant;a[4]=(byte)ambient;a[5]=(byte)intake;a[6]=(byte)fuel;a[8]=(byte)raw;a[13]=(byte)dtc;
        return new RoscoSample(a,null,false,0,firmware,id);
    }
    private static RoscoSample battery(int raw,int rpm){return frame(raw,rpm,100,75,80,85,0,"",null);}
    private static String batteryCycle(int... values){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(battery(values[0],0),100);
        assertTrue(o.start(RoscoSensorObservation.Mode.BATTERY,0,110));
        for(int i=0;i<values.length;i++)o.record(battery(values[i],0),200+250*i);
        return o.finish(200+250*(values.length-1));
    }
    @Test public void batteryChecksExactMeanRatherThanIndividualExtremes(){
        assertTrue(batteryCycle(109,110,111).contains("dans la référence"));
        assertTrue(batteryCycle(160,160,160).contains("dans la référence"));
        assertTrue(batteryCycle(160,161,160).contains("supérieure"));
        assertTrue(batteryCycle(109,110,109).contains("inférieure"));
        assertTrue(batteryCycle(120,120).contains("insuffisantes"));
    }
    @Test public void batteryInterruptsWhenEngineRuns(){
        RoscoSensorObservation o=new RoscoSensorObservation();o.record(battery(120,0),100);o.start(RoscoSensorObservation.Mode.BATTERY,0,110);
        o.record(battery(124,500),200);assertFalse(o.active());assertTrue(o.status().contains("incomplet"));
    }
    @Test public void temperaturesDistinguishMissingInvalidUnusedAndHistory(){
        RoscoElectricalObservation.Temperature t=new RoscoElectricalObservation.Temperature();
        RoscoSample s=frame(125,0,100,255,255,255,0x03,"KBHBG009",null);
        for(int i=0;i<3;i++)t.add(s,100+250*i);
        String r=t.result(600);assertTrue(r.contains("45 à 45 °C"));assertTrue(r.contains("non plausibles 3"));assertTrue(r.contains("non utilisées 3"));
        assertTrue(r.contains("défaut mémorisé reçu"));assertTrue(r.contains("DTC non qualifié"));assertTrue(t.ready(600));
    }
    @Test public void fuelMaskNotInferredForUnknownFirmware(){
        RoscoElectricalObservation.Temperature t=new RoscoElectricalObservation.Temperature();
        RoscoSample s=frame(125,0,100,75,80,85,0x20,"INCONNU",null);for(int i=0;i<3;i++)t.add(s,100+250*i);
        String r=t.result(600);
        String fuel=java.util.Arrays.stream(r.split("\\n")).filter(line->line.startsWith("Carburant :")).findFirst().orElse("");
        assertTrue(fuel,fuel.contains("Carburant : 30 à 30 °C"));
        assertTrue(fuel,fuel.endsWith("DTC non qualifié"));
        // Do not match the substring inside the opposite state « aucun défaut mémorisé reçu ».
        assertFalse(r,r.contains(" ; DTC défaut mémorisé reçu"));
        assertTrue(r,r.contains(" ; DTC aucun défaut mémorisé reçu"));
    }
}
