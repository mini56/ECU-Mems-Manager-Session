package fr.ecumems.manager;
import android.graphics.Canvas;
import android.graphics.ColorFilter;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.PixelFormat;
import android.graphics.RectF;
import android.graphics.drawable.Drawable;
/** Geometry of the 16 Windows icons from uishell.cpp::iconForRank,
 * plus the original sidebar collapse/expand utility glyphs. */
final class DesktopNavIcon extends Drawable {
    static final int COLLAPSE=16, EXPAND=17;
    private final int rank,color,size;
    private final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
    DesktopNavIcon(int rank,int color,int size){
        this.rank=rank;this.color=color;this.size=size;
        p.setColor(color);p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(1.7f);
        p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);
    }
    private void line(Canvas c,float x,float y,float a,float b){c.drawLine(x,y,a,b,p);}
    private void round(Canvas c,float x,float y,float w,float h,float r){c.drawRoundRect(new RectF(x,y,x+w,y+h),r,r,p);}
    private void oval(Canvas c,float x,float y,float w,float h){c.drawOval(new RectF(x,y,x+w,y+h),p);}
    private void dot(Canvas c,float x,float y,float r){oval(c,x-r,y-r,2*r,2*r);}
    private void path(Canvas c,boolean close,float... points){
        Path q=new Path();q.moveTo(points[0],points[1]);
        for(int i=2;i<points.length;i+=2)q.lineTo(points[i],points[i+1]);
        if(close)q.close();c.drawPath(q,p);
    }
    @Override public void draw(Canvas c){
        if(getBounds().isEmpty())return;
        c.save();c.translate(getBounds().left,getBounds().top);
        c.scale(getBounds().width()/22f,getBounds().height()/22f);
        switch(rank){
            case 0:
                round(c,3,4,7,6,1.2f);round(c,12,4,7,6,1.2f);round(c,3,12,7,6,1.2f);round(c,12,12,7,6,1.2f);break;
            case 1:
                line(c,5,17,16,6);line(c,7,19,18,8);line(c,13,5,19,11);line(c,4,14,9,19);line(c,4,18,2.5f,19.5f);break;
            case 2:
                line(c,4,6,18,6);line(c,4,11,18,11);line(c,4,16,18,16);dot(c,9,6,2);dot(c,14,11,2);dot(c,7,16,2);break;
            case 3:
                oval(c,6,6,10,10);dot(c,11,11,2.4f);line(c,11,3,11,6);line(c,11,16,11,19);line(c,3,11,6,11);line(c,16,11,19,11);break;
            case 4:
                path(c,true,11,3.5f,19,18,3,18);line(c,11,8,11,13);c.drawPoint(11,16,p);break;
            case 5:
                oval(c,4,4,11,11);line(c,14,14,19,19);line(c,7,10,9.5f,12.5f);line(c,9.5f,12.5f,13,8);break;
            case 6:
                round(c,3,4,16,11,3);line(c,8,15,6,19);line(c,8,15,12,15);dot(c,8,9.5f,.7f);dot(c,11,9.5f,.7f);dot(c,14,9.5f,.7f);break;
            case 7:
                line(c,4,18,4,5);line(c,4,18,19,18);path(c,false,5,15,9,10,12,12,18,6);break;
            case 8:
                round(c,4,12,3,6,.8f);round(c,9.5f,8,3,10,.8f);round(c,15,4,3,14,.8f);line(c,3,18.5f,19,18.5f);break;
            case 9:
                round(c,3,7,9,8,4);round(c,10,7,9,8,4);line(c,8,11,14,11);break;
            case 10:
                round(c,3.5f,3.5f,15,15,1.5f);line(c,8.5f,4,8.5f,18);line(c,13.5f,4,13.5f,18);line(c,4,8.5f,18,8.5f);line(c,4,13.5f,18,13.5f);break;
            case 11:
                oval(c,4,4,14,5);line(c,4,6.5f,4,16);line(c,18,6.5f,18,16);c.drawArc(new RectF(4,13.5f,18,18.5f),180,-180,false,p);c.drawArc(new RectF(4,9,18,14),180,-180,false,p);break;
            case 12:
                round(c,3,4,16,14,2);line(c,6,8,9,11);line(c,9,11,6,14);line(c,11.5f,14,16,14);break;
            case 14:
                round(c,3,4,4.5f,14,1);round(c,8.75f,4,4.5f,14,1);round(c,14.5f,4,4.5f,14,1);break;
            case 15:
                round(c,3,5,10,12,2);line(c,13,9,18,9);line(c,13,13,18,13);line(c,18,7,18,15);line(c,5,8,10,8);line(c,5,11,10,11);line(c,5,14,10,14);break;
            case COLLAPSE:
                line(c,4.6f,3.7f,4.6f,18.3f);line(c,8.3f,11,17.4f,11);line(c,8.3f,11,14.7f,6.4f);line(c,8.3f,11,14.7f,15.6f);break;
            case EXPAND:
                line(c,17.4f,3.7f,17.4f,18.3f);line(c,17.4f,11,8.3f,11);line(c,17.4f,11,7.3f,6.4f);line(c,17.4f,11,7.3f,15.6f);break;
            default: dot(c,11,11,7);break; // rank 13 uses the Windows fallback circle
        }
        c.restore();
    }
    @Override public int getIntrinsicWidth(){return size;}
    @Override public int getIntrinsicHeight(){return size;}
    @Override public void setAlpha(int alpha){p.setAlpha(alpha);invalidateSelf();}
    @Override public void setColorFilter(ColorFilter filter){p.setColorFilter(filter);invalidateSelf();}
    @Override public int getOpacity(){return PixelFormat.TRANSLUCENT;}
}
