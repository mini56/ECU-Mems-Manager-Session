package fr.ecumems.manager.core;

import java.util.Arrays;
import java.util.Locale;
import java.util.Map;

/** Four-slot passive monitor from lucas5asplipmonitor.h.
 * Counts only changes between consecutive available normal 83 responses.
 * Does not infer button presses, paired fobs or security state.
 */
public final class Lucas5AsPlipMonitor {
    public enum Command { START, RESET, STOP }
    private final Integer[] raw=new Integer[4];
    private final int[] changes=new int[4];
    private int lastChanged=-1;
    public void reset(){Arrays.fill(raw,null);Arrays.fill(changes,0);lastChanged=-1;}
    public void observe(Lucas5AsStatusSample sample){
        Map<String,Double> values=sample.values();
        for(int i=0;i<4;i++){
            Double value=values.get(Lucas5AsStatusSample.plipKey(i+1));
            if(value==null||value<0||value>255||value!=Math.rint(value)){raw[i]=null;continue;}
            int next=value.intValue();
            if(raw[i]!=null&&raw[i]!=next){
                if(changes[i]<999999)changes[i]++;
                lastChanged=i+1;
            }
            raw[i]=next;
        }
    }
    public Integer raw(int slot){return raw[slot-1];}
    public int changes(int slot){return changes[slot-1];}
    public int lastChanged(){return lastChanged;}
    public String describe(String state){
        StringBuilder b=new StringBuilder("PLIP — ").append(state);
        for(int i=0;i<4;i++)b.append("\nPLIP ").append(i+1).append(" : ")
                .append(raw[i]==null?"--":String.format(Locale.ROOT,"0x%02X",raw[i])).append(" ; variations : ").append(changes[i]);
        b.append(lastChanged<0?"\nAucune variation observée.":"\nDernier emplacement ayant varié : PLIP "+lastChanged);
        return b.append("\nUne variation peut survenir sans appui ; elle ne prouve pas une association.").toString();
    }
}
