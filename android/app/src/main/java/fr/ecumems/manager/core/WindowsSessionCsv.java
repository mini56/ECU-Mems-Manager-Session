package fr.ecumems.manager.core;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.charset.CodingErrorAction;
import java.text.*;
import java.util.*;

/** Read-only, bounded-memory replay of Windows numeric and structured receipt CSVs. */
public final class WindowsSessionCsv{
    private WindowsSessionCsv(){}
    private static final int LIMIT=256*1024,MAX_KEYS=1024;
    private static final String RECEIVED="# RECEIVED_JSON=";
    private static final Set<String> SPECIAL=new HashSet<>(Arrays.asList(
      "lambda_fault1_present","lambda_fault1_logged","lambda_fault2_present","lambda_fault2_logged","lambda_fitted1","lambda_fitted2",
      "intake_air_backup_active","ambient_air_failure_flag","map_range_backup_logged","map_variation_backup_logged","map_backup_active",
      "engine_failed_start","crank_missing_tooth_validation_failed","crank_missing_tooth_interval_invalid","cam_signal_ok","cam_sync_loss_detected",
      "idle_control_abort_flag","adaptation_disabled_fault_flag","ecu_serial_noise_flag","ecu_serial_data_loss_flag","ecu_serial_frame_error_flag",
      "ecu_serial_unexpected_interrupt_flag","ecu_message_contents_error_flag","ecu_tx_buffer_loss_flag","ecu_saved_data_defaults_warning",
      "ecu_saved_data_not_latest_warning","idle_learning_phase","idle_learning_authorized","iac_monitor_pass_signal","iac_monitor_abort_signal",
      "iac_monitor_phase","idle_learned_base_steps","throttle_strategy_state","map_strategy_state","fuel_cranking_inhibited","ignition_coil_stop_request",
      "ecu_immobilised","iac_force_requested","iac_lock_requested","iac_forced_position_steps","iac_selected_position_steps","iac_commanded_position_steps",
      "iac_moving","diagnostic_fuel_disable","diagnostic_ignition_disable","purge_applied_percent","purge_output_requested","purge_on_time_ms","purge_off_time_ms"));
    private static final Set<String> VARIANT=new HashSet<>(Arrays.asList("lambda_bank2_feedback_percent","lambda_bank2_voltage_v","lambda_bank2_closed_loop","lambda_bank1_average_percent"));
    private static final String[] NA_STEM={"ambient","fuel","pn","ac","idle_amplitude","idle_signed","idle_hot","learn_voltage","throttle_voltage","ignition_off","injection_time","idle_base","idle_error","tps_ref1","tps_ref2","tps_ref3","tps_ref4","learn_count","throttle_angle","lambda","lambda_fault","closed_loop","ignition_on","fan_request","ignition_adjustment","ignition_adjustment_min","ignition_adjustment_max","idle_contact","lambda_correction","pn_input"};
    private static final String[] NA_VALUE={"ambient_c","fuel_c","pn_active","ac_request","idle_amplitude_rpm","idle_signed_rpm","idle_hot_steps","learn_voltage_v","throttle_voltage_v","ignition_off","injection_time_us","idle_base_steps","idle_error_rpm","tps_ref1_tps","tps_ref2_tps","tps_ref3_tps","tps_ref4_tps","learn_count","throttle_angle_deg","lambda_mv","lambda_fault","closed_loop","ignition_on","fan_request","ignition_adjustment_deg","ignition_adjustment_min_deg","ignition_adjustment_max_deg","idle_contact","lambda_correction_percent","pn_input"};
    public static SessionAnalysis.RowSource source(CommunicationText.Source in){return row->read(in,row);}
    private static String line(Reader in)throws IOException{
        StringBuilder s=new StringBuilder();int ch;
        while((ch=in.read())!=-1&&ch!='\n'){if(s.length()>=LIMIT||ch==0)throw new IOException("Invalid or oversized CSV record");s.append((char)ch);}
        return ch<0&&s.length()==0?null:s.toString().trim();
    }
    private static char separator(String s){int comma=0,semi=0,tab=0;boolean q=false;for(int i=0;i<s.length();i++){char c=s.charAt(i);if(c=='"')q=!q;else if(!q){if(c==',')comma++;if(c==';')semi++;if(c=='\t')tab++;}}return semi>comma&&semi>=tab?';':tab>comma&&tab>semi?'\t':',';}
    private static List<String> fields(String s,char sep)throws IOException{
        ArrayList<String> a=new ArrayList<>();StringBuilder b=new StringBuilder();boolean q=false;
        for(int i=0;i<s.length();i++){char c=s.charAt(i);if(c=='"'){if(q&&i+1<s.length()&&s.charAt(i+1)=='"'){b.append('"');i++;}else q=!q;}else if(c==sep&&!q){a.add(b.toString().trim());b.setLength(0);}else b.append(c);if(a.size()>=MAX_KEYS)throw new IOException("Too many fields");}
        if(q)throw new IOException("Unclosed quotation");a.add(b.toString().trim());return a;
    }
    private static boolean timeKey(String k){k=k.toLowerCase(Locale.ROOT);return k.startsWith("time")||k.startsWith("temps")||k.startsWith("date")||k.startsWith("heure");}
    private static boolean plot(String k){return k.matches("[A-Za-z0-9][A-Za-z0-9_ .()/%-]{0,119}")&&!k.endsWith("_received_at")&&!k.endsWith("_availability")&&!k.equals("na_sample_valid")&&!k.equals("na_timestamp")&&!k.equals("frame80_raw")&&!k.equals("frame7d_raw")&&!k.equals("faults_raw")&&!k.equals("ecu_self_test_ram_positive_flag")&&!k.equals("ecu_self_test_read_guard");}
    private static Double numeric(Object o){if(o==null||o instanceof Boolean||o instanceof Map||o instanceof List)return null;String s=o.toString().trim().replace(',','.');if(!s.matches("[+-]?(?:\\d+(?:\\.\\d*)?|\\.\\d+)(?:[eE][+-]?\\d+)?"))return null;try{double x=Double.parseDouble(s);return Double.isFinite(x)?x:null;}catch(NumberFormatException e){return null;}}
    private static long integer(Object o){if(o==null)return -1;try{String s=o.toString();return s.length()<=64?new java.math.BigDecimal(s).longValueExact():-1;}catch(ArithmeticException|NumberFormatException e){return -1;}}
    private static boolean bool(Object o){return Boolean.TRUE.equals(o)||"true".equalsIgnoreCase(String.valueOf(o))||"1".equals(String.valueOf(o));}
    @SuppressWarnings("unchecked") private static Map<String,Object> map(Object o){return o instanceof Map?(Map<String,Object>)o:Collections.emptyMap();}
    private static byte[] hex(Object o){try{return o==null?null:Interactive2j.parse(o.toString());}catch(IllegalArgumentException e){return null;}}
    private static byte[] packet(Object o){byte[] b=hex(o);return b!=null&&Hex.u(b[0])==b.length?b:null;}
    private static String cell(List<String> cells,Map<String,Integer> idx,String key){int i=idx.getOrDefault(key,-1);return i>=0&&i<cells.size()?cells.get(i):"";}
    private static boolean emit(SessionAnalysis.Row row,long time,String family,String key,double value){return time>=0&&Double.isFinite(value)&&row.accept(time,new SessionAnalysis.Key(family,key),value);}
    private static final class Clock{
        long days=0,prior=-1;
        long parse(String s,boolean ms,boolean structured){
            if(s.matches("\\d{2}:\\d{2}:\\d{2}(?:\\.\\d{1,3})?")){
                if(s.contains(".")){int dot=s.indexOf('.');s=s.substring(0,dot+1)+(s.substring(dot+1)+"000").substring(0,3);}
                long t=date(s,s.contains(".")?"HH:mm:ss.SSS":"HH:mm:ss",TimeZone.getTimeZone("UTC"));if(t<0)return -1;
                if(prior>=0&&prior-t>43200000)days+=86400000;prior=t;return days+t;
            }
            if(s.contains("T")||s.contains(" ")){
                String v=s.replace(' ','T');int dot=v.indexOf('.');if(dot>=0){int end=dot+1;while(end<v.length()&&Character.isDigit(v.charAt(end)))end++;if(end==dot+1)return -1;v=v.substring(0,dot+1)+(v.substring(dot+1,end)+"000").substring(0,3)+v.substring(end);}
                for(String f:new String[]{"yyyy-MM-dd'T'HH:mm:ss.SSSXXX","yyyy-MM-dd'T'HH:mm:ssXXX","yyyy-MM-dd'T'HH:mm:ss.SSSZ","yyyy-MM-dd'T'HH:mm:ssZ","yyyy-MM-dd'T'HH:mm:ss.SSS","yyyy-MM-dd'T'HH:mm:ss"}){long t=date(v,f,TimeZone.getDefault());if(t>=0)return t;}return -1;
            }
            if(structured&&!ms)return -1;Double n=numeric(s);if(n==null||n<0)return -1;double t=ms?n:n*1000;return t<=1e15?Math.round(t):-1;
        }
        long date(String s,String format,TimeZone z){SimpleDateFormat f=new SimpleDateFormat(format,Locale.ROOT);f.setLenient(false);f.setTimeZone(z);ParsePosition p=new ParsePosition(0);Date v=f.parse(s,p);return v==null||p.getIndex()!=s.length()?-1:v.getTime();}
    }
    private static final class Prior{final long at,seq;final double value;Prior(long a,long s,double v){at=a;seq=s;value=v;}}
    private static boolean qualified(String key,Map<String,Object> e,String rom,boolean match){
        boolean special=SPECIAL.contains(key)||key.startsWith("idle_test_");
        if(!special&&!VARIANT.contains(key))return true;
        Map<String,Object> a=map(e.get("_measurement_available"));
        if(!match||bool(e.get("_terminal_receipt"))||bool(e.get("_clear_acknowledged"))||!map(e.get("_received")).containsKey(key)||a.containsKey(key)&&!bool(a.get(key)))return false;
        if(special)return !rom.isEmpty()&&map(e.get("_ram_field_addresses")).containsKey(key);
        if(!bool(a.get(key)))return false;
        if(key.equals("lambda_bank1_average_percent"))return Arrays.asList("ADJMP002","ADJMP003","KSJBI009","KSJBP005","KSJBP007").contains(rom);
        return rom.equals("KMJ7P003")||rom.equals("KMJ7V001")||bool(e.get("feature_two_banks"))&&integer(map(e.get("_received_at")).get("feature_two_banks"))>0&&bool(a.get("feature_two_banks"));
    }
    private static long read(CommunicationText.Source src,SessionAnalysis.Row row)throws IOException{
        InputStream input=src.open();if(input==null)throw new IOException("Document unavailable");
        try(Reader rd=new BufferedReader(new InputStreamReader(input,StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)),32768)){
            String l,sourceFamily="CSV",firmware="",ecuId="";boolean structured=false,na=false;
            List<String> headers=null;char sep=',';String time="";
            for(int j=0;j<4096&&(l=line(rd))!=null;j++){
                if(l.startsWith("\uFEFF"))l=l.substring(1).trim();if(l.isEmpty())continue;
                if(l.equals("# STRUCTURED_SCHEMA=1")){structured=true;continue;}if(l.equals("# MEMS16NA_SCHEMA=2")||l.equals("# MEMS80_7D_SCHEMA=3")){na=true;continue;}
                if(l.startsWith("# FAMILY=")){String f=l.substring(9);if(f.matches("[A-Za-z0-9_]{1,60}"))sourceFamily=f;continue;}
                if(l.startsWith("# ECU_ID=")){ecuId=l.substring(9);continue;}if(l.startsWith("# FIRMWARE=")){firmware=l.substring(11);continue;}
                if(l.startsWith("# FIRMWARE_HEX=")){byte[] f=hex(l.substring(15));if(f!=null&&f.length==8)firmware=new String(f,StandardCharsets.ISO_8859_1);continue;}
                String h=l.startsWith("#")?l.substring(1).trim():l;char c=separator(h);List<String> a=fields(h,c);if(a.size()<2)continue;
                if(na&&a.contains("na_timestamp"))time="na_timestamp";else if(timeKey(a.get(0)))time=a.get(0);else continue;
                headers=a;sep=c;break;
            }
            if(headers==null)throw new IOException("No Windows measurement header");
            Map<String,Integer> idx=new LinkedHashMap<>();for(int i=0;i<headers.size();i++)if(headers.get(i).isEmpty()||idx.put(headers.get(i),i)!=null)throw new IOException("Duplicate/empty CSV header");
            boolean nativeRows=headers.equals(Arrays.asList("date_ms","famille","mesure","valeur")),twoj=structured&&sourceFamily.equals("MEMS2J");
            if(na&&(!idx.containsKey("na_sample_valid")||!idx.containsKey("na_frame80_hex")||!idx.containsKey("na_frame7d_hex")))throw new IOException("Incomplete frame replay header");
            String family="WINDOWS_"+(na&&sourceFamily.equals("CSV")?"NA":sourceFamily);
            Map<String,Prior> prior=new HashMap<>();Clock clock=new Clock();Map<String,Object> evidence=Collections.emptyMap();boolean bad=false;long ignored=0,rows=0;
            while((l=line(rd))!=null){
                if((++rows&63)==0&&Thread.currentThread().isInterrupted())throw new InterruptedIOException();
                if(l.isEmpty())continue;
                if(l.startsWith(RECEIVED)&&structured){try{evidence=Json.parse(l.substring(RECEIVED.length()));bad=false;}catch(IOException e){evidence=Collections.emptyMap();bad=true;}continue;}
                if(l.startsWith("#"))continue;
                Map<String,Object> e=evidence;evidence=Collections.emptyMap();if(bad){bad=false;ignored++;continue;}
                List<String> cells;try{cells=fields(l,sep);}catch(IOException x){ignored++;continue;}if(cells.size()<2||cells.size()>headers.size()){ignored++;continue;}
                long at=clock.parse(cell(cells,idx,time),time.equalsIgnoreCase("date_ms"),structured||na);if(at<0){ignored++;continue;}
                boolean any=false;
                if(nativeRows){String f=cell(cells,idx,"famille"),key=cell(cells,idx,"mesure");Double n=numeric(cell(cells,idx,"valeur"));if(n!=null&&f.matches("[A-Za-z0-9_]{1,60}")&&plot(key))any=emit(row,at,"WINDOWS_"+f,key,n);}
                else if(na){
                    String valid=cell(cells,idx,"na_sample_valid"),aText=cell(cells,idx,"na_frame80_hex"),bText=cell(cells,idx,"na_frame7d_hex");
                    byte[] a=packet(aText),b=packet(bText);
                    if(!valid.equals("0")&&!valid.equals("1")||valid.equals("0")&&a!=null&&b!=null||!aText.isEmpty()&&a==null||!bText.isEmpty()&&b==null){ignored++;continue;}
                    if(a!=null||b!=null){byte[] id=hex(ecuId);if(id!=null&&id.length!=4)id=null;RoscoSample sample=new RoscoSample(a,b,sourceFamily.equals("MEMS19"),at,id==null?"":firmware,id);
                        for(Map.Entry<String,Double> v:sample.values().entrySet())any|=emit(row,at,family+"_DECODED",v.getKey(),v.getValue());}
                    boolean recorded=valid.equals("0")&&aText.isEmpty()&&bText.isEmpty()||valid.equals("1")&&a!=null&&b!=null;
                    for(String key:headers){if(!plot(key)||key.equals(time))continue;Double n=numeric(cell(cells,idx,key));if(n==null)continue;
                        if(key.endsWith("_value")){String stem=null;for(int k=0;k<NA_VALUE.length;k++)if(key.equals("na_"+NA_VALUE[k]+"_value")){stem=NA_STEM[k];break;}
                            if(stem==null||!recorded||!cell(cells,idx,"na_"+stem+"_availability").equals("available"))continue;
                        }else if(!key.endsWith("_raw")&&!key.startsWith("80x")&&!key.startsWith("7dx")&&!key.endsWith("_bits"))continue;
                        any|=emit(row,at,family+"_RECORDED",key,n);}
                }else{
                    Map<String,Object> times=map(e.get("_received_at")),seqs=map(e.get("_measurement_field_sequence")),available=map(e.get("_measurement_available")),packets=map(e.get("_measurement_packets"));
                    String rom=twoj?Mems2jIdentity.compare(hex(packets.get("0E")),hex(packets.get("32")),hex(packets.get("33"))).consistent:"";
                    LinkedHashSet<String> keys=new LinkedHashSet<>(headers);if(structured)for(String key:times.keySet())if(keys.size()<MAX_KEYS)keys.add(key);
                    for(String key:keys){
                        if(!plot(key)||key.equals(time))continue;String value=cell(cells,idx,key),stamp=cell(cells,idx,key+"_received_at");
                        Double recordedValue=numeric(e.get(key)),n=numeric(value);long recordedAt=integer(times.get(key)),receipt=integer(stamp);
                        if(value.isEmpty()&&recordedValue!=null&&recordedAt>0&&(stamp.isEmpty()||receipt==recordedAt))n=recordedValue;
                        if(stamp.isEmpty()&&recordedAt>0&&(value.isEmpty()||n!=null&&recordedValue!=null&&n.doubleValue()==recordedValue.doubleValue()))receipt=recordedAt;
                        if(n==null)continue;boolean has=recordedValue!=null&&recordedAt>0,match=has&&n.doubleValue()==recordedValue.doubleValue()&&receipt==recordedAt;
                        if(has&&!match||available.containsKey(key)&&!bool(available.get(key))||twoj&&!qualified(key,e,rom,match))continue;
                        boolean timed=structured&&(idx.containsKey(key+"_received_at")||times.containsKey(key));
                        if(timed){if(receipt<=0)continue;long seq=match?integer(seqs.get(key)):0;Prior p=prior.get(key);
                            if(p!=null&&(seq>0?seq<=p.seq:receipt<p.at||receipt==p.at&&n.doubleValue()==p.value))continue;
                            if(prior.size()>=MAX_KEYS&&!prior.containsKey(key))continue;prior.put(key,new Prior(receipt,seq>0?seq:p==null?0:p.seq,n));}
                        any|=emit(row,timed?receipt:at,family,key,n);
                    }
                }
                if(!any)ignored++;
            }
            return ignored;
        }
    }
    private static final class Json{
        final String text;int at;Json(String t){text=t;}IOException error(){return new IOException("Invalid receipt JSON");}
        void ws(){while(at<text.length()&&" \t\r\n".indexOf(text.charAt(at))>=0)at++;}
        boolean take(char c){ws();if(at<text.length()&&text.charAt(at)==c){at++;return true;}return false;}
        void expect(char c)throws IOException{if(!take(c))throw error();}
        String string()throws IOException{expect('"');StringBuilder s=new StringBuilder();while(at<text.length()){char c=text.charAt(at++);if(c=='"')return s.toString();if(c<32)throw error();if(c=='\\'){if(at>=text.length())throw error();char x=text.charAt(at++);switch(x){case '"':case '\\':case '/':c=x;break;case 'b':c='\b';break;case 'f':c='\f';break;case 'n':c='\n';break;case 'r':c='\r';break;case 't':c='\t';break;case 'u':if(at+4>text.length())throw error();try{c=(char)Integer.parseInt(text.substring(at,at+4),16);}catch(NumberFormatException e){throw error();}at+=4;break;default:throw error();}}s.append(c);}throw error();}
        Object object(int depth)throws IOException{if(depth>32)throw error();ws();if(at>=text.length())throw error();char c=text.charAt(at);
            if(c=='{'){at++;Map<String,Object> m=new LinkedHashMap<>();if(take('}'))return m;do{String key=string();expect(':');if(m.size()>=8192||m.containsKey(key))throw error();m.put(key,object(depth+1));}while(take(','));expect('}');return m;}
            if(c=='['){at++;List<Object> a=new ArrayList<>();if(take(']'))return a;do{if(a.size()>=8192)throw error();a.add(object(depth+1));}while(take(','));expect(']');return a;}
            if(c=='"')return string();if(text.startsWith("true",at)){at+=4;return Boolean.TRUE;}if(text.startsWith("false",at)){at+=5;return Boolean.FALSE;}if(text.startsWith("null",at)){at+=4;return null;}
            int start=at;while(at<text.length()&&"-+0123456789.eE".indexOf(text.charAt(at))>=0)at++;String num=text.substring(start,at);
            if(!num.matches("-?(?:0|[1-9]\\d*)(?:\\.\\d+)?(?:[eE][+-]?\\d+)?"))throw error();return num;
        }
        static Map<String,Object> parse(String text)throws IOException{Json p=new Json(text);Object v=p.object(0);p.ws();if(!(v instanceof Map)||p.at!=text.length())throw p.error();return map(v);}
    }
}
