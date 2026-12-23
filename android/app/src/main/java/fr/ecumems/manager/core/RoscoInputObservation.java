package fr.ecumems.manager.core;

/** DDBC5703 P/N and DDBC5702 A/C input observation.
 * Three operator-confirmed positions, each with its own new receipt window.
 * No assumed polarity, no actuator or selector command.
 */
public final class RoscoInputObservation {
    private final boolean ac;
    private final long started;
    private final int[] positions=new int[3];
    private int stages,mask;
    private boolean measuring,unstable;
    private long stageStart=-1,first=-1,last=-1;
    private RoscoSensorObservation.Range range=new RoscoSensorObservation.Range();
    private String error="";
    public RoscoInputObservation(boolean ac,long started){this.ac=ac;this.started=started;}
    static boolean stopped(RoscoSample sample){
        Integer rpm=RoscoSensorObservation.value(sample,"rpm"),signal=RoscoSensorObservation.value(sample,"crank_signal");
        return rpm!=null&&rpm==0&&(signal==null||signal==0);
    }
    private String position(int stage){return ac?(stage==1?"MARCHE":"ARRÊT"):(stage==1?"D":"P");}
    private String restore(){return ac?"Remettre la climatisation à l’arrêt.":"Revenir en P sans forcer le sélecteur.";}
    boolean canMeasure(long now){return !measuring&&stages<3&&error.isEmpty()&&now>=started&&now-started<=60000;}
    String advanceLabel(){return stages>=3?"Mesures terminées":"Mesurer : "+position(stages);}
    boolean begin(long now){
        if(!canMeasure(now))return false;
        range=new RoscoSensorObservation.Range();stageStart=now;first=last=-1;measuring=true;return true;
    }
    private boolean fail(String message){error=message;return false;}
    String error(){return error;}
    boolean add(RoscoSample sample,long time){
        if(time<=started)return true;
        if(!stopped(sample))return fail("moteur non arrêté ou régime absent");
        if(time-started>60000)return fail("durée totale maximale atteinte");
        if(!measuring||time<=stageStart||time<=last)return true;
        if(time-stageStart>15000)return fail("durée maximale de la mesure atteinte");
        if(time-(last<0?stageStart:last)>3000)return fail("rupture de fraîcheur");
        Integer raw=RoscoSensorObservation.value(sample,ac?"input_80_0C_raw":"input_80_0B_raw");
        if(raw==null||raw<0||raw>255||(ac?raw>1:(raw&(raw-1))!=0))return fail("état électrique non reçu ou non qualifié");
        if(raw!=0&&mask!=0&&raw!=mask)return fail("masque électrique différent");
        if(raw!=0)mask=raw;
        if(range.count==0)first=time;
        else if(raw!=range.first)unstable=true;
        range.add(raw);last=time;
        if(range.count>=3&&last-first>=500){
            positions[stages++]=range.last;measuring=false;
        }
        return true;
    }
    boolean done(){return stages==3&&error.isEmpty();}
    String details(){
        StringBuilder s=new StringBuilder("Étapes ");
        for(int i=0;i<3;i++){
            if(i>0)s.append(" / ");
            s.append(position(i)).append(" : ").append(i<stages?Integer.toString(positions[i]):"--");
        }
        s.append(" ; masque brut ").append(mask);
        if(unstable)s.append(" ; état instable");
        if(!done()&&error.isEmpty()){
            s.append("\n").append(measuring?"Mesure en cours : "+position(stages)+" · "+range.describe("brut"):"Placer en "+position(stages)+", puis confirmer la mesure sans changer la position.");
        }
        return s+"\n"+restore();
    }
    String result(){
        String verdict=!done()?"Observations insuffisantes":unstable||positions[0]!=positions[2]?"Signal instable ou retour différent":
            positions[0]==positions[1]?"Aucune commutation reçue":"Commutation aller-retour observée";
        return verdict+"\n"+details()+"\nPolarité et réglage constructeur non certifiés."+(ac?" Fonctionnement frigorifique et compresseur non certifiés.":"");
    }
}
