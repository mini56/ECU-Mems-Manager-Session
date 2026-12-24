package fr.ecumems.manager.core;
/** DDBC3906, 3904, 5901, 3903 and 4701. Normal-session receipts only.
 * Three consecutive qualifying observations spanning at least 500 ms. */
public final class RoscoReceptionObservation {
    public enum Kind { RUNNING, LINK, GAUGE, PRECHECK, IDLE_CONDITIONS }
    private final Kind kind;
    private final long started;
    private long first=-1,last=-1,previous=-1;
    private int qualified,complete,partial;
    private Integer rpm,temperature,voltage;
    private String error="";
    public RoscoReceptionObservation(Kind kind,long started){this.kind=kind;this.started=started;}
    static boolean completePair(RoscoSample s){return s!=null&&!s.frame80.isEmpty()&&!s.frame7d.isEmpty();}
    static boolean coolantQualified(RoscoSample s){
        Integer raw=RoscoSensorObservation.value(s,"coolant_raw"),temp=RoscoSensorObservation.value(s,"coolant_c"),dtc=s.dtcBytes().get(0);
        return raw!=null&&raw>0&&raw<250&&temp!=null&&dtc!=null&&(dtc&1)==0;
    }
    static boolean eligible(Kind kind,RoscoSample s){
        if(s==null)return false;
        Integer rpm=RoscoSensorObservation.value(s,"rpm"),battery=RoscoSensorObservation.value(s,"battery_raw"),idle=RoscoSensorObservation.value(s,"throttle_closed");
        switch(kind){
            case RUNNING:return rpm!=null&&rpm>0;
            case LINK:return completePair(s);
            case GAUGE:return coolantQualified(s);
            case PRECHECK:return completePair(s)&&RoscoInputObservation.stopped(s)&&battery!=null&&battery>=110&&battery<=160;
            case IDLE_CONDITIONS:return rpm!=null&&rpm>0&&coolantQualified(s)&&idle!=null&&idle==1;
            default:return false;
        }
    }
    public boolean add(RoscoSample s,long at){
        if(at<=started||at<=previous)return true;
        if(at-started>15000||at-(previous<0?started:previous)>3000){error="Délai ou fraîcheur dépassés";return false;}
        previous=at;if(completePair(s))complete++;else partial++;
        Integer r=RoscoSensorObservation.value(s,"rpm"),u=RoscoSensorObservation.value(s,"battery_raw");
        if(r!=null)rpm=r;if(u!=null)voltage=u;if(coolantQualified(s))temperature=RoscoSensorObservation.value(s,"coolant_c");
        if(!eligible(kind,s)){qualified=0;first=last=-1;return true;}
        if(qualified==0)first=at;last=at;qualified++;return true;
    }
    void terminalPartial(){partial++;qualified=0;first=last=-1;error="Échange partiel terminal";}
    public String error(){return error;}
    public boolean ready(long now){return error.isEmpty()&&qualified>=3&&last-first>=500&&now>=last&&now-last<=3000&&now-started<=15000;}
    public String details(){return "Paires 80/7D reçues : "+complete+" · partielles "+partial+" · série qualifiée "+qualified+
        " · Régime "+(rpm==null?"—":rpm)+" tr/min · LDR "+(temperature==null?"—":temperature)+" °C · U ECU "+(voltage==null?"—":String.format(java.util.Locale.FRANCE,"%.1f",voltage/10.0))+" V (dernières valeurs qualifiées disponibles)";}
    public String result(long now){
        return (ready(now)?"Observation qualifiée, trois réceptions consécutives sur ≥500 ms":"Observation non concluante")+" · "+details()+
            (kind==Kind.GAUGE?" · Comparer la température ECU à la jauge réelle, aucun pilotage ni seuil de concordance établi.":kind==Kind.IDLE_CONDITIONS?" · Conditions observées uniquement, pas de test actif ni de réglage.":" · Contrôle de réception uniquement, pas de certification de l’ensemble de la procédure constructeur.");
    }
}
