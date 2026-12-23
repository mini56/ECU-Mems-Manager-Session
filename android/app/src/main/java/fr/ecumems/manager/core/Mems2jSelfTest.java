package fr.ecumems.manager.core;
import java.util.ArrayList;
import java.util.Map;

/** 73 C8 is a stored result, not a proof of a just-executed full self-test.
 * Startup observations come from a single qualified RAM window. */
final class Mems2jSelfTest {
    private Mems2jSelfTest(){}
    static final String RAM="ecu_self_test_ram_positive_flag",GUARD="ecu_self_test_read_guard";
    static String code(int raw){
        switch(raw){case 0:return "TESTPASSED";case 1:return "ROMFAULT";case 4:return "ADCFAULT";case 5:return "BOTHFAULTS";default:return raw<0||raw>255?"NON_RECU":"DISPFAULT";}
    }
    static boolean known(int raw){return raw==0||raw==1||raw==4||raw==5;}
    static Mems2jRamMeasurements.Window window(String rom){
        for(Mems2jRamMeasurements.Window w:Mems2jRamMeasurements.windows(rom,Mems2jMeasurements.Group.RAM_STRATEGIES)){
            ArrayList<Mems2jRamMeasurements.Field> selected=new ArrayList<>();
            for(Mems2jRamMeasurements.Field f:w.fields)if(RAM.equals(f.key)||GUARD.equals(f.key))selected.add(f);
            if(selected.size()==2)return new Mems2jRamMeasurements.Window(w.address,w.count,selected.toArray(new Mems2jRamMeasurements.Field[0]));
        }
        return null;
    }
    static final class Snapshot{
        final String rom;final long sequence,at;final int ram,guard;
        Snapshot(String rom,long sequence,long at,int ram,int guard){this.rom=rom;this.sequence=sequence;this.at=at;this.ram=ram;this.guard=guard;}
        boolean fresh(String current,long now){return rom.equals(current)&&sequence>0&&at>=0&&now>=at&&now-at<=3000;}
        String text(){return "RAM "+ram+" / garde C8 "+guard;}
    }
    static Snapshot snapshot(String rom,long sequence,long at,Map<String,Double> values){
        if(rom==null||rom.isEmpty()||sequence<=0||at<0||values==null)return null;
        Double ram=values.get(RAM),guard=values.get(GUARD);
        if(ram==null||guard==null||ram!=0.0&&ram!=1.0||guard!=0.0&&guard!=1.0)return null;
        return new Snapshot(rom,sequence,at,ram.intValue(),guard.intValue());
    }
    static String compare(Snapshot before,Snapshot after){
        if(before==null||after==null||!before.rom.equals(after.rom)||after.sequence<=before.sequence||after.at<before.at)return "comparaison indisponible";
        return before.ram==after.ram&&before.guard==after.guard?"indicateurs inchangés":"variation observée";
    }
    static String describe(Snapshot before,Snapshot after){
        return "Indicateurs de démarrage avant : "+(before==null?"non disponibles":before.text())+" ; après : "+(after==null?"non disponibles":after.text())+" ; "+compare(before,after)+". Aucun nouvel autotest RAM/ADC démontré.";
    }
}
