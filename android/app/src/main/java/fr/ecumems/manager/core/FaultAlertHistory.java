package fr.ecumems.manager.core;

import java.util.HashSet;
import java.util.Map;
import java.util.Set;

/** Session-local notification history: absent or partial evidence never clears an unknown state. */
public final class FaultAlertHistory {
    private final int[] roscoMasks=new int[6];
    private final boolean[] roscoSeen=new boolean[6];
    private final Set<String> kwp2j=new HashSet<>();
    private boolean kwp2jValid,kwp3Valid;
    private final Set<Integer> kwp3=new HashSet<>();
    public void reset(){
        java.util.Arrays.fill(roscoMasks,0);java.util.Arrays.fill(roscoSeen,false);
        kwp2j.clear();kwp3.clear();kwp2jValid=false;kwp3Valid=false;
    }
    public boolean observeRoscoGroup(int index,RoscoDtc.Group group){
        if(group==null||group.missing||group.notUsed)return false;
        // An uninterpreted zero is not proof of a fault-free baseline.
        if(!roscoSeen[index]&&!group.verified&&group.faultBits==0)return false;
        boolean added=roscoSeen[index]&&(group.faultBits&~roscoMasks[index])!=0;
        roscoMasks[index]=group.verified?group.faultBits:roscoMasks[index]|group.faultBits;
        roscoSeen[index]=true;
        return added;
    }
    public boolean observeKwp2j(byte[] packet){
        KwpDtc.Result report=KwpDtc.mems2j(packet);if(!report.received)return false;
        boolean added=false;
        for(Map.Entry<String,Boolean> bit:KwpDtc.alertBits2j(packet).entrySet()){
            if(bit.getValue()){if(kwp2j.add(bit.getKey())&&kwp2jValid)added=true;}
            else kwp2j.remove(bit.getKey());
        }
        if(report.complete)kwp2jValid=true;
        return added;
    }
    public boolean observeKwp3(byte[] packet){
        KwpDtc.Result report=KwpDtc.mems3(packet);if(!report.received)return false;
        Set<Integer> received=KwpDtc.alertCodes3(packet);
        boolean added=false;
        for(Integer code:received)if(!kwp3.contains(code)&&kwp3Valid)added=true;
        if(report.complete&&!report.unknown){kwp3.clear();kwp3Valid=true;}
        kwp3.addAll(received);
        return added;
    }
}
