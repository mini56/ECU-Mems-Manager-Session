package fr.ecumems.manager.core;

/** Passive observation of one electrical input during normal 83 polling. No command. */
public final class Lucas5AsInputObservation {
    public static final long DURATION_MS=15000;
    public final Lucas5AsStatusSample.Input input;
    private final long started;
    private long low,high,missing,changes;
    private Double previous;
    public Lucas5AsInputObservation(Lucas5AsStatusSample.Input input,long now){
        this.input=java.util.Objects.requireNonNull(input);this.started=now;
    }
    public boolean expired(long now){return now-started>=DURATION_MS;}
    public void observe(Lucas5AsStatusSample sample,long now){
        if(now<started||expired(now))return;
        Double level=sample.values().get(input.key);
        if(level==null){missing++;previous=null;return;}
        if(level==0)low++;else if(level==1)high++;else{missing++;previous=null;return;}
        if(previous!=null&&Double.compare(previous,level)!=0)changes++;
        previous=level;
    }
    public String describe(String state){
        String conclusion=low>0&&high>0?"Les deux niveaux ont été reçus":low+high==0?"Aucun niveau exploitable reçu":"Un seul niveau a été reçu";
        return input.label+" — "+state+"\nBas (0) : "+low+" ; haut (1) : "+high+" ; absents : "+missing
            +"\nTransitions entre réceptions consécutives exploitables : "+changes+"\n"+conclusion
            +". Polarité et fonctionnement mécanique non établis.";
    }
}
