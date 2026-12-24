package fr.ecumems.manager.core;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.Locale;
/** RC5/EC5 desktop catalogue and validated 33/3C association. */
public final class Rc5Diagnostic {
    private Rc5Diagnostic(){}
    public static boolean reply(byte[] p,int expected){return p!=null&&Rc5Session.valid(p)&&(Hex.u(p[0])&0xc0)==0xc0&&Hex.u(p[1])==expected;}
    public static int variant(byte[] p){if(!reply(p,0xee)||p.length<11)return 0;int id=Hex.u(p[9]);return id==0x12?1:id==0x13||id==0x23?2:0;}
    public static String configuration(int cfg){
        int mask=cfg>=0xe0?cfg&31:cfg==1?0x19:31;
        String[] names={"Airbag conducteur","Airbag passager 1","Airbag passager 2","Prétensionneur droit","Prétensionneur gauche"};
        List<String> circuits=new ArrayList<>();for(int i=0;i<5;i++)if((mask&(1<<i))!=0)circuits.add(names[i]);
        if(cfg<0xe0&&cfg!=1)return "Tous les allumeurs (interprétation TestBook)";
        return (circuits.isEmpty()?"Aucun circuit déclaré":TextJoin.join(", ",circuits))+(cfg==1?" (configuration héritée TestBook)":"");
    }
    private static final int[] BASIC={0x150a,0x150b,0x150c,0x150d,0x150e,0x1512,0x1513,0x1514,0x1515,0x1516,0x151a,0x151b,0x151c,0x151d,0x151e,0x1524,0x1525,0x1526,0x152c,0x152d,0x152e,0x160c,0x160d,0x160e};
    static int key(int code,int variant){
        int normal=code>=0x2000&&code<=0x2fff?code-0x1000:code;
        for(int i=0;i<BASIC.length;i++)if(normal==BASIC[i])return 16840+i;
        switch(normal){
            case 0x1d13:return 297763100;case 0x1d14:return 297763101;case 0x1d09:return 297763102;case 0x1d1e:return 297763103;
            case 0x1109:return variant==1?297763118:variant==2?297763119:297763104;
            case 0x110a:return 297763105;case 0x110b:return variant==1?297763120:variant==2?297763121:297763106;
            case 0x1209:return 297763107;case 0x130a:return 297763108;case 0x1a0c:return 297763109;case 0x1a09:return 297763110;
            case 0x190a:return 297763111;case 0x1909:return 297763112;case 0x1a0a:return 297763113;case 0x1a0b:return 297763114;
            case 0x120a:return 297763115;case 0x190c:return 297763116;default:return 16880;
        }
    }
    static String description(int key){
        switch(key){
            case 16840:return "Airbag conducteur : court-circuit au positif";
            case 16841:return "Airbag conducteur : court-circuit à la masse";
            case 16842:return "Airbag conducteur : résistance trop élevée";
            case 16843:return "Airbag conducteur : résistance trop faible";
            case 16844:return "Airbag conducteur : circuit d'allumeur";
            case 16845:return "Airbag passager : court-circuit au positif";
            case 16846:return "Airbag passager 1 : court-circuit à la masse";
            case 16847:return "Airbag passager 1 : résistance trop élevée";
            case 16848:return "Airbag passager 1 : résistance trop faible";
            case 16849:return "Airbag passager 1 : circuit d'allumeur";
            case 16850:return "Prétensionneur : court-circuit au positif";
            case 16851:return "Prétensionneur : court-circuit à la masse";
            case 16852:return "Airbag passager 2 : résistance trop élevée";
            case 16853:return "Airbag passager 2 : résistance trop faible";
            case 16854:return "Airbag passager 2 : circuit d'allumeur";
            case 16855:return "Prétensionneur droit : résistance trop élevée";
            case 16856:return "Prétensionneur droit : résistance trop faible";
            case 16857:return "Prétensionneur droit : circuit d'allumeur";
            case 16858:return "Prétensionneur gauche : résistance trop élevée";
            case 16859:return "Prétensionneur gauche : résistance trop faible";
            case 16860:return "Prétensionneur gauche : circuit d'allumeur";
            case 16861:return "Témoin SRS : court-circuit";
            case 16862:return "Témoin SRS : circuit ouvert";
            case 16863:return "Témoin SRS : commande défectueuse";
            case 16880:return "Défaut SRS non répertorié";
            case 297763100:return "Défaut interne : tension du condensateur";
            case 297763101:return "Défaut interne : capacité du condensateur";
            case 297763102:return "Défaut interne : commutateur de réserve d’énergie";
            case 297763103:return "Défaut interne : coupure de l’alimentation";
            case 297763104:return "Accéléromètre : fonctionnement (EC5) ou fonctionnement/écart (RC5)";
            case 297763105:return "Défaut interne : accélération hors plage";
            case 297763106:return "Accéléromètre : écart (EC5) ou configuration des allumeurs (RC5)";
            case 297763107:return "Défaut interne : capteur de contrôle";
            case 297763108:return "Défaut interne : capteur de température";
            case 297763109:return "Défaut interne : tension analogique";
            case 297763110:return "Défaut interne : communication ASIC";
            case 297763111:return "Défaut interne : EEPROM non programmée";
            case 297763112:return "Défaut interne : somme de contrôle EEPROM";
            case 297763113:return "Défaut interne : watchdog externe";
            case 297763114:return "Défaut interne : délai du watchdog externe dépassé";
            case 297763115:return "Défaut interne : capteur de contrôle non fermé";
            case 297763116:return "Défaut interne : contrôle de la RAM";
            case 297763118:return "Accéléromètre : défaut de fonctionnement";
            case 297763119:return "Accéléromètre : défaut de fonctionnement ou d’écart";
            case 297763120:return "Accéléromètre : défaut d’écart";
            case 297763121:return "Défaut de configuration des allumeurs";
            default:return "Défaut SRS non répertorié";
        }
    }
    public static final class Fault {
        public final int code,key;public final Integer supplementary;
        Fault(int code,int variant,Integer supplementary){this.code=code;this.key=key(code,variant);this.supplementary=supplementary;}
        public String state(){return key==16880?"Inconnu":code>=0x2000&&code<=0x2fff?"Historique":"Présent";}
        public String describe(){return String.format(Locale.ROOT,"%04X",code)+" — "+state()+" — "+description(key)+(supplementary==null?"":" ; 3C : "+supplementary+" (unité/signification non établies)");}
    }
    public static final class Report {
        public final boolean complete,associated;public final List<Fault> faults;
        final byte[] primary,extra;
        Report(boolean complete,boolean associated,List<Fault> faults,byte[] primary,byte[] extra){this.complete=complete;this.associated=associated;this.faults=Collections.unmodifiableList(faults);this.primary=primary.clone();this.extra=extra==null?null:extra.clone();}
        public String describe(){
            StringBuilder b=new StringBuilder("Défauts SRS :\n");for(Fault fault:faults)b.append(fault.describe()).append('\n');
            if(!complete)b.append("Réception partielle — état global non établi\n");else if(faults.isEmpty())b.append("Aucun enregistrement DTC reçu\n");
            b.append("33 : ").append(Hex.of(primary));
            if(extra!=null)b.append("\n3C : ").append(Hex.of(extra)).append(associated?" (associé)":" (non associé)");
            else if(complete&&!faults.isEmpty())b.append("\n3C : non reçu");
            return b.toString();
        }
    }
    /** Display-only localisation. Canonical describe() remains unchanged for session records. */
    public static String localized(Report report,java.util.function.IntFunction<String> text){
        StringBuilder b=new StringBuilder(text.apply(-1)).append('\n');
        for(Fault fault:report.faults){
            int state=fault.key==16880?16833:fault.code>=0x2000&&fault.code<=0x2fff?16832:16831;
            b.append(String.format(Locale.ROOT,"%04X",fault.code)).append(" — ").append(text.apply(state)).append(" — ").append(text.apply(fault.key));
            if(fault.supplementary!=null)b.append(" ; 3C : ").append(fault.supplementary).append(' ').append(text.apply(-7));
            b.append('\n');
        }
        if(!report.complete)b.append(text.apply(-2)).append('\n');
        else if(report.faults.isEmpty())b.append(text.apply(-3)).append('\n');
        b.append("33 : ").append(Hex.of(report.primary));
        if(report.extra!=null)b.append("\n3C : ").append(Hex.of(report.extra)).append(' ').append(text.apply(report.associated?-4:-5));
        else if(report.complete&&!report.faults.isEmpty())b.append("\n3C : ").append(text.apply(-6));
        return b.toString();
    }
    public static Report decode(byte[] primary,byte[] extra,int variant){
        if(!reply(primary,0x33))throw new IllegalArgumentException("Réponse SRS 33 invalide");
        int count=(primary.length-3)/2;boolean complete=(primary.length-3)%2==0;
        boolean associated=complete&&count>0&&reply(extra,0x3c)&&(extra.length-3)%2==0&&(extra.length-3)/2==count;
        ArrayList<Fault> faults=new ArrayList<>();for(int i=0;i<count;i++){int offset=2+2*i;faults.add(new Fault(KwpCodec.word(primary,offset),variant,associated?KwpCodec.word(extra,offset):null));}
        return new Report(complete,associated,faults,primary,extra);
    }
}
