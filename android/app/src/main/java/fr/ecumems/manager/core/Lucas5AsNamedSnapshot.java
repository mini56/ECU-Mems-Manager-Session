package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.*;

/** Strict, small named-settings document reader. Not a raw EEPROM or a command file. */
public final class Lucas5AsNamedSnapshot {
    private static final String LAST="configuration-5as.json";
    private static final int MAX_BYTES=4096;
    private static final String[] BOOLS={"flashHazardsOnAlarm","lowBatteryLedOnUnlock","lowBatteryDoublePressOnUnlock","bonnetGroundedWhenOpen"};
    private static final String[] PATTERNS={"ledPatternDisarmed","ledPatternArmed"};
    private Lucas5AsNamedSnapshot(){}
    private static boolean nameAllowed(String filename){return LAST.equals(filename)||(filename!=null&&filename.matches("configuration-5as-(?:avant|cible)-[a-f0-9]{8}\\.json"));}
    private static File session(File root,String name)throws IOException{
        if(name==null||!name.matches("[0-9]{8}-[0-9]{6}-[a-f0-9]{8}"))throw new IOException("Session invalide");
        File dir=new File(root,name);
        if(!dir.isDirectory()||!dir.getCanonicalFile().equals(new File(root.getCanonicalFile(),name)))throw new IOException("Session invalide");
        return dir;
    }
    public static List<String> list(File root,String name)throws IOException{
        File dir=session(root,name);String[] files=dir.list((parent,file)->nameAllowed(file));
        List<String> result=new ArrayList<>();if(files!=null)for(String filename:files){
            File file=new File(dir,filename);
            if(file.isFile()&&file.length()>0&&file.length()<=MAX_BYTES&&file.getCanonicalFile().equals(new File(dir.getCanonicalFile(),filename)))result.add(filename);
        }
        Collections.sort(result);if(result.remove(LAST))result.add(0,LAST);return result;
    }
    public static Lucas5AsNamedSettings read(File root,String name,String filename)throws IOException{
        if(!nameAllowed(filename))throw new IOException("Nom de sauvegarde 5AS invalide");
        File dir=session(root,name),file=new File(dir,filename);
        if(!file.isFile()||file.length()==0||file.length()>MAX_BYTES||!file.getCanonicalFile().equals(new File(dir.getCanonicalFile(),filename)))throw new IOException("Sauvegarde 5AS invalide");
        try(InputStream in=new FileInputStream(file)){return readDocument(in);}
    }
    /** Both documents must come from the same immutable preparation identifier
     * within the same session. A half-written backup is not a recovery pair. */
    public static final class PreparationPair {
        public final Lucas5AsNamedSettings original,target;
        private PreparationPair(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target){this.original=original;this.target=target;}
    }
    private static boolean pairId(String id){return id!=null&&id.matches("[a-f0-9]{8}");}
    private static String pairFile(String id,boolean target){
        return "configuration-5as-"+(target?"cible-":"avant-")+id+".json";
    }
    public static List<String> listPairs(File root,String session)throws IOException{
        List<String> files=list(root,session),result=new ArrayList<>();Set<String> names=new HashSet<>(files);
        String prefix="configuration-5as-avant-";
        for(String file:files)if(file.startsWith(prefix)){
            String id=file.substring(prefix.length(),file.length()-5);
            if(pairId(id)&&names.contains(pairFile(id,true)))result.add(id);
        }
        Collections.sort(result);return result;
    }
    public static PreparationPair readPair(File root,String session,String id)throws IOException{
        if(!pairId(id))throw new IOException("Identifiant de sauvegarde 5AS invalide");
        Lucas5AsNamedSettings original=read(root,session,pairFile(id,false));
        Lucas5AsNamedSettings target=read(root,session,pairFile(id,true));
        return new PreparationPair(original,target);
    }
    /** Borrowed stream: callers close it. Accept only the six named settings, not raw data. */
    public static Lucas5AsNamedSettings readDocument(InputStream in)throws IOException{
        if(in==null)throw new IOException("Sauvegarde inaccessible");
        ByteArrayOutputStream data=new ByteArrayOutputStream();
        byte[] buffer=new byte[512];int n;
        while((n=in.read(buffer))!=-1){
            if(n==0||data.size()+n>MAX_BYTES)throw new IOException("Sauvegarde invalide ou trop volumineuse");
            data.write(buffer,0,n);
        }
        return parse(new String(data.toByteArray(),StandardCharsets.UTF_8));
    }
    public static Lucas5AsNamedSettings parse(String json)throws IOException{
        if(json==null||json.isEmpty()||json.length()>MAX_BYTES)throw new IOException("Sauvegarde 5AS invalide");
        Parser p=new Parser(json);p.expect('{');Set<String> seen=new HashSet<>();Lucas5AsNamedSettings settings=null;
        do{
            String key=p.string();p.expect(':');if(!seen.add(key))throw p.invalid();
            switch(key){
                case "format":if(!"lucas5as-named-settings".equals(p.string()))throw p.invalid();break;
                case "schema":if(p.number()!=1)throw p.invalid();break;
                case "settings":settings=p.settings();break;
                default:throw p.invalid();
            }
        }while(p.consume(','));
        p.expect('}');p.space();if(seen.size()!=3||settings==null||p.index!=json.length())throw p.invalid();return settings;
    }
    private static final class Parser{
        final String text;int index;
        Parser(String text){this.text=text;}
        IOException invalid(){return new IOException("Format de sauvegarde nommée 5AS non reconnu");}
        void space(){while(index<text.length()&&" \t\r\n".indexOf(text.charAt(index))>=0)index++;}
        boolean consume(char token){space();if(index<text.length()&&text.charAt(index)==token){index++;return true;}return false;}
        void expect(char token)throws IOException{if(!consume(token))throw invalid();}
        String string()throws IOException{
            expect('"');int start=index;
            while(index<text.length()&&text.charAt(index)!='"'){
                char c=text.charAt(index++);if(c<32||c=='\\'||c>126)throw invalid();
            }
            if(index==text.length())throw invalid();String result=text.substring(start,index);index++;return result;
        }
        int number()throws IOException{
            space();int start=index,n=0;
            while(index<text.length()&&text.charAt(index)>='0'&&text.charAt(index)<='9'){
                n=n*10+(text.charAt(index++)-'0');if(n>255||index-start>3)throw invalid();
            }
            if(index==start||(index-start>1&&text.charAt(start)=='0'))throw invalid();return n;
        }
        boolean bool()throws IOException{
            space();if(text.startsWith("true",index)){index+=4;return true;}if(text.startsWith("false",index)){index+=5;return false;}throw invalid();
        }
        Lucas5AsNamedSettings settings()throws IOException{
            expect('{');Set<String> keys=new HashSet<>();boolean[] flags=new boolean[4];int[] patterns=new int[2];
            do{
                String key=string();expect(':');if(!keys.add(key))throw invalid();
                int b=Arrays.asList(BOOLS).indexOf(key),p=Arrays.asList(PATTERNS).indexOf(key);
                if(b>=0)flags[b]=bool();else if(p>=0)patterns[p]=number();else throw invalid();
            }while(consume(','));
            expect('}');if(keys.size()!=6)throw invalid();
            return new Lucas5AsNamedSettings(flags[0],flags[1],flags[2],flags[3],patterns[0],patterns[1]);
        }
    }
}
