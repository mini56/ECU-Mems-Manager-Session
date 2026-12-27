package fr.ecumems.manager.core;
import java.io.IOException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.LongSupplier;
import java.util.function.Consumer;
/** Exclusive, qualified normal-session atelier requests, not firmware gates. */
public final class Mems2jWorkshop {
    private Mems2jWorkshop(){}
    public enum Action {
        IGNITION("Test bobine d’allumage (C1)",0xc1),INJECTION("Test injecteur (C2)",0xc2),
        COIL_SEQUENCE("Parcours bobines DDBR5913 (C1)",0xc1),INJECTOR_SEQUENCE("Parcours injecteurs DDBR4101 (C2)",0xc2),
        INITIAL_CHECK("Bilan initial du véhicule DDBR3901",0),FAULT_GUIDANCE("Orientation des défauts capteurs DDBR3600",0x19),LASTPOST_REPORT("Consigner contrôles électriques LASTPOST",0),STEPPER_CIRCUIT("Circuit électrique moteur pas à pas DDBR9200",0),REFERENCE_3902("Références véhicule DDBR3902",0),VIS_ACOUSTIC("Test acoustique VIS/VVC DDBR5904",0),PURGE_ACOUSTIC("Test acoustique purge DDBR5501 (5 cycles)",0),PURGE_HALF("Purge temporaire 50 % DDBR5502",0),WARM_GUIDED("Parcours moteur chaud DDBR2907 / 3906 / 4301",0),SCHEDULER_K("Diagnostic sélection manuelle DDBR8002",0),SUBSYSTEM_MENU("Diagnostic des sous-systèmes DDBR2907",0),IDLE_CORRECTION("Correction absolue du régime de ralenti DDBR5202 (C6)",0xc6),
        RELEASE("Désactiver tous les actionneurs (fin de session)",0x20),
        SECURITY_SIGNAL("Contrôler le signal 5AS (ECU moteur)",0),SECURITY_ASSOCIATE("Associer 5AS / MEMS 2J (remplacement)",0),
        BATTERY("Contrôle de tension DDBR3907",0x10),SELF_TEST_READ("Lire le résultat mémorisé ECM DDBR4406",0xc8),
        ROM_TEST("Demander le contrôle checksum ROM C8",0xc8),COIL_RESULT("Lire le résultat mémorisé bobine DDBR5913",0xc1),
        PUMP("Pompe carburant",0xa1),MIL("Témoin moteur MIL",0xa2),AC("Relais climatisation",0xa3),
        FAN("Ventilateur radiateur",0xa4),AUX_FAN("Ventilateur auxiliaire",0xa5),HEATER("Chauffage lambda",0xa6),
        VIS1("VIS/VVT 1",0xa7),VIS2("VIS/VVT 2",0xa8),BAY_FAN("Ventilateur compartiment moteur",0xa9),CRUISE_DISABLE("Inhibition régulateur",0xaa),
        PURGE("Purge canister proportionnelle",0xb1),MAP("Contrôle MAP DDBR5101",0x07),TPS("Balayage papillon DDBR5704",0x08),CRANK("Contrôle vilebrequin DDBR5305",0x11),IAC_OBSERVE("Observer moteur pas à pas 2J",0x12),IAC_MOVE("Déplacer moteur pas à pas 2J (B2)",0xb2),IAC_ABSOLUTE("Cible absolue pas à pas (B2, essai court)",0xb2),IAC_QUARTER("Fraction de course pas à pas (B2, essai court)",0xb2),IAC_MAINTAIN("Maintien pas à pas (B2, 3 s maximum)",0xb2),IAC_RENEW_RELATIVE("Déplacement relatif avec un renouvellement qualifié (B2)",0xb2),IAC_RENEW_ABSOLUTE("Cible absolue avec un renouvellement qualifié (B2)",0xb2),WARMUP("Mise en température moteur DDBR4301",0x01),IDLE_OBSERVE("Contrôle du ralenti sans actionnement DDBR5201",0x21),IDLE_B5("Contrôle butée de papillon au ralenti DDBR5203 (B5)",0xb5),IDLE_STEPPER("Contrôle actif du ralenti DDBR5201 (B2)",0xb2),STOPPED_CHECK("Contrôle moteur arrêté DDBR3905",0x14),CAM_CHECK("Moteur tournant et synchronisation DDBR3906",0x11),FAULT_SUMMARY("Synthèse des défauts DDBR3900",0x19),MAIN_RELAY("Relais principal : demande ECU DDBR7910",0x15),FAN_REQUEST("Demande grande vitesse ventilateur FANSWI6",0x0f),DRIVE_SWITCH("Contacteur boîte automatique DRIVESW6",0x0f),AC_SWITCH("Commutateur de climatisation DDBR5702",0x0f),LAMBDA("Test sonde(s) lambda DDBR5405",0x0a),TACH_CYCLE("Cycle compte-tours B7",0xb7),TEMP_GAUGE("Cycle jauge température BA",0xba),CURRENT_TEST("Mesure courant externe DDBR6901",0),CURRENT_GUIDED("Parcours de consommation électrique DDBR3913",0),CURRENT_REPORT("Consigner le courant mesuré DDBR6901",0),CRUISE_EXTERNAL("Relais régulateur : mesures externes DDBR5604",0),LINK_RESTART("Réinitialiser la liaison DDBR3904/2905",0),IGNITION_SWITCH("Test contact d’allumage DDBR4702",0),IGNITION_CYCLE("Cycle de contact 10 s DDBR3908",0);
        public final String label;final int id;
        Action(String label,int id){this.label=label;this.id=id;}
        public boolean security(){return this==SECURITY_SIGNAL||this==SECURITY_ASSOCIATE;}
        public boolean valveSequence(){return this==VIS_ACOUSTIC||this==PURGE_ACOUSTIC||this==PURGE_HALF;}
        public boolean pulseSequence(){return this==COIL_SEQUENCE||this==INJECTOR_SEQUENCE;}
        public boolean pulse(){return this==IGNITION||this==INJECTION;}
        public boolean stateObservation(){return this==STOPPED_CHECK||this==CAM_CHECK||this==FAULT_SUMMARY||this==MAIN_RELAY||this==FAN_REQUEST||this==DRIVE_SWITCH||this==AC_SWITCH;}
        public boolean idleActive(){return this==IDLE_B5||this==IDLE_STEPPER;}
        public boolean thermal(){return this==WARMUP||this==IDLE_OBSERVE;}
        public boolean iacMove(){return this==IAC_MOVE||this==IAC_ABSOLUTE||this==IAC_QUARTER||this==IAC_MAINTAIN||this==IAC_RENEW_RELATIVE||this==IAC_RENEW_ABSOLUTE;}
        public boolean instrument(){return this==TACH_CYCLE||this==TEMP_GAUGE;}
        public boolean timed(){return id>=0xa1&&id<=0xaa||id==0xb1||instrument()||this==CURRENT_TEST;}
        public boolean readOnly(){return this==SECURITY_SIGNAL||this==CRUISE_EXTERNAL||this==STEPPER_CIRCUIT||this==REFERENCE_3902||this==LASTPOST_REPORT||this==FAULT_GUIDANCE||this==BATTERY||this==SELF_TEST_READ||this==COIL_RESULT||this==MAP||this==TPS||this==CRANK||this==IAC_OBSERVE||thermal()||stateObservation()||this==LAMBDA||this==CURRENT_REPORT;
        } public boolean operatorFinish(){return this==TPS||this==CRANK||this==AC_SWITCH||this==LAMBDA||this==IDLE_B5||this==WARM_GUIDED||restartLink();}
        public boolean restartLink(){return this==LINK_RESTART||this==IGNITION_SWITCH||this==IGNITION_CYCLE;}
        @Override public String toString(){return label;}
    }
    public static final class Request {
        public final Action action;public final int topology,channel,baselineMa,activeMa;
        public final Mems2jExternalChecks.Report externalChecks;
        public final Mems2jStepperCircuit.Report stepperCircuit;
        public final Mems2jLinkRestart.Gate restartGate=new Mems2jLinkRestart.Gate();
        public final Mems2jPulseSequence.Gate pulseGate=new Mems2jPulseSequence.Gate();
        public Request(Action action,int topology,int channel){this(action,topology,channel,-1,-1);}
        public Request(Action action,int topology,int channel,int baselineMa,int activeMa){this(action,topology,channel,baselineMa,activeMa,null);}
        public Request(Mems2jExternalChecks.Report report){this(Action.LASTPOST_REPORT,0,0,-1,-1,report);}
        public Request(Mems2jStepperCircuit.Report report){this(Action.STEPPER_CIRCUIT,0,0,-1,-1,null,report);}
        private Request(Action action,int topology,int channel,int baselineMa,int activeMa,Mems2jExternalChecks.Report report){this(action,topology,channel,baselineMa,activeMa,report,null);}
        private Request(Action action,int topology,int channel,int baselineMa,int activeMa,Mems2jExternalChecks.Report report,Mems2jStepperCircuit.Report circuit){this.action=action;this.topology=topology;this.channel=channel;this.baselineMa=baselineMa;this.activeMa=activeMa;this.externalChecks=report;this.stepperCircuit=circuit;}
        public boolean valid(){if(action==null||action==Action.SUBSYSTEM_MENU)return false;if(action.security())return topology==0&&channel>=0&&channel<=(action==Action.SECURITY_SIGNAL?2:0);if(action==Action.CRUISE_EXTERNAL)return channel==0xaa&&Mems2jCurrent.valid(topology,channel,baselineMa,activeMa,true);if(action.valveSequence())return topology==0&&channel==0;if(action==Action.STEPPER_CIRCUIT)return stepperCircuit!=null;if(action==Action.SCHEDULER_K)return topology==0&&Mems2jSchedulerK.valid(channel);if(action==Action.IDLE_CORRECTION)return Mems2jIdleCorrection.valid(topology,channel);if(action==Action.WARM_GUIDED)return Mems2jWarmGuided.valid(topology,channel);if(action==Action.REFERENCE_3902)return Mems2jVehicleReferences.valid(topology,channel);if(action==Action.LASTPOST_REPORT)return externalChecks!=null;if(action==Action.FAULT_GUIDANCE)return Mems2jFaultGuidance.valid(channel);if(action==Action.INITIAL_CHECK)return topology==0&&channel==0;if(action.pulseSequence())return Mems2jPulseSequence.channels(action==Action.COIL_SEQUENCE,topology,channel).length>0;if(action==Action.CURRENT_GUIDED||action==Action.CURRENT_TEST||action==Action.CURRENT_REPORT)return Mems2jCurrent.valid(topology,channel,baselineMa,activeMa,action==Action.CURRENT_REPORT);if(action==Action.IDLE_B5)return channel==0&&Mems2jVehicleReferences.referenceValid(topology,true,0);if(action==Action.IDLE_STEPPER)return Mems2jIdleActive.stepLimit(channel)&&Mems2jVehicleReferences.referenceValid(topology,false,channel);if(action==Action.IAC_MOVE||action==Action.IAC_RENEW_RELATIVE)return channel!=0&&Math.abs((long)channel)<=10;if(action==Action.IAC_ABSOLUTE||action==Action.IAC_RENEW_ABSOLUTE)return channel>=0&&channel<=32767;if(action==Action.IAC_QUARTER||action==Action.IAC_MAINTAIN)return channel>=0&&channel<=4;if(action==Action.LAMBDA)return topology==4||topology==6;if(action.thermal())return channel>=0&&channel<Mems2jThermal.PROFILES.length;if(action==Action.MAP)return channel>=0&&channel<Mems2jSensors.MAP_PROFILES.length;if(action.instrument())return Mems2jTimedOutput.cycleInterval(action.id,channel);if(action.timed())return channel>=0&&channel<=(action==Action.PURGE?10000:1);return (!action.pulse()||
            ((topology==4||topology==6)&&channel>=1&&channel<=(action==Action.IGNITION?topology/2:topology)));}
        byte[] command(){if(!valid()||action.security())throw new IllegalArgumentException("Topologie ou transport spécialisé");return action==Action.RELEASE?Hex.bytes(0x20):Hex.bytes(0x31,action.id,channel);}
        byte[] expected(){return action==Action.RELEASE?Hex.bytes(0x60):Hex.bytes(0x71,action.id);}
    }
    public static boolean sessionGranted(byte[] p){return p!=null&&p.length>=3&&KwpCodec.prefix(p,Hex.bytes(0x61,0x18))&&Hex.u(p[2])==3;}
    public static boolean engineStopped(byte[] p){return p!=null&&p.length>=4&&KwpCodec.prefix(p,Hex.bytes(0x61,0x09))&&KwpCodec.word(p,2)==0;}
    public static final class Result {
        public final Request request;
        public boolean faultComplete,initialComplete,camSynchronized,warmReached,guidedChildReceived,settingReadback,schedulerReady,valveLastPost;
        public Mems2jFaultGuidance.Observation guidance;
        public Mems2jIdleFollowUp.Advice idleAdvice=Mems2jIdleFollowUp.Advice.NONE;
        public boolean sessionGranted,engineStopped,attempted,acknowledged,refused,interrupted,failed;
        public byte[] ack,cleanupReply;public String detail="";
        public Mems2jTimedOutput.Result timedResult;public Mems2jSecurity.Result securityResult;
        public int minMv=Integer.MAX_VALUE,maxMv=Integer.MIN_VALUE,samples,rawSelfTest=-1,coilOpaque=-1,coilChargeRaw,coilChargeUs;
        public long observationMs;
        public String startupDetail="";
        public Integer coilRamChargeRaw;public String coilResultState="",coilRamState="";
        Result(Request request){this.request=request;}
        public boolean mustClose(){return request.action==Action.RELEASE&&attempted&&!refused;}
        public boolean uncertain(){if(securityResult!=null)return securityResult.recoveryRequired;if(request.action.valveSequence()||request.action.pulseSequence()||request.action==Action.INITIAL_CHECK||request.action==Action.WARM_GUIDED||request.action==Action.CURRENT_GUIDED)return failed;if(timedResult!=null)return timedResult.uncertain();return failed||(attempted&&!refused&&(!acknowledged||interrupted));}
        public boolean readyForMeasuredCurrent(){return (request.action==Action.CURRENT_TEST||request.action==Action.CURRENT_GUIDED&&guidedChildReceived&&!failed&&!interrupted)&&timedResult!=null&&timedResult.acknowledged&&timedResult.releaseAck&&!timedResult.uncertain()&&!timedResult.interrupted&&(timedResult.beforeRelease==Mems2jTimedOutput.State.ON||timedResult.beforeRelease==Mems2jTimedOutput.State.UNKNOWN);}
        private String coilEvidence(){
            String result=coilOpaque<0?" · Résultat constructeur : "+(coilResultState.isEmpty()?"non lu":coilResultState):" · Résultat constructeur : octet opaque "+coilOpaque+", charge brute "+coilChargeRaw+", calcul TestBook "+coilChargeUs+" µs";
            if(coilRamChargeRaw!=null)result+=" · Charge RAM brute "+coilRamChargeRaw+(coilOpaque>=0?(coilRamChargeRaw==coilChargeRaw?" (concordante)":" (discordante)"):"");
            else if(!coilRamState.isEmpty())result+=" · RAM : "+coilRamState;
            return result+" · Âge du résultat non établi";
        }
        public String description(){
            if(securityResult!=null)return securityResult.describe();
            if(request.action.valveSequence()||request.action.pulseSequence()||request.action==Action.INITIAL_CHECK||request.action==Action.WARM_GUIDED||request.action==Action.IDLE_CORRECTION||request.action==Action.CURRENT_GUIDED||request.action==Action.SCHEDULER_K||request.action==Action.FAULT_GUIDANCE||request.action==Action.LASTPOST_REPORT||request.action==Action.STEPPER_CIRCUIT||request.action==Action.REFERENCE_3902)return request.action.label+" : "+detail;
            if(request.action.restartLink())return request.action.label+" : "+detail+(interrupted?" · Interrompu":"");
            if(request.action==Action.CURRENT_REPORT||request.action==Action.CRUISE_EXTERNAL)return request.action.label+" : "+detail;
            if(request.action==Action.CURRENT_TEST&&timedResult!=null)return request.action.label+" · "+Mems2jCurrent.PROFILES[request.topology]+" · "+Mems2jCurrent.OUTPUTS[Mems2jCurrent.index(request.channel)]+" · I0 "+Mems2jCurrent.amps(request.baselineMa)+" A : "+timedResult.description();
            if(request.action==Action.MAP||request.action==Action.TPS||request.action==Action.CRANK||request.action==Action.IAC_OBSERVE||request.action.iacMove()||request.action.idleActive()||request.action.thermal()||request.action.stateObservation()||request.action==Action.LAMBDA)return request.action.label+" : "+detail+(interrupted?" · Interrompu":"");
            if(timedResult!=null)return request.action.label+" · "+(request.action.instrument()?request.channel/1000+" s/phase":request.action==Action.PURGE?request.channel/100.0+" %":request.channel==1?"marche":"arrêt")+" : "+timedResult.description();
            if(request.action==Action.BATTERY)return request.action.label+" : "+(samples==3&&observationMs>=500&&!failed&&!interrupted?(minMv>=11000?"Minimum 11 V respecté":"Tension sous 11 V"):"Observation non concluante")+(samples==0?"":" · "+samples+" lecture(s), "+minMv/1000.0+" à "+maxMv/1000.0+" V / "+observationMs+" ms")+(detail.isEmpty()?"":" · "+detail)+" · Tension lue par l’ECU, pas une mesure indépendante de batterie.";
            if(request.action==Action.SELF_TEST_READ||request.action==Action.ROM_TEST){
                String value=rawSelfTest<0?"Résultat non reçu":Mems2jSelfTest.code(rawSelfTest)+" · "+String.format(java.util.Locale.ROOT,"Octet %02X · ROM %s · ADC %s · bits non attribués %02X",rawSelfTest,(rawSelfTest&1)!=0?"signalé":"non signalé",(rawSelfTest&4)!=0?"signalé":"non signalé",rawSelfTest&0xfa);
                return request.action.label+" : "+(request.action==Action.ROM_TEST?(acknowledged?"C8 acquitté · ":"Départ non confirmé · "):"")+value+(detail.isEmpty()?"":" · "+detail)+(startupDetail.isEmpty()?"":" · "+startupDetail)+" · Résultat potentiellement historique ; un zéro ne certifie pas la réussite ni la fraîcheur de l’autotest.";
            }
            if(request.action==Action.COIL_RESULT)return request.action.label+" : "+(coilOpaque<0?"Résultat non reçu":"Octet opaque "+coilOpaque+" · charge brute signée "+coilChargeRaw+" · calcul TestBook "+coilChargeUs+" µs")+(detail.isEmpty()?"":" · "+detail)+" · Âge inconnu, aucune mesure électrique certifiée.";
            return request.action.label+(!request.action.pulse()?"":" · "+request.topology+" cylindres, voie "+request.channel)+" : "+
                (!attempted?"Commande non envoyée":refused?"Refus ECU":acknowledged?(request.action==Action.IGNITION?"Retour de routine acquitté":request.action==Action.INJECTION?"Demande service acquittée":"Fin de session acquittée"):"Échange non confirmé")+
                (interrupted?" · Interrompu":"")+(request.action==Action.IGNITION&&acknowledged?coilEvidence():"")+(detail.isEmpty()?"":" · "+detail)+(mustClose()?" · Reconnexion manuelle requise":"")+" · Aucun fonctionnement électrique ou mécanique certifié.";
        }
    }
    interface Pause {void pause(int ms)throws IOException;}
    static Result run(Request request,Mems2jFaultClear.Exchange tx,BooleanSupplier stop){
        return run(request,tx,stop,Wire::now,ms->{try{Thread.sleep(ms);}catch(InterruptedException e){Thread.currentThread().interrupt();throw new IOException(e);}});
    }
    static Result run(Request request,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,LongSupplier clock,Pause pause){
        return run(request,tx,stop,clock,pause,()->false,x->{});
    }
    static Result run(Request request,Mems2jFaultClear.Exchange tx,BooleanSupplier stop,LongSupplier clock,Pause pause,BooleanSupplier finish,Consumer<String> progress){
        Result r=new Result(request);
        if(!request.valid()||request.action.security()||request.action.valveSequence()||request.action==Action.SCHEDULER_K||request.action==Action.CURRENT_GUIDED||request.action==Action.WARM_GUIDED||request.action==Action.INITIAL_CHECK||request.action.pulseSequence()||request.action.timed()||request.action==Action.IAC_OBSERVE||request.action.iacMove()||request.action.idleActive()||request.action.restartLink()){r.detail="Topologie/voie non confirmée ou transport spécialisé requis";return r;}
        try{
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            if(request.action==Action.IDLE_CORRECTION){Mems2jIdleCorrection.run(r,tx,stop);return r;}
            if(request.action==Action.REFERENCE_3902){r.detail=Mems2jVehicleReferences.description(request.topology,request.channel);return r;}
            if(request.action==Action.STEPPER_CIRCUIT){r.detail=request.stepperCircuit.description();return r;}
            if(request.action==Action.LASTPOST_REPORT){r.detail=request.externalChecks.description();return r;}
            if(request.action==Action.FAULT_GUIDANCE){Mems2jFaultGuidance.run(r,tx,stop);return r;}
            if(request.action==Action.CRUISE_EXTERNAL){r.detail=Mems2jCurrent.description(request.topology,request.channel,request.baselineMa,request.activeMa)+" · DDBR5604 banc isolé, aucun forçage ECU AA, fonctionnement du régulateur non vérifié.";return r;}
            if(request.action==Action.CURRENT_REPORT){r.detail=Mems2jCurrent.description(request.topology,request.channel,request.baselineMa,request.activeMa);return r;}
            if(request.action==Action.LAMBDA){Mems2jLambda.run(r,tx,stop,finish,clock,pause,progress);return r;}
            if(request.action.stateObservation()){Mems2jStates.run(r,tx,stop,finish,clock,pause,progress);return r;}
            if(request.action==Action.WARMUP){Mems2jThermal.warmup(r,tx,stop,clock,pause,progress);return r;}
            if(request.action==Action.IDLE_OBSERVE){Mems2jThermal.idle(r,tx,stop);return r;}
            if(request.action==Action.MAP){Mems2jSensors.map(r,tx,stop,clock,pause);return r;}
            if(request.action==Action.TPS){Mems2jSensors.throttle(r,tx,stop,finish,clock,pause,progress);return r;}
            if(request.action==Action.CRANK){Mems2jSensors.crank(r,tx,stop,finish,clock,pause,progress);return r;}
            if(request.action==Action.BATTERY){
                long first=-1;
                for(int i=0;i<3;i++){
                    if(stop.getAsBoolean()){r.interrupted=true;return r;}
                    if(i>0)pause.pause(250);
                    if(stop.getAsBoolean()){r.interrupted=true;return r;}
                    byte[] data=tx.request(Hex.bytes(0x21,0x10),Hex.bytes(0x61,0x10),400,false);
                    if(data==null||data.length<6||!KwpCodec.prefix(data,Hex.bytes(0x61,0x10))){r.failed=data==null;r.detail="Tension non reçue";return r;}
                    int mv=(short)KwpCodec.word(data,4);if(mv<0){r.detail="Tension signée invalide";return r;}
                    long now=clock.getAsLong();if(first<0)first=now;r.observationMs=now-first;
                    r.samples++;r.minMv=Math.min(r.minMv,mv);r.maxMv=Math.max(r.maxMv,mv);
                }
                return r;
            }
            if(request.action==Action.SELF_TEST_READ||request.action==Action.COIL_RESULT||request.action==Action.ROM_TEST){
                if(request.action==Action.ROM_TEST){
                    byte[] rpm=tx.request(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400,false);
                    r.engineStopped=engineStopped(rpm);if(!r.engineStopped){r.failed=rpm==null;r.detail="Régime nul non confirmé";return r;}
                    if(stop.getAsBoolean()){r.interrupted=true;return r;}
                    r.attempted=true;r.ack=tx.request(Hex.bytes(0x31,0xc8),Hex.bytes(0x71,0xc8),1000,false);
                    r.acknowledged=Arrays.equals(r.ack,Hex.bytes(0x71,0xc8));r.refused=Mems2jLearnedSettings.refused(r.ack,0x31);
                    if(!r.acknowledged)return r;
                }
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                int service=request.action==Action.COIL_RESULT?0xc1:0xc8;
                byte[] result=tx.request(Hex.bytes(0x33,service),Hex.bytes(0x73,service),400,false);
                if(result==null){r.failed=true;r.detail="Absence de résultat";return r;}
                if(!KwpCodec.prefix(result,Hex.bytes(0x73,service))||result.length!=(service==0xc1?5:3)){r.failed=!Mems2jLearnedSettings.refused(result,0x33);r.detail="Résultat refusé ou non qualifié";return r;}
                if(service==0xc1){r.coilOpaque=Hex.u(result[2]);r.coilChargeRaw=(short)KwpCodec.word(result,3);r.coilChargeUs=(short)(2*r.coilChargeRaw);}
                else r.rawSelfTest=Hex.u(result[2]);
                return r;
            }
            if(request.action.pulse()){
                byte[] level=tx.request(Hex.bytes(0x21,0x18),Hex.bytes(0x61,0x18),400,false);
                r.sessionGranted=sessionGranted(level);
                if(!r.sessionGranted){r.failed=level==null;r.detail="Niveau de session 3 non reçu";return r;}
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                byte[] speed=tx.request(Hex.bytes(0x21,0x09),Hex.bytes(0x61,0x09),400,false);
                r.engineStopped=engineStopped(speed);
                if(!r.engineStopped){r.failed=speed==null;r.detail="Régime nul non confirmé";return r;}
            }
            if(stop.getAsBoolean()){r.interrupted=true;return r;}
            r.attempted=true;r.ack=tx.request(request.command(),request.expected(),request.action==Action.RELEASE?1000:2000,false);
            r.acknowledged=Arrays.equals(r.ack,request.expected());r.refused=Mems2jLearnedSettings.refused(r.ack,request.action==Action.RELEASE?0x20:0x31);
            if(request.action==Action.IGNITION&&r.acknowledged&&!stop.getAsBoolean()){
                byte[] result=tx.request(Hex.bytes(0x33,0xc1),Hex.bytes(0x73,0xc1),400,false);
                if(stop.getAsBoolean()){r.interrupted=true;return r;}
                if(result!=null&&result.length==5&&KwpCodec.prefix(result,Hex.bytes(0x73,0xc1))){
                    r.coilOpaque=Hex.u(result[2]);r.coilChargeRaw=(short)KwpCodec.word(result,3);r.coilChargeUs=(short)(2*r.coilChargeRaw);r.coilResultState="reçu";
                }else if(Mems2jLearnedSettings.refused(result,0x33))r.coilResultState="refusé";
                else {r.coilResultState="non résolu";r.failed=true;}
            }
        }catch(IOException|RuntimeException e){r.failed=!(request.action.readOnly()&&stop.getAsBoolean());r.detail="Échange interrompu : "+e.getMessage();}
        finally{r.interrupted|=stop.getAsBoolean();}
        return r;
    }
}
