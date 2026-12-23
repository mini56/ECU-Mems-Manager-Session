package fr.ecumems.manager.core;

/** Compare actual DTC receipts. A CC reply never proves repair or erasure.
 * Group-level counts describe wire evidence, not unique physical faults.
 */
public final class RoscoClearReport {
    public final int groupsReceived,groupsUnqualified,disappeared,remaining;
    public final boolean afterAvailable;
    private RoscoClearReport(int groupsReceived,int groupsUnqualified,int disappeared,int remaining,boolean afterAvailable){
        this.groupsReceived=groupsReceived;this.groupsUnqualified=groupsUnqualified;this.disappeared=disappeared;this.remaining=remaining;this.afterAvailable=afterAvailable;
    }
    public static RoscoClearReport compare(RoscoSample before,RoscoSample after){
        if(after==null)return new RoscoClearReport(0,6,0,0,false);
        int received=0,unqualified=0,disappeared=0,remaining=0;
        boolean same=before!=null&&before.firmwareName.equals(after.firmwareName)&&before.profile==after.profile;
        for(int i=0;i<6;i++){
            Integer raw=after.dtcBytes().get(i);
            RoscoDtc.Group current=after.dtcGroup(i);
            if(raw==null){unqualified++;continue;}
            received++;
            if(!current.verified&&!current.notUsed)unqualified++;
            remaining+=Integer.bitCount(current.faultBits);
            // Compare only a known old bit against its actual new byte.
            // Do not infer clearing from a missing group, or its reserved value.
            if(same&&!current.notUsed){
                RoscoDtc.Group prior=before.dtcGroup(i);
                if(!prior.missing&&!prior.notUsed)disappeared+=Integer.bitCount(prior.faultBits&~raw);
            }
        }
        return new RoscoClearReport(received,unqualified,disappeared,remaining,received>0);
    }
    public String description(){
        if(!afterAvailable)return "Réponse CC reçue ; relecture DTC indisponible. Effacement non confirmé.";
        return "Réponse CC reçue · Relecture "+groupsReceived+"/6 groupes · Bits reconnus disparus : "+disappeared+
            " · Bits de défaut encore signalés : "+remaining+" · Groupes non qualifiés/absents : "+groupsUnqualified+
            ". Une disparition ne prouve pas une réparation.";
    }
}
