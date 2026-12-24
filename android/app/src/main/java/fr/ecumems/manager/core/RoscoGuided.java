package fr.ecumems.manager.core;

/** DDBC2906 known manual dispatch, not a reconstruction of OEM automatic scheduling. */
public enum RoscoGuided {
    IDLE(11,RoscoSensorObservation.Mode.IDLE),OUTPUT(19,"Actionneur équipé — DDBC4601"),INJECTORS(14,"Injecteurs collectifs — DDBC4101"),
    TEMPERATURE(3,RoscoSensorObservation.Mode.TEMPERATURE),WARMUP(18,RoscoSensorObservation.Mode.WARMUP),
    MAP(4,RoscoSensorObservation.Mode.MAP),LAMBDA(10,RoscoSensorObservation.Mode.LAMBDA_REGULATION),
    CONTACT(12,RoscoSensorObservation.Mode.CONTACT),REFERENCES(21,"Références véhicule — DDBC3902"),
    RUNNING(22,RoscoSensorObservation.Mode.RUNNING),LINK(23,RoscoSensorObservation.Mode.LINK),
    GAUGE(24,RoscoSensorObservation.Mode.GAUGE),PRECHECK(25,RoscoSensorObservation.Mode.PRECHECK),
    IDLE_CONDITIONS(26,RoscoSensorObservation.Mode.IDLE_CONDITIONS);
    public final int desktopIndex;
    public final String label;
    public final RoscoSensorObservation.Mode mode;
    RoscoGuided(int index,RoscoSensorObservation.Mode mode){this.desktopIndex=index;this.mode=mode;this.label=mode.label;}
    RoscoGuided(int index,String label){this.desktopIndex=index;this.mode=null;this.label=label;}
    @Override public String toString(){return label;}
    public RoscoWorkshop.Action[] actions(){
        if(this==OUTPUT)return new RoscoWorkshop.Action[]{RoscoWorkshop.Action.FAN1,RoscoWorkshop.Action.FAN2,RoscoWorkshop.Action.LAMBDA_HEATER,RoscoWorkshop.Action.PURGE,RoscoWorkshop.Action.AC,RoscoWorkshop.Action.PTC,RoscoWorkshop.Action.BOOST,RoscoWorkshop.Action.FUEL_PUMP};
        if(this==INJECTORS)return new RoscoWorkshop.Action[]{RoscoWorkshop.Action.INJECTOR_LEGACY,RoscoWorkshop.Action.INJECTORS_MPI,RoscoWorkshop.Action.INJECTORS_14,RoscoWorkshop.Action.INJECTORS_23};
        return new RoscoWorkshop.Action[0];
    }
}
