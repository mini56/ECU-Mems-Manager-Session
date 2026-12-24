package fr.ecumems.manager.core;

/** String.join equivalent for Android API 24/25 and plain JVM tests. */
public final class TextJoin {
    private TextJoin(){}
    public static String join(CharSequence delimiter,Iterable<? extends CharSequence> values){
        if(delimiter==null||values==null)throw new NullPointerException();
        StringBuilder text=new StringBuilder();boolean first=true;
        for(CharSequence value:values){
            if(!first)text.append(delimiter);
            text.append(value);first=false;
        }
        return text.toString();
    }
}
