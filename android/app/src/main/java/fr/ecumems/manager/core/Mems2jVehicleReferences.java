package fr.ecumems.manager.core;

/** DDBR3902 reference data, selected explicitly; no ECU write or inference of engine type. */
public final class Mems2jVehicleReferences {
    private Mems2jVehicleReferences(){}
    public static final String[] PROFILES={"Mini MPI","PR3 / MGF","R17 / KV6"};
    public static final String[] BANDS={"Moins de 100 miles","100 à 500 miles inclus","Plus de 500 miles"};
    private static final int[][] WARM={{85,88},{88,70},{85,80}};
    private static final int[][][] MAP={{{32,48},{32,48},{29,44}},{{34,44},{32,42},{30,40}},{{30,50},{30,50},{30,50}}};
    // Lower bound, upper bound, nominal; source IS_LOW/IS_HIGH/IS_NOMINAL.
    private static final int[][][] IAC={{{15,50,30},{15,50,30},{10,45,20}},{{20,65,30},{15,60,25},{10,55,20}},{{15,45,30},{10,40,25},{10,40,20}}};
    private static final int[] STEP_LIMIT={50,25,13};
    public static boolean valid(int profile,int band){return profile>=0&&profile<PROFILES.length&&band>=0&&band<BANDS.length;}
    public static int encode(int profile,int band){if(!valid(profile,band))throw new IllegalArgumentException("Profil / kilométrage");return 1+profile*3+band;}
    public static int profile(int encoded){return encoded>=1&&encoded<=9?(encoded-1)/3:-1;}
    public static int band(int encoded){return encoded>=1&&encoded<=9?(encoded-1)%3:-1;}
    public static int stepLimit(int profile){if(profile<0||profile>2)throw new IllegalArgumentException("Profil");return STEP_LIMIT[profile];}
    static boolean referenceValid(int encoded,boolean adjustment,int requested){
        int profile=profile(encoded);
        return encoded==0||profile>=0&&(adjustment?profile!=2:requested==stepLimit(profile));
    }
    static String initialPosition(int encoded,int halfSteps,boolean qualified){
        int profile=profile(encoded),band=band(encoded);if(!valid(profile,band))return "Référence de position initiale non sélectionnée";
        int[] range=IAC[profile][band];String limit=PROFILES[profile]+" / "+BANDS[band]+" · "+range[0]+"–"+range[1]+" pas";
        return limit+" · "+(!qualified||halfSteps<0?"Comparaison initiale non concluante":"Position initiale "+halfSteps/2.0+" pas "+(halfSteps>=2*range[0]&&halfSteps<=2*range[1]?"dans la plage":"hors plage"));
    }
    static int stopPosition(int encoded,int halfSteps){
        int profile=profile(encoded),band=band(encoded);
        if(!valid(profile,band)||profile==2||halfSteps<0)return -2;
        int nominal=IAC[profile][band][2];return halfSteps<2*(nominal-5)?-1:halfSteps>2*(nominal+5)?1:0;
    }
    static String stopDescription(int encoded,int halfSteps){
        int profile=profile(encoded),band=band(encoded);
        if(!valid(profile,band)||profile==2)return "Cible de butée non sélectionnée";
        int nominal=IAC[profile][band][2],state=stopPosition(encoded,halfSteps);
        return "Butée "+PROFILES[profile]+" / "+BANDS[band]+" · "+(nominal-5)+"–"+(nominal+5)+" pas : "+(state==-2?"non qualifiée":halfSteps/2.0+" pas — "+(state==0?"dans la plage":state<0?"en dessous":"au-dessus"));
    }
    public static String description(int profile,int band){
        if(!valid(profile,band))throw new IllegalArgumentException("Profil / kilométrage non défini");
        int[] map=MAP[profile][band],iac=IAC[profile][band],warm=WARM[profile];
        return PROFILES[profile]+" · "+BANDS[band]+"\n"
            +"Références : liquide "+warm[0]+" °C ; huile "+warm[1]+" °C.\n"
            +"MAP "+map[0]+"–"+map[1]+" kPa ; position pas à pas "+iac[0]+"–"+iac[1]+" pas (nominale "+iac[2]+").\n"
            +"Limite de parcours de test pas à pas : "+STEP_LIMIT[profile]+" pas.\n"
            +"Ces valeurs ne constituent pas une mesure du véhicule. Profil et kilométrage sélectionnés manuellement. Aucun changement de configuration ECU et aucun forçage.";
    }
}
