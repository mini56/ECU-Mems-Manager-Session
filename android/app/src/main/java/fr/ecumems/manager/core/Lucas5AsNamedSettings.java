package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.Arrays;
import java.util.Objects;

/** Explicit, named 5AS settings only. No raw image, key data, firmware or security-state editor. */
public final class Lucas5AsNamedSettings {
    public final boolean flashHazards,lowBatteryLed,lowBatteryDoublePress,bonnetGroundedWhenOpen;
    public final int disarmedPattern,armedPattern;
    public Lucas5AsNamedSettings(boolean hazards,boolean led,boolean doublePress,boolean bonnet,int disarmed,int armed){
        if(disarmed<0||disarmed>255||armed<0||armed>255)throw new IllegalArgumentException("Motif LED hors plage");
        flashHazards=hazards;lowBatteryLed=led;lowBatteryDoublePress=doublePress;bonnetGroundedWhenOpen=bonnet;
        disarmedPattern=disarmed;armedPattern=armed;
    }
    public boolean same(Lucas5AsNamedSettings other){
        return other!=null&&flashHazards==other.flashHazards&&lowBatteryLed==other.lowBatteryLed&&lowBatteryDoublePress==other.lowBatteryDoublePress
            &&bonnetGroundedWhenOpen==other.bonnetGroundedWhenOpen&&disarmedPattern==other.disarmedPattern&&armedPattern==other.armedPattern;
    }
    public String snapshot(){
        return "{\"format\":\"lucas5as-named-settings\",\"schema\":1,\"settings\":{"
            +"\"flashHazardsOnAlarm\":"+flashHazards+",\"lowBatteryLedOnUnlock\":"+lowBatteryLed
            +",\"lowBatteryDoublePressOnUnlock\":"+lowBatteryDoublePress+",\"bonnetGroundedWhenOpen\":"+bonnetGroundedWhenOpen
            +",\"ledPatternDisarmed\":"+disarmedPattern+",\"ledPatternArmed\":"+armedPattern+"}}\n";
    }
    private static String yes(boolean value){return value?"Oui":"Non";}
    private static void diff(StringBuilder text,String label,Object before,Object after){
        if(!before.equals(after))text.append(label).append(" : ").append(before).append(" → ").append(after).append('\n');
    }
    public String differencesTo(Lucas5AsNamedSettings target){
        Objects.requireNonNull(target);StringBuilder text=new StringBuilder();
        diff(text,"Clignotants sur alarme",yes(flashHazards),yes(target.flashHazards));
        diff(text,"LED pile faible",yes(lowBatteryLed),yes(target.lowBatteryLed));
        diff(text,"Double appui pile faible",yes(lowBatteryDoublePress),yes(target.lowBatteryDoublePress));
        diff(text,"Capot à la masse quand ouvert",yes(bonnetGroundedWhenOpen),yes(target.bonnetGroundedWhenOpen));
        diff(text,"Motif LED (mode désarmé)",disarmedPattern,target.disarmedPattern);
        diff(text,"Motif LED (mode armé)",armedPattern,target.armedPattern);
        return text.length()==0?"Aucune différence":text.toString().trim();
    }
    private static final Lucas5AsConfiguration.Field[] FIELDS={
        Lucas5AsConfiguration.Field.ALARM_INDICATORS,Lucas5AsConfiguration.Field.LOW_BATTERY,
        Lucas5AsConfiguration.Field.BONNET,Lucas5AsConfiguration.Field.LED_DISARMED,Lucas5AsConfiguration.Field.LED_ARMED
    };
    interface Writer {void write(Lucas5AsConfiguration.Field field,int value)throws IOException;}
    public enum State { UNAVAILABLE, ORIGINAL_MISMATCH, UNCHANGED, UNVERIFIED, VERIFIED }
    public static final class Result {
        public final State state;public final boolean writeAttempted;
        Result(State state,boolean writeAttempted){this.state=state;this.writeAttempted=writeAttempted;}
        public boolean confirmed(){return state==State.VERIFIED||state==State.UNCHANGED;}
        public String describe(){
            switch(state){
                case VERIFIED:return "Réglages nommés vérifiés par double relecture finale.";
                case UNCHANGED:return "Référence et cible identiques ; aucune écriture.";
                case ORIGINAL_MISMATCH:return "La référence ne correspond plus au boîtier ; aucune écriture.";
                case UNAVAILABLE:return "Vérification préalable incomplète ; aucune écriture.";
                default:return "Écriture tentée, résultat non vérifié ou partiel ; ne pas répéter automatiquement. Relire la configuration.";
            }
        }
    }
    private static int checked(Lucas5AsConfiguration.Reader reader,Lucas5AsConfiguration.Field field)throws IOException{
        int value=reader.read(field);if(value<0||value>255)throw new IOException("Champ invalide");return value;
    }
    private static int[] doubleRead(Lucas5AsConfiguration.Reader reader)throws IOException{
        int[] first=new int[FIELDS.length];
        for(int i=0;i<FIELDS.length;i++)first[i]=checked(reader,FIELDS[i]);
        for(int i=0;i<FIELDS.length;i++)if(first[i]!=checked(reader,FIELDS[i]))throw new IOException("Double lecture divergente");
        return first;
    }
    private static Lucas5AsNamedSettings decode(int[] raw){
        return new Lucas5AsNamedSettings((raw[0]&2)==0,(raw[1]&4)!=0,(raw[1]&8)!=0,(raw[2]&1)!=0,raw[3],raw[4]);
    }
    private int[] preserveUnrelated(int[] original){
        return new int[]{(original[0]&0xfd)|(flashHazards?0:2),(original[1]&0xf3)|(lowBatteryLed?4:0)|(lowBatteryDoublePress?8:0),
            (original[2]&0xfe)|(bonnetGroundedWhenOpen?1:0),disarmedPattern,armedPattern};
    }
    /** The caller supplies only the verified original and explicitly confirmed target.
     * Abort on the first failure; never retry a write or restore blindly. */
    static Result apply(Lucas5AsNamedSettings expected,Lucas5AsNamedSettings target,Lucas5AsConfiguration.Reader reader,Writer writer){
        if(expected==null||target==null||reader==null||writer==null)return new Result(State.UNAVAILABLE,false);
        boolean attempted=false;
        try{
            int[] original=doubleRead(reader);
            if(!expected.same(decode(original)))return new Result(State.ORIGINAL_MISMATCH,false);
            int[] desired=target.preserveUnrelated(original);
            if(Arrays.equals(original,desired))return new Result(State.UNCHANGED,false);
            for(int i=0;i<FIELDS.length;i++){
                if(original[i]==desired[i])continue;
                int a=checked(reader,FIELDS[i]),b=checked(reader,FIELDS[i]);
                if(a!=original[i]||b!=original[i])return new Result(attempted?State.UNVERIFIED:State.UNAVAILABLE,attempted);
                attempted=true;writer.write(FIELDS[i],desired[i]);
                a=checked(reader,FIELDS[i]);b=checked(reader,FIELDS[i]);
                if(a!=desired[i]||b!=desired[i])return new Result(State.UNVERIFIED,true);
            }
            return new Result(Arrays.equals(desired,doubleRead(reader))?State.VERIFIED:State.UNVERIFIED,true);
        }catch(IOException e){return new Result(attempted?State.UNVERIFIED:State.UNAVAILABLE,attempted);}
    }
}
