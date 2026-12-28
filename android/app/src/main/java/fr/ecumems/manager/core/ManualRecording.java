package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.*;

/** Explicit recording, independent of the always-on diagnostic journal.
 * Only real received samples supplied by the session owner are written.
 * Starting/stopping is synchronized with a possible in-flight sample. */
public final class ManualRecording {
    private final File directory;
    private BufferedWriter writer;
    private File file;
    private boolean ended;
    private volatile boolean accepting;
    private long startedAt;
    private IOException failure;
    public ManualRecording(File directory){this.directory=directory;}
    public static boolean validName(String name){return name!=null&&name.matches("enregistrement-[0-9]{8}-[0-9]{6}-[a-f0-9]{8}\\.csv");}
    public synchronized File start() throws IOException {
        if(ended)throw new IOException("Session terminée");
        if(writer!=null)throw new IOException("Enregistrement déjà actif");
        if(!directory.isDirectory())throw new IOException("Dossier de session indisponible");
        failure=null;file=new File(directory,"enregistrement-"+new SimpleDateFormat("yyyyMMdd-HHmmss",Locale.ROOT).format(new Date())+"-"+UUID.randomUUID().toString().substring(0,8)+".csv");
        try{
            if(!file.createNewFile())throw new IOException("Fichier déjà présent");
            writer=new BufferedWriter(new OutputStreamWriter(new FileOutputStream(file),StandardCharsets.UTF_8));
            writer.write("date_ms;famille;mesure;valeur\n");writer.flush();startedAt=System.currentTimeMillis();accepting=true;
            return file;
        }catch(IOException e){failure=e;closeWriter();throw e;}
    }
    /** Immediately stops accepting samples even if file closure is queued. */
    public void requestStop(){accepting=false;}
    public synchronized boolean active(){return writer!=null;}
    public synchronized File file(){return file;}
    public synchronized String error(){return failure==null?null:failure.getMessage();}
    public synchronized void sample(String family,long time,Map<String,Double> values){
        if(writer==null||!accepting||time<startedAt)return;
        try{
            for(Map.Entry<String,Double> entry:values.entrySet()){
                Double value=entry.getValue();
                if(value==null||!Double.isFinite(value))continue;
                writer.write(time+";"+family+";"+entry.getKey()+";"+Double.toString(value));writer.newLine();
            }
            writer.flush();
        }catch(IOException e){failure=e;closeWriter();}
    }
    private void closeWriter(){accepting=false;BufferedWriter old=writer;writer=null;if(old!=null)try{old.close();}catch(IOException e){if(failure==null)failure=e;}}
    public synchronized File stop()throws IOException {
        closeWriter();if(failure!=null)throw failure;return file;
    }
    public synchronized void end(){ended=true;closeWriter();}
}
