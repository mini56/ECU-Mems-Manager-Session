package fr.ecumems.manager.core;
import java.util.Arrays;

/** Interactive MEMS 2J payloads; no firmware allow-list. */
public final class Interactive2j {
    private Interactive2j(){}
    public enum Kind {READ,RAM,EXPERIMENTAL,OUTPUT,RELEASE_OUTPUT,IAC,IAC_RELEASE,PULSE,ROM,RESET,CLEAR,END}
    public enum Status {POSITIVE,NEGATIVE,UNCLASSIFIED,NO_RESPONSE,NOT_SENT}
    public static final class Request {
        private final byte[] payload; public final Kind kind; public final boolean secure; public final int topology;
        public Request(byte[] payload,boolean secure,int topology){
            this.kind=classify(payload);
            if(kind==null||maintenance(kind)&&!secure)throw new IllegalArgumentException("Invalid interactive request");
            if(kind==Kind.PULSE&&((topology!=4&&topology!=6)||Hex.u(payload[2])>(Hex.u(payload[1])==0xc1?topology/2:topology)))throw new IllegalArgumentException("Topology");
            this.payload=payload.clone();this.secure=secure;this.topology=topology;
        }
        public byte[] payload(){return payload.clone();}
    }
    public static final class Result {
        public final Status status;public final byte[] reply,cleanup;public final boolean reconnect;public final String detail;
        Result(Status status,byte[] reply,byte[] cleanup,boolean reconnect,String detail){this.status=status;this.reply=reply==null?null:reply.clone();this.cleanup=cleanup==null?null:cleanup.clone();this.reconnect=reconnect;this.detail=detail==null?"":detail;}
    }
    public static byte[] parse(String text){
        if(text==null)throw new IllegalArgumentException("Empty payload");
        StringBuilder h=new StringBuilder();for(char c:text.toCharArray()){
            if(Character.isWhitespace(c)||Character.isSpaceChar(c))continue;
            if(!(c>='0'&&c<='9'||c>='A'&&c<='F'||c>='a'&&c<='f')||h.length()>=510)throw new IllegalArgumentException("Invalid hex");h.append(c);
        }
        if(h.length()==0||h.length()%2!=0)throw new IllegalArgumentException("Invalid length");
        byte[] b=new byte[h.length()/2];for(int i=0;i<b.length;i++)b[i]=(byte)Integer.parseInt(h.substring(2*i,2*i+2),16);return b;
    }
    static boolean is(byte[] p,int...bytes){return Arrays.equals(p,Hex.bytes(bytes));}
    public static boolean maintenance(Kind k){return k!=Kind.READ&&k!=Kind.RAM&&k!=Kind.EXPERIMENTAL;}
    static boolean output(int id){return id>=0xa1&&id<=0xaa||id==0xb7||id==0xba||id==0xb1||id==0xb2;}
    public static Kind classify(byte[] p){
        if(p==null||p.length==0||p.length>255)return null;
        int svc=Hex.u(p[0]),id=p.length>=2?Hex.u(p[1]):-1,mode=p.length>=3?Hex.u(p[2]):-1;
        if(svc==0x23){if(p.length!=5)return null;try{Mems2jIac.ramRequest((Hex.u(p[1])<<16)|KwpCodec.word(p,2),Hex.u(p[4]));return Kind.RAM;}catch(IllegalArgumentException e){return null;}}
        if(svc==0x30&&output(id)){
            if(id==0xb2){if(is(p,0x30,0xb2,0,0,0))return Kind.IAC_RELEASE;return p.length==5&&mode==255&&KwpCodec.word(p,3)<=32767?Kind.IAC:null;}
            if(p.length==3&&mode==0)return Kind.RELEASE_OUTPUT;
            if(id==0xb1)return p.length==5&&mode==255&&KwpCodec.word(p,3)<=10000?Kind.OUTPUT:null;
            return p.length==3&&(mode==0xf0||mode==255)?Kind.OUTPUT:null;
        }
        if(svc==0x31&&(id==0xc1||id==0xc2))return p.length==3&&mode>=1&&mode<=(id==0xc1?3:6)?Kind.PULSE:null;
        if(is(p,0x31,0xc8))return Kind.ROM;if(is(p,0x31,0xc9))return Kind.RESET;
        if(p.length==17&&svc==0x31&&id==0xcb){boolean zero=true;for(int i=2;i<p.length;i++)zero&=p[i]==0;if(zero)return Kind.CLEAR;}
        if(is(p,0x20))return Kind.END;
        return readPrefix(p)!=null?Kind.READ:Kind.EXPERIMENTAL;
    }
    static byte[] readPrefix(byte[] p){
        int svc=Hex.u(p[0]);
        if(p.length>=2&&(svc==0x21||svc==0x33||svc==0x1a))return Hex.bytes(svc+0x40,Hex.u(p[1]));
        if(p.length>=3&&svc==0x22)return Hex.bytes(0x62,Hex.u(p[1]),Hex.u(p[2]));
        if(svc==0x17||svc==0x18||svc==0x19)return Hex.bytes(svc+0x40);
        if(is(p,0x3e))return Hex.bytes(0x7e);if(svc==0x23&&p.length==5)return Hex.bytes(0x63);return null;
    }
    static byte[] experimentalPrefix(byte[] p){int svc=Hex.u(p[0]),positive=svc+0x40;return svc<=0xbf&&positive!=0x7f&&positive!=0x63?Hex.bytes(positive):null;}
    static boolean negative(byte[] r,byte[] cmd){return r!=null&&r.length>=3&&Hex.u(r[0])==0x7f&&r[1]==cmd[0]&&Hex.u(r[2])!=0x78;}
    static Status status(byte[] r,byte[] cmd,byte[] expected){
        if(r==null)return Status.NO_RESPONSE;if(negative(r,cmd))return Status.NEGATIVE;
        if(expected==null||!KwpCodec.prefix(r,expected)||Hex.u(cmd[0])==0x23&&r.length!=Hex.u(cmd[4])+1)return Status.UNCLASSIFIED;
        return Status.POSITIVE;
    }
}
