package fr.ecumems.manager.core;

import java.io.IOException;
import java.util.Objects;

/** Named diagnostic settings only; mirrors Lucas5AsConfiguration on PC. */
public final class Lucas5AsConfiguration {
    enum Field { ALARM_INDICATORS, LOW_BATTERY, BONNET, LED_DISARMED, LED_ARMED, REMOTE_COUNT }
    interface Reader { int read(Field field)throws IOException; }
    private static final Field[] SETTINGS={Field.ALARM_INDICATORS,Field.LOW_BATTERY,Field.BONNET,Field.LED_DISARMED,Field.LED_ARMED};
    public final boolean flashHazards,lowBatteryLed,lowBatteryDoublePress,bonnetGroundedWhenOpen;
    public final int disarmedPattern,armedPattern,registeredRemoteCount;
    private Lucas5AsConfiguration(int[] values,int remotes){
        flashHazards=(values[0]&2)==0;lowBatteryLed=(values[1]&4)!=0;
        lowBatteryDoublePress=(values[1]&8)!=0;bonnetGroundedWhenOpen=(values[2]&1)!=0;
        disarmedPattern=values[3];armedPattern=values[4];registeredRemoteCount=remotes;
    }
    private static int octet(Reader reader,Field field)throws IOException{
        int value=reader.read(field);if(value<0||value>255)throw new IOException("Réponse configuration 5AS invalide");return value;
    }
    static Lucas5AsConfiguration readVerified(Reader reader)throws IOException{
        Objects.requireNonNull(reader);
        int[] first=new int[SETTINGS.length];
        for(int i=0;i<SETTINGS.length;i++)first[i]=octet(reader,SETTINGS[i]);
        for(int i=0;i<SETTINGS.length;i++)if(first[i]!=octet(reader,SETTINGS[i]))
            throw new IOException("Les deux lectures de configuration 5AS divergent");
        int a=octet(reader,Field.REMOTE_COUNT),b=octet(reader,Field.REMOTE_COUNT);
        return new Lucas5AsConfiguration(first,a==b&&a>=1&&a<=4?a:-1);
    }
    public static final class LedTiming{
        public final int onMs,offMs,pulses;
        LedTiming(int on,int transitions){onMs=on*8;offMs=1024-onMs;pulses=transitions/2;}
        public String describe(){return onMs+" ms allumée / "+offMs+" ms éteinte ; "+pulses+" impulsion(s) par cycle de 1024 ms";}
    }
    private static boolean ledOn(int mask,int tick){return (tick&(mask&127))==0?(mask&128)!=0:(mask&128)==0;}
    public static LedTiming ledTiming(int mask){
        if(mask<0||mask>255)throw new IllegalArgumentException("Motif LED");
        boolean previous=ledOn(mask,127);int on=0,transitions=0;
        for(int i=0;i<128;i++){boolean current=ledOn(mask,i);if(current)on++;if(current!=previous)transitions++;previous=current;}
        return new LedTiming(on,transitions);
    }
    private static String yes(boolean value){return value?"Oui":"Non";}
    public String describe(){
        return "Configuration 5AS — double lecture concordante\n"
            +"Clignotants sur alarme : "+yes(flashHazards)+"\n"
            +"LED pile faible au déverrouillage : "+yes(lowBatteryLed)+"\n"
            +"Double appui pile faible au déverrouillage : "+yes(lowBatteryDoublePress)+"\n"
            +"Capot configuré à la masse quand ouvert : "+yes(bonnetGroundedWhenOpen)+"\n"
            +"LED mode désarmé : "+ledTiming(disarmedPattern).describe()+"\n"
            +"LED mode armé : "+ledTiming(armedPattern).describe()+"\n"
            +"Nombre de télécommandes enregistrées : "+(registeredRemoteCount<0?"Non confirmé":registeredRemoteCount)
            +"\nValeurs stockées ; ne prouvent pas le fonctionnement physique.";
    }
}
