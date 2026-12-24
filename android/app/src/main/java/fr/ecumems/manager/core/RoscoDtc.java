package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** Shared and documentary ROSCO masks; a firmware-specific meaning requires
 * actual D1 evidence, but an unknown name never blocks the shared decoder.
 * Sources: mems16na_decoder.h, mems16na_session_evidence.h, memsextendeddtc.h.
 */
public final class RoscoDtc {
    private RoscoDtc(){}
    public static final class Group {
        public final boolean missing,verified,notUsed;
        public final int faultBits,stateBits,unknownBits;
        public final List<String> faults,states;
        private Group(boolean missing,boolean verified,boolean notUsed,int faultBits,int stateBits,int unknownBits,List<String> faults,List<String> states){
            this.missing=missing;this.verified=verified;this.notUsed=notUsed;
            this.faultBits=faultBits;this.stateBits=stateBits;this.unknownBits=unknownBits;
            this.faults=Collections.unmodifiableList(faults);this.states=Collections.unmodifiableList(states);
        }
        public String description(){
            if(missing)return "Non reçu";
            if(notUsed)return "Non utilisé (profil documenté)";
            List<String> parts=new ArrayList<>(faults);
            if(faultBits==0)parts.add(verified?"Aucun bit de défaut signalé":"Aucun défaut identifié");
            parts.addAll(states);
            if(unknownBits!=0)parts.add("Indicateurs non interprétés");
            if(!verified)parts.add("Interprétation partielle");
            return TextJoin.join(" · ",parts);
        }
    }
    private static boolean in(String name,String... names){
        if(name==null)return false;
        for(String s:names)if(s.equals(name))return true;
        return false;
    }
    private static boolean equivalent(String f){return in(f,"KBHBG009","KBHBV002");}
    private static boolean turbo(String f){return in(f,"TCF7X005","TCF8X005","TFF8X000","TFFSX000");}
    private static boolean short13(String f){return in(f,"ABEMR002","KBE6R003","MGE7R002");}
    private static boolean fan(String f){return in(f,"REGI1224","KLH3G015","KLH3G018","KLHCG002","REGI1360","REGI1365","REGI1374","REGI1384","KLH3G020");}
    private static boolean hdc(String f){return in(f,"REGI1297","REGI1330","REGI1341","KLH4G020","KLQ4G007");}
    private static boolean cruise(String f){return in(f,"TAHHG013","TAHHG019","TAHHV006");}
    private static boolean sync(String f){return equivalent(f)||in(f,"REGI1224","REGI1360","TAHHG019","TFHSG014");}
    private static boolean da(String f){return in(f,"KLH3G015","TAH7G018","REGI1224","TFHSG014");}
    private static boolean pressure(String f){return in(f,"KBHBG009","KBHBG010","KBHBV002","KFHBG009","KLH3G015","REGI1224","REGI1360","REGI1417","TAH7G018","TAHHG019","TFHSG014");}
    private static void add(List<String> labels,int mask,int bit,String name){if((mask&bit)!=0)labels.add(name);}
    private static Group empty(boolean missing,boolean unused,int r){
        return new Group(missing,false,unused,0,0,r,new ArrayList<>(),new ArrayList<>());
    }
    public static Group decode(int group,Integer raw){return decode(group,raw,null,"");}
    public static Group decode(int group,Integer raw,RoscoProfile profile,String firmware){
        if(group<0||group>5)throw new IllegalArgumentException("DTC group");
        if(raw==null)return empty(true,false,0);
        if(raw<0||raw>255)throw new IllegalArgumentException("DTC byte");
        int r=raw,mask=0,stateMask=0,possible=0;
        boolean complete=false;
        List<String> faults=new ArrayList<>(),states=new ArrayList<>();
        if(group<=1||profile!=null){
            if(group==0){
                mask=profile==null?(pressure(firmware)?7:3):profile.dtc0Mask;
                add(faults,r&mask,1,"Circuit sonde liquide de refroidissement");
                add(faults,r&mask,2,"Circuit sonde température d’air");
                add(faults,r&mask,4,"Défaut conduit de pression");
                if(profile!=null&&profile.fuelTemperature)add(faults,r&mask,0x20,"Circuit sonde température carburant");
            }else if(group==1){
                mask=profile==null?0xA2:0xBE;
                add(faults,r&mask,2,"Circuit pompe à carburant");
                if(profile!=null){
                    add(faults,r&mask,4,profile.dtc1Bit04);add(faults,r&mask,8,profile.dtc1Bit08);
                    add(faults,r&mask,0x10,"Circuit purge canister");
                }
                add(faults,r&mask,0x20,"Circuit capteur MAP");
                add(faults,r&mask,0x80,"Circuit potentiomètre papillon");
            }else if(group==2){
                mask=0x14;stateMask=0x40;
                add(faults,r&mask,4,profile.dtc2Bit04);add(faults,r&mask,0x10,"Défaut synchronisation moteur");
                add(states,r&stateMask,0x40,"État contact papillon");
            }else return empty(false,r==255,r==255?0:r);
            int unknown=r&~(mask|stateMask);
            return new Group(false,unknown==0,false,r&mask,r&stateMask,unknown,faults,states);
        }
        if((group==4&&equivalent(firmware))||
           (group>=3&&group<=5&&in(firmware,"TBP7F015"))||
           (group==3&&in(firmware,"SELFG007"))||(group==5&&turbo(firmware))){
            boolean unused=group==4&&equivalent(firmware)?r==0:r==255;
            return empty(false,unused,unused?0:r);
        }
        if(group>=3&&short13(firmware))return empty(false,false,r);
        if(r==0)return new Group(false,true,false,0,0,0,faults,states);
        if(group==2&&equivalent(firmware)){mask=0xB4;possible=0xF4;}
        if(group==2&&short13(firmware)){mask=3;possible=3;}
        if(group==3&&sync(firmware)){mask=1;stateMask=4;possible=5;complete=true;}
        if(group==3&&turbo(firmware)){possible=3;}
        if(group==4&&turbo(firmware)){mask=3;possible=3;complete=true;}
        if(group==4&&da(firmware)){possible=0x40;}
        if(group==5&&equivalent(firmware)){mask=6;possible=6;complete=true;}
        if(group==5&&fan(firmware)){mask=0x18;possible=0x1E;if(in(firmware,"REGI1224")){mask|=6;complete=true;}}
        if(group==5&&hdc(firmware)){mask=0x20;possible=0x26;}
        if(group==5&&cruise(firmware)){mask=0x40;possible=0x46;}
        if(possible==0||r==255)return empty(false,false,r);
        int confirmed=r&mask,state=r&stateMask,unknown=r&~(mask|stateMask);
        if(group==2&&equivalent(firmware)){
            add(faults,confirmed,4,"Défaut chauffage sonde lambda");
            add(faults,confirmed,0x10,"Défaut synchronisation moteur");
            add(faults,confirmed,0x20,"Défaut sortie BD (ventilateur, attribution à confirmer)");
            add(faults,confirmed,0x80,"Défaut sortie AD (ventilateur, attribution à confirmer)");
        }
        if(group==2&&short13(firmware)){
            add(faults,confirmed,1,"Défaut tension d’alimentation du potentiomètre papillon");
            add(faults,confirmed,2,"Entrée analogique hors plage");
        }
        if(group==3&&sync(firmware)){
            add(faults,confirmed,1,"Défaut synchronisation moteur");
            add(states,state,4,"Détection récente de dents du vilebrequin (état)");
        }
        if(group==3&&turbo(firmware))add(states,unknown,2,"Indicateur synchronisation arbre à cames (attribution à confirmer)");
        if(group==4&&turbo(firmware)){
            add(faults,confirmed,1,"Défaut circuit interne 34h");
            add(faults,confirmed,2,"Défaut circuit interne 29h");
        }
        if(group==4&&da(firmware))add(states,unknown,0x40,"Indicateur circuit DA (organe non confirmé)");
        if(group==5){
            add(faults,confirmed,2,"Défaut voie électrique d’injection AA");
            add(faults,confirmed,4,"Défaut voie électrique d’injection AB");
            add(faults,confirmed,8,"Défaut circuit témoin température compartiment moteur");
            add(faults,confirmed,0x10,"Défaut commande ventilateur compartiment moteur");
            add(faults,confirmed,0x20,"Défaut circuit signal moteur vers HDC");
            add(faults,confirmed,0x40,"Défaut circuit commande régulateur de vitesse");
        }
        return new Group(false,complete&&(r&~possible)==0&&unknown==0,false,confirmed,state,unknown,faults,states);
    }
}
