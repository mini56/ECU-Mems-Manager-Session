package fr.ecumems.manager.core;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

/** Optional D1 identification. No lookup is needed to accept an unknown identity.
 * Source: mems16na_session_evidence.h, D1 record and repeated-record validation.
 */
public final class RoscoIdentity {
    private RoscoIdentity(){}
    public static String firmware(byte[] d0,byte[] reply,boolean cableEcho){
        if(d0==null||d0.length!=4||reply==null)return "";
        int off=cableEcho&&reply.length>1&&Hex.u(reply[0])==0xd1&&Hex.u(reply[1])==0xd1?1:0;
        if(reply.length-off<13||Hex.u(reply[off])!=0xd1||(reply.length-off-1)%12!=0)return "";
        int first=off+1;
        if(!Arrays.equals(d0,Arrays.copyOfRange(reply,first+8,first+12)))return "";
        for(int i=first;i<reply.length;i++)
            if(reply[i]!=reply[first+(i-first)%12])return "";
        for(int i=first;i<first+8;i++){
            int c=Hex.u(reply[i]);if(c<0x20||c>0x7e)return "";
        }
        String name=new String(reply,first,8,StandardCharsets.US_ASCII);
        return name.trim().isEmpty()?"":name;
    }
}
