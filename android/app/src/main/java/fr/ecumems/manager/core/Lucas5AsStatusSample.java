package fr.ecumems.manager.core;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/** One actual ordinary 83 response; numeric journal values use stable names and omit absent fields. */
public final class Lucas5AsStatusSample {
    public final long receivedAtMs;
    private final String description;
    private final Map<String,Double> values;
    public enum Input {
        IGNITION("5as_ignition_input","Contact allumage",14,0),
        LOCK_BARREL("5as_lock_barrel_input","Barillet serrure",14,1),
        DRIVER_DOOR("5as_driver_door_input","Porte conducteur",14,3),
        PASSENGER_DOOR("5as_passenger_door_input","Porte passager",14,7),
        DRIVER_SILL_UP("5as_driver_sill_up_input","Verrou conducteur levé",15,1),
        DRIVER_SILL_DOWN("5as_driver_sill_down_input","Verrou conducteur baissé",15,3),
        PASSENGER_SILL_UP("5as_passenger_sill_up_input","Verrou passager levé",15,5),
        BONNET("5as_bonnet_input","Capot",15,0),
        BOOT("5as_boot_input","Coffre",14,5),
        INERTIA("5as_inertia_input","Contact inertie",14,6),
        VOLUMETRIC("5as_volumetric_input","Capteur volumétrique",15,7);
        public final String key,label;final int offset,bit;
        Input(String key,String label,int offset,int bit){this.key=key;this.label=label;this.offset=offset;this.bit=bit;}
        @Override public String toString(){return label;}
    }
    public Lucas5AsStatusSample(byte[] packet,long receivedAtMs){
        if(packet==null||packet.length<2||packet.length>255||Hex.u(packet[0])!=packet.length)throw new IllegalArgumentException("Invalid 5AS status");
        this.receivedAtMs=receivedAtMs;description=Lucas5AsSession.describe(packet);
        Map<String,Double> data=new LinkedHashMap<>();
        for(Input input:Input.values())if(input.offset<packet.length)
            data.put(input.key,(Hex.u(packet[input.offset])&(1<<input.bit))!=0?1.0:0.0);
        int[] offsets={1,6,9,11};String[] keys={"5as_bonnet_legacy_bit7","5as_ignition_legacy_bit7","5as_doors_legacy_bit7","5as_possible_boot_legacy_bit7"};
        for(int i=0;i<offsets.length;i++)if(offsets[i]<packet.length)data.put(keys[i],(Hex.u(packet[offsets[i]])&128)!=0?1.0:0.0);
        for(int slot=1;slot<=4;slot++)if(15+slot<packet.length)data.put(plipKey(slot),(double)Hex.u(packet[15+slot]));
        values=Collections.unmodifiableMap(data);
    }
    public Map<String,Double> values(){return values;}
    public String describe(){return description;}
    public static String plipKey(int slot){if(slot<1||slot>4)throw new IllegalArgumentException("PLIP slot");return "5as_plip_"+slot+"_raw";}
    public static boolean isPlipKey(String key){for(int slot=1;slot<=4;slot++)if(plipKey(slot).equals(key))return true;return false;}
    public static String labelForKey(String key){
        for(int slot=1;slot<=4;slot++)if(plipKey(slot).equals(key))return "PLIP "+slot+" — octet brut";
        for(Input input:Input.values())if(input.key.equals(key))return input.label+" — niveau électrique";
        switch(key){
            case "5as_bonnet_legacy_bit7":return "Capot (bit 7 historique)";
            case "5as_ignition_legacy_bit7":return "Contact (bit 7 historique)";
            case "5as_doors_legacy_bit7":return "Portes (bit 7 historique)";
            case "5as_possible_boot_legacy_bit7":return "Coffre possible (bit 7 historique)";
            default:return key;
        }
    }
}
