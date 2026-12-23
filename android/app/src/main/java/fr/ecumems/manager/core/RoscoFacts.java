package fr.ecumems.manager.core;

/** Read-only documentary facts from mems217_passive.h and mems19_field_facts.h.
 * All methods supplement, never authorize, ordinary acquisition.
 */
final class RoscoFacts {
    private RoscoFacts(){}
    private static boolean in(String name,String... names){for(String n:names)if(n.equals(name))return true;return false;}
    static boolean equivalent19(String name,byte[] id){
        return id!=null&&id.length==4&&
            (("KBHBG009".equals(name)&&Hex.u(id[0])==0x90&&Hex.u(id[2])==9)||
             ("KBHBV002".equals(name)&&Hex.u(id[0])==0xc2&&Hex.u(id[2])==2));
    }
    static boolean injectionProfile(String name,byte[] id){
        return equivalent19(name,id)||("KBHBV001".equals(name)&&matches(id,0xc2,0,1));
    }
    static boolean compatible010(String name,byte[] id){
        return "KBHBG010".equals(name)&&matches(id,0x90,0,0x10);
    }
    private static boolean matches(byte[] id,int a,int b,int c){
        return id!=null&&id.length==4&&Hex.u(id[0])==a&&Hex.u(id[1])==b&&Hex.u(id[2])==c;
    }
    static boolean unusedAmbient(String name){return in(name,"KBHBG009","KLH4V010","TAH7G018","TFHSV006","TBP7F015","SELFG007");}
    static boolean unusedFuel(String name){return in(name,"KBHBG009","KLH4V010","KLH3G015");}
    static boolean pnAcPolarityKnown(String name){return in(name,"KLH4V010","KBHBG009","KBHBV002");}
    static boolean fanRequestKnown(String name){
        return in(name,"KLH4V010","KBHBG009","KBHBV001","KBHBV002","KLH3G015","TAH7G018","TFHSV006","SELFG007","REGI1224","KFHBG009","FTST0152","KFACG001","KIH6G010","KJH6G008","KLQ4G007","KRHBG015","KTHBG010","KUHHG000","REGI0872","REGI1417","TAHHG019","TBH7G016");
    }
}
