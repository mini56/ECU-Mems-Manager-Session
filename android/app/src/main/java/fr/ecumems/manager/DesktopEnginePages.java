package fr.ecumems.manager;

import android.content.Context;
import android.graphics.*;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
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
        LinearLayout gauges=new GaugeRow(c,true);
        for(int i=0;i<4;i++){injection[i]=new Dial(c,DialKind.INJECTION);weighted(gauges,injection[i],1,dp(210));}
        ip.addView(gauges,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout under=row();history=new History(c);weighted(under,history,3,dp(175));
        LinearLayout data=column();data.setPadding(dp(8),dp(4),dp(8),dp(4));data.setBackgroundColor(palette.panel);
        String[] names={"Firmware",tr(R.string.engpage_base_raw),tr(R.string.engpage_trans_raw),tr(R.string.engpage_counter_raw),tr(R.string.engpage_read_mode)};
        for(int i=0;i<raw.length;i++){data.addView(text(names[i],12,palette.muted));raw[i]=text("--",13,palette.text);data.addView(raw[i]);}
        weighted(under,data,2,-1);ip.addView(under);
        LinearLayout controls=row();startMode4=button(tr(R.string.engpage_start_mode4));stopMode4=button(tr(R.string.engpage_stop_mode4));
        weighted(controls,startMode4,1,-2);weighted(controls,stopMode4,1,-2);ip.addView(controls);
        startMode4.setOnClickListener(v->command.run(11,startMode4));stopMode4.setOnClickListener(v->stop.run());
        injectionResult=text("--",13,palette.muted);ip.addView(injectionResult);
        GaugeRow upper=new GaugeRow(c,false);LinearLayout left=column(),right=column();
        settings[0]=new Dial(c,DialKind.IDLE);settings[1]=new Dial(c,DialKind.ADVANCE);
        settings[2]=new Dial(c,DialKind.RPM);settings[3]=new Dial(c,DialKind.TRIM);settings[4]=new Dial(c,DialKind.LAMBDA);
        left.addView(settings[0],new LinearLayout.LayoutParams(-1,dp(166)));
        left.addView(settings[1],new LinearLayout.LayoutParams(-1,dp(166)));
        right.addView(settings[3],new LinearLayout.LayoutParams(-1,dp(166)));
        right.addView(settings[4],new LinearLayout.LayoutParams(-1,dp(166)));
        weighted(upper,left,10,dp(220));weighted(upper,settings[2],18,dp(220));weighted(upper,right,10,dp(220));
        // Reserve the space used by the real buttons before sizing the gauges.
        LinearLayout lower=column();SettingsRows adjustments=new SettingsRows(c);
        LinearLayout lights=row();String[] lampNames={tr(R.string.engpage_idle_contact),tr(R.string.engpage_closed_loop),tr(R.string.engpage_iac_min),tr(R.string.engpage_lambda_valid)};
        for(int i=0;i<4;i++){lamps[i]=text("● "+lampNames[i],12,palette.grey);lamps[i].setTag(lampNames[i]);lamps[i].setGravity(Gravity.CENTER);weighted(lights,lamps[i],1,-2);}
        lower.addView(lights,new LinearLayout.LayoutParams(-1,-2));
        String[] names2={tr(R.string.engpage_inj_correction),tr(R.string.engpage_idle_decay),tr(R.string.engpage_rpm_correction),tr(R.string.engpage_advance_correction)};
        for(int i=0;i<4;i++){
            LinearLayout r=row();TextView name=text(names2[i],14,palette.text);weighted(r,name,2,-2);
            final int minus=2*i,plus=2*i+1;
            actions[minus]=button("−");actions[plus]=button("+");
            actions[minus].setContentDescription(names2[i]+" −");actions[plus].setContentDescription(names2[i]+" +");
            actions[minus].setOnClickListener(v->command.run(minus,actions[minus]));actions[plus].setOnClickListener(v->command.run(plus,actions[plus]));
            weighted(r,actions[minus],0.65f,-2);corrections[i]=text("--",15,palette.text);corrections[i].setGravity(Gravity.CENTER);weighted(r,corrections[i],1.3f,-2);weighted(r,actions[plus],0.65f,-2);adjustments.addView(r);
        }
        lower.addView(adjustments,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout end=row();String[] endNames={tr(R.string.engpage_save_correction),tr(R.string.engpage_zero_correction),tr(R.string.engpage_reset_ecu)};
        for(int i=8;i<11;i++){final int index=i;actions[i]=button(endNames[i-8]);actions[i].setOnClickListener(v->command.run(index,actions[index]));weighted(end,actions[i],1,-2);}
        lower.addView(end,new LinearLayout.LayoutParams(-1,-2));correctionResult=text("--",13,palette.muted);lower.addView(correctionResult);
        SettingsPanel panel=new SettingsPanel(c,sp,upper,lower,adjustments);
        sp.addView(panel,new LinearLayout.LayoutParams(-1,-2));setFamily(0);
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
        settings[0].config(tr(R.string.engpage_idle_error),"tr/min",f>=2?-200:0,200);
        settings[1].config(tr(R.string.engpage_advance),"°",0,40);
        settings[2].config(tr(R.string.engpage_rpm),"tr/min",0,2000);
        settings[3].config(tr(R.string.engpage_lambda_correction),"%",f<=1?-20:0,f<=1?20:200);
        settings[4].config(f==2?tr(R.string.engpage_lambda_estimated):tr(R.string.engpage_lambda_sensor),"mV",0,f==2?1000:900);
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

    /**
     * Keep the four adjustment groups in the Windows order. Only on a compact
     * landscape screen and with enough width, arrange them two per line, so
     * the save/reset buttons do not end up below an unnecessarily tall panel.
     */
    private final class SettingsRows extends ViewGroup {
        private boolean compact;private final int[] rowHeight=new int[4];
        SettingsRows(Context c){super(c);}
        boolean compact(boolean enabled){if(compact==enabled)return false;compact=enabled;forceLayout();return true;}
        @Override protected void onMeasure(int widthSpec,int heightSpec){
            int width=MeasureSpec.getSize(widthSpec),columns=compact?2:1;
            int gap=columns==2?dp(6):0,colWidth=Math.max(1,(width-gap)/columns),total=0;
            Arrays.fill(rowHeight,0);
            for(int i=0;i<getChildCount();i++){
                View child=getChildAt(i);
                child.measure(MeasureSpec.makeMeasureSpec(colWidth,MeasureSpec.EXACTLY),
                    MeasureSpec.makeMeasureSpec(0,MeasureSpec.UNSPECIFIED));
                rowHeight[i/columns]=Math.max(rowHeight[i/columns],child.getMeasuredHeight());
            }
            for(int i=0;i<(getChildCount()+columns-1)/columns;i++)total+=rowHeight[i];
            setMeasuredDimension(resolveSize(width,widthSpec),resolveSize(total,heightSpec));
        }
        @Override protected void onLayout(boolean changed,int l,int t,int r,int b){
            int columns=compact?2:1,gap=columns==2?dp(6):0;
            int width=Math.max(1,(r-l-gap)/columns),y=0;
            for(int i=0;i<getChildCount();i++){
                View child=getChildAt(i);int x=(i%columns)*(width+gap);
                int h=child.getMeasuredHeight(),top=y+(rowHeight[i/columns]-h)/2;
                child.layout(x,top,x+width,top+h);
                if(i%columns==columns-1)y+=rowHeight[i/columns];
            }
        }
        @Override protected ViewGroup.LayoutParams generateDefaultLayoutParams(){return new ViewGroup.LayoutParams(-1,-2);}
    }
    private final class SettingsPanel extends LinearLayout {
        final LinearLayout page,controls;final GaugeRow gauges;final SettingsRows rows;
        final ScrollView viewport;
        SettingsPanel(Context c,LinearLayout page,GaugeRow gauges,LinearLayout controls,SettingsRows rows){
            super(c);setOrientation(VERTICAL);this.page=page;this.gauges=gauges;this.controls=controls;this.rows=rows;
            viewport=page.getParent() instanceof ScrollView?(ScrollView)page.getParent():null;
            addView(gauges,new LinearLayout.LayoutParams(-1,-2));addView(controls,new LinearLayout.LayoutParams(-1,-2));
            if(viewport!=null)viewport.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,or,ob)->{
                if(b-t!=ob-ot||r-l!=or-ol)requestLayout();
            });
        }
        @Override protected void onMeasure(int widthSpec,int heightSpec){
            int w=MeasureSpec.getSize(widthSpec);
            // Intermediate size based on the run 23 tablet screenshot; command budget still wins.
            int ideal=Math.max(dp(170),Math.min(dp(316),Math.round(Math.max(1,w-dp(12))*332f/662f)));
            int available=viewport==null?0:viewport.getHeight();
            if(available>0){
                available-=page.getPaddingTop()+page.getPaddingBottom()+viewport.getPaddingTop()+viewport.getPaddingBottom();
                for(int i=0;i<page.getChildCount();i++){
                    View sibling=page.getChildAt(i);
                    if(sibling==this||sibling.getVisibility()==View.GONE)continue;
                    available-=sibling.getMeasuredHeight();
                    if(sibling.getLayoutParams() instanceof ViewGroup.MarginLayoutParams){
                        ViewGroup.MarginLayoutParams margins=(ViewGroup.MarginLayoutParams)sibling.getLayoutParams();
                        available-=margins.topMargin+margins.bottomMargin;
                    }
                }
            }
            if(rows.compact(w>=dp(360)&&available>0&&available<dp(430)))controls.forceLayout();
            // Measure actual translated labels and command buttons before deciding how much space remains.
            controls.measure(MeasureSpec.makeMeasureSpec(w,MeasureSpec.EXACTLY),MeasureSpec.makeMeasureSpec(0,MeasureSpec.UNSPECIFIED));
            int wanted=available>0?Math.max(dp(150),Math.min(ideal,available-controls.getMeasuredHeight()-dp(16))):ideal;
            if(gauges.settingsHeight!=wanted){gauges.settingsHeight=wanted;gauges.forceLayout();}
            super.onMeasure(widthSpec,heightSpec);
        }
    }

    /** Preserve Windows' four equal Injection cards and 10:18:10 Settings grid.
     * Measurement follows the actual available page width, including a collapsed
     * navigation rail. Leave the existing vertical page scroll available. */
    private final class GaugeRow extends LinearLayout {
        final boolean injectionRow;int settingsHeight;
        GaugeRow(Context c,boolean injectionRow){super(c);this.injectionRow=injectionRow;setOrientation(HORIZONTAL);setGravity(Gravity.CENTER_VERTICAL);}
        @Override protected void onMeasure(int widthSpec,int heightSpec){
            int width=MeasureSpec.getSize(widthSpec),n=getChildCount();
            if(width>0&&n>0){
                int useful=Math.max(1,width-dp(4)*n);
                int h=injectionRow?Math.max(dp(150),Math.round(useful/4f*210f/188f)):
                    (settingsHeight>0?settingsHeight:dp(220));
                if(!injectionRow)h=(h+1)&~1;
                for(int i=0;i<n;i++){
                    View child=getChildAt(i);child.getLayoutParams().height=h;
                    if(!injectionRow&&child instanceof LinearLayout){
                        LinearLayout side=(LinearLayout)child;
                        for(int j=0;j<side.getChildCount();j++)side.getChildAt(j).getLayoutParams().height=h/2;
                    }
                }
            }
            super.onMeasure(widthSpec,heightSpec);
        }
    }
    private enum DialKind { INJECTION, IDLE, ADVANCE, RPM, TRIM, LAMBDA }

    /** Direct Canvas port of the project's Windows InjectionGaugeCard
     * (mappedinjection_runtime_part1.inc) and SettingsGauge (settingspage.cpp).
     * Keep each original design coordinate system, including the bezel,
     * graduated scale, filled orange needle and internal digital readout.
     * Only the rendering and available screen area change. */
    private final class Dial extends View {
        final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.SUBPIXEL_TEXT_FLAG);
        final RectF rect=new RectF();final Path path=new Path();
        final DialKind kind;String title="",unit="";double min=0,max=100;Double number;
        Dial(Context c,DialKind k){super(c);kind=k;}
        void config(String t,String u,double low,double high){title=t;unit=u;min=low;max=high;value(null);}
        void value(Double n){number=n;setContentDescription(title+" : "+display(n,unit));invalidate();}
        int theme(int dark,int light){return palette.light?light:dark;}
        void fill(int col){p.setShader(null);p.setColor(col);p.setStyle(Paint.Style.FILL);}
        void stroke(int col,float thickness){p.setShader(null);p.setColor(col);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(thickness);p.setStrokeCap(Paint.Cap.ROUND);}
        void circle(Canvas c,float cx,float cy,float radius,int color){fill(color);c.drawCircle(cx,cy,radius,p);}
        void border(Canvas c,float cx,float cy,float radius,int color,float width){stroke(color,width);c.drawCircle(cx,cy,radius,p);}
        String fmt(double v,int precision){return String.format(getResources().getConfiguration().getLocales().get(0),"%."+precision+"f",v);}
        void line(Canvas c,String s,float x,float y,float size,int col,float maxWidth,boolean bold){
            fill(col);p.setTypeface(bold?Typeface.create(Typeface.DEFAULT,Typeface.BOLD):Typeface.DEFAULT);
            p.setTextAlign(Paint.Align.CENTER);p.setTextSize(size);float measured=p.measureText(s);
            if(measured>maxWidth&&measured>0)p.setTextSize(size*maxWidth/measured);
            c.drawText(s,x,y-(p.ascent()+p.descent())/2,p);
        }
        String heading(){return title.toUpperCase(getResources().getConfiguration().getLocales().get(0));}
        // All instruments in one page share the same screen-space heading size.
        float headingPx(){
            float size=dp(12);Dial[] peers=kind==DialKind.INJECTION?injection:settings;
            p.setTypeface(Typeface.create(Typeface.DEFAULT,Typeface.BOLD));p.setTextSize(size);
            for(Dial d:peers)if(d!=null&&d.getWidth()>0){
                float text=p.measureText(d.heading());
                if(text>0)size=Math.min(size,dp(12)*Math.max(1,d.getWidth()-dp(12))/text);
                if(kind!=DialKind.INJECTION&&d.getHeight()>0){
                    boolean large=d.kind==DialKind.RPM;
                    float peerScale=Math.min(d.getWidth()/(large?310f:176f),Math.max(1,d.getHeight()-(large?dp(30):0))/(large?300f:166f));
                    size=Math.min(size,14*peerScale);
                }
            }
            return size;
        }
        void arc(Canvas c,float cx,float cy,float radius,double low,double high,double lo,double hi,int col,float width){
            lo=Math.max(lo,low);hi=Math.min(hi,high);if(hi<=lo||high<=low)return;
            rect.set(cx-radius,cy-radius,cx+radius,cy+radius);stroke(col,width);
            c.drawArc(rect,135+270*(float)((lo-low)/(high-low)),270*(float)((hi-lo)/(high-low)),false,p);
        }
        void tick(Canvas c,float cx,float cy,float outer,float inner,double fraction,int col,float width){
            double a=Math.toRadians(135+270*fraction);float dx=(float)Math.cos(a),dy=(float)Math.sin(a);
            stroke(col,width);p.setStrokeCap(Paint.Cap.BUTT);c.drawLine(cx+dx*inner,cy+dy*inner,cx+dx*outer,cy+dy*outer,p);
        }
        void needle(Canvas c,float cx,float cy,float r,double low,double high,float tipInset,float halfWidth,float tail,int col){
            double fraction=Math.max(0,Math.min(1,((number==null?0:number)-low)/(high-low)));
            double a=Math.toRadians(135+270*fraction);float dx=(float)Math.cos(a),dy=(float)Math.sin(a);
            path.reset();path.moveTo(cx+dx*(r-tipInset),cy+dy*(r-tipInset));
            path.lineTo(cx-dy*halfWidth,cy+dx*halfWidth);path.lineTo(cx-dx*tail,cy-dy*tail);
            path.lineTo(cx+dy*halfWidth,cy-dx*halfWidth);path.close();fill(col);c.drawPath(path,p);
        }
        double upper(){return number!=null&&number>max?Math.ceil(number/Math.max(1,max))*Math.max(1,max):max;}
        double lower(){return number!=null&&number<min?Math.floor(number/Math.max(1,Math.abs(min)))*Math.max(1,Math.abs(min)):min;}
        String reading(boolean inj,double low,double high){return number==null?"--":fmt(number,inj?("ms".equals(unit)?2:0):(Math.abs(high-low)<=50?1:0));}
        @Override protected void onDraw(Canvas c){
            super.onDraw(c);if(getWidth()<=0||getHeight()<=0)return;
            if(kind==DialKind.INJECTION)drawInjectionCard(c);else drawSettingsGauge(c);
        }
        void drawInjectionCard(Canvas c){
            final float bw=188,bh=210,cx=94,cy=105,r=70;
            final float scale=Math.min(getWidth()/bw,getHeight()/bh);if(scale<=0)return;
            final float headingSize=headingPx()/scale;int fg=theme(0xffeef2f4,0xff101820);
            final double low=lower(),high=upper();
            c.save();c.translate((getWidth()-bw*scale)/2,(getHeight()-bh*scale)/2);c.scale(scale,scale);
            rect.set(.5f,.5f,187.5f,209.5f);fill(theme(0xff0c1217,0xffffffff));c.drawRoundRect(rect,5,5,p);
            stroke(theme(0xff34414a,0xffc5cfd7),1);c.drawRoundRect(rect,5,5,p);
            line(c,heading(),cx,15,Math.min(12,headingSize),fg,176,true);
            stroke(theme(0xff27333b,0xffcbd5dd),1);c.drawLine(8,26,180,26,p);
            if(palette.light){
                fill(0xffffffff);p.setShader(new RadialGradient(cx-12,cy-16,r*1.25f,new int[]{0xfff9fafb,0xffa1aab3,0xffeef1f4,0xffadb7c0,0xffe5eaee},new float[]{0,.22f,.52f,.83f,1},Shader.TileMode.CLAMP));c.drawCircle(cx,cy,r,p);
                border(c,cx,cy,r,0xff8996a0,1.2f);circle(c,cx,cy,r-5,0xffffffff);border(c,cx,cy,r-5,0xffcdd4da,5);
            }else{circle(c,cx,cy,r,0xff060a0d);border(c,cx,cy,r,0xff66727a,1.2f);}
            arc(c,cx,cy,58,low,high,low,high,theme(0xff38434a,0xffa4afb9),2);
            for(int i=0;i<=40;i++){boolean major=i%10==0;tick(c,cx,cy,r-8,r-(major?20:14),i/40d,major?fg:theme(0xff74818a,0xff56636e),major?1.4f:.7f);}
            for(int i=0;i<=4;i++){double v=low+(high-low)*i/4,a=Math.toRadians(135+270*i/4d);
                line(c,fmt(v,high<=6&&Math.abs(v-Math.rint(v))>=.01?1:0),cx+(float)Math.cos(a)*(r-31),cy+(float)Math.sin(a)*(r-31),8,fg,36,true);}
            needle(c,cx,cy,r,low,high,14,3.2f,10,0xffff7417);circle(c,cx,cy,6,0xff293239);
            line(c,reading(true,low,high),cx,144,24,theme(0xffffffff,0xff101820),108,true);
            line(c,unit,cx,165,11,theme(0xffd0d8dc,0xff101820),98,true);c.restore();
        }
        void drawSettingsGauge(Canvas c){
            final boolean large=kind==DialKind.RPM;final float bw=large?310:176,bh=large?300:166;
            final float usableHeight=Math.max(1,getHeight()-(large?dp(30):0));
            final float scale=Math.min(getWidth()/bw,usableHeight/bh);if(scale<=0)return;
            final float offX=(getWidth()-bw*scale)/2,offY=(usableHeight-bh*scale)/2;
            final float cx=bw/2,cy=large?151:87,r=large?126:68;
            double low=lower(),high=upper();if(kind==DialKind.IDLE&&family>=2){high=Math.max(high,Math.abs(low));low=-high;}
            int fg=theme(0xffeef2f4,0xff101820);
            line(c,heading(),getWidth()/2f,offY+10*scale,headingPx(),theme(0xffedf2f4,0xff101820),getWidth()-dp(12),true);
            c.save();c.translate(offX,offY);c.scale(scale,scale);
            fill(0xffffffff);p.setShader(new RadialGradient(cx-r*.18f,cy-r*.22f,r*1.15f,palette.light?
                new int[]{0xfff9fafb,0xff9fa9b3,0xffeef1f4,0xffb0bac3,0xffe9edf1}:
                new int[]{0xff5b646b,0xff2c343a,0xff11181d,0xff070b0e,0xff020304},
                new float[]{0,.18f,.58f,.86f,1},Shader.TileMode.CLAMP));c.drawCircle(cx,cy,r,p);
            border(c,cx,cy,r,theme(0xff6c7479,0xff87939d),large?2:1.35f);
            circle(c,cx,cy,r-6,theme(0xff05090c,0xffffffff));border(c,cx,cy,r-6,theme(0xff11191e,0xffd5dce2),large?8:5);
            border(c,cx,cy,r-12,theme(0xff3b474f,0xffacb8c2),large?1.5f:1);
            arc(c,cx,cy,r-10,low,high,low,high,theme(0xff3a454d,0xff9aa7b2),large?2.8f:1.8f);
            if(kind==DialKind.RPM)arc(c,cx,cy,r-10,low,high,high>=1900?1750:low+(high-low)*.875,high,0xffff3d32,7);
            else if(kind==DialKind.IDLE&&family<=1)arc(c,cx,cy,r-10,low,high,high>=180?100:low+(high-low)*.6,high,0xffff3d32,4.5f);
            int majors=kind==DialKind.LAMBDA?6:8,ticks=majors*5;
            for(int i=0;i<=ticks;i++){boolean major=i%5==0;float outer=r-(large?9:6.5f),length=major?(large?15:9):(large?7:4);
                tick(c,cx,cy,outer,outer-length,i/(double)ticks,major?fg:theme(0xff89949b,0xff53606b),major?(large?2:1.2f):(large?1:.62f));}
            float labelR=r-(large?38:25);
            for(int i=0;i<=majors;i++){double v=low+(high-low)*i/majors,a=Math.toRadians(135+270*i/(double)majors);
                line(c,fmt(v,0),cx+(float)Math.cos(a)*labelR,cy+(float)Math.sin(a)*labelR,large?12.3f:9.7f,fg,large?56:36,false);}
            needle(c,cx,cy,r,low,high,large?24:14,large?4.2f:2.8f,large?14:8,0xffff7a00);
            circle(c,cx,cy,large?10:6,0xff273038);border(c,cx,cy,large?10:6,0xff707980,large?1.3f:1);
            circle(c,cx,cy,large?6:3.5f,0xff11171b);
            line(c,reading(false,low,high),cx,cy+(large?74:37),large?30.7f:19.3f,theme(0xffffffff,0xff101820),large?124:80,true);
            line(c,unit,cx,cy+(large?108.5f:51.5f),large?12.3f:10.1f,theme(0xffd4dbe0,0xff101820),large?110:86,true);
            c.restore();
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
