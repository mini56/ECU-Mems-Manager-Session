package fr.ecumems.manager;
import android.graphics.*;
import android.graphics.drawable.Drawable;

/** The four existing Windows utility symbols, rendered natively at 24dp. */
final class FileToolbarIcon extends Drawable {
    static final int RECORD=0,STOP=1,CAMERA=2,GALLERY=3;
    private final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG);
    private final int kind,color;
    FileToolbarIcon(int kind,int color){this.kind=kind;this.color=color;}
    @Override public void draw(Canvas c){
        Rect b=getBounds();if(b.width()==0||b.height()==0)return;
        c.save();c.translate(b.left,b.top);c.scale(b.width()/24f,b.height()/24f);
        paint.setColor(color);paint.setStrokeWidth(1.8f);paint.setStrokeCap(Paint.Cap.ROUND);paint.setStrokeJoin(Paint.Join.ROUND);
        paint.setStyle(Paint.Style.FILL);
        if(kind==RECORD)c.drawCircle(12,12,5.2f,paint);
        else if(kind==STOP)c.drawRoundRect(7,7,17,17,1.5f,1.5f,paint);
        else{
            paint.setStyle(Paint.Style.STROKE);
            if(kind==CAMERA){c.drawRoundRect(4,7,20,18,2,2,paint);c.drawCircle(12,12.5f,3.3f,paint);c.drawLine(8,7,10,5,paint);c.drawLine(10,5,14,5,paint);c.drawLine(14,5,16,7,paint);}
            else{c.drawRoundRect(4,5,20,19,2,2,paint);c.drawCircle(15.7f,9,1.5f,paint);Path mountain=new Path();mountain.moveTo(6,17);mountain.lineTo(10.2f,12.3f);mountain.lineTo(13,15);mountain.lineTo(16,12.2f);mountain.lineTo(19,17);c.drawPath(mountain,paint);}
        }
        c.restore();
    }
    @Override public void setAlpha(int a){paint.setAlpha(a);}
    @Override public void setColorFilter(ColorFilter f){paint.setColorFilter(f);}
    @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
}
