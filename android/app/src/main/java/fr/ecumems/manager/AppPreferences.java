package fr.ecumems.manager;

import android.content.Context;
import android.content.SharedPreferences;
import android.content.res.Configuration;
import android.os.LocaleList;
import java.util.Locale;

/** Local display preferences. No ECU write, network access or automatic connection. */
final class AppPreferences {
    static final String ECU="default_ecu", FAULT_ALARM="fault_alarm", FAHRENHEIT="fahrenheit",
        LANGUAGE="language", USB="preferred_usb";
    static final String DEFAULT_ECU="1.9";
    static final String[] ECUS={"1.9","1.3/1.6","2J","3"};
    static final String[] LANGUAGES={"","fr","en","es","it","pt","de","nl","ja"};
    static final String[] LANGUAGE_LABELS={"","Français","English","Español","Italiano","Português","Deutsch","Nederlands","日本語"};
    private AppPreferences(){}
    static SharedPreferences prefs(Context c){return c.getSharedPreferences(UiPalette.PREFS,Context.MODE_PRIVATE);}
    static int index(String[] choices,String value){for(int i=0;i<choices.length;i++)if(choices[i].equals(value))return i;return 0;}
    static int defaultFamily(Context c){return index(ECUS,prefs(c).getString(ECU,DEFAULT_ECU));}
    static boolean alarm(Context c){return prefs(c).getBoolean(FAULT_ALARM,true);}
    static boolean fahrenheit(Context c){return prefs(c).getBoolean(FAHRENHEIT,false);}
    static String language(Context c){return LANGUAGES[index(LANGUAGES,prefs(c).getString(LANGUAGE,""))];}
    static String usb(Context c){return prefs(c).getString(USB,"");}
    static Context localized(Context base){
        String tag=language(base);if(tag.isEmpty())return base;
        Configuration config=new Configuration(base.getResources().getConfiguration());
        config.setLocales(new LocaleList(Locale.forLanguageTag(tag)));
        return base.createConfigurationContext(config);
    }
    static String displayUnit(String canonical,boolean fahrenheit){return fahrenheit&&"°C".equals(canonical)?"°F":canonical;}
    static double displayValue(double canonical,String unit,boolean fahrenheit){return fahrenheit&&"°C".equals(unit)?canonical*1.8+32:canonical;}
}
