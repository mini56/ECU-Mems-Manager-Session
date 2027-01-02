package fr.ecumems.manager.core;

import java.io.*;
import java.util.ArrayList;
import java.util.Collections;
import java.util.List;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

/** Export only files created by the application's offline session journal. */
public final class SessionArchive {
    private static final String[] FILES={"communication.log","mesures.csv"};
    private SessionArchive(){}
    private static boolean validName(String name){
        return name!=null&&name.matches("[0-9]{8}-[0-9]{6}-[a-f0-9]{8}");
    }
    public static List<String> list(File root){
        List<String> result=new ArrayList<>();
        File[] entries=root.listFiles();
        if(entries!=null)for(File entry:entries)
            if(entry.isDirectory()&&validName(entry.getName()))result.add(entry.getName());
        result.sort(Collections.reverseOrder());
        return result;
    }
    /** Filter saved sessions using their actual journal opening line, not a
     * guessed family or the directory's name. Reading is bounded. */
    public static List<String> listFamily(File root,String family){
        List<String> result=new ArrayList<>();
        if(family==null||!family.matches("[A-Z0-9_]{1,40}"))return result;
        for(String name:list(root)){
            File dir=new File(root,name),log=new File(dir,"communication.log");
            try{
                if(!dir.getCanonicalFile().equals(new File(root.getCanonicalFile(),name))||
                   !log.isFile()||!log.getCanonicalFile().equals(new File(dir.getCanonicalFile(),"communication.log")))continue;
                ByteArrayOutputStream line=new ByteArrayOutputStream();
                try(InputStream in=new FileInputStream(log)){
                    int ch;while(line.size()<200&&(ch=in.read())!=-1&&ch!='\n')if(ch!='\r')line.write(ch);
                }
                String first=new String(line.toByteArray(),java.nio.charset.StandardCharsets.UTF_8);
                if(first.matches("[0-9]{1,20} SESSION "+family))result.add(name);
            }catch(IOException ignored){}
        }
        return result;
    }
    public static void write(File root,String name,OutputStream output)throws IOException{
        if(!validName(name))throw new IOException("Nom de session invalide");
        File session=new File(root,name);
        if(!session.isDirectory())throw new IOException("Session introuvable");
        if(!session.getCanonicalFile().getParentFile().equals(root.getCanonicalFile()))
            throw new IOException("Dossier de session invalide");
        for(String filename:FILES){
            File file=new File(session,filename);
            if(!file.isFile()||!file.getCanonicalFile().getParentFile().equals(session.getCanonicalFile()))
                throw new IOException("Fichier de session manquant : "+filename);
        }
        List<String> included=new ArrayList<>();Collections.addAll(included,FILES);
        File config=new File(session,"configuration-5as.json");
        if(config.exists()){
            if(!config.isFile()||!config.getCanonicalFile().equals(new File(session.getCanonicalFile(),"configuration-5as.json")))
                throw new IOException("Fichier de configuration 5AS invalide");
            included.add(config.getName());
        }
        String[] backups=session.list((dir,filename)->filename.matches("configuration-5as-(?:avant|cible)-[a-f0-9]{8}\\.json"));
        if(backups!=null){
            java.util.Arrays.sort(backups);
            for(String filename:backups){
                File backup=new File(session,filename);
                if(!backup.isFile()||!backup.getCanonicalFile().equals(new File(session.getCanonicalFile(),filename)))
                    throw new IOException("Sauvegarde de référence 5AS invalide");
                included.add(filename);
            }
        }
        // Explicit recordings and captures are local files in this same session.
        String[] userFiles=session.list((dir,filename)->ManualRecording.validName(filename)||CaptureFiles.validName(filename));
        if(userFiles!=null){
            java.util.Arrays.sort(userFiles);
            for(String filename:userFiles){
                File file=new File(session,filename);
                if(!file.isFile()||!file.getCanonicalFile().equals(new File(session.getCanonicalFile(),filename)))
                    throw new IOException("Fichier de session invalide : "+filename);
                included.add(filename);
            }
        }
        File report=new File(session,SessionReport.FILE);
        if(report.exists()){
            if(!report.isFile()||!report.getCanonicalFile().equals(new File(session.getCanonicalFile(),SessionReport.FILE)))
                throw new IOException("Fichier de rapport invalide");
            included.add(SessionReport.FILE);
        }
        try(ZipOutputStream zip=new ZipOutputStream(output)){
            byte[] buffer=new byte[8192];
            for(String filename:included){
                zip.putNextEntry(new ZipEntry(filename));
                try(InputStream in=new FileInputStream(new File(session,filename))){
                    int length;
                    while((length=in.read(buffer))!=-1){
                        if(Thread.currentThread().isInterrupted())throw new InterruptedIOException("Export interrompu");
                        zip.write(buffer,0,length);
                    }
                }
                zip.closeEntry();
            }
            zip.finish();
        }
    }
}
