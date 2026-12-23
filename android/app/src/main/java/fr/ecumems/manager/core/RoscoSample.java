package fr.ecumems.manager.core;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/** Partial 80/7D decode; missing/invalid fields are absent, never replaced by zero. */
public final class RoscoSample {
    private final Map<String, Double> values = new LinkedHashMap<>();
    private final Map<Integer, Integer> dtcBytes = new LinkedHashMap<>();
    public final String frame80, frame7d;
    public final long receivedAtMs;
    public final String firmwareName;
    public final RoscoProfile profile;

    public RoscoSample(byte[] a, byte[] b, boolean mems19, long receivedAtMs) {
        this(a,b,mems19,receivedAtMs,"",null);
    }
    public RoscoSample(byte[] a,byte[] b,boolean mems19,long receivedAtMs,String firmwareName,byte[] identity) {
        check(a); check(b);
        this.firmwareName=firmwareName==null?"":firmwareName;
        this.profile=RoscoProfile.select(mems19,this.firmwareName,identity);
        this.frame80 = Hex.of(a);
        this.frame7d = Hex.of(b);
        this.receivedAtMs = receivedAtMs;
        word("rpm", a, 1, 1);
        temp("coolant_c", a, 3);
        temp("intake_c", a, 5);
        single("map_kpa", a, 7, 1);
        single("battery_v", a, 8, 0.1);
        single("battery_raw", a, 8, 1);
        single("idle_steps", a, 18, 1);
        word("coil_us", a, 23, 2);
        // Ordinary transport establishes the historical scale without a firmware catalogue.
        single("throttle_deg", b, 2, mems19||profile!=null?0.5:0.6);
        if(profile==null&&!RoscoFacts.unusedAmbient(this.firmwareName))temp("ambient_c",a,4);
        if(profile!=null?profile.fuelTemperature:!RoscoFacts.unusedFuel(this.firmwareName))temp("fuel_temp_c",a,6);
        single("throttle_mv",a,9,profile!=null?5000.0/255:20);
        scaled("ignition_advance_deg",a,22,0.5,-24);
        single("idle_base_steps",b,15,1);
        scaled("idle_signed_rpm",b,19,25,-3200);
        word("idle_deviation_rpm",a,19,1);
        single("air_fuel_ratio",b,4,0.1);
        percentage("lambda_duty_percent",b,8);
        percentage("canister_duty_percent",b,13);
        if(has(b,10))values.put("closed_loop",Hex.u(b[10])!=0?1.0:0.0);
        if(has(b,9)&&Hex.u(b[9])<=1)values.put("lambda_fault",Hex.u(b[9])==0?1.0:0.0);
        if(has(a,25)){values.put("crank_signal",Hex.u(a[25])!=0?1.0:0.0);values.put("crank_signal_raw",(double)Hex.u(a[25]));}
        if(has(a,10)&&(Hex.u(a[10])<=1||((mems19||profile!=null)&&oneBit(Hex.u(a[10])))))
            values.put("throttle_closed",Hex.u(a[10])==0?1.0:0.0);
        boolean injectionProfile=profile!=null||RoscoFacts.injectionProfile(this.firmwareName,identity);
        if(mems19||injectionProfile||RoscoFacts.compatible010(this.firmwareName,identity))
            scaled("injection_correction_us",b,11,8,-1024);
        if(mems19||(injectionProfile&&(profile==null||!profile.alternateTransmission)))
            scaled("lambda_feedback_percent",b,12,1,-100);
        if(mems19||profile!=null){
            single("idle_hot_steps",a,16,1);
            single("learn_voltage_v",a,17,0.1);
            if(has(b,21))values.put("idle_error_rpm",(double)(unsignedWord(b,20)-32768));
            single("learn_count",b,31,1);
            for(int i=0;i<4;i++)word("tps_ref"+(i+1),b,23+2*i,1.0/256);
            if(has(a,15)&&has(b,19)){
                int magnitude=Math.abs(Hex.u(b[19])-128);
                if(mems19&&((magnitude*4)&255)==Hex.u(a[15]))values.put("idle_amplitude_rpm",magnitude*25.0);
            }
            if(profile!=null&&has(a,15)){
                double amplitude=Hex.u(a[15])*6.25;values.put("idle_amplitude_rpm",amplitude);
                if(has(b,19))values.put("idle_amplitude_coherent",amplitude==Math.abs((Hex.u(b[19])-128)*25.0)?1.0:0.0);
            }
            if(has(a,11)){
                int dn=Hex.u(a[11]);
                if(mems19&&oneBit(dn)){
                    values.put("pn_input",dn!=0?1.0:0.0);
                    if(RoscoFacts.pnAcPolarityKnown(this.firmwareName))values.put("pn_active",dn!=0?1.0:0.0);
                }else if(profile!=null&&(dn==0||dn==profile.pnMask)){
                    values.put("pn_input",dn!=0?1.0:0.0);
                    values.put("pn_active",dn==0?1.0:0.0);
                }
            }
            if(has(a,12)&&Hex.u(a[12])<=1)values.put("ac_active",Hex.u(a[12])==0?1.0:0.0);
            boolean onKnown=has(b,1)&&(profile==null?oneBit(Hex.u(b[1])):(Hex.u(b[1])==0||Hex.u(b[1])==profile.ignitionMask));
            boolean offKnown=has(a,27)&&Hex.u(a[27])<=1;
            boolean on=onKnown&&Hex.u(b[1])!=0,off=offKnown&&Hex.u(a[27])!=0;
            if(!(onKnown&&offKnown&&on==off)){
                if(onKnown)values.put("ignition_on",on?1.0:0.0);
                if(offKnown)values.put("ignition_off",off?1.0:0.0);
            }
            if(mems19){
                ignitionAdjustment19(a,b);
                if(RoscoFacts.fanRequestKnown(this.firmwareName)&&has(b,32)&&(Hex.u(b[32])==0||Hex.u(b[32])==8))
                    values.put("fan_request",Hex.u(b[32])!=0?1.0:0.0);
            }else scaled("ignition_adjustment_deg",b,18,0.5,-24);
        }else{
            scaled("ignition_adjustment_deg",b,18,0.5,-24);
            if(has(b,1)&&Hex.u(b[1])<=1)values.put("ignition_on",Hex.u(b[1])!=0?1.0:0.0);
        }
        single("throttle_raw", b, 2, 1);
        single("lambda_mv", b, 6, 5);
        single("coolant_raw", a, 3, 1);
        single("intake_raw", a, 5, 1);
        single("ambient_raw", a, 4, 1);
        single("fuel_temp_raw", a, 6, 1);
        single("throttle_pot_raw", a, 9, 1);
        single("idle_switch_raw", a, 10, 1);
        single("loop_status_raw", b, 10, 1);
        single("injection_correction_raw", b, 11, 1);
        single("lambda_correction_raw", b, 12, 1);
        // Raw-only flags and optional fields remain available in the CSV.
        single("input_80_0B_raw",a,11,1);single("input_80_0C_raw",a,12,1);
        single("ignition_primary_raw",b,1,1);single("input_80_1B_raw",a,27,1);single("lambda_status_raw",b,9,1);
        single("lambda_frequency_raw",b,7,1);single("lambda_duty_raw",b,8,1);single("hot_idle_raw",a,16,1);
        single("idle_correction_raw",b,19,1);single("learn_count_raw",b,31,1);
        single("dtc_indirect_raw",b,16,1);single("ignition_adjustment_raw",b,18,1);
        single("fan_request_raw",b,32,1);
        fault(0, a, 13); fault(1, a, 14); fault(2, b, 5);
        fault(3, b, 14); fault(4, b, 17); fault(5, b, 22);
        for(int group:dtcBytes.keySet()){
            RoscoDtc.Group result=dtcGroup(group);
            values.put("dtc"+group+"_fault_mask",(double)result.faultBits);
            values.put("dtc"+group+"_state_mask",(double)result.stateBits);
            values.put("dtc"+group+"_unknown_mask",(double)result.unknownBits);
            values.put("dtc"+group+"_qualified",result.verified?1.0:0.0);
            values.put("dtc"+group+"_not_used",result.notUsed?1.0:0.0);
        }
    }
    private static void check(byte[] f) {
        if (f != null && (f.length == 0 || f.length > 255 || Hex.u(f[0]) != f.length))
            throw new IllegalArgumentException("Invalid ROSCO length");
    }
    private static boolean has(byte[] f, int i) { return f != null && i < f.length; }
    private void temp(String k, byte[] f, int i) {
        if (has(f, i)) { int raw = Hex.u(f[i]); if (raw > 0 && raw < 250) values.put(k, (double)(raw - 55)); }
    }
    private void single(String k, byte[] f, int i, double scale) { if (has(f,i)) values.put(k, Hex.u(f[i])*scale); }
    private void scaled(String k,byte[] f,int i,double factor,double bias){
        if(has(f,i))values.put(k,Hex.u(f[i])*factor+bias);
    }
    private void percentage(String k,byte[] f,int i){
        if(has(f,i)&&Hex.u(f[i])<=100)single(k,f,i,1);
    }
    private static boolean oneBit(int n){return (n&(n-1))==0;}
    private static int unsignedWord(byte[] f,int i){return (Hex.u(f[i])<<8)|Hex.u(f[i+1]);}
    // Invert the MEMS 1.9 wire quantizer. Do not invent a unique angle
    // when several half-degree values fit the two transmitted octets.
    private void ignitionAdjustment19(byte[] a,byte[] b){
        if(!has(b,18))return;
        int raw=Hex.u(b[18]),minimum=0,maximum=128;
        if(has(a,21)&&Hex.u(a[21])<=102){
            int magnitude=Hex.u(a[21]);
            minimum=(magnitude*256+203)/204;
            maximum=Math.min(128,((magnitude+1)*256+203)/204-1);
        }
        int low=129,high=-129;
        for(int ram=0;ram<=255;ram++){
            if(((-ram*191/256-113)&255)!=raw)continue;
            int n=128-ram;
            if(Math.abs(n)<minimum||Math.abs(n)>maximum)continue;
            low=Math.min(low,n);high=Math.max(high,n);
        }
        if(low<=high){
            values.put("ignition_adjustment_min_deg",low*0.5);
            values.put("ignition_adjustment_max_deg",high*0.5);
            if(low==high)values.put("ignition_adjustment_deg",low*0.5);
        }
    }
    private void word(String k, byte[] f, int i, double scale) { if(has(f,i+1)) values.put(k, ((Hex.u(f[i])<<8)|Hex.u(f[i+1]))*scale); }
    private void fault(int group, byte[] f, int i) { if(has(f,i)){dtcBytes.put(group,Hex.u(f[i]));values.put("dtc"+group+"_raw",(double)Hex.u(f[i]));} }
    public Map<String, Double> values() { return Collections.unmodifiableMap(values); }
    public RoscoDtc.Group dtcGroup(int group){return RoscoDtc.decode(group,dtcBytes.get(group),profile,firmwareName);}
    public Map<Integer, Integer> dtcBytes() { return Collections.unmodifiableMap(dtcBytes); }
}
