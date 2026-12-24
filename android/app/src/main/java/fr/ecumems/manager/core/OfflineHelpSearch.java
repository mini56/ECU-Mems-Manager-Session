package fr.ecumems.manager.core;

import java.text.Normalizer;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

/** Local full-text lookup over the same help shown by the app. No external index or I/O. */
public final class OfflineHelpSearch {
    private OfflineHelpSearch(){}
    public static final class Entry {
        public final String title,body;
        private final String keywords;
        public Entry(String title,String body,String keywords){
            this.title=title;this.body=body;this.keywords=keywords;
        }
    }
    private static String normalize(String s){
        return Normalizer.normalize(s,Normalizer.Form.NFD).replaceAll("\\p{M}+","")
            .toLowerCase(Locale.ROOT).replaceAll("[^\\p{L}\\p{N}]+"," ").trim();
    }
    private static boolean all(String text,String[] words){
        for(String word:words)if(!text.contains(word))return false;
        return true;
    }
    public static List<Entry> find(List<Entry> entries,String query){
        List<Entry> titles=new ArrayList<>(),bodies=new ArrayList<>();
        String q=normalize(query==null?"":query);
        if(q.isEmpty())return titles;
        String[] words=q.split(" +");
        for(Entry entry:entries){
            String title=normalize(entry.title);
            if(all(title,words))titles.add(entry);
            else if(all(normalize(entry.title+" "+entry.body+" "+entry.keywords),words))bodies.add(entry);
        }
        titles.addAll(bodies);return titles;
    }
}
