package fr.ecumems.manager.core;

import java.util.Arrays;
import java.util.Locale;

/** Identification EE as in RC5/EC5 desktop decodeIdentification and TestBook. */
public final class Rc5Identification {
    public final int variant, payloadLength;
    public final Integer configuration, circuitMask;
    public final String barcode;
    private final byte[] payload,packet;
    private Rc5Identification(byte[] p){
        packet=p.clone();payload=Arrays.copyOfRange(p,2,p.length-1);
        payloadLength=payload.length;variant=Rc5Diagnostic.variant(p);
        configuration=payload.length>=9?Hex.u(payload[8]):null;
        circuitMask=configuration==null?null:configuration>=0xe0?configuration&31:configuration==1?0x19:31;
        if(payload.length>=13){
            StringBuilder b=new StringBuilder(8);
            for(int i=9;i<13;i++)b.append(String.format(Locale.ROOT,"%02X",Hex.u(payload[i])));
            barcode=b.toString();
        }else barcode=null;
    }
    public static Rc5Identification decode(byte[] p){
        if(!Rc5Diagnostic.reply(p,0xee))throw new IllegalArgumentException("Invalid RC5 ID");
        return new Rc5Identification(p);
    }
    public String type(){return variant==1?"EC5":variant==2?"RC5":"Non déterminé";}
    public String payloadHex(){return Hex.of(payload);}
    public String packetHex(){return Hex.of(packet);}
    public String describe(){
        StringBuilder b=new StringBuilder();
        if(payloadLength<15)b.append("Identification partielle : ").append(payloadLength).append("/15 octets\n");
        b.append("Type : ").append(type());
        b.append("\nCode-barres : ").append(barcode==null?"Non disponible":barcode);
        b.append("\nConfiguration déclarée : ").append(configuration==null?"Non disponible":Rc5Diagnostic.configuration(configuration));
        if(configuration!=null)b.append(" (").append(String.format(Locale.ROOT,"%02X",configuration)).append(')');
        return b.append("\nIdentification : ").append(payloadHex()).append("\nRéponse EE : ").append(packetHex()).toString();
    }
}
