package fr.ecumems.manager;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.view.View;

import fr.ecumems.manager.core.SessionAnalysis;
import java.util.Locale;

/** Native plot with time-proportional positions and observed min/max bars, no invented connecting lines. */
public final class SessionPlotView extends View {
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final UiPalette palette;
    private SessionAnalysis.Timeline timeline;
    private String unit="";
    public SessionPlotView(Context context){super(context);palette=new UiPalette(UiPalette.light(context));setContentDescription("Courbe de mesures enregistrées");}
    public void setTimeline(SessionAnalysis.Timeline timeline,String unit){
        this.timeline=timeline;this.unit=unit==null?"":unit;invalidate();
        if(timeline!=null)setContentDescription("Courbe : "+timeline.summary.count+" valeurs reçues, minimum "+number(timeline.summary.min)+", maximum "+number(timeline.summary.max)+" "+this.unit);
        else setContentDescription("Aucune mesure reçue");
    }
    private float dp(float value){return value*getResources().getDisplayMetrics().density;}
    private String number(double value){return String.format(Locale.FRANCE,"%.4g",value);}
    private void label(Canvas canvas,String value,float x,float y,Paint.Align align){
        paint.setColor(palette.text);paint.setTextSize(dp(11));paint.setTextAlign(align);canvas.drawText(value,x,y,paint);
    }
    private float ordinate(double value,double low,double high,float top,float bottom){
        if(high==low)return (top+bottom)/2;
        double scale=Math.max(Math.abs(low),Math.abs(high));
        double span=high/scale-low/scale;
        if(span==0||!Double.isFinite(span))return (top+bottom)/2;
        double fraction=(value/scale-low/scale)/span;
        return bottom-(float)(Math.max(0,Math.min(1,fraction))*(bottom-top));
    }
    @Override protected void onDraw(Canvas canvas){
        super.onDraw(canvas);canvas.drawColor(palette.plot);
        SessionAnalysis.Timeline data=timeline;
        float top=dp(24),bottom=getHeight()-dp(29),right=getWidth()-dp(14);
        if(data==null||data.buckets.isEmpty()||bottom<=top){
            label(canvas,"Aucune mesure reçue",getWidth()/2f,getHeight()/2f,Paint.Align.CENTER);return;
        }
        SessionAnalysis.Summary s=data.summary;
        paint.setTextSize(dp(11));
        float left=Math.max(dp(50),dp(15)+Math.max(paint.measureText(number(s.min)),paint.measureText(number(s.max))));
        if(right-left<dp(24)){label(canvas,"Élargir l’affichage",getWidth()/2f,getHeight()/2f,Paint.Align.CENTER);return;}
        paint.setStrokeWidth(dp(1));paint.setColor(palette.track);
        for(int i=0;i<=4;i++){float y=top+(bottom-top)*i/4;canvas.drawLine(left,y,right,y,paint);}
        canvas.drawLine(left,top,left,bottom,paint);
        label(canvas,unit,left,dp(15),Paint.Align.LEFT);
        label(canvas,number(s.max),left-dp(6),s.max==s.min?(top+bottom)/2+dp(4):top+dp(4),Paint.Align.RIGHT);
        if(s.max!=s.min)label(canvas,number(s.min),left-dp(6),bottom,Paint.Align.RIGHT);
        long duration=s.lastMs-s.firstMs;
        label(canvas,"0 s",left,bottom+dp(18),Paint.Align.LEFT);
        if(duration>0)label(canvas,number(duration/1000.0)+" s",right,bottom+dp(18),Paint.Align.RIGHT);
        paint.setColor(palette.accent);paint.setStrokeWidth(dp(1.7f));
        for(SessionAnalysis.Bucket bucket:data.buckets){
            double relative=(bucket.fromMs-s.firstMs)/2.0+(bucket.toMs-s.firstMs)/2.0;
            float x=duration==0?left+(right-left)/2:left+(float)(relative/duration*(right-left));
            float yMin=ordinate(bucket.min,s.min,s.max,top,bottom),yMax=ordinate(bucket.max,s.min,s.max,top,bottom);
            if(yMin==yMax)canvas.drawCircle(x,yMin,dp(2.1f),paint);else canvas.drawLine(x,yMax,x,yMin,paint);
        }
    }
}
