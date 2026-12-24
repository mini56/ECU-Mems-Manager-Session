package fr.ecumems.manager.core;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
/** MEMS 3 TestBook DAVP0078 ECUS_READVIN, response layout 5A 87. */
public final class Mems3Identity {
    private Mems3Identity(){}
    public static String vin(byte[] p){
        if(p==null||p.length!=16||!KwpCodec.prefix(p,Hex.bytes(0x5a,0x87)))return null;
        for(int i=2;i<13;i++){int b=Hex.u(p[i]);if(!(b>='0'&&b<='9'||b>='A'&&b<='Z'))return null;}
        return new String(p,2,11,StandardCharsets.US_ASCII)+String.format(Locale.ROOT,"%02X%02X%02X",Hex.u(p[13]),Hex.u(p[14]),Hex.u(p[15]));
    }
    public static String description(byte[] p){
        String result=vin(p);
        if(result!=null)return "VIN reçu : "+result+" (valeur ECU, non vérifiée sur véhicule)";
        if(p==null)return "VIN : réponse absente ; dialogue normal conservé";
        return (KwpCodec.prefix(p,Hex.bytes(0x5a,0x87))?"VIN : format non interprété":"VIN : lecture refusée/non reconnue")+" ; réponse "+Hex.of(p);
    }
}
