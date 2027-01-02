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
    private final SessionReport report;
    private boolean closed;
    private final ManualRecording recording;
    public SessionJournal(File root,String family){
        report=new SessionReport(family,System.currentTimeMillis());
        directory=new File(root,new SimpleDateFormat("yyyyMMdd-HHmmss",Locale.ROOT).format(new Date())+"-"+UUID.randomUUID().toString().substring(0,8));
        recording=new ManualRecording(directory);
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
    public ManualRecording recording(){return recording;}
    public String error(){return error;}
    @Override public void accept(String line){
        if(frames==null||error!=null)return;
        try{frames.write(System.currentTimeMillis()+" "+line);frames.newLine();}
        catch(IOException e){error=e.getMessage();}
    }
    public void identity(String id){report.identity(id);}
    public void diagnostic(long receivedAt,String diagnostic){report.diagnostic(receivedAt,diagnostic);}
    public void outcome(String result){report.event(System.currentTimeMillis(),result);}
    public void ending(String reason){report.reason(reason);}
    public void sample(String family,long time,Map<String,Double> values){
        recording.sample(family,time,values);
        report.measures(time,values);
        if(samples==null||error!=null)return;
        try{
            for(Map.Entry<String,Double> entry:values.entrySet()){
                samples.write(time+";"+family+";"+entry.getKey()+";"+Double.toString(entry.getValue()));
                samples.newLine();
            }
            samples.flush();frames.flush();
        }catch(IOException e){error=e.getMessage();}
    }
    /** Save the latest fully verified named-settings snapshot for the current 5AS session. */
    public boolean save5asSettings(Lucas5AsConfiguration configuration){
        return configuration!=null&&save5asNamedSettings(configuration.namedSettings());
    }
    public boolean save5asNamedSettings(Lucas5AsNamedSettings settings){
        return settings!=null&&saveNamed(settings,"configuration-5as.json",true);
    }
    /** Unique immutable backup, stored before an explicitly requested configuration write. */
    public String save5asReference(Lucas5AsNamedSettings settings){
        if(settings==null||error!=null)return null;
        String name="configuration-5as-avant-"+UUID.randomUUID().toString().substring(0,8)+".json";
        return saveNamed(settings,name,false)?name:null;
    }
    /** Both the before and target documents must be durable before any write.
     * Same operation ID makes recovery possible even after an interrupted session. */
    public String save5asPreparation(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target){
        if(original==null||target==null||error!=null)return null;
        String id=UUID.randomUUID().toString().substring(0,8);
        if(!saveNamed(original,"configuration-5as-avant-"+id+".json",false))return null;
        if(!saveNamed(target,"configuration-5as-cible-"+id+".json",false))return null;
        return id;
    }
    private boolean saveNamed(Lucas5AsNamedSettings settings,String name,boolean replace){
        if(error!=null)return false;
        File temporary=null;
        try{
            temporary=File.createTempFile("configuration-5as-",".tmp",directory);
            byte[] expected=settings.snapshot().getBytes(StandardCharsets.UTF_8);
            try(FileOutputStream out=new FileOutputStream(temporary)){
                out.write(expected);out.flush();out.getFD().sync();
            }
            if(temporary.length()!=expected.length)throw new IOException("Taille de sauvegarde 5AS incorrecte");
            try(InputStream in=new FileInputStream(temporary)){
                for(byte octet:expected)if(in.read()!=(octet&255))throw new IOException("Vérification de sauvegarde 5AS incorrecte");
                if(in.read()!=-1)throw new IOException("Sauvegarde 5AS trop longue");
            }
            File target=new File(directory,name);
            if(!replace&&target.exists())throw new IOException("Sauvegarde de référence déjà présente");
            if(!temporary.renameTo(target))throw new IOException("Enregistrement de la sauvegarde 5AS impossible");
            return true;
        }catch(IOException e){accept("SAUVEGARDE CONFIGURATION 5AS : "+e.getMessage());return false;}
        finally{if(temporary!=null&&temporary.exists())temporary.delete();}
    }
    @Override public void close(){
        if(closed)return;closed=true;recording.end();
        try{if(samples!=null)samples.close();}catch(IOException e){error=e.getMessage();}
        try{if(frames!=null)frames.close();}catch(IOException e){error=e.getMessage();}
        if(directory.isDirectory()){
            File temporary=null;
            try{
                temporary=File.createTempFile("rapport-",".tmp",directory);
                try(Writer out=new OutputStreamWriter(new FileOutputStream(temporary),StandardCharsets.UTF_8)){
                    out.write(report.render(directory.getName(),System.currentTimeMillis(),error));
                }
                if(!temporary.renameTo(new File(directory,SessionReport.FILE)))throw new IOException("Enregistrement du rapport impossible");
            }catch(IOException e){error=e.getMessage();}
            finally{if(temporary!=null&&temporary.exists())temporary.delete();}
        }
    }
}
