package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;

/** LASTPOST, external operator evidence only; no ECU requests or inferred
 * pinout, no global component verdict. Numeric limits from TestBook. */
public final class Mems2jExternalChecks {
    private Mems2jExternalChecks(){}
    public static final String[] LABELS={"Fusibles","Alimentations batterie","Continuité masses et faisceau","Isolation des lignes vers masse"};
    public static final String[] STATUS={"Non vérifié","Conforme selon contrôle externe","Anomalie constatée","Minimum réellement mesuré"};
    public enum State{UNCHECKED,PASS,FAULT}
    public static final class Entry {
        public final State state;public final Double minimum;
        Entry(State state,Double minimum){this.state=state;this.minimum=minimum;}
    }
    public static Entry entry(int index,int selected,String measured){
        if(index<0||index>=4||selected<0||selected>3)throw new IllegalArgumentException("Étape inconnue");
        if(selected==0)return new Entry(State.UNCHECKED,null);
        if(selected==1)return new Entry(State.PASS,null);
        if(selected==2)return new Entry(State.FAULT,null);
        if(index!=1&&index!=3)throw new IllegalArgumentException("Aucune référence numérique pour cette étape");
        double value;
        try{value=Double.parseDouble(measured==null?"":measured.trim().replace(',','.'));}catch(NumberFormatException e){throw new IllegalArgumentException("Saisir une mesure numérique réelle");}
        if(!Double.isFinite(value)||index==1&&(value< -1000||value>1000)||index==3&&(value<0||value>1e9))throw new IllegalArgumentException("Valeur hors plage numérique");
        return new Entry(value>=(index==1?11.7:10.0)?State.PASS:State.FAULT,value);
    }
    public static final class Report {
        public final String circuit;
        private final Entry[] entries;
        public Report(String circuit,Entry[] entries){
            if(circuit==null||circuit.trim().isEmpty()||entries==null||entries.length!=4)throw new IllegalArgumentException("Rapport incomplet");
            for(Entry e:entries)if(e==null)throw new IllegalArgumentException("État d’étape absent");
            this.circuit=circuit;this.entries=entries.clone();
        }
        public String description(){
            List<String> lines=new ArrayList<>();int checked=0;
            for(int i=0;i<entries.length;i++){
                Entry e=entries[i];if(e.state!=State.UNCHECKED)checked++;
                lines.add(LABELS[i]+" : "+(e.minimum==null?"":e.minimum+(i==1?" V (minimum 11,7 V)":" kΩ (minimum 10 kΩ)")+" · ")+
                    STATUS[e.state==State.UNCHECKED?0:e.state==State.PASS?1:2]);
            }
            return "Circuit "+circuit+" · "+checked+"/4 contrôles renseignés hors « non vérifié »\n"+TextJoin.join("\n",lines)+
                "\nRelevés externes déclarés ; aucune mesure ECU, aucune conclusion globale sur le composant.";
        }
    }
}
