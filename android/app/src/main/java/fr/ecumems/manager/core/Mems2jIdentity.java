package fr.ecumems.manager.core;

import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/** 61 0E / 32 / 33: firmware evidence is never a condition for ordinary reads. */
public final class Mems2jIdentity {
    private Mems2jIdentity(){}
    static String candidate(int id,byte[] p){
        if(p==null||p.length<2||Hex.u(p[0])!=0x61||Hex.u(p[1])!=id)return "";
        byte[] raw=new byte[8];
        if(id==0x0e&&p.length>=18){
            for(int i=0;i<8;i++){if(p[2+i*2]!=p[3+i*2])return "";raw[i]=p[2+i*2];}
        }else if(id==0x32&&p.length>=10)System.arraycopy(p,2,raw,0,8);
        else if(id==0x33&&p.length>=18)System.arraycopy(p,10,raw,0,8);
        else return "";
        for(byte b:raw)if(Hex.u(b)<0x20||Hex.u(b)>0x7e)return "";
        return new String(raw,StandardCharsets.US_ASCII).trim().toUpperCase(Locale.ROOT);
    }
    public static final class Result {
        public final String display,consistent;
        public final int candidates;
        Result(String display,String consistent,int candidates){this.display=display;this.consistent=consistent;this.candidates=candidates;}
        public String description(){return candidates==0?"Session confirmée · identification ROM non reçue":consistent.isEmpty()?"ROM discordantes · "+(display.isEmpty()?"aucune identité concordante":display+" (majorité)"):"ROM "+consistent+" · "+candidates+" source(s) concordante(s)";}
    }
    public static Result compare(byte[] a,byte[] b,byte[] c){
        List<String> names=new ArrayList<>();String[] raw={candidate(0x0e,a),candidate(0x32,b),candidate(0x33,c)};
        for(String name:raw)if(!name.isEmpty())names.add(name);
        if(names.isEmpty())return new Result("","",0);
        String first=names.get(0);boolean same=true;
        for(String name:names)if(!name.equals(first))same=false;
        if(same)return new Result(first,first,names.size());
        for(String name:names){int count=0;for(String item:names)if(item.equals(name))count++;if(count>=2)return new Result(name,"",names.size());}
        return new Result("","",names.size());
    }
    /** Only map the current decoded receipt, with demonstrated identity/configuration. */
    static void lambda(Result identity,Map<String,Double> values){
        String name=identity==null?"":identity.consistent;
        boolean twoBank=name.equals("KMJ7P003")||name.equals("KMJ7V001")||Double.valueOf(1).equals(values.get("feature_two_banks"));
        boolean average=name.equals("ADJMP002")||name.equals("ADJMP003")||name.equals("KSJBI009")||name.equals("KSJBP005")||name.equals("KSJBP007");
        Double neutral=values.get("lambda_other_correction_percent");
        if(twoBank){
            if(neutral!=null)values.put("lambda_bank2_feedback_percent",neutral);
            Double raw=values.get("lambda_offset10_raw");
            if(raw!=null)values.put("lambda_bank2_voltage_v",(short)raw.intValue()*0.001);
            Double bit=values.get("lambda_feedback_bit1");if(bit!=null)values.put("lambda_bank2_closed_loop",bit);
        }else if(average&&neutral!=null)values.put("lambda_bank1_average_percent",neutral);
    }
}
