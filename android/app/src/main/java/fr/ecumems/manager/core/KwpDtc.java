package fr.ecumems.manager.core;

import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Read-only DTC interpretation ported from mems2jprotocol.h and mems3protocol.h.
 * The catalogue adds meaning; it does not decide whether a reply is accepted.
 */
public final class KwpDtc {
    private KwpDtc(){}
    private static final class Bit {
        final int index,mask;final String name;
        Bit(int index,int mask,String name){this.index=index;this.mask=mask;this.name=name;}
    }
    private static final Bit[] TABLE={
        new Bit(4,0x40,"Température extérieure : tension basse"),
        new Bit(4,0x20,"Alimentation : tension basse"),
        new Bit(4,0x10,"Température huile : tension basse"),
        new Bit(4,0x04,"Température liquide : tension basse"),
        new Bit(4,0x02,"Pression atmosphérique : tension basse"),
        new Bit(4,0x08,"Température carburant : tension basse"),
        new Bit(4,0x80,"Purge : tension basse"),
        new Bit(3,0x01,"VIS 1 : tension basse"),
        new Bit(4,0x01,"Système : tension basse"),
        new Bit(5,0x80,"Batterie : tension basse"),
        new Bit(5,0x10,"Lambda banc 1 : tension basse"),
        new Bit(5,0x08,"Cliquetis : tension basse"),
        new Bit(5,0x20,"Lambda banc 2 : tension basse"),
        new Bit(5,0x40,"Potentiomètre EGR : tension basse"),
        new Bit(5,0x04,"Papillon : tension basse"),
        new Bit(5,0x02,"Air admission : tension basse"),
        new Bit(5,0x01,"MAP : tension basse"),
        new Bit(8,0x40,"Température extérieure : tension haute"),
        new Bit(8,0x20,"Alimentation : tension haute"),
        new Bit(8,0x10,"Température huile : tension haute"),
        new Bit(8,0x04,"Température liquide : tension haute"),
        new Bit(8,0x02,"Pression atmosphérique : tension haute"),
        new Bit(8,0x08,"Température carburant : tension haute"),
        new Bit(8,0x80,"Purge : tension haute"),
        new Bit(7,0x01,"VIS 1 : tension haute"),
        new Bit(8,0x01,"Système : tension haute"),
        new Bit(9,0x80,"Batterie : tension haute"),
        new Bit(9,0x10,"Lambda banc 1 : tension haute"),
        new Bit(9,0x08,"Cliquetis : tension haute"),
        new Bit(9,0x20,"Lambda banc 2 : tension haute"),
        new Bit(9,0x40,"Potentiomètre EGR : tension haute"),
        new Bit(9,0x04,"Papillon : tension haute"),
        new Bit(9,0x02,"Air admission : tension haute"),
        new Bit(9,0x01,"MAP : tension haute"),
        new Bit(11,0x01,"VIS 1 : présent"),
        new Bit(12,0x80,"Purge : présent"),
        new Bit(12,0x40,"Température extérieure : présent"),
        new Bit(12,0x20,"Alimentation : présent"),
        new Bit(12,0x10,"Température huile : présent"),
        new Bit(12,0x08,"Température carburant : présent"),
        new Bit(12,0x04,"Température liquide : présent"),
        new Bit(12,0x02,"Pression atmosphérique : présent"),
        new Bit(12,0x01,"Système : présent"),
        new Bit(13,0x80,"Batterie : présent"),
        new Bit(13,0x40,"Potentiomètre EGR : présent"),
        new Bit(13,0x20,"Lambda banc 2 : présent"),
        new Bit(13,0x10,"Lambda banc 1 : présent"),
        new Bit(13,0x08,"Cliquetis : présent"),
        new Bit(13,0x04,"Papillon : présent"),
        new Bit(13,0x02,"Air admission : présent"),
        new Bit(13,0x01,"MAP : présent"),
        new Bit(15,0x01,"VIS/VVT : incohérence détectée"),
        new Bit(15,0x02,"Étage de commande : déclenchement détecté (bit 1)"),
        new Bit(15,0x04,"Étage de commande groupe A : déclenchement détecté"),
        new Bit(15,0x08,"Étage de commande groupe B : déclenchement détecté"),
        new Bit(15,0x10,"Étage de commande groupe C : déclenchement détecté"),
        new Bit(19,0x01,"VIS/VVT : historique (incohérence)"),
        new Bit(19,0x02,"Étage de commande : historique (bit 1)"),
        new Bit(19,0x04,"Étage de commande : historique (bit 2)"),
        new Bit(19,0x08,"Étage de commande : historique (bit 3)"),
        new Bit(19,0x10,"Étage de commande : historique (bit 4)"),
        new Bit(23,0x08,"MAP : détecté (second groupe)"),
        new Bit(23,0x04,"Température huile : détecté (second groupe)"),
        new Bit(23,0x02,"Air admission : détecté (second groupe)"),
        new Bit(23,0x01,"Température liquide : détecté (second groupe)"),
        new Bit(25,0x08,"MAP : historique"),
        new Bit(25,0x04,"Température huile : historique"),
        new Bit(25,0x02,"Air admission : historique"),
        new Bit(25,0x01,"Température liquide : historique"),
        new Bit(24,0x02,"Synchronisation moteur : historique"),
        new Bit(27,0x01,"Vitesse route : historique"),
        new Bit(27,0x02,"Communication boîte auto : historique"),
        new Bit(26,0x01,"Vitesse route : présent"),
        new Bit(26,0x02,"Communication boîte auto : présent"),
        new Bit(26,0x10,"Correction carburant banc 1 : présent"),
        new Bit(26,0x20,"Correction carburant banc 2 : présent"),
        new Bit(27,0x10,"Correction carburant banc 1 : historique"),
        new Bit(27,0x20,"Correction carburant banc 2 : historique"),
        new Bit(28,0x01,"Vitesse route : historique"),
        new Bit(28,0x02,"Communication boîte auto : historique"),
        new Bit(28,0x10,"Correction carburant : historique")
    };
    public static final class Result {
        public final boolean received,complete,unknown;
        public final int recognized;
        public final String text;
        Result(boolean received,boolean complete,boolean unknown,int recognized,String text){
            this.received=received;this.complete=complete;this.unknown=unknown;this.recognized=recognized;this.text=text;
        }
    }
    private static Result unavailable(byte[] payload){
        boolean refused=payload!=null&&payload.length>=3&&Hex.u(payload[0])==0x7f;
        return new Result(false,false,false,0,refused?"Lecture DTC refusée par le calculateur":"DTC non reçus");
    }
    private static int category(int index){
        if(index>=2&&index<=9)return 0;
        if(index>=10&&index<=13)return 1;
        if((index>=14&&index<=17)||index==22||index==23)return 2;
        if(index==26)return 1;
        if(index>=18&&index<=28)return 0;
        throw new IllegalArgumentException("DTC index");
    }
    private static void section(List<String> lines,String name,List<String> items){
        if(!items.isEmpty()){lines.add(name);for(String item:items)lines.add("• "+item);}
    }
    public static Result mems2j(byte[] p){
        if(p==null||p.length<2||Hex.u(p[0])!=0x61||Hex.u(p[1])!=0x19)return unavailable(p);
        List<String> stored=new ArrayList<>(),present=new ArrayList<>(),detected=new ArrayList<>();
        int[] masks=new int[p.length];
        int recognized=0;
        for(Bit bit:TABLE){
            if(bit.index>=p.length)continue;
            masks[bit.index]|=bit.mask;
            if((Hex.u(p[bit.index])&bit.mask)==0)continue;
            recognized++;
            switch(category(bit.index)){
                case 0:stored.add(bit.name+(bit.index==28?" (variante)":""));break;
                case 1:present.add(bit.name);break;
                case 2:detected.add(bit.name);break;
                default:break;
            }
        }
        // 28 bytes for the ordinary 61 19 reply, byte 28 is optional.
        boolean complete=p.length>=28,unknown=false;
        for(int i=2;i<p.length;i++)if((Hex.u(p[i])&~masks[i])!=0)unknown=true;
        List<String> lines=new ArrayList<>();
        section(lines,"Présents",present);
        section(lines,"Détectés",detected);
        section(lines,"Mémorisés",stored);
        if(recognized==0)lines.add(complete?"Aucun défaut reconnu":"Aucun défaut identifié dans les octets reçus");
        if(!complete)lines.add("Réponse DTC partielle");
        if(unknown)lines.add("Indicateurs non interprétés : trame conservée");
        return new Result(true,complete,unknown,recognized,TextJoin.join("\n",lines));
    }
    // Stable identities are the documented byte and bit, not translated labels.
    static java.util.Map<String,Boolean> alertBits2j(byte[] p){
        java.util.Map<String,Boolean> bits=new java.util.LinkedHashMap<>();
        if(p==null||p.length<2||Hex.u(p[0])!=0x61||Hex.u(p[1])!=0x19)return bits;
        for(Bit bit:TABLE)if(bit.index<p.length)
            bits.put(bit.index+":"+bit.mask,(Hex.u(p[bit.index])&bit.mask)!=0);
        return bits;
    }
    static java.util.Set<Integer> alertCodes3(byte[] p){
        java.util.Set<Integer> codes=new java.util.HashSet<>();
        if(p==null||p.length<1||Hex.u(p[0])!=0x58)return codes;
        for(int i=2;i+2<p.length;i+=3){
            int code=KwpCodec.word(p,i);
            if(description(code)!=null&&state(Hex.u(p[i+2]))!=null)codes.add(code);
        }
        return codes;
    }
    private static String description(int code){
        switch(code){
            case 0x1232:return "Relais pompe carburant, circuit ouvert";
            case 0x0650:return "Circuit temoin moteur";
            case 0x0481:return "Ventilateur condenseur climatisation";
            case 0x1508:return "Commande moteur pas a pas, circuit ouvert";
            case 0x1186: case 0x1185:return "Chauffage sonde lambda amont";
            case 0x1192:return "Chauffage sonde lambda aval";
            case 0x0445:return "Commande purge canister";
            case 0x0480:return "Ventilateur refroidissement";
            case 0x1610:return "Relais principal, circuit ouvert";
            case 0x0113:return "Sonde air admission, court-circuit";
            case 0x0118:return "Sonde liquide, court-circuit";
            case 0x0122:return "Capteur papillon, court-circuit";
            case 0x0562:return "Tension alimentation";
            case 0x0197:return "Sonde huile, court-circuit";
            case 0x0462:return "Niveau carburant, court-circuit masse";
            case 0x0340:return "Capteur position arbre a cames";
            case 0x0106:return "Pression admission incorrecte";
            case 0x1316:return "Rates combustion / emissions";
            case 0x0170:return "Systeme carburant";
            case 0x0655:return "Voyant temperature compartiment moteur, circuit ouvert";
            default:return null;
        }
    }
    private static String state(int n){
        switch(n){
            case 0x20:return "historique";
            case 0x74:case 0x58:case 0x71:return "présent, test incomplet";
            case 0x30:return "historique, test incomplet";
            case 0x61:case 0x62:case 0x64:return "présent";
            default:return null;
        }
    }
    public static Result mems3(byte[] p){
        if(p==null||p.length<1||Hex.u(p[0])!=0x58)return unavailable(p);
        List<String> lines=new ArrayList<>();
        boolean complete=p.length>=2&&(p.length-2)%3==0,unknown=false;
        int recognized=0;
        for(int i=2;i+2<p.length;i+=3){
            int code=KwpCodec.word(p,i),status=Hex.u(p[i+2]);
            String d=description(code),s=state(status);
            if(d==null||s==null)unknown=true;
            if(d!=null)recognized++;
            lines.add(String.format(Locale.ROOT,"%04X : %s (%s)",code,
                d==null?"Défaut non catalogué":d,s==null?String.format(Locale.ROOT,"État non catalogué %02X",status):s));
        }
        if(lines.isEmpty()&&complete)lines.add("Aucun enregistrement DTC reçu");
        if(!complete)lines.add("Réponse DTC partielle");
        return new Result(true,complete,unknown,recognized,TextJoin.join("\n",lines));
    }
}
