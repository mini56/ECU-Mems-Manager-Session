package fr.ecumems.manager.core;

import java.util.Map;

/** Common 61 responses from desktop mems2jprotocol.h::decodeMeasurement.
 * No assumed bank, cylinder count, physical output state or firmware allowlist. */
public final class Mems2jMeasurements {
    private Mems2jMeasurements(){}
    public enum Group {
        BASIC("Mesures principales"),INJECTION("Injection"),INPUTS("Entrées et synchronisation"),
        OUTPUTS("Demandes de sorties"),ADAPTATIONS("Adaptations et distribution"),RAM_POWERTRAIN("Injection / allumage internes (RAM)"),RAM_STRATEGIES("Stratégies et états internes (RAM)"),RAM_IDLE("Lambda, ralenti et purge internes (RAM)");
        public final String label;
        Group(String label){this.label=label;}
        @Override public String toString(){return label;}
        public boolean ram(){return this==RAM_POWERTRAIN||this==RAM_STRATEGIES||this==RAM_IDLE;}
        int[] requests(){
            switch(this){
                case INJECTION:return new int[]{0x0c,0x0d};
                case INPUTS:return new int[]{0x0f,0x11,0x13,0x14};
                case OUTPUTS:return new int[]{0x15,0x16,0x20};
                case ADAPTATIONS:return new int[]{0x12,0x21,0x25,0x35,0x3a};
                default:return new int[]{};
            }
        }
    }
    private static void word(Map<String,Double> values,String key,byte[] p,int offset,double factor,double bias){
        if(p.length>=offset+2)values.put(key,(short)KwpCodec.word(p,offset)*factor+bias);
    }
    private static void raw(Map<String,Double> values,String key,byte[] p,int offset){
        if(p.length>=offset+2)values.put(key,(double)KwpCodec.word(p,offset));
    }
    private static void flag(Map<String,Double> v,String key,int x,int bit,boolean invert){v.put(key,(((x>>bit)&1)!=0)^invert?1.0:0.0);}
    public static void decode(int id,byte[] p,Map<String,Double> v){
        if(p==null||p.length<2||p.length>255||Hex.u(p[0])!=0x61||Hex.u(p[1])!=id)return;
        switch(id){
            case 0x00:
                String[] temperatures={"coolant_c","coolant_acquired_c","oil_c","oil_acquired_c","intake_c","intake_acquired_c","ambient_c","ambient_acquired_c","fuel_temp_c","fuel_acquired_c"};
                for(int i=0;i<temperatures.length;i++)word(v,temperatures[i],p,2+2*i,0.1,-273.2);break;
            case 0x01:word(v,"coolant_c",p,2,0.1,-273.2);break;
            case 0x02:word(v,"oil_c",p,2,0.1,-273.2);break;
            case 0x03:word(v,"intake_c",p,2,0.1,-273.2);break;
            case 0x04:word(v,"ambient_c",p,2,0.1,-273.2);break;
            case 0x05:word(v,"fuel_temp_c",p,2,0.1,-273.2);break;
            case 0x06:
                word(v,"map_kpa",p,2,0.01,0);word(v,"map_acquired_kpa",p,4,0.01,0);
                word(v,"throttle_deg",p,6,0.01,0);word(v,"throttle_mv",p,8,1,0);word(v,"rpm",p,10,1,0);break;
            case 0x07:word(v,"map_kpa",p,2,0.01,0);break;
            case 0x08:word(v,"throttle_deg",p,2,0.01,0);break;
            case 0x09:word(v,"rpm",p,2,1,0);break;
            case 0x0a:
                word(v,"lambda_feedback_percent",p,2,0.01,0);word(v,"lambda_mv",p,4,1,0);raw(v,"lambda_o2_raw",p,4);
                word(v,"lambda_acquired_v",p,6,0.001,0);word(v,"lambda_other_correction_percent",p,8,0.01,0);raw(v,"lambda_offset10_raw",p,10);
                word(v,"lambda2_acquired_v",p,12,0.001,0);word(v,"rpm",p,14,1,0);break;
            case 0x0b:{
                int coils=p.length==21?3:2;
                for(int i=0;i<coils;i++){
                    int pos=2+2*i;raw(v,"coil"+(i+1)+"_raw",p,pos);
                    if(p.length>=pos+2&&KwpCodec.word(p,pos)<0x8000){
                        word(v,"coil"+(i+1)+"_ms",p,pos,0.002,0);if(i==0)word(v,"coil_us",p,pos,2,0);
                    }
                }
                if(p.length==15||p.length==21)for(int i=0;i<coils*2;i++)word(v,"ignition_calculated"+(i+1)+"_deg",p,2+2*coils+2*i,0.1,0);
                break;
            }
            case 0x0c:
                word(v,"injection_interval_deg",p,2,0.1,0);
                for(int i=0;i<(p.length==30?6:4);i++){
                    int offset=4+4*i;if(p.length<offset+4)break;
                    long data=((long)KwpCodec.word(p,offset)<<16)|KwpCodec.word(p,offset+2);
                    v.put("injector"+(i+1)+"_raw",(double)data);v.put("injection_calculated"+(i+1)+"_ms",((int)data)*0.001);
                }
                if(p.length==22||p.length==30)word(v,"injection_deadtime_ms",p,p.length-2,0.001,0);break;
            case 0x0d:if(p.length>=3)v.put("vehicle_speed_kmh",(double)Hex.u(p[2]));break;
            case 0x0f:
                if(p.length>=3){
                    int x=Hex.u(p[2]);v.put("input_status_raw",(double)x);
                    String[] keys={"throttle_closed","ignition_on","fan_request_input","ac_requested","drive_neutral_input","security_input_high","kick_down_request"};
                    for(int i=0;i<keys.length;i++)flag(v,keys[i],x,i,i==0);
                }break;
            case 0x10:word(v,"battery_v",p,2,0.001,0);word(v,"battery_acquired_v",p,4,0.001,0);break;
            case 0x11:
                if(p.length>=3){int x=Hex.u(p[2]);flag(v,"primary_sync",x,0,true);flag(v,"secondary_sync",x,1,true);flag(v,"sync_loss_logged",x,2,false);}
                word(v,"cam_position",p,3,1,0);word(v,"crank_position_deg",p,5,10,0);break;
            case 0x12:word(v,"idle_steps",p,2,0.5,0);break;
            case 0x13:if(p.length>=3){int x=Hex.u(p[2]);flag(v,"closed_loop",x,0,false);flag(v,"lambda_feedback_bit1",x,1,false);}break;
            case 0x14:if(p.length>=3){
                int x=Hex.u(p[2]);v.put("engine_status_raw",(double)x);
                flag(v,"idle_control_closed_loop",x,0,false);flag(v,"engine_cranking",x,3,false);flag(v,"engine_started",x,4,false);
                flag(v,"engine_stopped",x,5,false);flag(v,"fuel_overrun_cutoff",x,6,false);flag(v,"fuel_high_speed_cutoff",x,7,false);
            }break;
            case 0x15:{
                raw(v,"output_status_raw",p,2);
                String[] keys={"extended_powerdown","fuel_pump","mil","ac","radiator_fan","auxiliary_fan","oxygen_heater1","vis1","vis2","engine_bay_fan","cruise_disable"};
                for(int i=0;i<keys.length;i++){int offset=i<8?3:2;if(p.length>offset)flag(v,"output_request_"+keys[i],Hex.u(p[offset]),i%8,false);}
                break;
            }
            case 0x16:word(v,"purge_requested_percent",p,2,0.01,0);break;
            case 0x20:
                if(p.length>=6){
                    long x=((long)KwpCodec.word(p,2)<<16)|KwpCodec.word(p,4);v.put("features_raw",(double)x);
                    int[] bits={1,2,3,4,5,6,8,9,10,11,12,13,14,15,16,17,19,23};
                    String[] keys={"two_banks","bay_warning","automatic","vvc","vis","six_cylinders","lambda_heaters","oil_sensor","fuel_sensor","ambient_sensor","full_adaptation","purge","bay_fan","cruise_disable","twin_speed_fan","radiator_fan","speed_sensor","pwm_gauge"};
                    for(int i=0;i<bits.length;i++)if(bits[i]!=16||(((x>>16)^(x>>18))&1)==0)v.put("feature_"+keys[i],(double)((x>>bits[i])&1));
                }break;
            case 0x21:word(v,"rpm_error",p,2,1,0);break;
            case 0x25:
                raw(v,"cam_raw",p,2);
                if(p.length==10){word(v,"vvc_requested_period_deg",p,2,0.1,0);word(v,"vvc_measured_period_deg",p,4,0.1,0);word(v,"vvc_start_angle_deg",p,6,0.1,0);word(v,"vvc_end_angle_deg",p,8,0.1,0);}
                break;
            case 0x35:word(v,"purge_diag_v",p,2,0.001,0);word(v,"vis1_diag_v",p,4,0.001,0);break;
            case 0x3a:
                word(v,"ignition_correction_deg",p,2,0.1,0);word(v,"idle_target_correction_rpm",p,4,1,0);word(v,"injection_adaptation_us",p,6,1,0);
                if(p.length==10)word(v,"injection_adaptation2_us",p,8,1,0);break;
            default:break;
        }
    }
}
