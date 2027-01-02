package fr.ecumems.manager.core;

import java.util.*;

/** Compare exact DTC records from two complete diagnostic receipts.
 * Multiplicity is preserved; no absence of a code proves repair or SRS readiness. */
public final class Rc5DtcComparison {
    private Rc5DtcComparison(){}
    public static final class Entry {
        public final int code,before,after;
        Entry(int code,int before,int after){this.code=code;this.before=before;this.after=after;}
        public int retained(){return Math.min(before,after);}
        public int noLongerReceived(){return Math.max(0,before-after);}
        public int newlyReceived(){return Math.max(0,after-before);}
    }
    public static final class Result {
        public final boolean complete;
        public final List<Entry> entries;
        public final int beforeCount,afterCount,retained,noLongerReceived,newlyReceived;
        private Result(boolean complete,List<Entry> entries,int before,int after,int retained,int absent,int added){
            this.complete=complete;this.entries=Collections.unmodifiableList(new ArrayList<>(entries));beforeCount=before;afterCount=after;
            this.retained=retained;noLongerReceived=absent;newlyReceived=added;
        }
        public String describe(){
            if(!complete)return "Comparaison impossible : deux lectures complètes requises.";
            StringBuilder b=new StringBuilder("Comparaison DTC SRS : avant "+beforeCount+" / après "+afterCount+
                " ; encore reçus "+retained+" ; non reçus à la relecture "+noLongerReceived+" ; nouveaux enregistrements "+newlyReceived);
            for(Entry item:entries)b.append('\n').append(String.format(Locale.ROOT,"%04X",item.code)).append(" : ").append(item.before).append(" → ").append(item.after);
            return b.append("\nNe démontre ni réparation ni disponibilité du SRS.").toString();
        }
    }
    public static Result compare(Rc5Diagnostic.Report before,Rc5Diagnostic.Report after){
        if(before==null||after==null||!before.complete||!after.complete)return new Result(false,Collections.emptyList(),0,0,0,0,0);
        TreeMap<Integer,int[]> counts=new TreeMap<>();
        for(Rc5Diagnostic.Fault fault:before.faults)counts.computeIfAbsent(fault.code,k->new int[2])[0]++;
        for(Rc5Diagnostic.Fault fault:after.faults)counts.computeIfAbsent(fault.code,k->new int[2])[1]++;
        List<Entry> entries=new ArrayList<>();int retained=0,absent=0,added=0;
        for(Map.Entry<Integer,int[]> item:counts.entrySet()){
            int[] n=item.getValue();Entry e=new Entry(item.getKey(),n[0],n[1]);entries.add(e);
            retained+=e.retained();absent+=e.noLongerReceived();added+=e.newlyReceived();
        }
        return new Result(true,entries,before.faults.size(),after.faults.size(),retained,absent,added);
    }
}
