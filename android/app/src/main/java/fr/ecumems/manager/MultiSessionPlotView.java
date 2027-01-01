package fr.ecumems.manager;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.view.View;
import fr.ecumems.manager.core.SessionAnalysis;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Shared time origin and common ordinate for series with the same known unit.
 * Observed buckets only: no synthetic samples or connecting lines. */
public final class MultiSessionPlotView extends View {
    private static final int[] COLORS={0xffe57a24,0xff3d91de,0xff32a47c,0xffb779df,0xffd64b5b,0xff9a9f27,0xff37a6b0,0xffb08059};
    public static int seriesColor(int i){return COLORS[i%COLORS.length];}
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final UiPalette palette;
    private List<SessionAnalysis.Timeline> series=new ArrayList<>();
    private long first,last;
    private String unit="";
    public MultiSessionPlotView(Context context){super(context);palette=new UiPalette(UiPalette.light(context));}
    public void setSeries(List<SessionAnalysis.Timeline> timelines,List<String> names,String unit,long first,long last){
        series=new ArrayList<>(timelines);this.unit=unit==null?"":unit;this.first=first;this.last=last;
        setContentDescription(android.text.TextUtils.join(", ",names)+" · "+this.unit);invalidate();
    }
    private float dp(float value){return value*getResources().getDisplayMetrics().density;}
    private String number(double n){return String.format(Locale.FRANCE,"%.4g",n);}
    private void label(Canvas canvas,String text,float x,float y,Paint.Align align){
        paint.setColor(palette.text);paint.setTextSize(dp(11));paint.setTextAlign(align);canvas.drawText(text,x,y,paint);
    }
    private float y(double value,double low,double high,float top,float bottom){
        if(high==low)return (top+bottom)/2;
        double scale=Math.max(Math.abs(low),Math.abs(high));
        double span=high/scale-low/scale;
        if(!Double.isFinite(span)||span==0)return (top+bottom)/2;
        return bottom-(float)(Math.max(0,Math.min(1,(value/scale-low/scale)/span))*(bottom-top));
    }
    @Override protected void onDraw(Canvas canvas){
        super.onDraw(canvas);canvas.drawColor(palette.plot);
        if(series.isEmpty())return;
        double low=Double.POSITIVE_INFINITY,high=Double.NEGATIVE_INFINITY;
        for(SessionAnalysis.Timeline t:series){low=Math.min(low,t.summary.min);high=Math.max(high,t.summary.max);}
        if(!Double.isFinite(low)||!Double.isFinite(high))return;
        paint.setTextSize(dp(11));
        float left=Math.max(dp(50),dp(15)+Math.max(paint.measureText(number(low)),paint.measureText(number(high)))),right=getWidth()-dp(14),top=dp(24),bottom=getHeight()-dp(29);
        if(right<=left||bottom<=top)return;
        paint.setStrokeWidth(dp(1));paint.setColor(palette.track);
        for(int i=0;i<=4;i++){float y=top+(bottom-top)*i/4;canvas.drawLine(left,y,right,y,paint);}
        canvas.drawLine(left,top,left,bottom,paint);
        label(canvas,unit,left,dp(15),Paint.Align.LEFT);
        label(canvas,number(high),left-dp(6),high==low?(top+bottom)/2+dp(4):top+dp(4),Paint.Align.RIGHT);
        if(high!=low)label(canvas,number(low),left-dp(6),bottom,Paint.Align.RIGHT);
        long duration=last-first;
        label(canvas,"0 s",left,bottom+dp(18),Paint.Align.LEFT);
        if(duration>0)label(canvas,number(duration/1000.0)+" s",right,bottom+dp(18),Paint.Align.RIGHT);
        paint.setStrokeWidth(dp(1.7f));
        for(int i=0;i<series.size();i++){
            paint.setColor(seriesColor(i));
            for(SessionAnalysis.Bucket bucket:series.get(i).buckets){
                double ms=(bucket.fromMs-first)/2.0+(bucket.toMs-first)/2.0;
                float x=duration==0?(left+right)/2:left+(float)(ms/duration*(right-left));
                float a=y(bucket.min,low,high,top,bottom),b=y(bucket.max,low,high,top,bottom);
                if(a==b)canvas.drawCircle(x,a,dp(2.1f),paint);else canvas.drawLine(x,b,x,a,paint);
            }
        }
    }
}
