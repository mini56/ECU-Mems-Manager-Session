package fr.ecumems.manager;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RadialGradient;
import android.graphics.RectF;
import android.graphics.Shader;
import android.graphics.Typeface;
import android.view.View;
import fr.ecumems.manager.core.OverviewGauge;
import java.util.ArrayDeque;
import java.util.EnumMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;

/**
 * Native port of Windows overviewpage.cpp, RebuildGaugeCard and SystemStateCard.
 * Same card order, 188x226 design coordinates, 270° graduated dial and 120 s receipt trace.
 * Reflows on small landscape viewports instead of shrinking the labels to illegibility.
 */
public final class EngineInstrumentsView extends View {
    private static final float W=188,H=226,CX=94,CY=106,DIAL_RADIUS=75,ARC=64.5f,START=135,SWEEP=270;
    private static final long WINDOW_MS=120_000L;
    private static final int CAP=600,ORANGE=0xffff7a00,RED=0xffff3d32,GREEN=0xff63d64b;
    private static final int DISCONNECTED=0,CONNECTING=1,CONNECTED=2;
    public static final int FAULT_UNKNOWN=0,FAULT_CLEAR=1,FAULT_PRESENT=2;
    private final boolean light;
    private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF rect=new RectF();
    private final Path path=new Path();
    private final EnumMap<OverviewGauge,Double> values=new EnumMap<>(OverviewGauge.class);
    private final EnumMap<OverviewGauge,ArrayDeque<Point>> history=new EnumMap<>(OverviewGauge.class);
    private final EnumMap<OverviewGauge,Double> minimums=new EnumMap<>(OverviewGauge.class),maximums=new EnumMap<>(OverviewGauge.class);
    private int family=0,connection=DISCONNECTED,fault=FAULT_UNKNOWN;
    private long timestamp=-1;
    private boolean airBackup,mapBackup,simulation;
    private static final class Point {
        final long at;final Double value;
        Point(long at,Double value){this.at=at;this.value=value;}
    }
    public EngineInstrumentsView(Context context){
        super(context);light=UiPalette.light(context);setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_YES);
        for(OverviewGauge g:OverviewGauge.values())history.put(g,new ArrayDeque<>());
        updateDescription();
    }
    private int c(int dark,int bright){return light?bright:dark;}
    private float dp(float value){return value*getResources().getDisplayMetrics().density;}
    private List<OverviewGauge> cards(){return OverviewGauge.visible(family);}
    private int columns(int width){
        float available=width/getResources().getDisplayMetrics().density;
        return available>=660?6:available>=440?4:available>=330?3:2;
    }
    private float tileWidth(int width,int columns){return (width-dp(5)*(columns-1))/columns;}
    @Override protected void onMeasure(int widthSpec,int heightSpec){
        int width=MeasureSpec.getSize(widthSpec),n=columns(width),rows=(cards().size()+n-1)/n;
        float tile=tileWidth(width,n),height=tile*H/W;
        int desiredHeight=Math.round(rows*height+(rows-1)*dp(5));
        setMeasuredDimension(resolveSize(width,widthSpec),resolveSize(desiredHeight,heightSpec));
    }
    public void setFamily(int selected){
        if(selected<0||selected>3||selected==family)return;
        family=selected;clearSamples();requestLayout();updateDescription();invalidate();
    }
    private void clearSamples(){
        values.clear();minimums.clear();maximums.clear();timestamp=-1;airBackup=false;mapBackup=false;
        for(ArrayDeque<Point> points:history.values())points.clear();
    }
    public void setSample(Map<String,Double> sample){setSample(sample,System.currentTimeMillis());}
    public void setSample(Map<String,Double> sample,long receivedAt){
        if(sample==null){clearSamples();updateDescription();invalidate();return;}
        if(timestamp>=0&&receivedAt<timestamp)clearSamples();
        if(receivedAt<=0)receivedAt=System.currentTimeMillis();
        timestamp=receivedAt;
        boolean fahrenheit=AppPreferences.fahrenheit(getContext());
        values.clear();
        for(OverviewGauge gauge:cards()){
            if(gauge==OverviewGauge.SYSTEM)continue;
            Double value=gauge.read(family,sample);
            Double shown=value==null?null:gauge.display(value,fahrenheit);
            if(shown!=null){
                values.put(gauge,shown);
                OverviewGauge.Spec spec=gauge.spec(family,fahrenheit);
                // Only the visual scale expands; the original numeric measurement is retained.
                if(shown<spec.min)minimums.merge(gauge,Math.floor(shown),Math::min);
                if(shown>spec.max)maximums.merge(gauge,Math.ceil(shown),Math::max);
            }
            ArrayDeque<Point> points=history.get(gauge);
            if(points.peekLast()==null||points.peekLast().at!=receivedAt)points.addLast(new Point(receivedAt,shown));
            else {points.removeLast();points.addLast(new Point(receivedAt,shown));}
            while(!points.isEmpty()&&(points.size()>CAP||receivedAt-points.peekFirst().at>WINDOW_MS))points.removeFirst();
        }
        airBackup=family==2&&Double.valueOf(1).equals(sample.get("intake_air_backup_active"));
        mapBackup=family==2&&Double.valueOf(1).equals(sample.get("map_backup_active"));
        updateDescription();invalidate();
    }
    public void setConnection(boolean connected,boolean transitioning){
        int next=connected?CONNECTED:transitioning?CONNECTING:DISCONNECTED;
        if(next!=CONNECTED){fault=FAULT_UNKNOWN;clearSamples();}
        if(connection!=next||next!=CONNECTED){connection=next;updateDescription();invalidate();}
    }
    public void setFaultState(int next){if(fault!=next){fault=next;updateDescription();invalidate();}}
    public void setSimulation(boolean enabled){if(simulation!=enabled){simulation=enabled;updateDescription();invalidate();}}
    private String title(OverviewGauge g){
        int res;
        switch(g){
            case RPM:res=R.string.instrument_rpm;break;
            case COOLANT:res=R.string.instrument_coolant;break;
            case MAP:res=R.string.instrument_map;break;
            case THROTTLE:res=family==3?R.string.desktop_gauge_throttle_voltage:R.string.instrument_throttle;break;
            case BATTERY:res=R.string.instrument_battery;break;
            case TRIM:res=R.string.desktop_gauge_trim;break;
            case LAMBDA:res=family==2?R.string.desktop_gauge_lambda_estimate:R.string.instrument_lambda;break;
            case DWELL:res=R.string.desktop_gauge_dwell;break;
            case AIR:res=R.string.desktop_gauge_air;break;
            case IAC:res=R.string.desktop_gauge_iac;break;
            case ADVANCE:res=family==2?R.string.desktop_gauge_injection:R.string.desktop_gauge_advance;break;
            default:res=R.string.desktop_gauge_system;
        }
        return getResources().getString(res);
    }
    private String unit(OverviewGauge g,OverviewGauge.Spec spec){
        if(g==OverviewGauge.RPM)return getResources().getString(R.string.instrument_speed_unit);
        if(g==OverviewGauge.IAC&&family==2)return getResources().getString(R.string.desktop_gauge_steps);
        return spec.unit;
    }
    private String format(double value,int decimals){
        return String.format(getResources().getConfiguration().getLocales().get(0),"%."+decimals+"f",value);
    }
    private String systemText(){
        if(simulation){
            if(connection!=CONNECTED)return getResources().getString(R.string.simulation_connecting);
            return getResources().getString(fault==FAULT_PRESENT?R.string.simulation_fault:
                    fault==FAULT_CLEAR?R.string.simulation_no_fault:R.string.desktop_gauge_unknown);
        }
        if(connection==DISCONNECTED)return getResources().getString(R.string.state_disconnected);
        if(connection==CONNECTING)return getResources().getString(R.string.state_connecting);
        return getResources().getString(fault==FAULT_PRESENT?R.string.desktop_gauge_fault:
                fault==FAULT_CLEAR?R.string.desktop_gauge_clear:R.string.desktop_gauge_unknown);
    }
    private int systemColor(){return connection!=CONNECTED||fault==FAULT_UNKNOWN?0xffff9828:fault==FAULT_PRESENT?RED:GREEN;}
    private void updateDescription(){
        StringBuilder text=new StringBuilder(getResources().getString(R.string.instrument_dashboard));
        boolean f=AppPreferences.fahrenheit(getContext());
        for(OverviewGauge g:cards()){
            text.append(". ").append(title(g)).append(" : ");
            if(g==OverviewGauge.SYSTEM){text.append(systemText());continue;}
            Double x=connection==CONNECTED?values.get(g):null;OverviewGauge.Spec spec=g.spec(family,f);
            text.append(x==null?getResources().getString(R.string.instrument_missing):format(x,spec.decimals)+" "+unit(g,spec));
        }
        if(connection!=CONNECTED)text.append(". ").append(getResources().getString(R.string.desktop_gauge_rest));
        if(simulation)text.append(". ").append(getResources().getString(R.string.simulation_notice));
        setContentDescription(text.toString());
    }
    private void fill(int color){p.setShader(null);p.setColor(color);p.setStyle(Paint.Style.FILL);}
    private void stroke(int color,float width){p.setShader(null);p.setColor(color);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(width);p.setStrokeCap(Paint.Cap.ROUND);}
    private void text(Canvas canvas,String value,float x,float y,float size,int color,float maxWidth,boolean bold){
        fill(color);p.setTypeface(bold?Typeface.create(Typeface.DEFAULT,Typeface.BOLD):Typeface.DEFAULT);p.setTextAlign(Paint.Align.CENTER);p.setTextSize(size);
        float measured=p.measureText(value);if(measured>maxWidth)p.setTextSize(Math.max(5,size*maxWidth/measured));
        canvas.drawText(value,x,y-(p.ascent()+p.descent())/2,p);
    }
    private void card(Canvas canvas,OverviewGauge gauge){
        rect.set(.5f,.5f,W-.5f,H-.5f);fill(c(0xff0c1217,0xffffffff));canvas.drawRoundRect(rect,5,5,p);
        stroke(c(0xff34414a,0xffc4cdd5),1);canvas.drawRoundRect(rect,5,5,p);
        text(canvas,title(gauge).toUpperCase(getResources().getConfiguration().getLocales().get(0)),CX,14,12,c(0xffedf2f4,0xff101820),174,true);
        stroke(c(0xff27333b,0xffcbd5de),1);canvas.drawLine(8,25,180,25,p);
    }
    private void arc(Canvas canvas,double lo,double hi,double min,double max,int color,float width){
        lo=Math.max(lo,min);hi=Math.min(hi,max);if(hi<=lo||max<=min)return;
        rect.set(CX-ARC,CY-ARC,CX+ARC,CY+ARC);
        stroke(color,width);canvas.drawArc(rect,START+SWEEP*(float)((lo-min)/(max-min)),SWEEP*(float)((hi-lo)/(max-min)),false,p);
    }
    private void dial(Canvas canvas,OverviewGauge g){
        boolean f=AppPreferences.fahrenheit(getContext());
        OverviewGauge.Spec spec=g.spec(family,f);
        double min=Math.min(spec.min,minimums.getOrDefault(g,spec.min)),max=Math.max(spec.max,maximums.getOrDefault(g,spec.max));
        Double reading=connection==CONNECTED?values.get(g):null;int fg=c(0xffeef2f4,0xff101820);
        fill(0xffffffff);p.setShader(new RadialGradient(CX-16,CY-19,DIAL_RADIUS*1.22f,
            light?new int[]{0xfff9fafb,0xff9fa9b3,0xffeef1f4,0xffb0bac3,0xffe9edf1}:new int[]{0xff56616a,0xff252e35,0xff10171c,0xff060a0d,0xff020304},
            new float[]{0,.17f,.55f,.83f,1},Shader.TileMode.CLAMP));
        canvas.drawCircle(CX,CY,DIAL_RADIUS,p);stroke(c(0xff66727a,0xff87939d),1.35f);canvas.drawCircle(CX,CY,DIAL_RADIUS,p);
        fill(c(0xff05090c,0xffffffff));canvas.drawCircle(CX,CY,DIAL_RADIUS-5.8f,p);
        stroke(c(0xff151d22,0xffd5dce2),5.8f);canvas.drawCircle(CX,CY,DIAL_RADIUS-5.8f,p);
        stroke(c(0xff3d4a53,0xffacb8c2),1.2f);canvas.drawCircle(CX,CY,ARC,p);
        arc(canvas,min,max,min,max,c(0xff38434a,0xff9aa7b2),2.1f);
        if(g==OverviewGauge.RPM){arc(canvas,6000,6500,min,max,0xffff9a20,3.8f);arc(canvas,6500,8000,min,max,RED,4.2f);}
        if(g==OverviewGauge.BATTERY){arc(canvas,13.5,14.5,min,max,GREEN,3.8f);arc(canvas,14.5,max,min,max,RED,4.2f);}
        if(g==OverviewGauge.COOLANT){arc(canvas,g.display(85,f),g.display(95,f),min,max,GREEN,3.8f);arc(canvas,g.display(95,f),max,min,max,RED,4.2f);}
        if(g==OverviewGauge.AIR)arc(canvas,g.display(50,f),g.display(80,f),min,max,RED,4.2f);
        if(g==OverviewGauge.ADVANCE&&family!=2){arc(canvas,5,15,min,max,GREEN,3.8f);arc(canvas,15,max,min,max,RED,4.2f);}
        boolean rpm=g==OverviewGauge.RPM;int ticks=rpm?64:40,labels=rpm?8:4;
        for(int i=0;i<=ticks;i++){
            boolean major=i%(rpm?8:10)==0,medium=!major&&i%(rpm?4:5)==0;
            double angle=Math.toRadians(START+SWEEP*i/ticks),cos=Math.cos(angle),sin=Math.sin(angle);
            float outer=DIAL_RADIUS-8,inner=outer-(major?13.5f:medium?8.2f:4.5f);
            stroke(major?fg:medium?c(0xffb4bec5,0xff344250):c(0xff707d85,0xff6c7781),major?1.55f:medium?1:.68f);
            canvas.drawLine(CX+(float)(cos*inner),CY+(float)(sin*inner),CX+(float)(cos*outer),CY+(float)(sin*outer),p);
        }
        for(int i=0;i<=labels;i++){
            double v=min+(max-min)*i/labels,ang=Math.toRadians(START+SWEEP*i/labels);
            String label=rpm?format(v/1000,0):format(v,Math.abs(max-min)<=25?1:0);
            text(canvas,label,CX+(float)(Math.cos(ang)*(DIAL_RADIUS-32)),CY+(float)(Math.sin(ang)*(DIAL_RADIUS-32)),9,fg,35,true);
        }
        Double needle=OverviewGauge.needleFraction(reading,connection==CONNECTED,min,max);
        if(needle!=null){
            double angle=Math.toRadians(START+SWEEP*needle);
            float dx=(float)Math.cos(angle),dy=(float)Math.sin(angle);
            path.reset();path.moveTo(CX+dx*(DIAL_RADIUS-13),CY+dy*(DIAL_RADIUS-13));path.lineTo(CX-dy*3.4f,CY+dx*3.4f);
            path.lineTo(CX-dx*11,CY-dy*11);path.lineTo(CX+dy*3.4f,CY-dx*3.4f);path.close();
            fill(0xffff7417);canvas.drawPath(path,p);
        }
        fill(0xff293239);canvas.drawCircle(CX,CY,6.3f,p);stroke(0xff77838a,1);canvas.drawCircle(CX,CY,6.3f,p);
        fill(0xff59636a);canvas.drawCircle(CX,CY,2.6f,p);
        text(canvas,reading==null?"--":format(reading,spec.decimals),CX,137,23,fg,90,true);
        text(canvas,unit(g,spec),CX,157,10,c(0xffd0d8dc,0xff101820),98,true);
        if(family==2&&(g==OverviewGauge.AIR||g==OverviewGauge.MAP)){
            boolean active=g==OverviewGauge.AIR?airBackup:mapBackup;
            fill(active?0xffff8a00:c(0xff342a21,0xffe2d9cf));canvas.drawCircle(14,177,5,p);
            stroke(active?0xffb84d00:0xff99704b,1);canvas.drawCircle(14,177,5,p);
            if(active)text(canvas,getResources().getString(R.string.desktop_gauge_backup),100,177,10,c(0xffffad50,0xff963b00),148,true);
        }
        trace(canvas,g);
    }
    private void trace(Canvas canvas,OverviewGauge gauge){
        rect.set(8,192,180,217);fill(c(0xff070c10,0xffffffff));canvas.drawRoundRect(rect,3,3,p);
        stroke(c(0xff2d3942,0xffcbd4dc),.85f);canvas.drawRoundRect(rect,3,3,p);
        stroke(c(0xff192229,0xffd8e0e7),.5f);canvas.drawLine(12,204.5f,176,204.5f,p);
        for(int i=1;i<6;i++)canvas.drawLine(8+172*i/6f,195,8+172*i/6f,214,p);
        if(connection!=CONNECTED||timestamp<0)return;
        ArrayDeque<Point> points=history.get(gauge);double min=Double.POSITIVE_INFINITY,max=Double.NEGATIVE_INFINITY;
        for(Point pt:points)if(pt.value!=null){min=Math.min(min,pt.value);max=Math.max(max,pt.value);}
        if(!Double.isFinite(min)||!Double.isFinite(max))return;
        if(max-min<.001){min-=1;max+=1;}
        path.reset();boolean start=true;long origin=timestamp-WINDOW_MS;
        for(Point pt:points){
            if(pt.value==null){start=true;continue;}
            float x=13+162*(float)((pt.at-origin)/(double)WINDOW_MS),y=214-19*(float)((pt.value-min)/(max-min));
            if(start){path.moveTo(x,y);start=false;}else path.lineTo(x,y);
        }
        stroke(ORANGE,1.25f);canvas.drawPath(path,p);
    }
    private void system(Canvas canvas){
        int color=systemColor();float cx=94,cy=97,rr=45;
        path.reset();path.moveTo(cx,cy-rr);path.lineTo(cx+rr*.75f,cy-rr*.65f);path.lineTo(cx+rr*.62f,cy+rr*.28f);
        path.quadTo(cx,cy+rr,cx-rr*.62f,cy+rr*.28f);path.lineTo(cx-rr*.75f,cy-rr*.65f);path.close();
        stroke(color,2.6f);canvas.drawPath(path,p);
        if(connection==CONNECTED&&fault==FAULT_CLEAR){stroke(color,3.3f);canvas.drawLine(cx-18,cy+2,cx-5,cy+15,p);canvas.drawLine(cx-5,cy+15,cx+23,cy-18,p);}
        else if(connection==CONNECTED&&fault==FAULT_PRESENT){stroke(color,3.3f);canvas.drawLine(cx,cy-15,cx,cy+7,p);fill(color);canvas.drawCircle(cx,cy+16,2,p);}
        text(canvas,systemText(),CX,171,13,color,168,true);
        text(canvas,getResources().getString(R.string.desktop_gauge_system_hint),CX,202,9,c(0xff8d99a3,0xff485767),166,false);
    }
    @Override protected void onDraw(Canvas canvas){
        super.onDraw(canvas);
        int n=columns(getWidth());float tile=tileWidth(getWidth(),n),height=tile*H/W,gap=dp(5);
        if(tile<=0)return;List<OverviewGauge> items=cards();
        for(int i=0;i<items.size();i++){
            OverviewGauge gauge=items.get(i);canvas.save();
            canvas.translate((i%n)*(tile+gap),(i/n)*(height+gap));canvas.scale(tile/W,tile/W);
            card(canvas,gauge);if(gauge==OverviewGauge.SYSTEM)system(canvas);else dial(canvas,gauge);
            canvas.restore();
        }
    }
}
