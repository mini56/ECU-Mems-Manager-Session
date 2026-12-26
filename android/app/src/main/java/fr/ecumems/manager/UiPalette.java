package fr.ecumems.manager;

import android.content.Context;
import android.content.res.ColorStateList;
import android.graphics.drawable.GradientDrawable;
import android.graphics.drawable.StateListDrawable;
import android.widget.Button;

/** Android equivalent of the Windows darkstyle.cpp / styles.h shell palette. */
final class UiPalette {
    static final String PREFS="appearance", KEY="light";
    final boolean light;
    final int background,panel,plot,track,text,muted,accent,heading,grey,warning,green,red;
    private final int button,pressed,border,disabled,disabledText,disabledBorder;
    static boolean light(Context c){return c.getSharedPreferences(PREFS,Context.MODE_PRIVATE).getBoolean(KEY,false);}
    UiPalette(boolean light){
        this.light=light;
        background=light?0xffffffff:0xff070c11;
        panel=light?0xfff8fafc:0xff141d24;
        plot=light?0xfff7f9fb:0xff071016;
        track=light?0xffcbd5df:0xff35434e;
        text=light?0xff202936:0xfff0f3f5;
        muted=light?0xff475564:0xffa4b2c2;
        accent=light?0xfff07800:0xffff7a00;
        heading=light?0xffa95800:0xffffa149;
        // Status semantics are unchanged; darker foregrounds give light mode contrast.
        grey=light?0xff596675:0xff8493a3;
        warning=light?0xffa95800:0xffff9a41;
        green=light?0xff19753c:0xff65d48a;
        red=light?0xffb3261e:0xffff7373;
        button=light?0xfff3f6f9:0xff1b252c;
        pressed=light?0xffffead4:0xff3b2918;
        border=light?0xffbfcbd7:0xff35434e;
        disabled=light?0xfff3f5f8:0xff141b20;
        disabledText=light?0xff657281:0xff8493a3;
        disabledBorder=light?0xffd6dce2:0xff27313a;
    }
    private GradientDrawable shape(Context c,int fill,int stroke){
        GradientDrawable d=new GradientDrawable();d.setColor(fill);
        float density=c.getResources().getDisplayMetrics().density;
        d.setCornerRadius(5*density);d.setStroke(Math.max(1,Math.round(density)),stroke);return d;
    }
    void styleButton(Button b,boolean primary){
        int l=b.getPaddingLeft(),t=b.getPaddingTop(),r=b.getPaddingRight(),bottom=b.getPaddingBottom();
        StateListDrawable states=new StateListDrawable();
        states.addState(new int[]{-android.R.attr.state_enabled},shape(b.getContext(),disabled,disabledBorder));
        states.addState(new int[]{android.R.attr.state_pressed},shape(b.getContext(),primary?0xffff9a32:pressed,accent));
        states.addState(new int[]{android.R.attr.state_focused},shape(b.getContext(),primary?accent:button,accent));
        states.addState(new int[]{},shape(b.getContext(),primary?accent:button,primary?accent:border));
        b.setBackgroundTintList(null);b.setBackground(states);b.setPadding(l,t,r,bottom);
        b.setTextColor(new ColorStateList(new int[][]{new int[]{-android.R.attr.state_enabled},new int[]{}},
            new int[]{disabledText,primary?0xff101419:text}));
    }
}
