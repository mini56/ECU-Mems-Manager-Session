package fr.ecumems.manager.core;

/** DDBC3902: exact table lookup, never inference from firmware or automatic adjustment. */
public final class RoscoVehicleReferences {
    private RoscoVehicleReferences(){}
    public static String describe(int reference,int band){
        if(!RoscoIdleObservation.validReferences(reference,band))throw new IllegalArgumentException("Référence / tranche");
        if(reference==0)return "Référence non établie ; aucun verdict ni commande.";
        String result=RoscoIdleObservation.REFERENCES[reference]+"\nEngineWarm: 88 | HotIdleSpeed: "+(reference==15?800:875)+" | ThrotPotRange: "+(reference>=11&&reference<=14?130:100)+" | HalfAirBypass: 10";
        int[] map=RoscoMapObservation.referenceLimits(reference,band),iac=RoscoIdleObservation.referenceLimits(reference,band);
        if(map!=null&&iac!=null)result+="\n"+RoscoIdleObservation.BANDS[band]+"\nMAP min/max : "+map[0]+"/"+map[1]+"\nIAC min/nom/max : "+iac[0]+"/"+iac[1]+"/"+iac[2];
        else result+="\nMAP / IAC : tranche non établie";
        return result+"\nValeurs SML brutes du CD ; unités et échelles ECU non toutes confirmées. Consultation uniquement, aucun verdict ni réglage, aucune commande envoyée.";
    }
}
