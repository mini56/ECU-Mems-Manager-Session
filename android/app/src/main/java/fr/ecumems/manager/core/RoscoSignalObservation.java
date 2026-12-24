package fr.ecumems.manager.core;

/** D2 observation: preserve raw terminal code; no inferred protection state. */
public final class RoscoSignalObservation {
    private RoscoSignalObservation(){}
    public enum Kind {
        MISSING("Aucune réponse"), MALFORMED("Réponse non délimitée ou mal formée"),
        UNKNOWN("Résultat non reconnu"), PENDING("En attente"), TERMINAL("Résultat reçu");
        final String label; Kind(String label){this.label=label;}
    }
    public static final class Receipt {
        public final Kind kind;public final int code;
        Receipt(Kind kind,int code){this.kind=kind;this.code=code;}
    }
    public static Receipt decode(byte[] bytes,boolean localEcho,boolean bounded){
        if(!bounded)return new Receipt(Kind.MALFORMED,-1);
        if(bytes==null||bytes.length==0)return new Receipt(Kind.MISSING,-1);
        int start=localEcho?1:0;
        if(localEcho&&Hex.u(bytes[0])!=0xd2)return new Receipt(Kind.MALFORMED,-1);
        if(bytes.length==start)return new Receipt(Kind.MISSING,-1);
        if(bytes.length!=start+3||Hex.u(bytes[start])!=0xd2)return new Receipt(Kind.MALFORMED,-1);
        int code=Hex.u(bytes[start+2]);
        if(Hex.u(bytes[start+1])!=2||code>7)return new Receipt(Kind.UNKNOWN,-1);
        if(code==7)return new Receipt(Kind.PENDING,-1);
        return new Receipt(Kind.TERMINAL,code);
    }
    public static final class Result {
        public final boolean mustClose,pendingSeen;public final int code;
        private final String state;
        Result(String state,boolean mustClose,boolean pendingSeen,int code){
            this.state=state;this.mustClose=mustClose;this.pendingSeen=pendingSeen;this.code=code;
        }
        public String description(){
            return "Observation signal 5AS D2 : "+state+(code>=0?" · Code ECU "+code:"")+
                (pendingSeen?" · Attente observée":"")+" · État de protection non établi"+
                (mustClose?" · Reconnexion manuelle requise":"");
        }
    }
}
