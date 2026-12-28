package fr.ecumems.manager.core;

import java.io.*;
import java.text.SimpleDateFormat;
import java.util.*;

/** Image names and private paths shared by the capture gallery and session ZIP. */
public final class CaptureFiles {
    private CaptureFiles(){}
    public static boolean validName(String name){return name!=null&&name.matches("capture-(simulation-)?[0-9]{8}-[0-9]{6}-[0-9]{3}-[a-f0-9]{8}\\.png");}
    public static File newFile(File directory,boolean simulation)throws IOException{
        if(!directory.isDirectory()&&!directory.mkdirs())throw new IOException("Dossier de captures indisponible");
        String name="capture-"+(simulation?"simulation-":"")+new SimpleDateFormat("yyyyMMdd-HHmmss-SSS",Locale.ROOT).format(new Date())+"-"+UUID.randomUUID().toString().substring(0,8)+".png";
        return new File(directory,name);
    }
    private static void collect(List<File> result,File folder)throws IOException{
        File[] entries=folder.listFiles();
        if(entries==null)return;
        for(File f:entries)if(validName(f.getName())&&f.isFile()&&f.getCanonicalFile().equals(new File(folder.getCanonicalFile(),f.getName())))result.add(f);
    }
    public static List<File> list(File filesRoot)throws IOException{
        ArrayList<File> result=new ArrayList<>();
        collect(result,new File(filesRoot,"captures"));
        File sessions=new File(filesRoot,"sessions");
        for(String session:SessionArchive.list(sessions)){
            File folder=new File(sessions,session);
            if(folder.getCanonicalFile().getParentFile().equals(sessions.getCanonicalFile()))collect(result,folder);
        }
        result.sort((a,b)->Long.compare(b.lastModified(),a.lastModified()));
        return result;
    }
    public static File resolve(File root,String path)throws IOException{
        if(path==null)throw new IOException("Capture absente");
        File target=new File(path).getCanonicalFile();
        for(File f:list(root))if(f.getCanonicalFile().equals(target))return f;
        throw new IOException("Capture introuvable");
    }
}
