package fr.ecumems.manager.core;

import java.util.Arrays;

/** Framing distinct from ROSCO: 2J additive and MEMS3 XOR. */
public final class KwpCodec {
    private KwpCodec(){}
    public static boolean prefix(byte[] array,byte[] prefix){
        if(array.length<prefix.length)return false;
        for(int i=0;i<prefix.length;i++)if(array[i]!=prefix[i])return false;
        return true;
    }
    public static byte[] encode(byte[] payload,boolean mems3){
        if(payload.length<1||payload.length>255)throw new IllegalArgumentException("Invalid KWP payload length");
        int header=mems3?4:1;
        byte[] frame=new byte[header+payload.length+1];
        if(mems3){frame[0]=(byte)0xB8;frame[1]=0x13;frame[2]=(byte)0xF7;}
        frame[header-1]=(byte)payload.length;
        System.arraycopy(payload,0,frame,header,payload.length);
        int check=0;
        for(int i=0;i<frame.length-1;i++)check=mems3?check^Hex.u(frame[i]):(check+Hex.u(frame[i]))&255;
        frame[frame.length-1]=(byte)check;
        return frame;
    }
    public static byte[] decode(byte[] frame,boolean mems3){
        int header=mems3?4:1;
        if(frame.length<header+2)return null;
        int n=Hex.u(frame[header-1]);
        if(n==0||frame.length!=header+n+1)return null;
        int check=0;
        for(int i=0;i<frame.length-1;i++)check=mems3?check^Hex.u(frame[i]):(check+Hex.u(frame[i]))&255;
        return check==Hex.u(frame[frame.length-1])?Arrays.copyOfRange(frame,header,header+n):null;
    }
    public static int word(byte[] p,int offset){return (Hex.u(p[offset])<<8)|Hex.u(p[offset+1]);}
    private static int bit(int n,int i){return (n>>i)&1;}
    /** Same diagnostic session key algorithm as the desktop protocol. */
    public static int key(int seed){
        if(seed==0)return 0;
        int loops=1+8*bit(seed,15)+4*bit(seed,7)+2*bit(seed,4)+bit(seed,0);
        int k=0;
        while(loops-->0){
            k=seed>>>1;
            if(bit(seed,13)==1&&bit(seed,3)==1)k&=0xfffe;else k|=1;
            if((bit(seed,9)^bit(seed,8)^bit(seed,2)^bit(seed,1))!=0)k|=0x8000;
            seed=k;
        }
        return k;
    }
}
