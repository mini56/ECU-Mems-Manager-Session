package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Offline analysis of the private journal CSV. Memory use is independent of session length. */
public final class SessionAnalysis {
    private static final String HEADER="date_ms;famille;mesure;valeur";
    private static final int MAX_KEYS=1024,MAX_LINE=2048;
    private static final java.util.regex.Pattern FAMILY=java.util.regex.Pattern.compile("[A-Za-z0-9_]{1,80}"),MEASURE=java.util.regex.Pattern.compile("[A-Za-z0-9_]{1,120}");
    private SessionAnalysis(){}
    public static final class Key {
        public final String family,measurement;
        public Key(String family,String measurement){this.family=Objects.requireNonNull(family);this.measurement=Objects.requireNonNull(measurement);}
        @Override public boolean equals(Object other){if(!(other instanceof Key))return false;Key k=(Key)other;return family.equals(k.family)&&measurement.equals(k.measurement);}
        @Override public int hashCode(){return Objects.hash(family,measurement);}
        @Override public String toString(){return family+" / "+measurement;}
    }
    public static final class Summary {
        public final Key key;public final long count,firstMs,lastMs,clockRegressions;
        public final double min,max,mean,last;
        private Summary(Key key,Accumulator a){this.key=key;count=a.count;firstMs=a.first;lastMs=a.end;clockRegressions=a.regressions;min=a.min;max=a.max;mean=a.mean;last=a.last;}
    }
    private static final class Accumulator {
        long count,first=Long.MAX_VALUE,end=-1,previous=-1,regressions;
        double min=Double.POSITIVE_INFINITY,max=Double.NEGATIVE_INFINITY,mean,last;
        void add(long time,double value){
            if(previous>time)regressions++;
            previous=time;first=Math.min(first,time);end=Math.max(end,time);
            min=Math.min(min,value);max=Math.max(max,value);last=value;
            count++;mean=mean*((count-1.0)/count)+value/count;
        }
    }
    public static final class Catalog {
        public final List<Summary> series;public final long ignoredRows;
        Catalog(List<Summary> series,long ignoredRows){this.series=Collections.unmodifiableList(new ArrayList<>(series));this.ignoredRows=ignoredRows;}
    }
    public static final class Bucket {
        public final long count,fromMs,toMs;
        public final double min,max;
        Bucket(long count,long fromMs,long toMs,double min,double max){this.count=count;this.fromMs=fromMs;this.toMs=toMs;this.min=min;this.max=max;}
    }
    public static final class Timeline {
        public final Summary summary;public final List<Bucket> buckets;
        Timeline(Summary summary,List<Bucket> buckets){this.summary=summary;this.buckets=Collections.unmodifiableList(new ArrayList<>(buckets));}
    }
    public interface Row {boolean accept(long timestamp,Key key,double value);}
    @FunctionalInterface public interface RowSource {long read(Row handler)throws IOException;}
    private static File csv(File root,String name)throws IOException{
        if(name==null||!name.matches("[0-9]{8}-[0-9]{6}-[a-f0-9]{8}"))throw new IOException("Nom de session invalide");
        File session=new File(root,name);
        if(!session.isDirectory()||!session.getCanonicalFile().equals(new File(root.getCanonicalFile(),name)))throw new IOException("Dossier de session invalide");
        File file=new File(session,"mesures.csv");
        if(!file.isFile()||!file.getCanonicalFile().equals(new File(session.getCanonicalFile(),"mesures.csv")))throw new IOException("Fichier de mesures introuvable ou invalide");
        return file;
    }
    // Consume an overlong line without retaining it. Null means EOF; empty or invalid rows are counted.
    private static String boundedLine(BufferedReader in)throws IOException{
        StringBuilder s=new StringBuilder();boolean any=false,tooLong=false;
        for(int ch;(ch=in.read())!=-1;){
            any=true;if(ch=='\n')break;
            if(s.length()<MAX_LINE)s.append((char)ch);else tooLong=true;
        }
        if(!any)return null;if(tooLong)return "";
        if(s.length()>0&&s.charAt(s.length()-1)=='\r')s.setLength(s.length()-1);
        return s.toString();
    }
    private static long rows(File file,Row handler)throws IOException{
        long invalid=0,lines=0;
        try(BufferedReader in=new BufferedReader(new InputStreamReader(new FileInputStream(file),StandardCharsets.UTF_8),32768)){
            if(!HEADER.equals(boundedLine(in)))throw new IOException("En-tête CSV non reconnu");
            String line;
            while((line=boundedLine(in))!=null){
                if((++lines&255)==0&&Thread.currentThread().isInterrupted())throw new InterruptedIOException("Analyse interrompue");
                String[] parts=line.split(";",-1);
                if(parts.length!=4||!FAMILY.matcher(parts[1]).matches()||!MEASURE.matcher(parts[2]).matches()){invalid++;continue;}
                try{
                    long timestamp=Long.parseLong(parts[0]);
                    double value=Double.parseDouble(parts[3]);
                    if(timestamp<0||!Double.isFinite(value)){invalid++;continue;}
                    if(!handler.accept(timestamp,new Key(parts[1],parts[2]),value))invalid++;
                }catch(NumberFormatException e){invalid++;}
            }
        }
        return invalid;
    }
    public static Catalog scan(File root,String session)throws IOException{
        return scanSource(handler->rows(csv(root,session),handler));
    }
    public static Catalog scanSource(RowSource source)throws IOException{
        Map<Key,Accumulator> data=new LinkedHashMap<>();
        long ignored=source.read((time,key,value)->{
            Accumulator a=data.get(key);
            if(a==null){if(data.size()>=MAX_KEYS)return false;a=new Accumulator();data.put(key,a);}
            a.add(time,value);return true;
        });
        List<Summary> series=new ArrayList<>();for(Map.Entry<Key,Accumulator> entry:data.entrySet())series.add(new Summary(entry.getKey(),entry.getValue()));
        return new Catalog(series,ignored);
    }
    /** Time buckets preserve min/max of actual recorded values; empty buckets are absent, never zero. */
    public static Timeline timeline(File root,String session,Summary summary,int maxBuckets)throws IOException{
        return timelineSource(handler->rows(csv(root,session),handler),summary,maxBuckets);
    }
    public static Timeline timelineSource(RowSource source,Summary summary,int maxBuckets)throws IOException{
        if(summary==null||maxBuckets<1||maxBuckets>1024)throw new IllegalArgumentException("Invalid timeline size");
        Accumulator[] buckets=new Accumulator[maxBuckets];Accumulator observed=new Accumulator();
        long duration=summary.lastMs-summary.firstMs;
        boolean[] changed={false};
        source.read((time,key,value)->{
            if(!summary.key.equals(key))return true;
            if(time<summary.firstMs||time>summary.lastMs){changed[0]=true;return false;}
            int index=duration==0?0:Math.min(maxBuckets-1,(int)(((double)(time-summary.firstMs)/duration)*maxBuckets));
            Accumulator a=buckets[index];if(a==null){a=new Accumulator();buckets[index]=a;}a.add(time,value);observed.add(time,value);return true;
        });
        if(changed[0]||observed.count!=summary.count||observed.first!=summary.firstMs||observed.end!=summary.lastMs
                ||Double.compare(observed.min,summary.min)!=0||Double.compare(observed.max,summary.max)!=0
                ||Double.compare(observed.mean,summary.mean)!=0||Double.compare(observed.last,summary.last)!=0||observed.regressions!=summary.clockRegressions)
            throw new IOException("Session modifiée pendant l’analyse ; relire la liste");
        List<Bucket> result=new ArrayList<>();
        for(Accumulator a:buckets)if(a!=null)result.add(new Bucket(a.count,a.first,a.end,a.min,a.max));
        return new Timeline(summary,result);
    }
    /** UI-owned rolling view. No new ECU requests and no zero substituted for an absent sample. */
    public static final class LiveTrace {
        private static final long WINDOW_MS=60_000;
        private static final int CAPACITY=600;
        private static final class Sample{
            final long time;final double value;
            Sample(long time,double value){this.time=time;this.value=value;}
        }
        private final Key key;
        private final ArrayDeque<Sample> samples=new ArrayDeque<>();
        private long latest=-1;
        private boolean fresh;
        private int clockResets;
        public LiveTrace(Key key){this.key=Objects.requireNonNull(key);}
        public boolean fresh(){return fresh;}
        public int clockResets(){return clockResets;}
        public void observe(long time,Double value){
            if(time<0){fresh=false;return;}
            if(latest>time){samples.clear();clockResets++;}
            latest=time;fresh=value!=null&&Double.isFinite(value);
            while(!samples.isEmpty()&&time-samples.peekFirst().time>WINDOW_MS)samples.removeFirst();
            if(fresh){
                if(samples.size()==CAPACITY)samples.removeFirst();
                samples.addLast(new Sample(time,value));
            }
        }
        public Timeline snapshot(){
            if(samples.isEmpty())return null;
            Accumulator a=new Accumulator();List<Bucket> result=new ArrayList<>(samples.size());
            for(Sample sample:samples){a.add(sample.time,sample.value);result.add(new Bucket(1,sample.time,sample.time,sample.value,sample.value));}
            return new Timeline(new Summary(key,a),result);
        }
    }

}
