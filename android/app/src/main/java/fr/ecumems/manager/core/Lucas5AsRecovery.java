package fr.ecumems.manager.core;

/** Read-only assessment of the six documented named settings, matching
 * the Windows recovery classification. Never writes or restores a module. */
public final class Lucas5AsRecovery {
    private Lucas5AsRecovery(){}
    public enum State { UNAVAILABLE, ORIGINAL, TARGET, MIXED, UNEXPECTED, IDENTICAL_REFERENCES }
    private static int[] values(Lucas5AsNamedSettings s){
        return new int[]{s.flashHazards?1:0,s.lowBatteryLed?1:0,s.lowBatteryDoublePress?1:0,
            s.bonnetGroundedWhenOpen?1:0,s.disarmedPattern,s.armedPattern};
    }
    public static State classify(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target,Lucas5AsNamedSettings actual){
        if(original==null||target==null||actual==null)return State.UNAVAILABLE;
        int[] a=values(original),b=values(target),c=values(actual);
        boolean before=false,after=false,changed=false;
        for(int i=0;i<a.length;i++){
            if(c[i]!=a[i]&&c[i]!=b[i])return State.UNEXPECTED;
            if(a[i]!=b[i]){changed=true;if(c[i]==a[i])before=true;else after=true;}
        }
        if(!changed)return State.IDENTICAL_REFERENCES;
        if(before&&after)return State.MIXED;
        return after?State.TARGET:State.ORIGINAL;
    }
    public static String[][] rows(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target,Lucas5AsNamedSettings actual){
        if(original==null||target==null||actual==null)return new String[0][];
        int[] a=values(original),b=values(target),c=values(actual);
        String[][] rows=new String[a.length][3];
        for(int i=0;i<a.length;i++){
            rows[i][0]=Integer.toString(a[i]);rows[i][1]=Integer.toString(b[i]);rows[i][2]=Integer.toString(c[i]);
        }
        return rows;
    }
}
