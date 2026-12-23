package fr.ecumems.manager.core;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/** One acquisition cycle; fields not freshly received do not exist. */
public final class KwpSample {
    private final Map<String,Double> values=new LinkedHashMap<>();
    private final StringBuilder evidence=new StringBuilder();
    private final boolean mems3;
    private String faults="--";
    public final long receivedAtMs=System.currentTimeMillis();
    public KwpSample(boolean mems3){this.mems3=mems3;}
    public Map<String,Double> values(){return Collections.unmodifiableMap(values);}
    public String evidence(){return evidence.toString();}
    public String faults(){return faults;}
    private void word(String key,byte[] p,int offset,double factor,double bias){
        if(p.length>=offset+2){
            int n=KwpCodec.word(p,offset);
            int raw=mems3?n:(short)n; // desktop MEMS2J common words are signed
            values.put(key,raw*factor+bias);
        }
    }
    public void receipt(byte[] request,byte[] payload){
        if(evidence.length()>0)evidence.append('\n');
        evidence.append(Hex.of(request)).append(" → ").append(payload==null?"absent":Hex.of(payload));
        if(payload==null||payload.length<1||Hex.u(payload[0])==0x7f)return;
        if(mems3&&Hex.u(request[0])==0x18&&Hex.u(payload[0])==0x58){
            StringBuilder result=new StringBuilder();
            for(int i=2;i+2<payload.length;i+=3){
                if(result.length()>0)result.append('\n');
                result.append(Hex.of(new byte[]{payload[i],payload[i+1]}))
                    .append(" · état ").append(Hex.of(new byte[]{payload[i+2]})); // retain raw code/status
            }
            if(payload.length<2||(payload.length-2)%3!=0)result.append("\nRéponse partielle");
            else if(result.length()==0)result.append("Aucun enregistrement DTC reçu");
            faults=result.toString();return;
        }
        if(request.length<2||payload.length<2||Hex.u(payload[0])!=0x61||payload[1]!=request[1])return;
        int id=Hex.u(request[1]);
        if(!mems3&&id==0x19){faults="61 19 : "+Hex.of(payload);return;}
        double bias=mems3?-273.0:-273.2;
        switch(id){
            case 0x00:
                word("coolant_c",payload,2,0.1,bias);
                word("oil_c",payload,6,0.1,bias);
                word("intake_c",payload,10,0.1,bias);
                if(!mems3){word("ambient_c",payload,14,0.1,bias);word("fuel_temp_c",payload,18,0.1,bias);}
                break;
            case 0x01: if(!mems3)word("coolant_c",payload,2,0.1,bias);break;
            case 0x03: if(!mems3)word("intake_c",payload,2,0.1,bias);break;
            case 0x06:
                word("map_kpa",payload,2,0.01,0);
                if(!mems3)word("throttle_deg",payload,6,0.01,0);
                word("throttle_mv",payload,8,1,0);
                word("rpm",payload,10,1,0);break;
            case 0x07: if(!mems3)word("map_kpa",payload,2,0.01,0);break;
            case 0x08: if(!mems3)word("throttle_deg",payload,2,0.01,0);break;
            case 0x09: if(!mems3)word("rpm",payload,2,1,0);break;
            case 0x0A:
                word("lambda_feedback_percent",payload,2,0.01,0);
                word("lambda_mv",payload,4,1,0);
                if(!mems3)word("rpm",payload,14,1,0);
                break;
            case 0x0B:
                if(mems3)word("coil_us",payload,2,1,0);
                else if(payload.length>=4&&KwpCodec.word(payload,2)<0x8000)word("coil_us",payload,2,2,0);
                break;
            case 0x10: if(!mems3)word("battery_v",payload,2,0.001,0);break;
            case 0x21: if(mems3)word("rpm_deviation_raw",payload,2,1,0);break;
            default: break; // evidence remains available
        }
    }
}
