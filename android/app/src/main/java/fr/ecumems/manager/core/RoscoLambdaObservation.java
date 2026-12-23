package fr.ecumems.manager.core;

/** DDBC5405 and ordinary lambda observation. Received status, voltage, frequency
 * and duty are independent; missing samples/open-loop gaps break continuity.
 */
public final class RoscoLambdaObservation {
    private final boolean regulation;
    private final RoscoSensorObservation.Range voltage=new RoscoSensorObservation.Range(),closedVoltage=new RoscoSensorObservation.Range(),
        closedFrequency=new RoscoSensorObservation.Range(),closedDuty=new RoscoSensorObservation.Range();
    private int normal,fault,unknown,open,closed,loopMissing,changes,frequencyMissing,dutyMissing,dutyInvalid,voltageMissing;
    private Integer previousClosedVoltage;
    private long firstVoltage=-1,lastVoltage=-1,last=-1;
    public RoscoLambdaObservation(boolean regulation){this.regulation=regulation;}
    public boolean add(RoscoSample s,long at){
        if(at<=last)return true;
        Integer rpm=RoscoSensorObservation.value(s,"rpm");
        if(rpm==null||rpm<=0)return false;
        last=at;
        Integer status=RoscoSensorObservation.value(s,"lambda_status_raw"),loop=RoscoSensorObservation.value(s,"loop_status_raw"),
            mv=RoscoSensorObservation.value(s,"lambda_mv"),freq=RoscoSensorObservation.value(s,"lambda_frequency_raw"),duty=RoscoSensorObservation.value(s,"lambda_duty_raw");
        if(status==null||status<0||status>1)unknown++;
        else if(status==0)fault++;else normal++;
        if(loop==null)loopMissing++;else if(loop==0)open++;else closed++;
        boolean inClosed=loop!=null&&loop!=0;
        if(inClosed){
            if(freq==null)frequencyMissing++;else closedFrequency.add(freq);
            if(duty==null)dutyMissing++;else if(duty<0||duty>100)dutyInvalid++;else closedDuty.add(duty);
        }
        if(mv==null||mv<0||mv>1275){voltageMissing++;previousClosedVoltage=null;}
        else{
            if(voltage.count==0)firstVoltage=at;
            voltage.add(mv);lastVoltage=at;
            if(inClosed){
                if(previousClosedVoltage!=null&&!previousClosedVoltage.equals(mv))changes++;
                previousClosedVoltage=mv;closedVoltage.add(mv);
            }else previousClosedVoltage=null;
        }
        return true;
    }
    public boolean ready(long now){return voltage.count>=3&&lastVoltage-firstVoltage>=5000&&now>=last&&now-lastVoltage<=3000;}
    public String details(){
        return "Tension "+voltage.describe("mV")+" ; tension boucle fermée "+closedVoltage.describe("mV")+" ; variations consécutives "+changes
            +"\nÉtat ECU : normal "+normal+", défaut "+fault+", inconnu "+unknown
            +" ; boucle fermée "+closed+", ouverte "+open+", non reçue "+loopMissing+" ; tension non reçue "+voltageMissing
            +"\nFréquence en boucle fermée "+closedFrequency.describe("brut")+" ; absente "+frequencyMissing
            +" ; rapport cyclique en boucle fermée "+closedDuty.describe("%")+" ; absent "+dutyMissing+", invalide "+dutyInvalid;
    }
    public String result(long now){
        String verdict="Observations insuffisantes ou contradictoires";
        if(ready(now)){
            if(fault>=3&&normal==0&&unknown==0)verdict="État défaut lambda répété, signalé par le calculateur";
            else if(fault==0&&unknown==0&&normal>=3&&loopMissing==0&&open==0&&closed>=3&&closedVoltage.count==closed&&changes>0){
                boolean sufficient=!regulation||(frequencyMissing==0&&dutyMissing==0&&dutyInvalid==0&&closedFrequency.count==closed
                    &&closedDuty.count==closed&&closedFrequency.low>0&&closedFrequency.high<255);
                if(sufficient)verdict=regulation?"Activité lambda et mesures de régulation observées":"Activité lambda observée";
                else verdict="Activité de tension observée ; régulation non concluante";
            }
        }
        return verdict+"\n"+details()+"\nObservation des mesures reçues uniquement. Pas de certification de la sonde, du chauffage ou du circuit ; fréquence sans unité confirmée.";
    }
}
