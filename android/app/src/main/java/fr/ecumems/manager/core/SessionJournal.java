package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.Map;
import java.util.UUID;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.function.Consumer;

/** Private, offline session storage. One directory per connection.
 * All I/O is performed by the serial worker; no disk writes in fast-init before
 * the wake request. A journal failure is reported but never falsifies ECU data.
 */
public final class SessionJournal implements Closeable, Consumer<String> {
    private final File directory;
    private BufferedWriter frames,samples;
    private String error;
    public SessionJournal(File root,String family){
        directory=new File(root,new SimpleDateFormat("yyyyMMdd-HHmmss",Locale.ROOT).format(new Date())+"-"+UUID.randomUUID().toString().substring(0,8));
        try{
            if(!directory.mkdirs())throw new IOException("Création du dossier impossible");
            frames=writer("communication.log");
            samples=writer("mesures.csv");
            samples.write("date_ms;famille;mesure;valeur\n");
            accept("SESSION "+family);
        }catch(IOException e){error=e.getMessage();}
    }
    private BufferedWriter writer(String name)throws IOException{return new BufferedWriter(new OutputStreamWriter(new FileOutputStream(new File(directory,name)),StandardCharsets.UTF_8));}
    public File directory(){return directory;}
    public String error(){return error;}
    @Override public void accept(String line){
        if(frames==null||error!=null)return;
        try{frames.write(System.currentTimeMillis()+" "+line);frames.newLine();}
        catch(IOException e){error=e.getMessage();}
    }
    public void sample(String family,long time,Map<String,Double> values){
        if(samples==null||error!=null)return;
        try{
            for(Map.Entry<String,Double> entry:values.entrySet()){
                samples.write(time+";"+family+";"+entry.getKey()+";"+Double.toString(entry.getValue()));
                samples.newLine();
            }
            samples.flush();frames.flush();
        }catch(IOException e){error=e.getMessage();}
    }
    @Override public void close(){
        try{if(samples!=null)samples.close();}catch(IOException e){error=e.getMessage();}
        try{if(frames!=null)frames.close();}catch(IOException e){error=e.getMessage();}
    }
}
