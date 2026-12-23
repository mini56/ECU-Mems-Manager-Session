package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Shared 1.x ordinary masks, without assuming a firmware-specific profile.
 * Source: mems16na_decoder.h (ordinaryFaultMask / circuit / decodeDtcByte).
 */
public final class RoscoDtc {
    private RoscoDtc(){}
    public static final class Group {
        public final boolean missing,verified;
        public final int faultBits,unknownBits;
        public final List<String> faults;
        private Group(boolean missing,boolean verified,int faultBits,int unknownBits,List<String> faults){
            this.missing=missing;this.verified=verified;this.faultBits=faultBits;
            this.unknownBits=unknownBits;this.faults=Collections.unmodifiableList(faults);
        }
        public String description(){
            if(missing)return "Non reçu";
            List<String> parts=new ArrayList<>(faults);
            if(faultBits==0)parts.add(verified?"Aucun défaut commun signalé":"Aucun défaut identifié");
            if(unknownBits!=0)parts.add("Indicateurs non interprétés");
            if(!verified)parts.add("Interprétation partielle");
            return String.join(" · ",parts);
        }
    }
    public static Group decode(int group,Integer raw){
        if(group<0||group>5)throw new IllegalArgumentException("DTC group");
        List<String> faults=new ArrayList<>();
        if(raw==null)return new Group(true,false,0,0,faults);
        if(raw<0||raw>255)throw new IllegalArgumentException("DTC byte");
        int mask=group==0?0x03:group==1?0xA2:0;
        int confirmed=raw&mask,unknown=raw&~mask;
        if(group==0){
            if((confirmed&1)!=0)faults.add("Circuit sonde liquide de refroidissement");
            if((confirmed&2)!=0)faults.add("Circuit sonde température d’air");
        }else if(group==1){
            if((confirmed&2)!=0)faults.add("Circuit pompe à carburant");
            if((confirmed&0x20)!=0)faults.add("Circuit capteur MAP");
            if((confirmed&0x80)!=0)faults.add("Circuit potentiomètre papillon");
        }
        return new Group(false,group<2&&unknown==0,confirmed,unknown,faults);
    }
}
