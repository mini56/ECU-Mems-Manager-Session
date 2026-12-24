package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
/** DDBR5202 absolute C6 target. Normal diagnostic session only.
 * One explicit read -> write -> read; no retry or EEPROM assertion. */
public final class Mems2jIdleCorrection {
    private Mems2jIdleCorrection(){}
    public static final String[] GEARBOX={"Boîte manuelle (0 à 200 tr/min)","Boîte automatique (0 à 50 tr/min)"};
    public static boolean valid(int gearbox,int rpm){return (gearbox==0||gearbox==1)&&rpm>=0&&rpm<=(gearbox==1?50:200)&&rpm%25==0;}
    public static String[] options(int gearbox){
        if(!valid(gearbox,0))return new String[0];
        String[] result=new String[gearbox==1?3:9];for(int i=0;i<result.length;i++)result[i]=(i*25)+" tr/min"+(i==0?" — remise à zéro":"");return result;
    }
    static void run(Mems2jWorkshop.Result r,Mems2jFaultClear.Exchange tx,BooleanSupplier stop)throws IOException{
        int target=r.request.channel;byte[] read=Hex.bytes(0x21,0x3a),prefix=Hex.bytes(0x61,0x3a);
        if(!valid(r.request.topology,target)||stop.getAsBoolean())return;
        byte[] before=tx.request(read,prefix,400,false);
        if(!Mems2jLearnedSettings.full(before)){r.failed=before==null;r.detail="Relecture initiale 61/3A non qualifiée ; aucune écriture";return;}
        int previous=(short)KwpCodec.word(before,4);
        r.detail="Avant : "+previous+" tr/min · cible absolue "+target+" tr/min";
        if(stop.getAsBoolean())return;
        r.attempted=true;byte[] expected=Hex.bytes(0x71,0xc6);
        r.ack=tx.request(Hex.bytes(0x31,0xc6,(target>>>8)&255,target&255),expected,1000,false);
        r.acknowledged=Arrays.equals(r.ack,expected);r.refused=Mems2jLearnedSettings.refused(r.ack,0x31);
        if(!r.acknowledged){r.detail+=r.refused?" · Refus ECU":" · Acquittement non confirmé ; aucune répétition";return;}
        if(stop.getAsBoolean()){r.interrupted=true;return;}
        byte[] after=tx.request(read,prefix,400,false);
        if(!Mems2jLearnedSettings.full(after)||after.length!=before.length){r.failed=true;r.detail+=" · Relecture non qualifiée ; ne pas répéter";return;}
        int current=(short)KwpCodec.word(after,4);r.settingReadback=current==target&&!stop.getAsBoolean();
        r.detail+=" · Après : "+current+" tr/min · "+(r.settingReadback?"Correction confirmée par relecture":"Correction non confirmée ; aucune répétition")+" · Persistance non volatile non vérifiée.";
    }
}
