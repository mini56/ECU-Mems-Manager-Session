package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.charset.CodingErrorAction;

/** Read-only, bounded text pages of a local journal or a user-selected UTF-8 document. */
public final class CommunicationText {
    private static final int PAGE_CHARS=32768;
    private CommunicationText(){}
    @FunctionalInterface public interface Source {InputStream open()throws IOException;}
    public static final class Page {
        public final String text;
        public final long end;
        public final boolean more;
        private Page(String text,long end,boolean more){this.text=text;this.end=end;this.more=more;}
    }
    public static InputStream openSession(File root,String name)throws IOException{
        if(name==null||!name.matches("[0-9]{8}-[0-9]{6}-[a-f0-9]{8}"))throw new IOException("Invalid session name");
        File session=new File(root,name);
        if(!session.isDirectory()||!session.getCanonicalFile().equals(new File(root.getCanonicalFile(),name)))throw new IOException("Invalid session directory");
        File journal=new File(session,"communication.log");
        if(!journal.isFile()||!journal.getCanonicalFile().equals(new File(session.getCanonicalFile(),"communication.log")))throw new IOException("Invalid journal");
        return new FileInputStream(journal);
    }
    private static void validate(char ch)throws IOException{
        if((Character.isISOControl(ch)&&ch!='\r'&&ch!='\n'&&ch!='\t')||ch=='\uffff'||ch=='\ufffe')
            throw new IOException("Binary document");
    }
    public static Page read(Source source,long offset)throws IOException{
        if(offset<0)throw new IOException("Invalid offset");
        InputStream input=source.open();if(input==null)throw new IOException("Document unavailable");
        try(Reader reader=new BufferedReader(new InputStreamReader(input,StandardCharsets.UTF_8.newDecoder()
                .onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT)),8192)){
            char[] buffer=new char[4096];
            long remaining=offset;
            while(remaining>0){
                if(Thread.currentThread().isInterrupted())throw new InterruptedIOException();
                int n=reader.read(buffer,0,(int)Math.min(buffer.length,remaining));
                if(n<0)throw new IOException("Document changed");
                remaining-=n;
            }
            StringBuilder page=new StringBuilder(PAGE_CHARS+1);
            while(page.length()<PAGE_CHARS){
                if(Thread.currentThread().isInterrupted())throw new InterruptedIOException();
                int n=reader.read(buffer,0,Math.min(buffer.length,PAGE_CHARS-page.length()));
                if(n<0)break;
                for(int i=0;i<n;i++)validate(buffer[i]);
                page.append(buffer,0,n);
            }
            // Never split a valid UTF-16 surrogate pair at a page boundary.
            if(page.length()>0&&Character.isHighSurrogate(page.charAt(page.length()-1))){
                int next=reader.read();if(next<0||!Character.isLowSurrogate((char)next))throw new IOException("Invalid text");
                page.append((char)next);
            }
            if(offset>0&&page.length()==0)throw new IOException("Document changed");
            int next=reader.read();if(next>=0)validate((char)next);
            return new Page(page.toString(),offset+page.length(),next>=0);
        }
    }
}
