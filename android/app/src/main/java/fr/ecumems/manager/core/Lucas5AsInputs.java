package fr.ecumems.manager.core;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;
/** Descriptor-derived 5AS inputs of the same ordinary 83 frame.
 * Electrical level only: no open/closed, armed/disarmed or mechanical inference. */
public final class Lucas5AsInputs {
    private Lucas5AsInputs(){}
    private static final String[] NAMES={"Contact allumage","Barillet serrure","Porte conducteur","Porte passager","Verrou conducteur levé","Verrou conducteur baissé","Verrou passager levé","Capot","Coffre","Contact inertie","Capteur volumétrique"};
    private static final int[] OFFSETS={14,14,14,14,15,15,15,15,14,14,15};
    private static final int[] BITS={0,1,3,7,1,3,5,0,5,6,7};
    public static Map<String,Boolean> decode(byte[] p){
        if(p==null||p.length<2||p.length>255||Hex.u(p[0])!=p.length)return Collections.emptyMap();
        LinkedHashMap<String,Boolean> out=new LinkedHashMap<>();
        for(int i=0;i<NAMES.length;i++)if(OFFSETS[i]<p.length)out.put(NAMES[i],(Hex.u(p[OFFSETS[i]])&(1<<BITS[i]))!=0);
        return Collections.unmodifiableMap(out);
    }
    public static String describe(byte[] p){
        Map<String,Boolean> levels=decode(p);
        if(levels.isEmpty())return "Entrées complémentaires : non reçues";
        StringBuilder b=new StringBuilder("Entrées complémentaires 83 (niveaux électriques, polarités physiques non qualifiées) :\n");
        for(String name:NAMES){Boolean state=levels.get(name);b.append(name).append(" : ").append(state==null?"—":state?"haut":"bas").append('\n');}
        return b.toString().trim();
    }
}
