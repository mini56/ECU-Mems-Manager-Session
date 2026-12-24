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
    private static final int PANEL=0xff222a36,TRACK=0xff3d4c60,VALUE=0xfff0f3f5,MUTED=0xffa4b2c2,ACCENT=0xff60c7dc;
    private static final EngineInstrument[] ITEMS=EngineInstrument.values();
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF rect=new RectF();
    private Map<String,Double> values=Collections.emptyMap();
    public EngineInstrumentsView(Context context){super(context);setSample(null);}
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
        values=received;StringBuilder content=new StringBuilder("Instruments moteur. ");
        for(EngineInstrument item:ITEMS){EngineInstrument.Reading reading=item.reading(values);content.append(item.label).append(" : ").append(reading.present?format(item,reading.value)+" "+item.unit:"non reçu").append(". ");}
        setContentDescription(content.toString());invalidate();
    }
    private static String format(EngineInstrument item,double value){return String.format(Locale.FRANCE,"%."+item.decimals+"f",value);}
    private void text(Canvas canvas,String value,float x,float y,float size,int color){
        paint.setStyle(Paint.Style.FILL);paint.setColor(color);paint.setTextSize(dp(size));paint.setTextAlign(Paint.Align.CENTER);canvas.drawText(value,x,y,paint);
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
            text(canvas,item.label,cx,top+dp(19),12,VALUE);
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
            text(canvas,reading.present?format(item,reading.value)+" "+item.unit:"—",cx,bottom-dp(23),15,reading.present?VALUE:MUTED);
            String range=reading.outsideDisplayRange?"Hors échelle visuelle":format(item,item.minimum)+" – "+format(item,item.maximum);
            text(canvas,range,cx,bottom-dp(8),10,MUTED);
        }
    }
}
