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
    // Exact read-only flag mappings from documentedRam2JReads.
    private static final int[][] BACKUP={
        {0x056c,0x056e,0x0571,0x0575,0x02,0x08,0x01,0x01,0x02},
        {0x0576,0x0578,0x057b,0x057f,0x02,0x08,0x01,0x01,0x02},
        {0x0641,0x0642,0x0645,0x064a,0x02,0x08,0x80,0x80,0x02},
        {0x0649,0x064a,0x064d,0x0652,0x02,0x08,0x80,0x80,0x02},
        {0x05d0,0x05d2,0x05d5,0x05d9,0x04,0x10,0x01,0x02,0x04},
        {0x057c,0x057e,0x0581,0x0585,0x04,0x10,0x01,0x02,0x04},
        {0x057c,0x057e,0x0581,0x0585,0x04,0x10,0x01,0x02,0x04},
        {0x0590,0x0592,0x0595,0x0599,0x04,0x10,0x01,0x02,0x04},
        {0x058e,0x0590,0x0593,0x0597,0x04,0x10,0x01,0x02,0x04}
    };
    private static final int[][] INTERNAL={
        {0x0573,0x0574,0x0577,0x0224,0x057e,0x20,1,1,0x20,8},
        {0x057d,0x057e,0x0581,0x0224,0x0588,0x20,1,1,0x20,8},
        {0x0648,0x0649,0x064c,0x02a2,0x0653,0x20,1,0x20,0x20,8},
        {0x0650,0x0651,0x0654,0x02a5,0x065b,0x20,1,0x20,0x40,0x10},
        {0x05d7,0x05d8,0x05db,0x0281,0x05e2,0x40,4,0x10,0x80,0x20},
        {0x0583,0x0584,0x0587,0x022f,0x058e,0x40,4,0x10,0x80,0x20},
        {0x0583,0x0584,0x0587,0x022f,0x058e,0x40,4,0x10,0x80,0x20},
        {0x0597,0x0598,0x059b,0x0238,0x05a2,0x40,4,0x10,0x80,0x20},
        {0x0595,0x0596,0x0599,0x0238,0x05a0,0x40,4,0x10,0x80,0x20}
    };
    private static final int[][] SYSTEM={
        {0x05b4,0x0221,0x0222,0x057c,2,2,8},
        {0x05bc,0x0221,0x0222,0x0586,2,2,8},
        {0x068a,0x029f,0x02a0,0x0651,1,4,8},
        {0x0692,0x02a2,0x02a3,0x0659,1,4,0x10},
        {0x0618,0x027e,0x027f,0x05e0,0x10,0x10,0x20},
        {0x05c4,0x022c,0x022d,0x058c,0x10,0x10,0x20},
        {0x05c4,0x022c,0x022d,0x058c,0x10,0x10,0x20},
        {0x05d8,0x0235,0x0236,0x05a0,0x10,0x10,0x20},
        {0x05d4,0x0235,0x0236,0x059e,0x10,0x10,0x20}
    };
    private static final int[][] COMBUSTION={
        {0x0579,0x0576,1,0x20},
        {0x0583,0x0580,1,0x20},
        {0x064e,0x064b,1,0x20},
        {0x0656,0x0653,2,0x20},
        {0x05dd,0x05da,4,0x80},
        {0x0589,0x0586,4,0x80},
        {0x0589,0x0586,4,0x80},
        {0x059d,0x059a,4,0x80},
        {0x059b,0x0598,4,0x80}
    };
    private static final int[][] IDLETEST={
        {0x0570,0x057b,0x057f,0x01,0x80,0x80},
        {0x057a,0x0585,0x0589,0x01,0x80,0x80},
        {0x0644,0x0650,0x0654,0x80,0x80,0x80},
        {0x064c,0x0659,0x065d,0x80,0x01,0x01},
        {0x05d4,0x05e0,0x05e4,0x02,0x02,0x02},
        {0x0580,0x058c,0x0590,0x02,0x02,0x02},
        {0x0580,0x058c,0x0590,0x02,0x02,0x02},
        {0x0594,0x05a0,0x05a4,0x02,0x02,0x02},
        {0x0592,0x059e,0x05a2,0x02,0x02,0x02}
    };
    private static final int[][] STRATEGY={
        {0x051c,0x0523,0x021e,0x0226,0x0221,0,1,0x10,1},
        {0x0526,0x052d,0x021e,0x0226,0x0221,0,1,0x10,1},
        {0x05e6,0x05ef,0x029b,0x02a5,0x029e,0x02a4,2,0x20,0x80},
        {0x05ee,0x05f7,0x029e,0x02a8,0x02a1,0x02a7,2,0x20,0x80},
        {0x0580,0x0587,0x027b,0x0284,0x027e,0,1,1,8},
        {0x052c,0x0533,0x0229,0x0232,0x022c,0,1,1,8},
        {0x052c,0x0533,0x0229,0x0232,0x022c,0,1,1,8},
        {0x0540,0x0547,0x0232,0x023b,0x0235,0,1,1,8},
        {0x053e,0x0545,0x0232,0x023b,0x0235,0,1,1,8}
    };
    private static final int[][] IMMOBILISED={{0x0571,0x80},{0x057b,0x80},{0x0646,0x40},{0x064e,0x40},{0x05d6,1},{0x0582,1},{0x0582,1},{0x0596,1},{0x0594,1}};
    private static final int[][] STEP={{0x0222,0x0226,4,4},{0x0222,0x0226,4,4},{0x02a0,0x02a5,8,4},{0x02a3,0x02a8,8,4},{0x027f,0x0283,0x20,0x40},{0x022d,0x0231,0x20,0x40},{0x022d,0x0231,0x20,0x40},{0x0236,0x023a,0x20,0x40},{0x0236,0x023a,0x20,0x40}};
    private static void strategies(List<Window> windows,int index){
        int[] b=BACKUP[index],i=INTERNAL[index],s=SYSTEM[index],c=COMBUSTION[index],t=IDLETEST[index],v=STRATEGY[index],step=STEP[index],imm=IMMOBILISED[index];
        boolean early=index<3,kmj=index==2||index==3;
        ArrayList<Field> flags=new ArrayList<>();
        java.util.Collections.addAll(flags,
            flag("intake_air_backup_active","Secours température air admission",b[0],b[4]),
            flag("ambient_air_failure_flag","Défaillance température ambiante",b[0],b[5]),
            flag("map_range_backup_logged","MAP : hors plage mémorisé",b[1],b[6]),
            flag("map_variation_backup_logged","MAP : variation insuffisante mémorisée",b[2],b[7]),
            flag("map_backup_active","MAP : valeur de secours active",b[3],b[8]),
            flag("ecu_serial_noise_flag","Bruit liaison série",i[0],i[5]),
            flag("ecu_serial_data_loss_flag","Perte de données série",i[1],i[5]),
            flag("ecu_serial_frame_error_flag","Erreur de trame série",i[2],i[6]),
            flag("idle_control_abort_flag","Abandon régulation de ralenti",i[4],i[8]),
            flag("adaptation_disabled_fault_flag","Adaptations inhibées sur défaut",i[4],i[9]),
            flag("fuel_cranking_inhibited","Injection au démarrage inhibée",c[0],c[2]),
            flag("ignition_coil_stop_request","Demande d'arrêt des bobines",c[1],c[3]),
            flag("ecu_message_contents_error_flag","Erreur contenu message",s[3],s[6]),
            flag("idle_test_conditions_met","Conditions test ralenti réunies",t[0],t[3]),
            flag("idle_test_pass_signal","Signal positif test ralenti",t[1],t[4]),
            flag("idle_test_speed_difference_in_range","Écart régime dans plage du test",t[2],t[5]),
            flag("diagnostic_fuel_disable","Inhibition injection par diagnostic",b[0]+4,index<2?0x20:kmj?0x10:0x40),
            flag("diagnostic_ignition_disable","Inhibition allumage par diagnostic",b[0]+6,index<4?1:2),
            flag("ecu_immobilised","ECU : état immobilisé déclaré",imm[0],imm[1]),
            flag("idle_learning_authorized","Apprentissage ralenti autorisé",b[0]+12,early?2:index==3?4:8),
            flag("iac_monitor_pass_signal","Signal positif moniteur IAC",b[0]+(early?12:13),early?0x80:index==3?1:2),
            flag("iac_monitor_abort_signal","Abandon moniteur IAC",b[0]+12,early?4:index==3?8:0x10),
            flag("ecu_self_test_ram_positive_flag","Signal positif autotest RAM",b[0]+5,index<2?0x40:kmj?0x20:0x80),
            flag("ecu_self_test_read_guard","Indicateur lecture autotest C8",b[0]+10,index<4?0x10:0x20));
        if(index<4)flags.add(flag("engine_failed_start","Échec démarrage détecté",b[0]+10,4));
        windows.add(new Window(b[0],21,flags.toArray(new Field[0])));
        windows.add(new Window(v[0],12,
            raw("throttle_strategy_state","État stratégie papillon",v[0],1),
            raw("map_strategy_state","État stratégie MAP",v[1],1)));
        ArrayList<Field> sync=new ArrayList<>();
        java.util.Collections.addAll(sync,
            flag("crank_missing_tooth_validation_failed","Validation dent manquante échouée",v[2],v[6]),
            flag("crank_missing_tooth_interval_invalid","Intervalle dent manquante invalide",v[3],v[7]),
            flag("cam_signal_ok","Signal arbre à cames déclaré correct",v[4],v[8]),
            flag("ecu_serial_unexpected_interrupt_flag","Interruption série inattendue",i[3],i[7]),
            flag("iac_moving","État mouvement IAC interne",v[2],kmj?0x20:8),
            flag("iac_force_requested","Demande forçage IAC",step[0],step[2]),
            flag("iac_lock_requested","Demande verrouillage IAC",step[1],step[3]),
            flag("ecu_saved_data_defaults_warning","Données sauvegardées : valeurs par défaut",s[1],s[4]),
            flag("ecu_saved_data_not_latest_warning","Données sauvegardées non les plus récentes",s[2],s[5]));
        if(v[5]!=0)sync.add(flag("cam_sync_loss_detected","Perte synchronisation arbre à cames",v[5],4));
        windows.add(new Window(v[2],13,sync.toArray(new Field[0])));
        windows.add(new Window(s[0],1,flag("ecu_tx_buffer_loss_flag","Perte tampon transmission ECU",s[0],4)));
        int stack=kmj?0x48:index==4?0x94:0x40;
        windows.add(new Window(stack,8,raw("cpu32_stack_word0_raw","Pile CPU32 : mot brut 0",stack,4),raw("cpu32_stack_word1_raw","Pile CPU32 : mot brut 1",stack+4,4)));
    }
    private static final int[][] IDLE={
        {0x04e4,0x02c0,0x00c6,0x00bc,0x00c0,0x03c6,0x059a},
        {0x04ee,0x02c0,0x00c6,0x00bc,0x00c0,0x03d0,0x05a2},
        {0x05ad,0x0368,0x00e2,0x00da,0x00dc,0x046e,0x066e},
        {0x05b3,0x036c,0x00e2,0x00da,0x00dc,0x0476,0x0676},
        {0x0548,0x031e,0x0118,0x0110,0x0112,0x0422,0x05fe},
        {0x04f4,0x02ca,0x00c6,0x00bc,0x00c0,0x03ce,0x05aa},
        {0x04f4,0x02ca,0x00c6,0x00bc,0x00c0,0x03ce,0x05aa},
        {0x0507,0x02d8,0x00c6,0x00bc,0x00c0,0x03e0,0x05be},
        {0x0505,0x02d8,0x00c6,0x00bc,0x00c0,0x03dc,0x05ba}
    };
    private static void idle(List<Window> windows,int index){
        int[] m=IDLE[index];int lambda=m[0],speed=m[1],step=m[2],purge=m[3],on=m[5],learned=m[6];
        ArrayList<Field> fields=new ArrayList<>();
        for(int bank=1;bank<=POWER[index][8];bank++){
            int mask=1<<(bank-1);
            fields.add(flag("lambda_fault"+bank+"_present","Défaut lambda présent banc "+bank,lambda,mask));
            fields.add(flag("lambda_fault"+bank+"_logged","Défaut lambda mémorisé banc "+bank,lambda+3,mask));
            if(index<7)fields.add(flag("lambda_fitted"+bank,"Sonde lambda présente selon configuration banc "+bank,lambda+2,mask));
        }
        java.util.Collections.addAll(fields,
            raw("idle_learning_phase","Phase apprentissage ralenti",lambda+8,1),
            raw("idle_test_phase","Phase autotest ralenti",lambda+9,1),
            raw("iac_monitor_phase","Phase moniteur IAC",lambda+13,1));
        windows.add(new Window(lambda,14,fields.toArray(new Field[0])));
        windows.add(new Window(speed,6,
            f("idle_test_speed_difference_rpm","Écart régime test ralenti","tr/min",speed,2,1),
            f("idle_test_max_difference_rpm","Écart maximal régime test ralenti","tr/min",speed+2,2,1),
            f("idle_test_error_reference_rpm","Référence interne erreur test ralenti","",speed+4,2,1)));
        windows.add(new Window(purge,24,
            f("iac_forced_position_steps","Position IAC forcée mémorisée","pas",step,2,0.5),
            f("iac_selected_position_steps","Position IAC sélectionnée","pas",step+6,2,0.5),
            f("iac_commanded_position_steps","Position IAC commandée","pas",step+10,2,0.5),
            f("purge_applied_percent","Purge canister appliquée (calcul ECU)","%",purge,2,0.01),
            flag("purge_output_requested","Demande sortie purge",m[4],2)));
        windows.add(new Window(on,4,
            f("purge_on_time_ms","Durée PWM purge active calculée","ms",on,2,1),
            f("purge_off_time_ms","Durée PWM purge inactive calculée","ms",on+2,2,1)));
        windows.add(new Window(learned,3,f("idle_learned_base_steps","Position de base apprise au ralenti","pas",learned,2,0.5)));
    }
    private static final int[] COIL_RESULT={0x037c,0x0386,0x0424,0x041c,0x03da,0x0386,0x0386,0x0398,0x0394};
    static int coilResultAddress(String rom){int i=index(rom);return i<0?-1:COIL_RESULT[i];}
    static int index(String rom){for(int i=0;i<ROMS.length;i++)if(ROMS[i].equals(rom))return i;return -1;}
    static List<Window> windows(String rom,Mems2jMeasurements.Group group){
        ArrayList<Window> windows=new ArrayList<>();int index=index(rom);
        if(index<0)return windows;
        if(group==Mems2jMeasurements.Group.RAM_STRATEGIES){strategies(windows,index);return windows;}
        if(group==Mems2jMeasurements.Group.RAM_IDLE){idle(windows,index);return windows;}
        if(group!=Mems2jMeasurements.Group.RAM_POWERTRAIN)return windows;
        int[] m=POWER[index];int corrected=m[0],base=m[1],async=m[2],advance=m[4],count=m[7],banks=m[8];
        ArrayList<Field> fuel=new ArrayList<>();
        for(int i=0;i<banks;i++){
            int b=i+1;fuel.add(f("injection_corrected"+b+"_ms","Injection corrigée banc "+b,"ms",corrected+4*i,4,0.001));
            fuel.add(f("injection_base"+b+"_ms","Injection de base banc "+b,"ms",base+4*i,4,0.001));
            if(b==1)fuel.add(raw("injection_base1_received","Injection de base 1 brute",base,4));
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
            f("injection_transient_percent","Correction transitoire","%",m[3],4,0.01),raw("injection_transient_received","Correction transitoire brute",m[3],4)));
        windows.add(new Window(advance,10,
            f("ignition_advance_deg","Avance allumage","°",advance,2,0.1),
            f("ignition_base_or_idle_deg","Avance de base ou ralenti","°",advance+4,2,0.1),
            f("ignition_base_advance_deg","Avance de base","°",m[5],2,0.1)));
        windows.add(new Window(m[6]-1,2,f("injection_async_state","État injection asynchrone","",m[6]-1,1,1),raw("injection_transient_state","État injection transitoire",m[6],1)));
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
