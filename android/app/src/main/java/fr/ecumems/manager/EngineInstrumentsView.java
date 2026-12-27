package fr.ecumems.manager;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.View;
import fr.ecumems.manager.core.EngineInstrument;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;

/** Compact native dashboard. The needle is absent when the current frame did not supply the value. */
public final class EngineInstrumentsView extends View {
    private final int PANEL,TRACK,VALUE,MUTED,ACCENT;
    private static final EngineInstrument[] ITEMS=EngineInstrument.values();
    private final android.text.TextPaint paint=new android.text.TextPaint(Paint.ANTI_ALIAS_FLAG);
    private final RectF rect=new RectF();
    private Map<String,Double> values=Collections.emptyMap();
    public EngineInstrumentsView(Context context){super(context);UiPalette p=new UiPalette(UiPalette.light(context));PANEL=p.panel;TRACK=p.track;VALUE=p.text;MUTED=p.muted;ACCENT=p.accent;setSample(null);}
    private float dp(float value){return value*getResources().getDisplayMetrics().density;}
    private int columns(int width){return width>=dp(570)?3:2;}
    @Override protected void onMeasure(int widthSpec,int heightSpec){
        int width=MeasureSpec.getSize(widthSpec),columns=columns(width),rows=(ITEMS.length+columns-1)/columns;
        int desiredHeight=Math.round(rows*dp(145)+(rows-1)*dp(6));
        setMeasuredDimension(resolveSize(width,widthSpec),resolveSize(desiredHeight,heightSpec));
    }
    public void setSample(Map<String,Double> sample){
        Map<String,Double> received=new LinkedHashMap<>();
        if(sample!=null)for(EngineInstrument item:ITEMS){Double value=sample.get(item.key);if(value!=null&&Double.isFinite(value))received.put(item.key,value);}
        values=received;StringBuilder content=new StringBuilder(getResources().getString(R.string.instrument_dashboard)+". ");
        for(EngineInstrument item:ITEMS){EngineInstrument.Reading reading=item.reading(values);content.append(label(item)).append(" : ").append(reading.present?format(item,reading.value)+" "+unit(item):getResources().getString(R.string.instrument_missing)).append(". ");}
        setContentDescription(content.toString());invalidate();
    }
    private String format(EngineInstrument item,double value){double shown=AppPreferences.displayValue(value,item.unit,AppPreferences.fahrenheit(getContext()));return String.format(getResources().getConfiguration().getLocales().get(0),"%."+item.decimals+"f",shown);}
    private String unit(EngineInstrument item){return item==EngineInstrument.RPM?getResources().getString(R.string.instrument_speed_unit):AppPreferences.displayUnit(item.unit,AppPreferences.fahrenheit(getContext()));}
    private String label(EngineInstrument item){
        int res;
        switch(item){
            case RPM:res=R.string.instrument_rpm;break;
            case COOLANT:res=R.string.instrument_coolant;break;
            case MAP:res=R.string.instrument_map;break;
            case BATTERY:res=R.string.instrument_battery;break;
            case THROTTLE:res=R.string.instrument_throttle;break;
            default:res=R.string.instrument_lambda;
        }
        return getResources().getString(res);
    }
    private void text(Canvas canvas,String value,float x,float y,float size,int color,float maxWidth){
        paint.setStyle(Paint.Style.FILL);paint.setColor(color);paint.setTextSize(dp(size));paint.setTextAlign(Paint.Align.CENTER);
        float measured=paint.measureText(value);if(measured>maxWidth)paint.setTextSize(Math.max(dp(9),dp(size)*maxWidth/measured));
        CharSequence fitting=android.text.TextUtils.ellipsize(value,paint,Math.max(1,maxWidth),android.text.TextUtils.TruncateAt.END);canvas.drawText(fitting.toString(),x,y,paint);
    }
    @Override protected void onDraw(Canvas canvas){
        super.onDraw(canvas);
        int columns=columns(getWidth()),rows=(ITEMS.length+columns-1)/columns;float gap=dp(6),tile=(getWidth()-(columns-1)*gap)/columns,cardHeight=(getHeight()-(rows-1)*gap)/rows;
        if(tile<=0||cardHeight<dp(95))return;
        for(int i=0;i<ITEMS.length;i++){
            int row=i/columns,col=i%columns;float left=col*(tile+gap),top=row*(cardHeight+gap),right=left+tile,bottom=top+cardHeight;
            EngineInstrument item=ITEMS[i];EngineInstrument.Reading reading=item.reading(values);
            float cx=(left+right)/2;
            paint.setStyle(Paint.Style.FILL);paint.setColor(PANEL);rect.set(left,top,right,bottom);canvas.drawRoundRect(rect,dp(9),dp(9),paint);
            text(canvas,label(item),cx,top+dp(19),12,VALUE,tile-dp(12));
            float radius=Math.min(tile*.35f,cardHeight*.30f),cy=top+dp(27)+radius;
            paint.setStyle(Paint.Style.STROKE);paint.setStrokeCap(Paint.Cap.ROUND);paint.setStrokeWidth(dp(5));paint.setColor(TRACK);
            rect.set(cx-radius,cy-radius,cx+radius,cy+radius);canvas.drawArc(rect,145,250,false,paint);
            if(reading.present){
                float angle=(float)(145+250*reading.fraction);
                paint.setColor(ACCENT);canvas.drawArc(rect,145,(float)(250*reading.fraction),false,paint);
                double rad=Math.toRadians(angle);paint.setStrokeWidth(dp(2.5f));
                canvas.drawLine(cx,cy,cx+(float)(radius*.85*Math.cos(rad)),cy+(float)(radius*.85*Math.sin(rad)),paint);
                paint.setStyle(Paint.Style.FILL);canvas.drawCircle(cx,cy,dp(3),paint);
            }
            text(canvas,reading.present?format(item,reading.value)+" "+unit(item):"—",cx,bottom-dp(23),15,reading.present?VALUE:MUTED,tile-dp(12));
            String range=reading.outsideDisplayRange?getResources().getString(R.string.instrument_outside):format(item,item.minimum)+" – "+format(item,item.maximum);
            text(canvas,range,cx,bottom-dp(8),10,MUTED,tile-dp(12));
        }
    }
}
