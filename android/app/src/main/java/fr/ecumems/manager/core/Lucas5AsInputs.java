package fr.ecumems.manager.core;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
/** Descriptor-derived 5AS inputs of the same ordinary 83 frame.
 * Electrical level only: no open/closed, armed/disarmed or mechanical inference. */
public final class Lucas5AsInputs {
    private Lucas5AsInputs(){}
    public static Map<String,Boolean> decode(byte[] p){
        if(p==null||p.length<2||p.length>255||Hex.u(p[0])!=p.length)return Collections.emptyMap();
        LinkedHashMap<String,Boolean> out=new LinkedHashMap<>();
        for(Lucas5AsStatusSample.Input input:Lucas5AsStatusSample.Input.values())if(input.offset<p.length)out.put(input.label,(Hex.u(p[input.offset])&(1<<input.bit))!=0);
        return Collections.unmodifiableMap(out);
    }
    public static String describe(byte[] p){
        Map<String,Boolean> levels=decode(p);
        if(levels.isEmpty())return "Entrées complémentaires : non reçues";
        StringBuilder b=new StringBuilder("Entrées complémentaires 83 (niveaux électriques, polarités physiques non qualifiées) :\n");
        for(Lucas5AsStatusSample.Input input:Lucas5AsStatusSample.Input.values()){Boolean state=levels.get(input.label);b.append(input.label).append(" : ").append(state==null?"—":state?"haut":"bas").append('\n');}
        return b.toString().trim();
    }
}
