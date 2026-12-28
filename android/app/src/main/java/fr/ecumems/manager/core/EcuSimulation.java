package fr.ecumems.manager.core;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Deterministic fictional engine data for a UI demonstration only.
 * No transport, commands, ECU identities, protocol frames or persistent session.
 */
public final class EcuSimulation {
    private EcuSimulation(){}
    private static double seconds(long elapsedMs){return Math.max(0L,elapsedMs)/1000d;}

    public static boolean exampleFault(long elapsedMs){
        double phase=seconds(elapsedMs)%32.0;
        // A clearly labelled demonstration fault, never an actual diagnostic code.
        return phase>=22.0&&phase<27.0;
    }

    public static Map<String,Double> sample(int family,long elapsedMs){
        if(family<0||family>3)throw new IllegalArgumentException("Engine family");
        double t=seconds(elapsedMs),phase=t%32d;
        // Idle, progressive acceleration, descent to idle and another short rise.
        double load=phase>=4&&phase<15?Math.sin(Math.PI*(phase-4)/11):
                    phase>=16&&phase<22?.62*Math.sin(Math.PI*(phase-16)/6):0;
        double rpm=Math.round(850+35*Math.sin(t*1.6)+2650*load);
        double throttle=4+63*load, map=32+56*load+1.6*Math.sin(t*.8);
        double coolant=78+Math.min(11,t*.055)+.6*Math.sin(t*.12);
        double intake=28+4*load+1.1*Math.sin(t*.35),battery=13.85+.22*Math.sin(t*.45)+.13*load;
        double trim=3.5*Math.sin(t*.9),lambda=480+310*Math.sin(t*2.15);
        double dwell=2.8+.65*load+.13*Math.sin(t*.8),iac=35+42*load+3*Math.sin(t*.65);
        double advance=10+23*load+1.3*Math.sin(t*.5),injection=2.1+5.4*load+.16*Math.sin(t*1.1);
        Map<String,Double> v=new LinkedHashMap<>();
        v.put("rpm",rpm);v.put("coolant_c",coolant);v.put("intake_c",intake);
        v.put("map_kpa",map);v.put("throttle_mv",50*throttle);
        v.put("lambda_feedback_percent",family>=2?100+trim:trim);
        v.put("lambda_mv",family==2?lambda*4.5:lambda);
        if(family!=3){
            v.put("battery_v",battery);v.put("idle_steps",iac);
            v.put("throttle_closed",load<.02?1d:0d);v.put("closed_loop",1d);
            v.put("injection_calculated1_ms",injection);v.put("injection_base1_ms",injection/(1+.08*load));
            v.put("injection_transient_state",load>.05?2d:0d);
            if(family==2){v.put("rpm_error",rpm-850);v.put("ignition_advance_deg",advance);v.put("injection_transient_percent",8*load);
                v.put("injection_adaptation_us",trim*35);v.put("idle_learned_base_steps",35d);v.put("idle_target_correction_rpm",trim*4);v.put("ignition_correction_deg",trim*.45);}
            else{v.put("idle_deviation_rpm",Math.abs(rpm-850));v.put("idle_switch_raw",load<.02?0d:1d);v.put("crank_signal_raw",16d);v.put("lambda_status_raw",1d);v.put("mode4_injection_transient_ms",injection-injection/(1+.08*load));}
            if(family<2){
                v.put("coil_us",dwell*1000);v.put("ignition_advance_deg",advance);
                v.put("ignition_adjustment_deg",trim*.45);
                v.put("idle_base_steps",35d);v.put("idle_hot_steps",32d);
                v.put("idle_signed_rpm",rpm-850);v.put("air_fuel_ratio",14.7+trim*.08);
                v.put("injection_correction_us",trim*35);
                v.put("canister_duty_percent",20+35*load);
                v.put("fan_request",coolant>=89?1d:0d);
            }else{
                v.put("map_acquired_kpa",map);v.put("throttle_deg",throttle*.9);
                v.put("lambda_o2_raw",lambda*4.5);v.put("coil1_ms",dwell);
                v.put("injection_calculated1_ms",injection);
                v.put("injection_calculated2_ms",injection*.99);
                v.put("oil_c",coolant+3);v.put("ambient_c",22d);v.put("fuel_temp_c",29+load);
            }
        }else{
            // Preserve the established MEMS 3 display scope: no added gauges.
            v.put("coil1_us",dwell*1000);v.put("coil2_us",dwell*1010);
        }
        return Collections.unmodifiableMap(v);
    }
}
