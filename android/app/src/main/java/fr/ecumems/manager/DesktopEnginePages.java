package fr.ecumems.manager;

import android.content.Context;
import android.graphics.*;
import android.view.Gravity;
import android.view.View;
import android.widget.*;
import fr.ecumems.manager.core.RoscoMode4Live;
import java.util.*;

/** Windows-style Injection and Settings screens. Presentation only: all commands
 * use MainActivity's existing confirmed, serialized workshop paths. */
final class DesktopEnginePages {
    private final Context context;
    private final UiPalette palette;
    private final Dial[] injection=new Dial[4],settings=new Dial[5];
    private final TextView[] raw=new TextView[5],corrections=new TextView[4],lamps=new TextView[4];
    private final TextView correctionResult,injectionResult;
    private final Button[] actions=new Button[11];
    final Button startMode4,stopMode4;
    private final History history;
    private int family=-1;
    private boolean mode4;
    interface Command { void run(int index,Button button); }
    DesktopEnginePages(Context c,LinearLayout ip,LinearLayout sp,Command command,Runnable stop){
        context=c;palette=new UiPalette(UiPalette.light(c));
        LinearLayout gauges=row();
        for(int i=0;i<4;i++){injection[i]=new Dial(c);weighted(gauges,injection[i],1,dp(166));}
        ip.addView(gauges);
        LinearLayout under=row();history=new History(c);weighted(under,history,3,dp(175));
        LinearLayout data=column();data.setPadding(dp(8),dp(4),dp(8),dp(4));data.setBackgroundColor(palette.panel);
        String[] names={"Firmware",tr(R.string.engpage_base_raw),tr(R.string.engpage_trans_raw),tr(R.string.engpage_counter_raw),tr(R.string.engpage_read_mode)};
        for(int i=0;i<raw.length;i++){data.addView(text(names[i],12,palette.muted));raw[i]=text("--",13,palette.text);data.addView(raw[i]);}
        weighted(under,data,2,-1);ip.addView(under);
        LinearLayout controls=row();startMode4=button(tr(R.string.engpage_start_mode4));stopMode4=button(tr(R.string.engpage_stop_mode4));
        weighted(controls,startMode4,1,-2);weighted(controls,stopMode4,1,-2);ip.addView(controls);
        startMode4.setOnClickListener(v->command.run(11,startMode4));stopMode4.setOnClickListener(v->stop.run());
        injectionResult=text("--",13,palette.muted);ip.addView(injectionResult);
        LinearLayout upper=row(),left=column(),right=column();
        for(int i=0;i<5;i++)settings[i]=new Dial(c);
        left.addView(settings[0],new LinearLayout.LayoutParams(-1,dp(105)));
        left.addView(settings[1],new LinearLayout.LayoutParams(-1,dp(105)));
        right.addView(settings[3],new LinearLayout.LayoutParams(-1,dp(105)));
        right.addView(settings[4],new LinearLayout.LayoutParams(-1,dp(105)));
        weighted(upper,left,1,dp(210));weighted(upper,settings[2],1.6f,dp(210));weighted(upper,right,1,dp(210));sp.addView(upper);
        LinearLayout lights=row();String[] lampNames={tr(R.string.engpage_idle_contact),tr(R.string.engpage_closed_loop),tr(R.string.engpage_iac_min),tr(R.string.engpage_lambda_valid)};
        for(int i=0;i<4;i++){lamps[i]=text("● "+lampNames[i],12,palette.grey);lamps[i].setTag(lampNames[i]);lamps[i].setGravity(Gravity.CENTER);weighted(lights,lamps[i],1,-2);}
        sp.addView(lights);
        String[] names2={tr(R.string.engpage_inj_correction),tr(R.string.engpage_idle_decay),tr(R.string.engpage_rpm_correction),tr(R.string.engpage_advance_correction)};
        for(int i=0;i<4;i++){
            LinearLayout r=row();TextView name=text(names2[i],14,palette.text);weighted(r,name,2,-2);
            final int minus=2*i,plus=2*i+1;
            actions[minus]=button("−");actions[plus]=button("+");
            actions[minus].setContentDescription(names2[i]+" −");actions[plus].setContentDescription(names2[i]+" +");
            actions[minus].setOnClickListener(v->command.run(minus,actions[minus]));actions[plus].setOnClickListener(v->command.run(plus,actions[plus]));
            weighted(r,actions[minus],0.65f,-2);corrections[i]=text("--",15,palette.text);corrections[i].setGravity(Gravity.CENTER);weighted(r,corrections[i],1.3f,-2);weighted(r,actions[plus],0.65f,-2);sp.addView(r);
        }
        LinearLayout end=row();String[] endNames={tr(R.string.engpage_save_correction),tr(R.string.engpage_zero_correction),tr(R.string.engpage_reset_ecu)};
        for(int i=8;i<11;i++){final int index=i;actions[i]=button(endNames[i-8]);actions[i].setOnClickListener(v->command.run(index,actions[index]));weighted(end,actions[i],1,-2);}
        sp.addView(end);correctionResult=text("--",13,palette.muted);sp.addView(correctionResult);setFamily(0);
    }
    private String tr(int res){return context.getString(res);}
    private int dp(float v){return Math.round(v*context.getResources().getDisplayMetrics().density);}
    private LinearLayout row(){LinearLayout r=new LinearLayout(context);r.setGravity(Gravity.CENTER_VERTICAL);return r;}
    private LinearLayout column(){LinearLayout r=new LinearLayout(context);r.setOrientation(LinearLayout.VERTICAL);return r;}
    private void weighted(LinearLayout r,View v,float w,int h){LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,h,w);lp.setMargins(dp(2),dp(2),dp(2),dp(2));r.addView(v,lp);}
    private TextView text(String s,int size,int color){TextView v=new TextView(context);v.setText(s);v.setTextColor(color);v.setTextSize(size);return v;}
    private Button button(String s){Button b=new Button(context);b.setText(s);b.setTextSize(12);b.setAllCaps(false);b.setMinHeight(dp(34));b.setMinimumHeight(dp(34));b.setPadding(dp(4),dp(4),dp(4),dp(4));palette.styleButton(b,false);b.setEnabled(false);return b;}
    void setFamily(int f){
        if(family==f)return;family=f;clear();
        injection[0].config(tr(R.string.engpage_final_inj),"ms",0,20);
        injection[1].config(tr(R.string.engpage_base_inj),"ms",0,20);
        injection[2].config(tr(R.string.engpage_trans_inj),f==2?"%":"ms",f==2?-100:0,f==2?100:5);
        injection[3].config(tr(R.string.engpage_trans_state),"brut",0,40);
        settings[0].config(tr(R.string.engpage_idle_error),"tr/min",f==2?-200:0,200);
        settings[1].config(tr(R.string.engpage_advance),"°",-20,60);
        settings[2].config(tr(R.string.engpage_rpm),"tr/min",0,2000);
        settings[3].config(tr(R.string.engpage_lambda_correction),"%",f<=1?-20:0,f<=1?20:200);
        settings[4].config(f==2?tr(R.string.engpage_lambda_estimated):tr(R.string.engpage_lambda_sensor),"mV",0,1000);
        startMode4.setVisibility(f<=1?View.VISIBLE:View.GONE);stopMode4.setVisibility(f<=1?View.VISIBLE:View.GONE);
    }
    void clear(){
        mode4=false;history.clear();for(Dial d:injection)d.value(null);for(Dial d:settings)d.value(null);
        for(TextView t:raw)t.setText("--");for(TextView t:corrections)t.setText("--");
        for(int i=0;i<4;i++)lamp(i,null);setControls(false,false,false,false,false);correctionResult.setText("--");injectionResult.setText("--");
    }
    void setControls(boolean rosco,boolean hot,boolean twoJ,boolean canStart,boolean canStop){
        for(int i=0;i<actions.length;i++)actions[i].setEnabled((family<=1?(i==2||i==3?hot:rosco):family==2&&twoJ&&i!=2&&i!=3));
        startMode4.setEnabled(family<=1&&canStart);stopMode4.setEnabled(family<=1&&canStop);
    }
    void result(String text,boolean injectionPage){(injectionPage?injectionResult:correctionResult).setText(text);}
    void endMode4(){if(mode4){mode4=false;for(Dial d:injection)d.value(null);for(int i=1;i<=3;i++)raw[i].setText("--");raw[4].setText(tr(R.string.engpage_normal));history.clear();}}
    static Double get(Map<String,Double> values,String key){Double n=values.get(key);return n!=null&&Double.isFinite(n)?n:null;}
    static Double exactBoolean(Double x){return x!=null&&(x==0||x==1)?x:null;}
    private void lamp(int i,Double value){boolean known=exactBoolean(value)!=null;lamps[i].setText("● "+lamps[i].getTag()+" : "+(!known?"--":value==1?tr(R.string.engpage_yes):tr(R.string.engpage_no)));lamps[i].setTextColor(!known?palette.grey:value==1?palette.green:palette.warning);}
    private static String display(Double v,String unit){return v==null?"--":String.format(Locale.FRANCE,Math.abs(v-Math.rint(v))<1e-8?"%.0f %s":"%.2f %s",v,unit).trim();}
    private static String rawDisplay(Number v){return v==null?"--":String.format(Locale.ROOT,"%d",v.longValue());}
    void adaptations(Map<String,Double> v){corrections[0].setText(display(get(v,"injection_adaptation_us"),"µs"));corrections[2].setText(display(get(v,"idle_target_correction_rpm"),"tr/min"));corrections[3].setText(display(get(v,"ignition_correction_deg"),"°"));}
    void sample(Map<String,Double> v,long at,String firmware,boolean simulated,boolean settingsSelected,boolean injectionSelected){
        if(mode4)endMode4();
        if(settingsSelected||simulated){
            Double idle=get(v,family==2?"rpm_error":"idle_deviation_rpm");
            if(family<=1){Double sw=get(v,"idle_switch_raw"),crank=get(v,"crank_signal_raw");if(sw==null||crank==null)idle=null;else if(sw!=0||crank!=16)idle=0d;else if(idle!=null)idle=Math.min(200,idle);}
            if(family==3)idle=null;
            settings[0].value(idle);settings[1].value(get(v,"ignition_advance_deg"));settings[2].value(get(v,"rpm"));
            settings[3].value(get(v,"lambda_feedback_percent"));
            Double lambda=get(v,"lambda_mv");if(family==2)lambda=lambda!=null&&get(v,"lambda_o2_raw")!=null?lambda/4.5:null;
            settings[4].value(lambda);
            lamp(0,exactBoolean(get(v,"throttle_closed")));lamp(1,exactBoolean(get(v,"closed_loop")));
            Double iac=get(v,"idle_steps");lamp(2,iac==null||iac<0?null:iac==0?1d:0d);
            lamp(3,family<=1?exactBoolean(get(v,"lambda_status_raw")):null);
            if(family==2){adaptations(v);corrections[1].setText(display(get(v,"idle_learned_base_steps"),"pas"));}
            else if(family<=1){
                Double fuel=get(v,"injection_correction_us");corrections[0].setText(fuel==null?display(get(v,"injection_correction_raw"),"brut"):display(fuel,"µs"));
                Double hot=get(v,"idle_hot_steps"),hotRaw=get(v,"hot_idle_raw");corrections[1].setText(display(hot!=null?hot:hotRaw==null?null:hotRaw-35,"pas"));
                corrections[2].setText(display(get(v,"idle_signed_rpm"),"tr/min"));corrections[3].setText(display(get(v,"ignition_adjustment_deg"),"°"));
            }
        }
        if(injectionSelected||simulated){
            Double fin=family==2?get(v,"injection_calculated1_ms"):simulated?get(v,"injection_calculated1_ms"):null;
            Double base=get(v,"injection_base1_ms"),trans=get(v,family==2?"injection_transient_percent":"mode4_injection_transient_ms"),state=get(v,"injection_transient_state");
            drawInjection(at,fin,base,trans,state);
            raw[0].setText(simulated?"SIMULATION":firmware==null||firmware.isEmpty()?"--":firmware);
            raw[1].setText(rawDisplay(get(v,"injection_base1_received")));raw[2].setText(rawDisplay(get(v,"injection_transient_received")));
            raw[3].setText(rawDisplay(get(v,"injection_async_count")));
            raw[4].setText(simulated?tr(R.string.engpage_simulation):family==2?"61/0C + RAM":family<=1?tr(R.string.engpage_normal_start4):tr(R.string.engpage_unavailable));
        }
    }
    void prepareMode4(){mode4=true;history.clear();for(Dial dial:injection)dial.value(null);for(Dial dial:settings)dial.value(null);for(int i=0;i<4;i++)lamp(i,null);for(TextView t:corrections)t.setText("--");for(TextView t:raw)t.setText("--");raw[4].setText("Mode 4 RAM");}
    void mode4(RoscoMode4Live.Sample sample){
        mode4=true;Map<String,Double> v=sample.values();drawInjection(sample.receivedAtMs,get(v,"mode4_injection_final_ms"),get(v,"mode4_injection_base_ms"),get(v,"mode4_injection_transient_ms"),sample.state==null?null:sample.state.doubleValue());
        raw[0].setText(sample.firmware.isEmpty()?"--":sample.firmware);raw[1].setText(rawDisplay(sample.base));raw[2].setText(rawDisplay(sample.source));raw[3].setText(rawDisplay(sample.state));raw[4].setText("Mode 4 RAM");
        for(Dial d:settings)d.value(null);for(int i=0;i<4;i++)lamp(i,null);for(TextView t:corrections)t.setText("--");
    }
    private void drawInjection(long at,Double a,Double b,Double c,Double d){injection[0].value(a);injection[1].value(b);injection[2].value(c);injection[3].value(d);history.add(at,a,b);}
    private final class Dial extends View {
        final Paint p=new Paint(3);String title="",unit="";double min=0,max=100;Double number;
        Dial(Context c){super(c);}
        void config(String t,String u,double low,double high){title=t;unit=u;min=low;max=high;value(null);}
        void value(Double n){number=n;setContentDescription(title+" : "+display(n,unit));invalidate();}
        void color(int c){p.setColor(c);p.setStyle(Paint.Style.FILL);p.setShader(null);}
        void line(Canvas c,String s,float x,float y,float size,int col){color(col);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(size);c.drawText(s,x,y,p);}
        @Override protected void onDraw(Canvas c){
            super.onDraw(c);float w=getWidth(),h=getHeight(),cx=w/2,cy=h*.49f,r=Math.min(w*.44f,h*.39f);if(r<8)return;
            color(palette.panel);c.drawRoundRect(new RectF(0,0,w,h),dp(5),dp(5),p);
            line(c,title,cx,dp(14),Math.min(dp(12),w/(Math.max(1,title.length())*.55f)),palette.text);
            p.setShader(new RadialGradient(cx,cy,r,new int[]{palette.plot,palette.panel,palette.track,0xff77838d,palette.track},new float[]{0,.78f,.88f,.95f,1},Shader.TileMode.CLAMP));c.drawCircle(cx,cy,r,p);p.setShader(null);
            double upper=number!=null&&number>max?Math.ceil(number/max)*max:max;double lower=number!=null&&number<min?Math.floor(number/Math.max(1,Math.abs(min)))*Math.max(1,Math.abs(min)):min;
            for(int i=0;i<=20;i++){double a=Math.toRadians(135+270*i/20.0);float inner=r*(i%5==0?.79f:.85f);color(i%5==0?palette.text:palette.muted);p.setStrokeWidth(i%5==0?dp(1.7f):dp(1));c.drawLine(cx+(float)Math.cos(a)*inner,cy+(float)Math.sin(a)*inner,cx+(float)Math.cos(a)*r*.91f,cy+(float)Math.sin(a)*r*.91f,p);
                if(i%5==0){String n=String.format(Locale.ROOT,"%.0f",lower+(upper-lower)*i/20);line(c,n,cx+(float)Math.cos(a)*r*.64f,cy+(float)Math.sin(a)*r*.64f+r*.04f,Math.min(dp(10),r*.16f),palette.muted);}}
            double fraction=Math.max(0,Math.min(1,((number==null?0:number)-lower)/(upper-lower)));double angle=Math.toRadians(135+270*fraction);
            color(palette.accent);p.setStrokeWidth(dp(2.5f));p.setStrokeCap(Paint.Cap.ROUND);c.drawLine(cx-(float)Math.cos(angle)*r*.15f,cy-(float)Math.sin(angle)*r*.15f,cx+(float)Math.cos(angle)*r*.76f,cy+(float)Math.sin(angle)*r*.76f,p);c.drawCircle(cx,cy,dp(4),p);
            line(c,display(number,unit),cx,h-dp(8),Math.min(dp(16),w*.14f),palette.text);
        }
    }
    private final class History extends View{
        final Paint p=new Paint(3);final ArrayDeque<double[]> points=new ArrayDeque<>();
        History(Context c){super(c);setContentDescription(tr(R.string.engpage_history));}
        void clear(){points.clear();invalidate();}
        void add(long t,Double a,Double b){if(!points.isEmpty()&&t<points.getLast()[0])points.clear();points.addLast(new double[]{t,a==null?Double.NaN:a,b==null?Double.NaN:b});while(points.size()>1200||t-points.getFirst()[0]>120000)points.removeFirst();invalidate();}
        void stroke(Canvas c,float x,float y,float x2,float y2,int col){p.setColor(col);p.setStrokeWidth(dp(1));c.drawLine(x,y,x2,y2,p);}
        void str(Canvas c,String s,float x,float y,int col){p.setColor(col);p.setTextSize(dp(11));c.drawText(s,x,y,p);}
        @Override protected void onDraw(Canvas c){super.onDraw(c);float w=getWidth(),h=getHeight(),left=dp(30),right=w-dp(9),top=dp(24),bottom=h-dp(23);if(right<=left||bottom<=top)return;c.drawColor(palette.plot);
            double max=20;for(double[] pt:points)for(int j=1;j<=2;j++)if(Double.isFinite(pt[j]))max=Math.max(max,Math.ceil(pt[j]/5)*5);
            str(c,"ms",dp(3),dp(13),palette.muted);str(c,tr(R.string.engpage_final_legend),left,dp(14),palette.accent);str(c,tr(R.string.engpage_base_legend),left+dp(74),dp(14),0xff39a5e8);
            for(int i=0;i<=4;i++){float y=bottom-(bottom-top)*i/4;stroke(c,left,y,right,y,palette.track);str(c,String.format(Locale.ROOT,"%.0f",max*i/4),dp(3),y+dp(3),palette.muted);}
            for(int i=0;i<=4;i++){float x=left+(right-left)*i/4;stroke(c,x,top,x,bottom,palette.track);if(i<4)str(c,(-120+30*i)+" s",x,bottom+dp(15),palette.muted);}str(c,"0",right-dp(6),bottom+dp(15),palette.muted);
            if(points.isEmpty())return;double last=points.getLast()[0];for(int j=1;j<=2;j++){p.setColor(j==1?palette.accent:0xff39a5e8);for(double[] pt:points){if(!Double.isFinite(pt[j])||pt[j]<0)continue;float x=right-(float)((last-pt[0])/120000*(right-left)),y=bottom-(float)(pt[j]/max*(bottom-top));c.drawCircle(x,y,dp(2),p);}}
        }
    }
}
