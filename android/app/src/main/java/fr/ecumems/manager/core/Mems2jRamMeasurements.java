package fr.ecumems.manager.core;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.HashSet;
import java.util.Set;
/** Qualified, read-only service 23 windows ported from documentedRam2JReads.
 * Identity determines only address interpretation, never access to 21/normal
 * connection. Each 63 must belong to exactly one outstanding request. */
public final class Mems2jRamMeasurements {
    private Mems2jRamMeasurements(){}
    static final String[] ROMS={"ADJMP002","ADJMP003","KMJ7P003","KMJ7V001","KSJBI009","KSJBP005","KSJBP007","KSJ3P008","KSJ3P010"};
    public static final class Field{
        public final String key,label,unit;final int address,width,mask;final double factor;final boolean unsigned;public final int decimals;
        Field(String key,String label,String unit,int address,int width,double factor,int mask,boolean unsigned){
            this.key=key;this.label=label;this.unit=unit;this.address=address;this.width=width;this.factor=factor;this.mask=mask;this.unsigned=unsigned;
            this.decimals=factor==0.001?3:factor==0.01?2:factor==0.1||factor==0.5?1:0;
        }
    }
    static Field f(String key,String label,String unit,int address,int width,double factor){return new Field(key,label,unit,address,width,factor,0,false);}
    static Field flag(String key,String label,int address,int mask){return new Field(key,label,"0/1",address,1,1,mask,true);}
    static Field raw(String key,String label,int address,int width){return new Field(key,label,"",address,width,1,0,true);}
    static final class Window{
        final int address,count;final Field[] fields;
        Window(int address,int count,Field... fields){
            Mems2jIac.ramRequest(address,count);this.address=address;this.count=count;this.fields=fields;
            Set<String> keys=new HashSet<>();
            for(Field f:fields)if(f.address<address||f.address+f.width>address+count||f.width!=1&&f.width!=2&&f.width!=4||f.mask!=0&&f.width!=1||!keys.add(f.key))throw new IllegalArgumentException("Champ RAM hors fenêtre ou dupliqué : "+f.key);
        }
        byte[] request(){return Mems2jIac.ramRequest(address,count);}
        Map<String,Double> decode(byte[] payload){
            if(payload==null||payload.length!=count+1||Hex.u(payload[0])!=0x63)return null;
            Map<String,Double> result=new LinkedHashMap<>();
            for(Field f:fields){
                long n=0;int offset=1+f.address-address;
                for(int i=0;i<f.width;i++)n=(n<<8)|Hex.u(payload[offset+i]);
                long modulus=1L<<(8*f.width),signed=n>=modulus/2?n-modulus:n;
                result.put(f.key,f.mask!=0?((n&f.mask)!=0?1.0:0.0):(f.unsigned?n:signed)*f.factor);
            }
            return result;
        }
    }
    // XF3 + homologous ROM routines, exactly the nine layouts from the PC.
    // corrected, base, asynchronous, transient %, advance, advance base,
    // transient state, async count, banks
    private static final int[][] POWER={
        {0x0280,0x028c,0x0258,0x025c,0x0342,0x034a,0x0536,0x041e,1},
        {0x0280,0x028c,0x0258,0x025c,0x0342,0x034a,0x0540,0x0428,1},
        {0x0310,0x0328,0x02d8,0x02dc,0x03ea,0x03f2,0x05ff,0x04c6,2},
        {0x0314,0x032c,0x02dc,0x02e0,0x03ee,0x03f6,0x0607,0x04cc,2},
        {0x02e0,0x02ec,0x02b8,0x02bc,0x03a0,0x03a8,0x0597,0x0478,1},
        {0x028c,0x0298,0x0264,0x0268,0x034c,0x0354,0x0543,0x0424,1},
        {0x028c,0x0298,0x0264,0x0268,0x034c,0x0354,0x0543,0x0424,1},
        {0x0298,0x02a4,0x0270,0x0274,0x035a,0x0362,0x0557,0x0434,1},
        {0x0298,0x02a4,0x0270,0x0274,0x035a,0x0362,0x0555,0x0432,1}
    };
    static int index(String rom){for(int i=0;i<ROMS.length;i++)if(ROMS[i].equals(rom))return i;return -1;}
    static List<Window> windows(String rom,Mems2jMeasurements.Group group){
        ArrayList<Window> windows=new ArrayList<>();int index=index(rom);
        if(index<0||group!=Mems2jMeasurements.Group.RAM_POWERTRAIN)return windows;
        int[] m=POWER[index];int corrected=m[0],base=m[1],async=m[2],advance=m[4],count=m[7],banks=m[8];
        ArrayList<Field> fuel=new ArrayList<>();
        for(int i=0;i<banks;i++){
            int b=i+1;fuel.add(f("injection_corrected"+b+"_ms","Injection corrigée banc "+b,"ms",corrected+4*i,4,0.001));
            fuel.add(f("injection_base"+b+"_ms","Injection de base banc "+b,"ms",base+4*i,4,0.001));
            fuel.add(f("injection_minimum"+b+"_ms","Injection minimale banc "+b,"ms",corrected+4*banks+4*i,4,0.001));
        }
        windows.add(new Window(corrected,base-corrected+4*banks,fuel.toArray(new Field[0])));
        windows.add(new Window(async-20,28,
            f("injection_cranking_remaining_ms","Enrichissement démarrage restant","ms",async-20,4,0.001),
            f("injection_electrical1_ms","Durée électrique calculée 1","ms",async-16,4,0.001),
            f("injection_cranking_base_ms","Durée démarrage de base","ms",async-12,4,0.001),
            f("injection_cranking_battery_ms","Durée démarrage corrigée batterie","ms",async-8,4,0.001),
            f("injection_cranking_decayed_ms","Durée démarrage après décroissance","ms",async-4,4,0.001),
            f("injection_async_ms","Injection asynchrone","ms",async,4,0.001),
            f("injection_transient_percent","Correction transitoire","%",m[3],4,0.01)));
        windows.add(new Window(advance,10,
            f("ignition_advance_deg","Avance allumage","°",advance,2,0.1),
            f("ignition_base_or_idle_deg","Avance de base ou ralenti","°",advance+4,2,0.1),
            f("ignition_base_advance_deg","Avance de base","°",m[5],2,0.1)));
        windows.add(new Window(m[6]-1,2,f("injection_async_state","État injection asynchrone","",m[6]-1,1,1),f("injection_transient_state","État injection transitoire","",m[6],1,1)));
        windows.add(new Window(count-10,30,
            f("injection_transient_throttle_percent","Correction transitoire papillon","%",count-10,2,0.01),
            f("injection_transient_map_fast_percent","Correction MAP rapide","%",count-8,2,0.01),
            f("injection_transient_map_medium_percent","Correction MAP moyenne","%",count-6,2,0.01),
            f("injection_transient_map_slow_percent","Correction MAP lente","%",count-4,2,0.01),
            f("injection_async_filter_deg","Filtre injection asynchrone","°",count-2,2,0.01),
            f("injection_async_count","Compteur injection asynchrone","",count,2,1),
            f("injection_transient_map_fast_gain","Gain MAP rapide","",count+12,2,0.01),
            f("injection_transient_map_medium_gain","Gain MAP moyen","",count+14,2,0.001),
            f("injection_transient_map_slow_gain","Gain MAP lent","",count+16,2,0.001),
            f("injection_async_fine_gain","Gain fin asynchrone","",count+18,2,0.001)));
        return windows;
    }
    public static List<Field> fields(Mems2jMeasurements.Group group){
        Map<String,Field> unique=new LinkedHashMap<>();
        for(String rom:ROMS)for(Window w:windows(rom,group))for(Field f:w.fields)unique.putIfAbsent(f.key,f);
        return new ArrayList<>(unique.values());
    }
    public static int precision(String key){
        return PRECISION.containsKey(key)?PRECISION.get(key):-1;
    }
    private static final Map<String,Integer> PRECISION=new LinkedHashMap<>();
    static{for(Mems2jMeasurements.Group group:Mems2jMeasurements.Group.values())if(group.ram())for(Field f:fields(group))PRECISION.put(f.key,f.decimals);}
}
