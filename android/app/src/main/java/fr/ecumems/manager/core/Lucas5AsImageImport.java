package fr.ecumems.manager.core;

import java.io.IOException;
import java.io.InputStream;

/** Read-only import of settings from an operator-identified Lucas 5AS image.
 * The size is not proof of model, authenticity or compatibility.
 * Only the five documented named-field bytes are retained. The complete image
 * is never kept, returned, modified, exported or sent to a controller. */
public final class Lucas5AsImageImport {
    private static final int SIZE=256;
    private static final int[] FIELDS={0x36,0x38,0x3e,0x89,0x90};
    private Lucas5AsImageImport(){}
    public static Lucas5AsNamedSettings read(InputStream input,boolean identifiedLucas5as)throws IOException{
        if(!identifiedLucas5as||input==null)throw new IOException("Lucas 5AS source not confirmed");
        int[] values=new int[FIELDS.length];
        int selected=0;boolean allZero=true,allErased=true;
        for(int i=0;i<SIZE;i++){
            int b=input.read();
            if(b<0)throw new IOException("Incomplete Lucas 5AS image");
            if(b!=0)allZero=false;if(b!=255)allErased=false;
            if(selected<FIELDS.length&&i==FIELDS[selected])values[selected++]=b;
        }
        if(input.read()!=-1)throw new IOException("Invalid Lucas 5AS image length");
        if(selected!=FIELDS.length||allZero||allErased)throw new IOException("Blank Lucas 5AS image");
        return Lucas5AsNamedSettings.decode(values);
    }
}
