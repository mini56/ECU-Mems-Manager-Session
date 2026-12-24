package fr.ecumems.manager.core;
/** DDBR8002 manual menu matching the ten known desktop dispatch targets. */
public enum Mems2jSchedulerMenu {
    INJECTORS(4,0,null),AC(13,1,null),PUMP_CURRENT(17,-1,Mems2jWorkshop.Action.CURRENT_TEST),
    MAP(0,-1,Mems2jWorkshop.Action.MAP),TPS(1,2,null),IDLE(8,-1,Mems2jWorkshop.Action.IDLE_STEPPER),
    THROTTLE_STOP(9,-1,Mems2jWorkshop.Action.IDLE_B5),LAMBDA(6,-1,Mems2jWorkshop.Action.LAMBDA),
    CONTACT(12,3,null),COILS(10,4,null);
    public final int desktopIndex,kIndex;
    public final Mems2jWorkshop.Action direct;
    Mems2jSchedulerMenu(int desktop,int k,Mems2jWorkshop.Action direct){desktopIndex=desktop;kIndex=k;this.direct=direct;}
    public String label(){return (kIndex>=0?Mems2jSchedulerK.target(kIndex).label+" — prérequis K":this==PUMP_CURRENT?"Pompe carburant — mesure courant externe":direct.label);}
    public static String[] labels(){return java.util.Arrays.stream(values()).map(Mems2jSchedulerMenu::label).toArray(String[]::new);}
}
