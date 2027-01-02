package fr.ecumems.manager;

import android.app.Activity;
import android.app.PendingIntent;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.graphics.Color;
import android.hardware.usb.UsbDevice;
import android.hardware.usb.UsbManager;
import android.os.Build;
import android.os.Bundle;
import android.view.Gravity;
import android.view.View;
import android.view.WindowInsets;
import android.widget.*;
import com.hoho.android.usbserial.driver.*;
import fr.ecumems.manager.core.*;
import fr.ecumems.manager.usb.UsbSerialLink;
import java.io.IOException;
import java.util.*;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicReference;

public final class MainActivity extends Activity {
    private static final int EXPORT_SESSION=401, IMPORT_5AS=402, IMPORT_COMMUNICATION=403, IMPORT_MEASUREMENTS=404, EXPORT_CAPTURE=405, EXPORT_5AS_NAMED=406, EXPORT_RC5_LOG=407, EXPORT_5AS_LOG=408;
    private static final String USB_PERMISSION="fr.ecumems.manager.USB_PERMISSION", CABLE_PERMISSION="fr.ecumems.manager.CABLE_PERMISSION";
    private UiPalette palette;
    private int GREY, ORANGE, GREEN, RED, WHITE;
    private Button themeButton,simulationButton,recordStart,recordStop,captureScreen,captureGallery;
    private View captureRoot;
    private final ExecutorService fileWorker=Executors.newSingleThreadExecutor();
    private volatile SessionJournal currentJournal;
    private boolean recordingReady,recordingBusy,captureBusy;
    private String pendingCaptureExport;
    private String reportedRecordingError;
    private final android.os.Handler fileUi=new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable recordingTick=new Runnable(){@Override public void run(){if(destroyed)return;refreshFileToolbar();SessionJournal j=currentJournal;if(j!=null&&j.recording().active())fileUi.postDelayed(this,500);}};
    private TextView simulationBanner;
    private CheckBox showInstruments;
    private boolean changingTheme,simulationActive;
    private int simulationFamily=-1;
    private long simulationConnectedAt=-1;
    private final android.os.Handler simulationHandler=new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable simulationTimer=new Runnable(){
        @Override public void run(){
            if(!simulationActive||destroyed)return;
            long now=android.os.SystemClock.elapsedRealtime();
            if(simulationConnectedAt<0){
                simulationConnectedAt=now;
                setFamilyStatus(simulationFamily,getString(R.string.simulation_connected),GREEN,getString(R.string.simulation_notice));
                identity.setText(getString(R.string.ecu_identity,getString(R.string.simulation_identity,family.getSelectedItem().toString())));
            }
            renderSimulation(now-simulationConnectedAt);
            simulationHandler.postDelayed(this,1500L);
        }
    };
    private final FaultAlertHistory faultAlertHistory=new FaultAlertHistory();
    private android.media.ToneGenerator faultTone;
    private static final class ThemeState {
        final int family; final Lucas5AsNamedSettings reference; final String name,status;
        ThemeState(int family,Lucas5AsNamedSettings reference,String name,String status){this.family=family;this.reference=reference;this.name=name;this.status=status;}
    }
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private final ArrayList<UsbSerialPort> ports=new ArrayList<>();
    private final LinkedHashMap<String,TextView> live=new LinkedHashMap<>();
    private final LinkedHashMap<String,TextView> live2j=new LinkedHashMap<>();
    private final TextView[] dtc=new TextView[6];
    private final LinearLayout[] dtcRows=new LinearLayout[6];
    private final View[] dtcLamps=new View[6];
    private View connectionLamp,faultLamp;
    private UsbManager manager;
    private Spinner adapter, family;
    private Button refresh,connect,disconnect,exportSession,clearRosco,clear2j;
    private TextView clear2jStatus,settings2jStatus;
    private LinearLayout settings2jPanel;
    private Spinner settings2jSelector;
    private Button settings2jButton;
    private AtomicReference<Mems2jLearnedSettings.Action> settings2jRequested;
    private boolean settings2jWaiting,settings2jReady,settings2jAffectsFaults;
    private LinearLayout workshop2jPanel;
    private Spinner workshop2jSelector;
    private android.app.AlertDialog pulse2jDialog;
    private long pulsePromptId;
    private Mems2jWorkshop.Request pulseDialogRequest;
    private Button workshop2jButton,workshop2jStopButton,workshop2jFinishButton;
    private AtomicBoolean workshop2jFinish;
    private boolean workshop2jFinishReady;
    private Mems2jWorkshop.Action workshop2jRunning;
    private Mems2jWorkshop.Request workshop2jRunningRequest;
    private AtomicBoolean workshop2jCancel;
    private TextView workshop2jStatus;
    private AtomicReference<Mems2jWorkshop.Request> workshop2jRequested;
    private boolean workshop2jWaiting,workshop2jReady;
    private AtomicBoolean clear2jRequested;
    private boolean clear2jWaiting,clear2jReady;
    private TextView clearStatus;
    private AtomicBoolean clearRequested;
    private boolean clearWaiting;
    private LinearLayout workshopPanel,mems2jPanel,mems3Panel;
    private TextView mems3Vin,clear3Status;
    private Button clear3;
    private AtomicBoolean clear3Requested;
    private boolean clear3Ready,clear3Waiting,workshop3Waiting,workshop3FinishReady;
    private Spinner workshop3Selector;
    private Button workshop3Start,workshop3Stop,workshop3Finish;
    private TextView workshop3Status;
    private AtomicReference<Mems3Workshop.Mode> workshop3Requested;
    private AtomicBoolean workshop3Cancel,workshop3Confirmed;
    private Mems3Workshop.Mode workshop3Running;
    private TextView ram2jStatus;
    private final AtomicReference<Mems2jMeasurements.Group> mems2jGroup=new AtomicReference<>(Mems2jMeasurements.Group.BASIC);
    private Spinner sensorSelector;
    private Button sensorStart,sensorAdvance,sensorFinish,sensorCancel;
    private TextView sensorStatus;
    private RoscoSensorObservation sensorObservation;
    private RoscoCurrentMeasurement.Trial pendingRoscoCurrent;
    private final RoscoContactCycle contactCycle=new RoscoContactCycle();
    private Button cycleStart,cycleNext,cycleCancel;
    private TextView cycleStatus;
    private volatile java.io.File cycleLog;
    private Button stepperButton,outputButton,workshopStopButton,releaseAllButton,currentButton,referenceButton,guidedRoscoButton;
    private TextView currentStatus;
    private Spinner outputSelector;
    private LinearLayout mode4LivePanel;private Spinner mode4LiveSelector;private TextView mode4LiveStatus;private SessionPlotView mode4LivePlot;private SessionAnalysis.LiveTrace mode4Trace;
    private static final String[] MODE4_KEYS={"mode4_injection_final_ms","mode4_injection_base_ms","mode4_injection_transient_ms","mode4_rpm"};
    private RoscoWorkshop.Action[] outputActions;
    private TextView workshopStatus;
    private AtomicReference<RoscoWorkshop.Action> workshopRequested;
    private AtomicBoolean workshopCancel;
    private java.util.concurrent.atomic.AtomicInteger roscoIacTarget;
    private boolean workshopWaiting,workshopReady,workshopStationary,roscoDtcReady,roscoSampleReady,workshopHotReady,rapidPhase1Ready;
    private TextView exportStatus;
    private String pendingExport;
    private boolean pending5asImport,pending5asImportTarget,pending5asImportImage,pending5asNamedExportOriginal,pendingCommunicationImport,pendingMeasurementImport;
    private String pending5asNamedExport;
    private Button importMeasurements,interactiveSend;private CheckBox interactiveSecure;private EditText interactiveHex;private TextView interactiveReply;
    private boolean interactiveWaiting,interactiveResultReceived,interactiveSessionReady;
    private Interactive2j.Request interactiveOneShot;private AtomicReference<Interactive2j.Request> interactiveQueue;
    private boolean exporting,analysisBusy;
    private long analysisEpoch;
    private Button analyzeSession,reportSession,communicationSession;
    private EngineInstrumentsView engineInstruments;
    private final AtomicBoolean overviewSelected=new AtomicBoolean(true), overviewEnabled=new AtomicBoolean(true);
    // Canonical Windows page order (uishell.cpp kTabs), independent of ECU state.
    private static final int OVERVIEW=0,INJECTION=1,SETTINGS=2,ACTUATORS=3,ERRORS=4,DIAGNOSTIC=5,IA=6,
        ANALYSIS=7,MEASUREMENTS=8,WORKSHOP=9,DATA=10,DATABASE=11,INTERACTIVE=12,USB_CABLE=13,OTHER_ECUS=14,CONNECTION_TESTS=15;
    private static final int[] DESKTOP_TITLES={R.string.desktop_page_overview,R.string.desktop_page_injection,
        R.string.desktop_page_settings,R.string.desktop_page_actuators,R.string.desktop_page_errors,R.string.desktop_page_diagnostic,
        R.string.desktop_page_ia,R.string.desktop_page_analysis,R.string.desktop_page_measurements,R.string.desktop_page_workshop,
        R.string.desktop_page_data,R.string.desktop_page_database,R.string.desktop_page_interactive,R.string.desktop_page_usb_cable,
        R.string.desktop_page_other_ecus,R.string.desktop_page_connection_tests};
    private final ScrollView[] desktopPages=new ScrollView[DESKTOP_TITLES.length];
    private final LinearLayout[] pageRoots=new LinearLayout[DESKTOP_TITLES.length],commandHosts=new LinearLayout[DESKTOP_TITLES.length],
        navRows=new LinearLayout[DESKTOP_TITLES.length];
    private final TextView[] navLabels=new TextView[DESKTOP_TITLES.length];
    private LinearLayout navShell,navToggle;private ScrollView navScroll;
    private ImageView navToggleIcon;private TextView navToggleLabel;
    private boolean navCollapsed;private int currentPage=OVERVIEW,expandedNavWidth;
    private LinearLayout roscoSensorPanel,roscoCyclePanel,roscoDiagnosticPanel,mems3WorkshopPanel,actuator2jPanel;
    private DesktopEnginePages desktopEnginePages;
    private final java.util.concurrent.atomic.AtomicInteger acquiredPage=new java.util.concurrent.atomic.AtomicInteger(OVERVIEW);
    private boolean desktopMode4Requested;
    private Button refreshCable,cableMonitorButton,cableOpenButton;private TextView usbTestStatus,cableResult;
    private UsbSerialPort cablePending;
    private boolean cableTesting,cableMonitoring,cableForeground,cableApproved;
    private long cableStarted;
    private final Set<String> initialCablePorts=new HashSet<>();
    private final android.os.Handler cableHandler=new android.os.Handler(android.os.Looper.getMainLooper());
    private final Runnable cableTick=new Runnable(){
        @Override public void run(){
            if(!cableMonitoring||destroyed)return;
            refreshAdapters();
            for(int i=0;i<ports.size();i++)if(!initialCablePorts.contains(usbKey(ports.get(i)))){
                adapter.setSelection(i,false);
                finishCableMonitor(getString(R.string.cable_detected,cableDescription(ports.get(i))));
                return;
            }
            long remaining=15000-(android.os.SystemClock.elapsedRealtime()-cableStarted);
            if(remaining<=0){finishCableMonitor(getString(R.string.cable_none));return;}
            cableResult.setText(getString(R.string.cable_countdown,(remaining+999)/1000));
            cableHandler.postDelayed(this,Math.min(300,remaining));
        }
    };
    private boolean cableBusy(){return cableMonitoring||cableTesting||cablePending!=null;}
    private LinearLayout livePlotPanel;private Spinner livePlotSelector;private SessionPlotView livePlot;private TextView livePlotStatus;
    private SessionAnalysis.LiveTrace liveTrace;
    private static final String[] LIVE_KEYS={"rpm","coolant_c","intake_c","map_kpa","battery_v","throttle_deg","throttle_mv","lambda_mv","idle_steps","coil_us"};
    private TextView analysisStatus;
    private final Map<String,String> measurementTitles=new LinkedHashMap<>(),measurementUnits=new LinkedHashMap<>();
    private TextView status,identity,detail,raw,dtcTitle,kwpFaults;
    private LinearLayout parityActuators,parityWorkshop,parityWorkshopList,parityMeasureTables,parityRawTable,parityUsbTable,parityConnection,parityLiveFaults;
    private TextView parityDiagStatus,parityDiagFault,parityConnectionStatus,parityConnectionIdentity,parityConnectionRx;
    private Button parityConnectionStart,parityConnectionStop,parityReportButton;
    private final Map<Button,Boolean> parityStopControls=new LinkedHashMap<>();
    private final ArrayList<TextView> parityCommandResults=new ArrayList<>();
    private final Map<Button,Object> parityActionButtons=new LinkedHashMap<>();
    private final Map<String,TextView[]> parityMeasurementCells=new LinkedHashMap<>();
    private final Map<String,TextView[]> parityDiagnosticCells=new LinkedHashMap<>();
    private final Map<String,TextView> parityLiveFaultCells=new LinkedHashMap<>();
    private final ArrayList<Button> parityUsbChoices=new ArrayList<>();
    private final Map<String,Double> parityValues=new LinkedHashMap<>();
    private int parityFamily=-1,parityGroup=0,parityTestFamily=0,parityFaultColor=0;
    private boolean parityBuilt;
    private String parityLastRaw="";
    private View bar;
    private final TextView[] auxStatus=new TextView[2],auxDetail=new TextView[2],auxData=new TextView[2];
    private TextView keysConnection;
    private View keysBar;
    private LinearLayout rc5FaultRows;
    private TextView[] fiveAsValues, plipRawValues, plipChangeValues;
    private final View[] auxBar=new View[2];
    private final Button[] auxConnect=new Button[2],auxDisconnect=new Button[2];
    private int activeFamily=-1;
    private Button engineSecurityButton,enginePairButton,engineSecurityStop;private TextView engineSecurityStatus;
    private Button replacementVerify,replacementFinish,replacementReset;private TextView replacementStatus;
    private Mems2jReplacement replacement=new Mems2jReplacement();
    private static final String REPLACEMENT_PREFS="mems2j_replacement_tracking",REPLACEMENT_RECORD="record";
    private boolean replacementStorageFailed;
    private java.util.concurrent.atomic.AtomicInteger legacy5asObservationMode;
    private AtomicReference<String> legacy5asObservationJob;
    private long replacementSession;
    private String replacementRom="";
    private Mems2jWorkshop.Request replacementRequest;
    private static final class ReplacementTrace {
        final Mems2jWorkshop.Request request;final String note;
        ReplacementTrace(Mems2jWorkshop.Request request,String note){this.request=request;this.note=note;}
    }
    private volatile ReplacementTrace replacementTrace;
    private Button rc5ClearButton,rc5ReadButton,rc5IdentityButton,rc5LogButton,rc5HistoryButton;private TextView rc5ClearStatus,rc5IdentityView,rc5ReadStatus;
    private boolean rc5ClearReady,rc5ClearWaiting,rc5Busy;private AtomicBoolean rc5ClearRequested,rc5ReadRequested,rc5IdentityRequested;
    private Button config5asButton,config5asEdit,config5asCompare,reference5asChoose,reference5asClear;
    private TextView reference5asStatus;private Lucas5AsNamedSettings reference5as;private String reference5asName;private TextView config5asStatus;
    private Button target5asChoose,target5asClear,local5asEdit,local5asCompare,local5asExport,local5asExportOriginal,local5asPair,verify5as,recover5as,apply5asTarget,history5as,log5as;
    private TextView target5asStatus;
    private Lucas5AsNamedSettings target5as;private String target5asName,reference5asUri,target5asUri;
    private static final class FiveAsRead {
        final Lucas5AsNamedSettings original,target;
        FiveAsRead(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target){this.original=original;this.target=target;}
    }
    private Lucas5AsNamedSettings config5asVerified;private AtomicReference<Named5asChange> config5asApplyRequested;private boolean config5asApplyWaiting;
    private static final class Named5asChange{
        final Lucas5AsNamedSettings original,target;final String source;
        Named5asChange(Lucas5AsNamedSettings original,Lucas5AsNamedSettings target,String source){this.original=original;this.target=target;this.source=source;}
    }
    private Button manual5asRead,live5asToggle;private TextView live5asStatus;private boolean manual5asWaiting,legacy5asRunning;private AtomicBoolean manual5asRequested,live5asEnabled;
    private boolean config5asReady,config5asWaiting;private AtomicReference<FiveAsRead> config5asRequested;
    private Spinner output5asSelector;private Button output5asStart,output5asStop;private TextView output5asStatus;
    private boolean output5asWaiting;private AtomicReference<Lucas5AsOutput> output5asRequested;private AtomicBoolean output5asCancel;
    private Spinner lock5asSelector;private Button lock5asStart,lock5asStop;private TextView lock5asStatus;
    private boolean lock5asActive,lock5asWaiting;private AtomicReference<Lucas5AsLockCycle.Output> lock5asRequested;private AtomicBoolean lock5asStopRequested;
    private Spinner observe5asSelector;private Button observe5asStart,observe5asFinish;private TextView observe5asStatus;
    private boolean observe5asWaiting;private AtomicReference<Lucas5AsStatusSample.Input> observe5asRequested;private AtomicBoolean observe5asStop;
    private Button plip5asStart,plip5asStop,plip5asReset;private TextView plip5asStatus;
    private boolean plip5asActive,plip5asWaiting;private AtomicReference<Lucas5AsPlipMonitor.Command> plip5asRequested;
    private Button learning5asStart,learning5asFinish;private TextView learning5asStatus;
    private boolean learning5asWaiting,learning5asActive;private AtomicBoolean learning5asStartRequest,learning5asFinishRequest;
    private UsbSerialPort pending;
    private int pendingFamily;
    private boolean active,receiversRegistered,destroyed;
    private int activeDevice=-1;
    private AtomicBoolean stop;
    private long lastClosed=-1; // accessed only on worker
    private final BroadcastReceiver permissionReceiver=new BroadcastReceiver(){
        @Override public void onReceive(Context c,Intent intent){
            if(CABLE_PERMISSION.equals(intent.getAction())){
                if(cablePending==null)return;
                UsbDevice d=device(intent);
                if(d==null||d.getDeviceId()!=cablePending.getDriver().getDevice().getDeviceId())return;
                if(intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED,false)&&manager.hasPermission(d)){
                    cableApproved=true;
                    if(cableForeground)finishCablePermission();
                }else{cablePending=null;cableApproved=false;cableResult.setText(getString(R.string.usb_denied));refreshAdapters();}
                return;
            }
            if(!USB_PERMISSION.equals(intent.getAction())||pending==null)return;
            UsbDevice device=device(intent);
            if(device==null||device.getDeviceId()!=pending.getDriver().getDevice().getDeviceId())return;
            UsbSerialPort selected=pending;int selectedFamily=pendingFamily;pending=null;
            if(intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED,false)&&manager.hasPermission(device))
                begin(selected,selectedFamily);
            else {activeDevice=-1;resetInteractiveOnClose();setFamilyStatus(selectedFamily,getString(R.string.state_disconnected),GREY,getString(R.string.usb_denied));activeFamily=-1;controls(false);}
        }
    };
    private final BroadcastReceiver detachReceiver=new BroadcastReceiver(){
        @Override public void onReceive(Context c,Intent intent){
            if(UsbManager.ACTION_USB_DEVICE_ATTACHED.equals(intent.getAction())){
                if(!active&&pending==null)refreshAdapters();return;
            }
            if(!UsbManager.ACTION_USB_DEVICE_DETACHED.equals(intent.getAction()))return;
            UsbDevice d=device(intent);
            if(d!=null&&contactCycle.sameDevice(d.getDeviceId())){contactCycle.cancel("Adaptateur USB retiré");refreshContactCycle();}
            if(d!=null&&d.getDeviceId()==activeDevice)stopSession("Adaptateur USB retiré");
            if(d!=null&&cablePending!=null&&d.getDeviceId()==cablePending.getDriver().getDevice().getDeviceId()){
                cablePending=null;cableApproved=false;cableResult.setText(getString(R.string.cable_removed));
            }
            if(!active&&pending==null)refreshAdapters();
        }
    };
    private static UsbDevice device(Intent i){
        return Build.VERSION.SDK_INT>=33?i.getParcelableExtra(UsbManager.EXTRA_DEVICE,UsbDevice.class):
            (UsbDevice)i.getParcelableExtra(UsbManager.EXTRA_DEVICE);
    }
    @Override protected void attachBaseContext(Context base){super.attachBaseContext(AppPreferences.localized(base));}
    @Override public void onCreate(Bundle b){
        palette=new UiPalette(UiPalette.light(this));
        setTheme(palette.light?R.style.EcuTheme_Light:R.style.EcuTheme_Dark);
        GREY=palette.grey;ORANGE=palette.warning;GREEN=palette.green;RED=palette.red;WHITE=palette.text;
        super.onCreate(b);
        loadReplacementTracking();
        manager=(UsbManager)getSystemService(USB_SERVICE);
        if(b!=null){pendingCaptureExport=b.getString("pendingCaptureExport");pendingExport=b.getString("pendingExport");pending5asImport=b.getBoolean("pending5asImport");pending5asImportTarget=b.getBoolean("pending5asImportTarget");pending5asImportImage=b.getBoolean("pending5asImportImage");pending5asNamedExport=b.getString("pending5asNamedExport");pending5asNamedExportOriginal=b.getBoolean("pending5asNamedExportOriginal");pendingCommunicationImport=b.getBoolean("pendingCommunicationImport");pendingMeasurementImport=b.getBoolean("pendingMeasurementImport");}
        createUi();
        refreshReplacement(false);
        if(b!=null){
            restore5asDocuments(b);
            navCollapsed=b.getBoolean("navCollapsed",false);
            updateNavigationAppearance();
            showDesktopPage(b.getInt("desktopPage",OVERVIEW));
        }
        Object retained=getLastNonConfigurationInstance();
        if(retained instanceof ThemeState){
            ThemeState state=(ThemeState)retained;
            family.setSelection(state.family);
            reference5as=state.reference;reference5asName=state.name;
            if(state.status!=null)reference5asStatus.setText(state.status);
        }
        IntentFilter usbEvents=new IntentFilter(UsbManager.ACTION_USB_DEVICE_DETACHED);usbEvents.addAction(UsbManager.ACTION_USB_DEVICE_ATTACHED);
        IntentFilter permissionEvents=new IntentFilter(USB_PERMISSION);permissionEvents.addAction(CABLE_PERMISSION);
        androidx.core.content.ContextCompat.registerReceiver(this,permissionReceiver,permissionEvents,androidx.core.content.ContextCompat.RECEIVER_NOT_EXPORTED);
        androidx.core.content.ContextCompat.registerReceiver(this,detachReceiver,usbEvents,androidx.core.content.ContextCompat.RECEIVER_NOT_EXPORTED);
        receiversRegistered=true;refreshAdapters();
    }
    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}
    private TextView label(String text,int sp,int color){
        TextView t=new TextView(this);t.setText(text);t.setTextSize(sp);t.setTextColor(color);return t;
    }
    private LinearLayout column(){LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);return l;}
    private Button button(String text){Button b=new Button(this);b.setText(text);b.setAllCaps(false);palette.styleButton(b,false);return b;}
    private void margin(LinearLayout root,View v,int h){
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,h<0?h:dp(h));p.bottomMargin=dp(8);root.addView(v,p);
    }
    @Override public Object onRetainNonConfigurationInstance(){
        return changingTheme?new ThemeState(family.getSelectedItemPosition(),reference5as,reference5asName,reference5asStatus.getText().toString()):null;
    }
    private void switchTheme(){
        if(changingTheme||!analysisAvailable()||contactCycle.active()){
            Toast.makeText(this,R.string.theme_idle_only,Toast.LENGTH_SHORT).show();return;
        }
        // Recreate only while offline; native dialogs, spinners and system chrome
        // must all get the selected theme without disturbing a running ECU session.
        changingTheme=true;themeButton.setEnabled(false);
        if(!getSharedPreferences(UiPalette.PREFS,MODE_PRIVATE).edit().putBoolean(UiPalette.KEY,!palette.light).commit()){
            changingTheme=false;themeButton.setEnabled(true);return;
        }
        recreate();
    }
    private Spinner optionSpinner(LinearLayout root,int title,String[] choices,int selected){
        TextView caption=label(getString(title),14,WHITE);margin(root,caption,-2);
        Spinner input=new Spinner(this,Spinner.MODE_DIALOG);
        input.setContentDescription(getString(title));
        input.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,choices));
        input.setSelection(Math.max(0,selected),false);margin(root,input,-2);return input;
    }
    private void showOptions(){
        boolean idle=analysisAvailable()&&!contactCycle.active()&&!changingTheme;
        android.content.SharedPreferences prefs=AppPreferences.prefs(this);
        ScrollView scroll=new ScrollView(this);LinearLayout content=column();content.setPadding(dp(16),dp(10),dp(16),dp(10));scroll.addView(content);
        // Only real, currently enumerated USB adapters; never invent a COM port.
        String[] usbLabels=new String[ports.size()+1],usbKeys=new String[ports.size()+1];
        usbLabels[0]=getString(R.string.options_auto_usb);usbKeys[0]="";
        for(int i=0;i<ports.size();i++){usbLabels[i+1]=usbDescription(ports.get(i));usbKeys[i+1]=usbPreferenceKey(ports.get(i));}
        Spinner usb=optionSpinner(content,R.string.adapter_usb,usbLabels,AppPreferences.index(usbKeys,AppPreferences.usb(this)));
        Spinner ecu=optionSpinner(content,R.string.options_default_ecu,new String[]{"MEMS 1.9","MEMS 1.3 / 1.6","MEMS 2J","MEMS 3"},AppPreferences.defaultFamily(this));
        Spinner units=optionSpinner(content,R.string.options_temperature,new String[]{"Celsius (°C)","Fahrenheit (°F)"},AppPreferences.fahrenheit(this)?1:0);
        Spinner theme=optionSpinner(content,R.string.options_theme,new String[]{getString(R.string.theme_dark),getString(R.string.theme_light)},palette.light?1:0);
        String[] languages=AppPreferences.LANGUAGE_LABELS.clone();languages[0]=getString(R.string.options_device_language);
        Spinner language=optionSpinner(content,R.string.options_language,languages,AppPreferences.index(AppPreferences.LANGUAGES,AppPreferences.language(this)));
        CheckBox alarm=new CheckBox(this);alarm.setText(R.string.options_fault_alarm);alarm.setChecked(AppPreferences.alarm(this));margin(content,alarm,-2);
        margin(content,label(getString(R.string.options_help),13,palette.muted),-2);
        if(!idle)margin(content,label(getString(R.string.options_idle_only),14,ORANGE),-2);
        for(Spinner input:new Spinner[]{usb,ecu,units,theme,language})input.setEnabled(idle);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(R.string.options_title).setView(scroll)
            .setNegativeButton(android.R.string.cancel,null).setNeutralButton(R.string.options_reset,null)
            .setPositiveButton(android.R.string.ok,null).create();
        dialog.show();
        Button reset=dialog.getButton(android.app.AlertDialog.BUTTON_NEUTRAL);reset.setEnabled(idle);
        reset.setOnClickListener(v->{usb.setSelection(0);ecu.setSelection(0);units.setSelection(0);theme.setSelection(0);language.setSelection(0);alarm.setChecked(true);});
        dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            boolean nowIdle=analysisAvailable()&&!contactCycle.active()&&!changingTheme;
            if(idle&&!nowIdle){Toast.makeText(this,R.string.options_idle_only,Toast.LENGTH_SHORT).show();return;}
            android.content.SharedPreferences.Editor edit=prefs.edit().putBoolean(AppPreferences.FAULT_ALARM,alarm.isChecked());
            boolean recreateUi=false,ecuChanged=false,usbChanged=false;
            int newFamily=AppPreferences.defaultFamily(this);
            if(idle&&nowIdle){
                newFamily=ecu.getSelectedItemPosition();
                boolean newF=units.getSelectedItemPosition()==1,newLight=theme.getSelectedItemPosition()==1;
                String newLanguage=AppPreferences.LANGUAGES[language.getSelectedItemPosition()],newUsb=usbKeys[usb.getSelectedItemPosition()];
                recreateUi=newF!=AppPreferences.fahrenheit(this)||newLight!=palette.light||!newLanguage.equals(AppPreferences.language(this));
                ecuChanged=newFamily!=AppPreferences.defaultFamily(this);usbChanged=!newUsb.equals(AppPreferences.usb(this));
                edit.putString(AppPreferences.ECU,AppPreferences.ECUS[newFamily]).putBoolean(AppPreferences.FAHRENHEIT,newF)
                    .putBoolean(UiPalette.KEY,newLight).putString(AppPreferences.LANGUAGE,newLanguage).putString(AppPreferences.USB,newUsb);
            }
            if(!edit.commit()){Toast.makeText(this,R.string.options_save_failed,Toast.LENGTH_SHORT).show();return;}
            dialog.dismiss();
            if(ecuChanged){family.setSelection(newFamily,false);displayEngineFamily(newFamily);}
            if(usbChanged)selectPreferredUsb();
            if(recreateUi){changingTheme=true;recreate();}
        });
    }
    private void createUi(){
        // Landscape shell: Windows page order, a collapsible icon sidebar,
        // and independent scrollable pages. Existing diagnostic widgets and
        // their listeners remain the sole owners of the ECU command paths.
        LinearLayout shell=column();captureRoot=shell;shell.setBackgroundColor(palette.background);
        shell.setOnApplyWindowInsetsListener((v,insets)->{
            if(Build.VERSION.SDK_INT>=30){
                android.graphics.Insets bars=insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                shell.setPadding(bars.left,bars.top,bars.right,bars.bottom);
            }return insets;
        });
        LinearLayout header=new LinearLayout(this);header.setGravity(Gravity.CENTER_VERTICAL);
        header.setBackgroundColor(palette.panel);header.setPadding(dp(8),dp(2),dp(8),dp(2));
        ImageView logo=new ImageView(this);logo.setImageResource(R.drawable.ecu_manager_icon);
        logo.setScaleType(ImageView.ScaleType.FIT_CENTER);logo.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        header.addView(logo,new LinearLayout.LayoutParams(dp(36),dp(36)));
        TextView title=label(getString(R.string.app_name),19,palette.heading);
        title.setTypeface(null,android.graphics.Typeface.BOLD);title.setMaxLines(2);
        LinearLayout.LayoutParams titleLayout=new LinearLayout.LayoutParams(0,-2,1);titleLayout.leftMargin=dp(6);
        header.addView(title,titleLayout);
        Button help=button(getString(R.string.help_android));help.setOnClickListener(v->showHelpIndex());
        themeButton=button(getString(palette.light?R.string.theme_light:R.string.theme_dark));themeButton.setOnClickListener(v->switchTheme());
        Button options=button(getString(R.string.options_title));options.setOnClickListener(v->showOptions());
        Button about=button(getString(R.string.about_button));about.setOnClickListener(v->showAbout());
        simulationButton=button(getString(R.string.simulation_button));simulationButton.setOnClickListener(v->toggleSimulation());
        recordStart=fileButton(R.string.file_record_start,FileToolbarIcon.RECORD,()->recordingAction(true));
        recordStop=fileButton(R.string.file_record_stop,FileToolbarIcon.STOP,()->recordingAction(false));
        captureScreen=fileButton(R.string.file_capture,FileToolbarIcon.CAMERA,this::takeAppCapture);
        captureGallery=fileButton(R.string.file_gallery,FileToolbarIcon.GALLERY,this::showCaptures);
        HorizontalScrollView utilityScroll=new HorizontalScrollView(this){
            @Override protected void onMeasure(int widthSpec,int heightSpec){
                int max=Math.max(dp(180),getResources().getDisplayMetrics().widthPixels-dp(96));
                super.onMeasure(MeasureSpec.makeMeasureSpec(MeasureSpec.getMode(widthSpec)==MeasureSpec.UNSPECIFIED?max:Math.min(max,MeasureSpec.getSize(widthSpec)),MeasureSpec.AT_MOST),heightSpec);
            }
        };
        utilityScroll.setHorizontalScrollBarEnabled(false);
        LinearLayout utilityStrip=new LinearLayout(this);utilityStrip.setGravity(Gravity.CENTER_VERTICAL);
        boolean compactHeader=getResources().getConfiguration().screenWidthDp<760;
        for(Button utility:new Button[]{help,recordStart,recordStop,captureScreen,captureGallery,themeButton,simulationButton,options,about}){
            boolean icon=utility==recordStart||utility==recordStop||utility==captureScreen||utility==captureGallery;
            utility.setTextSize(compactHeader?11:12);utility.setMinWidth(0);utility.setMinimumWidth(0);
            boolean iconOnly=icon&&utility.getText().length()==0;int padding=compactHeader?5:iconOnly?9:8;
            utility.setPadding(dp(padding),0,dp(padding),0);
            LinearLayout.LayoutParams item=new LinearLayout.LayoutParams(iconOnly?dp(compactHeader?36:42):-2,dp(46));item.leftMargin=dp(compactHeader?2:4);utilityStrip.addView(utility,item);
        }
        utilityScroll.addView(utilityStrip,new HorizontalScrollView.LayoutParams(-2,-2));
        header.addView(utilityScroll,new LinearLayout.LayoutParams(-2,-2));
        shell.addView(header,new LinearLayout.LayoutParams(-1,-2));
        // Fixed connection strip, visible on every page and while the menu is collapsed.
        LinearLayout connectionStrip=new LinearLayout(this);connectionStrip.setGravity(Gravity.CENTER_VERTICAL);
        connectionStrip.setBackgroundColor(palette.panel);connectionStrip.setPadding(dp(6),0,dp(6),0);
        connectionLamp=new View(this);setLamp(connectionLamp,GREY);
        connectionStrip.addView(connectionLamp,new LinearLayout.LayoutParams(dp(14),dp(14)));
        LinearLayout stateColumn=column();stateColumn.setPadding(dp(5),0,dp(4),0);
        status=label(getString(R.string.state_disconnected),13,GREY);status.setMaxLines(1);
        detail=label("USB OTG",10,GREY);detail.setMaxLines(1);detail.setEllipsize(android.text.TextUtils.TruncateAt.END);
        stateColumn.addView(status);stateColumn.addView(detail);
        connectionStrip.addView(stateColumn,new LinearLayout.LayoutParams(0,-2,1.15f));
        LinearLayout dtcIndicator=new LinearLayout(this);dtcIndicator.setGravity(Gravity.CENTER_VERTICAL);
        faultLamp=new View(this);setLamp(faultLamp,GREY);dtcIndicator.addView(faultLamp,new LinearLayout.LayoutParams(dp(13),dp(13)));
        TextView dtcIndicatorLabel=label("DTC",11,palette.text);dtcIndicatorLabel.setPadding(dp(3),0,dp(5),0);dtcIndicator.addView(dtcIndicatorLabel);
        dtcIndicator.setOnClickListener(v->showDesktopPage(ERRORS));connectionStrip.addView(dtcIndicator,new LinearLayout.LayoutParams(-2,-2));
        refresh=button(getString(R.string.refresh_usb));refresh.setOnClickListener(v->refreshAdapters());
        connect=button(getString(R.string.connect));palette.styleButton(connect,true);disconnect=button(getString(R.string.disconnect));
        for(Button action:new Button[]{refresh,connect,disconnect}){
            action.setTextSize(12);action.setMinWidth(0);action.setMinimumWidth(0);action.setMaxLines(2);
            action.setPadding(dp(3),0,dp(3),0);action.setMinHeight(dp(44));
            LinearLayout.LayoutParams actionLayout=new LinearLayout.LayoutParams(0,dp(44),1);
            actionLayout.leftMargin=dp(3);connectionStrip.addView(action,actionLayout);
        }
        connect.setOnClickListener(v->requestConnection(family.getSelectedItemPosition()));
        disconnect.setOnClickListener(v->stopSession(getString(R.string.stop_requested)));
        shell.addView(connectionStrip,new LinearLayout.LayoutParams(-1,-2));
        bar=new View(this);bar.setBackgroundColor(GREY);
        shell.addView(bar,new LinearLayout.LayoutParams(-1,dp(6)));
        simulationBanner=label(getString(R.string.simulation_notice),13,ORANGE);
        simulationBanner.setTypeface(null,android.graphics.Typeface.BOLD);simulationBanner.setGravity(Gravity.CENTER);
        simulationBanner.setBackgroundColor(palette.plot);simulationBanner.setPadding(dp(6),dp(3),dp(6),dp(3));
        simulationBanner.setVisibility(View.GONE);
        shell.addView(simulationBanner,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout workspace=new LinearLayout(this);
        shell.addView(workspace,new LinearLayout.LayoutParams(-1,0,1));
        navShell=column();navShell.setBackgroundColor(palette.panel);
        expandedNavWidth=Math.max(136,Math.min(190,getResources().getConfiguration().screenWidthDp/4));
        workspace.addView(navShell,new LinearLayout.LayoutParams(dp(expandedNavWidth),-1));
        addDesktopNavigation();
        View separator=new View(this);separator.setBackgroundColor(palette.track);workspace.addView(separator,new LinearLayout.LayoutParams(dp(1),-1));
        FrameLayout pageHost=new FrameLayout(this);
        workspace.addView(pageHost,new LinearLayout.LayoutParams(0,-1,1));
        createDesktopPages(pageHost);
        LinearLayout root=pageRoots[OVERVIEW];
        setContentView(shell);
        shell.requestApplyInsets();
        // The adapter and explicit ECU connection choice remain on Aperçu.
        LinearLayout connectionRow=new LinearLayout(this);
        LinearLayout portColumn=column(),familyColumn=column();
        LinearLayout.LayoutParams portLayout=new LinearLayout.LayoutParams(0,-2,1);portLayout.rightMargin=dp(8);
        connectionRow.addView(portColumn,portLayout);connectionRow.addView(familyColumn,new LinearLayout.LayoutParams(0,-2,1));
        portColumn.addView(label(getString(R.string.adapter_usb),14,WHITE),new LinearLayout.LayoutParams(-1,-2));
        adapter=new Spinner(this);portColumn.addView(adapter,new LinearLayout.LayoutParams(-1,-2));
        familyColumn.addView(label(getString(R.string.controller),14,WHITE),new LinearLayout.LayoutParams(-1,-2));
        family=new Spinner(this,Spinner.MODE_DIALOG);
        family.setPrompt(getString(R.string.controller));
        family.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,new String[]{"MEMS 1.9 — K-Line","MEMS 1.3 / 1.6 — ROSCO direct","MEMS 2J — K-Line","MEMS 3 — K-Line"}));
        family.setSelection(AppPreferences.defaultFamily(this),false);
        familyColumn.addView(family,new LinearLayout.LayoutParams(-1,-2));
        root.addView(connectionRow,new LinearLayout.LayoutParams(-1,-2));
        LinearLayout gaugeHeader=new LinearLayout(this);gaugeHeader.setGravity(Gravity.CENTER_VERTICAL);
        identity=label(getString(R.string.ecu_identity,"--"),13,WHITE);identity.setMaxLines(2);
        gaugeHeader.addView(identity,new LinearLayout.LayoutParams(0,-2,1));
        showInstruments=new CheckBox(this);showInstruments.setText(getString(R.string.instrument_toggle));showInstruments.setTextSize(12);showInstruments.setTextColor(WHITE);showInstruments.setChecked(true);
        gaugeHeader.addView(showInstruments,new LinearLayout.LayoutParams(-2,-2));margin(root,gaugeHeader,-2);
        engineInstruments=new EngineInstrumentsView(this);margin(root,engineInstruments,-2);
        Button instrumentHelp=button(getString(R.string.instrument_help));margin(root,instrumentHelp,-2);instrumentHelp.setOnClickListener(v->showHelpText(getString(R.string.instrument_help),getString(R.string.desktop_gauge_help)));
        showInstruments.setOnCheckedChangeListener((v,checked)->{overviewEnabled.set(checked);engineInstruments.setVisibility(checked?View.VISIBLE:View.GONE);});
        root=pageRoots[MEASUREMENTS];
        addValue(root,"rpm","Régime","tr/min");
        addValue(root,"coolant_c","Liquide de refroidissement","°C");
        addValue(root,"intake_c","Température d'air","°C");
        addValue(root,"oil_c","Température d’huile","°C");
        addValue(root,"ambient_c","Température ambiante","°C");
        addValue(root,"fuel_temp_c","Température carburant","°C");
        addValue(root,"map_kpa","Pression collecteur","kPa");
        addValue(root,"battery_v","Tension batterie","V");
        addValue(root,"throttle_deg","Papillon","°");
        addValue(root,"throttle_mv","Tension papillon","mV");
        addValue(root,"lambda_mv","Tension lambda (diagnostic)","mV");
        addValue(root,"lambda_feedback_percent","Correction lambda","%");
        addValue(root,"idle_steps","Moteur pas à pas","pas");
        addValue(root,"coil_us","Temps charge bobine","µs");
        addLivePlot(root);
        CheckBox expanded=new CheckBox(this);expanded.setText(getString(R.string.rosco_extra));expanded.setTextColor(WHITE);margin(root,expanded,-2);
        LinearLayout roscoDetails=column();roscoDetails.setVisibility(View.GONE);
        addValue(roscoDetails,"ignition_advance_deg","Avance allumage","°");
        addValue(roscoDetails,"ignition_adjustment_deg","Correction avance","°");
        addValue(roscoDetails,"ignition_adjustment_min_deg","Correction avance minimale","°");
        addValue(roscoDetails,"ignition_adjustment_max_deg","Correction avance maximale","°");
        addValue(roscoDetails,"injection_correction_us","Correction injection ROSCO","µs");
        addValue(roscoDetails,"air_fuel_ratio","Rapport air/carburant","");
        addValue(roscoDetails,"idle_base_steps","Position de base IAC","pas");
        addValue(roscoDetails,"idle_hot_steps","Position IAC à chaud","pas");
        addValue(roscoDetails,"idle_signed_rpm","Correction ralenti signée","tr/min");
        addValue(roscoDetails,"idle_amplitude_rpm","Amplitude correction ralenti","tr/min");
        addValue(roscoDetails,"idle_deviation_rpm","Écart ralenti","tr/min");
        addValue(roscoDetails,"idle_error_rpm","Erreur ralenti signée","tr/min");
        addValue(roscoDetails,"learn_voltage_v","Tension apprentissage","V");
        addValue(roscoDetails,"learn_count","Compteur apprentissage","");
        addValue(roscoDetails,"lambda_duty_percent","Rapport cyclique lambda","%");
        addValue(roscoDetails,"canister_duty_percent","Rapport cyclique canister","%");
        addValue(roscoDetails,"closed_loop","Boucle lambda fermée","0/1");
        addValue(roscoDetails,"lambda_fault","Défaut lambda signalé","0/1");
        addValue(roscoDetails,"throttle_closed","Papillon fermé","0/1");
        addValue(roscoDetails,"crank_signal","Signal vilebrequin","0/1");
        addValue(roscoDetails,"ignition_on","Contact établi","0/1");
        addValue(roscoDetails,"ignition_off","Contact coupé","0/1");
        addValue(roscoDetails,"pn_input","Entrée P/N électrique","0/1");
        addValue(roscoDetails,"ac_active","Climatisation active","0/1");
        addValue(roscoDetails,"pn_active","Position P/N (qualifiée)","0/1");
        addValue(roscoDetails,"fan_request","Demande ventilateur (calculateur)","0/1");
        addValue(roscoDetails,"tps_ref1","Référence papillon 1","");
        addValue(roscoDetails,"tps_ref2","Référence papillon 2","");
        addValue(roscoDetails,"tps_ref3","Référence papillon 3","");
        addValue(roscoDetails,"tps_ref4","Référence papillon 4","");
        margin(root,roscoDetails,-2);
        addMems2jDetails(root);
        mems3Panel=column();mems3Panel.setVisibility(View.GONE);margin(mems3Panel,label("Mesures complémentaires MEMS 3",17,WHITE),-2);
        mems3Vin=label("VIN : --",14,GREY);margin(mems3Panel,mems3Vin,-2);
        addValue(mems3Panel,"coil1_us","Charge bobine 1","µs");addValue(mems3Panel,"coil2_us","Charge bobine 2","µs");
        addValue(mems3Panel,"rpm_deviation_raw","Écart de régime — mot brut (signe/unité non établis)","");
        mems3WorkshopPanel=column();mems3WorkshopPanel.setVisibility(View.GONE);
        margin(mems3WorkshopPanel,label(getString(R.string.workshop_3),17,WHITE),-2);
        workshop3Selector=new Spinner(this);workshop3Selector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,Mems3Workshop.Mode.values()));margin(mems3WorkshopPanel,workshop3Selector,-2);
        Button workshop3Help=button("Aide contrôle sélectionné");margin(mems3WorkshopPanel,workshop3Help,-2);
        workshop3Help.setOnClickListener(v->{Mems3Workshop.Mode mode=(Mems3Workshop.Mode)workshop3Selector.getSelectedItem();if(mode!=null)showHelpText(mode.label,AndroidHelp.mems3(mode));});
        workshop3Start=button(getString(R.string.start_check));workshop3Start.setEnabled(false);margin(mems3WorkshopPanel,workshop3Start,-2);
        workshop3Finish=button("Cycle de pédale effectué");workshop3Finish.setVisibility(View.GONE);workshop3Finish.setEnabled(false);margin(mems3WorkshopPanel,workshop3Finish,-2);
        workshop3Stop=button(getString(R.string.control_stop));workshop3Stop.setEnabled(false);margin(mems3WorkshopPanel,workshop3Stop,-2);
        workshop3Status=label(getString(R.string.select_check),14,GREY);margin(mems3WorkshopPanel,workshop3Status,-2);
        workshop3Start.setOnClickListener(v->askMems3Workshop());
        workshop3Finish.setOnClickListener(v->{if(workshop3Finish.isEnabled()&&workshop3Confirmed!=null){workshop3Confirmed.set(true);update3Controls();}});
        workshop3Stop.setOnClickListener(v->{if(workshop3Stop.isEnabled()&&workshop3Cancel!=null){workshop3Cancel.set(true);workshop3Status.setText(getString(R.string.stop_requested));update3Controls();}});
        margin(pageRoots[WORKSHOP],mems3WorkshopPanel,-2);
        margin(root,mems3Panel,-2);
        expanded.setOnCheckedChangeListener((button,checked)->roscoDetails.setVisibility(checked?View.VISIBLE:View.GONE));
        root=pageRoots[ERRORS];
        LinearLayout faultColumns=new LinearLayout(this);faultColumns.setBaselineAligned(false);
        LinearLayout storedFaults=column();parityLiveFaults=column();
        parityColumn(faultColumns,storedFaults,1);parityColumn(faultColumns,parityLiveFaults,1);
        margin(root,faultColumns,-2);
        root=storedFaults;
        dtcTitle=label(getString(R.string.dtc_groups),20,WHITE);margin(root,dtcTitle,-2);
        for(int i=0;i<6;i++){
            LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);
            View lamp=new View(this);setLamp(lamp,GREY);dtcLamps[i]=lamp;
            LinearLayout.LayoutParams lampLayout=new LinearLayout.LayoutParams(dp(16),dp(16));lampLayout.rightMargin=dp(8);row.addView(lamp,lampLayout);
            dtc[i]=label("DTC "+i+" : --",15,GREY);row.addView(dtc[i],new LinearLayout.LayoutParams(0,-2,1));
            dtcRows[i]=row;margin(root,row,-2);
        }
        kwpFaults=label("--",15,GREY);kwpFaults.setVisibility(View.GONE);margin(root,kwpFaults,-2);
        clearRosco=button(getString(R.string.clear_mems1));clearRosco.setEnabled(false);margin(root,clearRosco,-2);
        clearStatus=label("--",14,GREY);margin(root,clearStatus,-2);
        clearRosco.setOnClickListener(v->askRoscoClear());
        clear2j=button(getString(R.string.clear_mems2j));clear2j.setEnabled(false);clear2j.setVisibility(View.GONE);margin(root,clear2j,-2);
        clear2jStatus=label("--",14,GREY);clear2jStatus.setVisibility(View.GONE);margin(root,clear2jStatus,-2);
        clear2j.setOnClickListener(v->askMems2jClear());
        clear3=button(getString(R.string.clear_mems3));clear3.setVisibility(View.GONE);clear3.setEnabled(false);margin(root,clear3,-2);
        clear3Status=label("--",14,GREY);clear3Status.setVisibility(View.GONE);margin(root,clear3Status,-2);
        clear3.setOnClickListener(v->askMems3Clear());
        root=pageRoots[SETTINGS];
        settings2jPanel=column();settings2jPanel.setVisibility(View.GONE);
        margin(settings2jPanel,label(getString(R.string.adaptations_2j),17,WHITE),-2);
        settings2jSelector=new Spinner(this);settings2jSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,Mems2jLearnedSettings.Action.values()));margin(settings2jPanel,settings2jSelector,-2);
        settings2jButton=button("Exécuter l’opération sélectionnée");settings2jButton.setEnabled(false);margin(settings2jPanel,settings2jButton,-2);
        settings2jStatus=label("--",14,GREY);margin(settings2jPanel,settings2jStatus,-2);
        settings2jButton.setOnClickListener(v->askMems2jSettings());margin(root,settings2jPanel,-2);
        workshop2jPanel=column();workshop2jPanel.setVisibility(View.GONE);margin(workshop2jPanel,label(getString(R.string.workshop_2j),17,WHITE),-2);
        workshop2jSelector=new Spinner(this);workshop2jSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,Arrays.stream(Mems2jWorkshop.Action.values()).filter(a->a!=Mems2jWorkshop.Action.CURRENT_REPORT).toArray(Mems2jWorkshop.Action[]::new)));margin(workshop2jPanel,workshop2jSelector,-2);
        workshop2jButton=button(getString(R.string.execute_selected));workshop2jButton.setEnabled(false);margin(workshop2jPanel,workshop2jButton,-2);
        workshop2jStatus=label("--",14,GREY);margin(workshop2jPanel,workshop2jStatus,-2);
        workshop2jButton.setOnClickListener(v->askMems2jWorkshop());
        workshop2jStopButton=button("Arrêter le test 2J");workshop2jStopButton.setEnabled(false);margin(workshop2jPanel,workshop2jStopButton,-2);
        workshop2jStopButton.setOnClickListener(v->{if(workshop2jCancel!=null){workshop2jCancel.set(true);workshop2jStopButton.setEnabled(false);workshop2jFinishButton.setEnabled(false);workshop2jStatus.setText("Arrêt demandé · libération en attente si nécessaire");if(workshop2jRunning!=null&&workshop2jRunning.security()&&engineSecurityStop!=null){engineSecurityStop.setEnabled(false);engineSecurityStatus.setText(getString(R.string.stop_uncertain));}}}); 
        workshop2jFinishButton=button(getString(R.string.cycle_done));workshop2jFinishButton.setEnabled(false);workshop2jFinishButton.setVisibility(View.GONE);margin(workshop2jPanel,workshop2jFinishButton,-2);
        workshop2jFinishButton.setOnClickListener(v->{if(workshop2jFinish!=null&&workshop2jFinishReady&&workshop2jWaiting&&workshop2jCancel!=null&&!workshop2jCancel.get()){
            if(workshop2jRunningRequest!=null&&workshop2jRunningRequest.action.restartLink()){
                if(!workshop2jRunningRequest.restartGate.confirm())return;workshop2jFinishReady=false;
            }else workshop2jFinish.set(true);
            workshop2jFinishButton.setEnabled(false);workshop2jStatus.setText("Confirmation reçue · traitement en cours");
        }});
        // The shared panels are attached once the destination pages exist.
        workshopPanel=column();margin(workshopPanel,label(getString(R.string.workshop_1x),20,WHITE),-2);
        stepperButton=button("Test moteur pas à pas");stepperButton.setEnabled(false);margin(workshopPanel,stepperButton,-2);
        outputSelector=new Spinner(this);
        outputActions=Arrays.stream(RoscoWorkshop.Action.values()).filter(action->action!=RoscoWorkshop.Action.STEPPER&&action!=RoscoWorkshop.Action.RELEASE_ALL).toArray(RoscoWorkshop.Action[]::new);
        outputSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,outputActions));margin(workshopPanel,outputSelector,-2);
        Button commandHelp=button("Aide commande sélectionnée");margin(workshopPanel,commandHelp,-2);
        commandHelp.setOnClickListener(v->{RoscoWorkshop.Action action=(RoscoWorkshop.Action)outputSelector.getSelectedItem();if(action!=null)showHelpText(action.label,AndroidHelp.action(action));});
        outputButton=button("Exécuter la commande sélectionnée");outputButton.setEnabled(false);margin(workshopPanel,outputButton,-2);
        outputButton.setOnClickListener(v->{int i=outputSelector.getSelectedItemPosition();if(i>=0&&i<outputActions.length)askWorkshop(outputActions[i]);});
        outputSelector.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){if(releaseAllButton!=null)updateRoscoActions();}
            @Override public void onNothingSelected(AdapterView<?> parent){if(releaseAllButton!=null)updateRoscoActions();}
        });
        workshopStopButton=button(getString(R.string.workshop_stop));workshopStopButton.setEnabled(false);margin(workshopPanel,workshopStopButton,-2);
        releaseAllButton=button("Désactiver tous les actionneurs");releaseAllButton.setEnabled(false);margin(workshopPanel,releaseAllButton,-2);
        releaseAllButton.setOnClickListener(v->askWorkshop(RoscoWorkshop.Action.RELEASE_ALL));
        workshopStatus=label(getString(R.string.engine_stopped_required),14,GREY);margin(workshopPanel,workshopStatus,-2);
        addMode4LivePanel(workshopPanel);
        stepperButton.setOnClickListener(v->askWorkshop(RoscoWorkshop.Action.STEPPER));
        workshopStopButton.setOnClickListener(v->{if(workshopCancel!=null){workshopCancel.set(true);workshopStopButton.setEnabled(false);workshopStatus.setText("Arrêt demandé · fin sécurisée de la commande en attente");}});
        roscoSensorPanel=column();
        margin(roscoSensorPanel,label(getString(R.string.sensor_read_only),17,WHITE),-2);
        sensorSelector=new Spinner(this);sensorSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,RoscoSensorObservation.Mode.values()));margin(roscoSensorPanel,sensorSelector,-2);
        Button sensorHelp=button("Aide observation sélectionnée");margin(roscoSensorPanel,sensorHelp,-2);
        sensorHelp.setOnClickListener(v->{RoscoSensorObservation.Mode mode=(RoscoSensorObservation.Mode)sensorSelector.getSelectedItem();if(mode!=null)showHelpText(mode.label,AndroidHelp.observation(mode));});
        sensorStart=button("Démarrer l’observation");sensorStart.setEnabled(false);margin(roscoSensorPanel,sensorStart,-2);
        sensorAdvance=button("Démarrer la mesure transitoire MAP");sensorAdvance.setEnabled(false);sensorAdvance.setVisibility(View.GONE);margin(roscoSensorPanel,sensorAdvance,-2);
        sensorFinish=button("Cycle ou tentative effectué(e)");sensorFinish.setEnabled(false);margin(roscoSensorPanel,sensorFinish,-2);
        sensorCancel=button("Annuler l’observation");sensorCancel.setEnabled(false);margin(roscoSensorPanel,sensorCancel,-2);
        sensorStatus=label(getString(R.string.select_test),14,GREY);margin(roscoSensorPanel,sensorStatus,-2);
        sensorSelector.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){updateRoscoActions();}
            @Override public void onNothingSelected(AdapterView<?> parent){updateRoscoActions();}
        });
        sensorStart.setOnClickListener(v->askSensor());
        sensorAdvance.setOnClickListener(v->{if(sensorObservation!=null&&sensorAdvance.isEnabled()){sensorObservation.advance(Wire.now());refreshSensor();}});
        sensorFinish.setOnClickListener(v->finishSensor());
        sensorCancel.setOnClickListener(v->{if(sensorObservation!=null){sensorObservation.interrupt("annulation opérateur");refreshSensor();}});
        roscoCyclePanel=column();
        margin(roscoCyclePanel,label("Cycle de contact DDBC4702",17,WHITE),-2);
        cycleStart=button("Démarrer le cycle de contact");cycleStart.setEnabled(false);margin(roscoCyclePanel,cycleStart,-2);
        cycleNext=button("Confirmer l’extinction physique");cycleNext.setEnabled(false);margin(roscoCyclePanel,cycleNext,-2);
        cycleCancel=button("Annuler le cycle");cycleCancel.setEnabled(false);margin(roscoCyclePanel,cycleCancel,-2);
        cycleStatus=label(contactCycle.status(),14,GREY);margin(roscoCyclePanel,cycleStatus,-2);
        cycleStart.setOnClickListener(v->askContactCycle());
        cycleNext.setOnClickListener(v->advanceContactCycle());
        cycleCancel.setOnClickListener(v->{contactCycle.cancel("Annulation opérateur");refreshContactCycle();updateRoscoActions();});
        margin(pageRoots[CONNECTION_TESTS],roscoCyclePanel,-2);
        roscoDiagnosticPanel=column();
        guidedRoscoButton=button("Diagnostic guidé — DDBC2906");guidedRoscoButton.setEnabled(false);margin(roscoDiagnosticPanel,guidedRoscoButton,-2);guidedRoscoButton.setOnClickListener(v->askRoscoGuided());
        referenceButton=button("Références véhicule — DDBC3902");referenceButton.setEnabled(false);margin(roscoDiagnosticPanel,referenceButton,-2);referenceButton.setOnClickListener(v->askRoscoReferences());
        margin(pageRoots[DIAGNOSTIC],roscoDiagnosticPanel,-2);
        currentButton=button("Courant des actionneurs (pince externe)");currentButton.setEnabled(false);margin(roscoSensorPanel,currentButton,-2);
        currentStatus=label("DDBC6901 — mesures relevées manuellement",14,GREY);margin(roscoSensorPanel,currentStatus,-2);
        currentButton.setOnClickListener(v->askCurrentOutput());
        margin(pageRoots[WORKSHOP],roscoSensorPanel,-2);
        root=pageRoots[DATA];
        parityRawTable=column();margin(root,parityRawTable,-2);
        margin(root,label(getString(R.string.diag_frames),17,WHITE),-2);
        raw=label("--",12,GREY);raw.setTypeface(android.graphics.Typeface.MONOSPACE);margin(root,raw,-2);
        LinearLayout other5as=buildOtherEcuColumns(pageRoots[OTHER_ECUS]);
        root=pageRoots[ANALYSIS];
        margin(root,label(getString(R.string.sessions_heading),21,WHITE),-2);
        analyzeSession=button(getString(R.string.analyze_session));margin(root,analyzeSession,-2);
        analysisStatus=label(getString(R.string.sessions_offline),14,GREY);margin(root,analysisStatus,-2);
        analyzeSession.setOnClickListener(v->chooseAnalysisSession());
        reportSession=button(getString(R.string.report_session));margin(root,reportSession,-2);reportSession.setOnClickListener(v->chooseReportSession());
        communicationSession=button(getString(R.string.comm_view));margin(root,communicationSession,-2);communicationSession.setOnClickListener(v->chooseCommunication());
        importMeasurements=button(getString(R.string.windows_import));margin(root,importMeasurements,-2);importMeasurements.setOnClickListener(v->startMeasurementImport());
        root=other5as;
        reference5asChoose=button(getString(R.string.ref_5as_choose));margin(root,reference5asChoose,-2);reference5asChoose.setOnClickListener(v->choose5asReference());
        reference5asStatus=label(getString(R.string.ref_5as_none),14,GREY);margin(root,reference5asStatus,-2);
        reference5asClear=button(getString(R.string.ref_5as_remove));margin(root,reference5asClear,-2);reference5asClear.setOnClickListener(v->{reference5as=null;reference5asName=null;reference5asUri=null;reference5asStatus.setText(getString(R.string.ref_5as_none));controls(active||pending!=null);});
        add5asDocumentControls(root);
        root=pageRoots[ANALYSIS];
        exportSession=button(getString(R.string.export_session));margin(root,exportSession,-2);
        exportStatus=label(getString(R.string.sessions_csv),14,GREY);margin(root,exportStatus,-2);
        exportSession.setOnClickListener(v->chooseSession());
        addDesktopPageLink(pageRoots[ANALYSIS],OVERVIEW,R.string.return_connection);
        addDesktopProjections();
        // Windows cable diagnostic parity: enumeration, 15 s monitoring,
        // and explicit serial open/configure/close. Never transmit ECU data.
        root=pageRoots[USB_CABLE];
        margin(root,label(getString(R.string.cable_scope),14,WHITE),-2);
        refreshCable=button(getString(R.string.refresh_usb));margin(root,refreshCable,-2);refreshCable.setOnClickListener(v->{if(cableMonitoring)finishCableMonitor(getString(R.string.cable_cancelled));refreshAdapters();});
        usbTestStatus=label(getString(R.string.usb_no_adapter),14,GREY);margin(root,usbTestStatus,-2);
        cableMonitorButton=button(getString(R.string.cable_monitor));margin(root,cableMonitorButton,-2);cableMonitorButton.setOnClickListener(v->startCableMonitor());
        cableOpenButton=button(getString(R.string.cable_open));margin(root,cableOpenButton,-2);cableOpenButton.setOnClickListener(v->requestCableTest());
        cableResult=label("--",14,GREY);margin(root,cableResult,-2);
        addDesktopPageLink(root,OVERVIEW,R.string.return_connection);
        addDesktopPageLink(pageRoots[CONNECTION_TESTS],OVERVIEW,R.string.return_connection);
        margin(pageRoots[IA],label(getString(R.string.desktop_page_unported),15,ORANGE),-2);
        margin(pageRoots[DATABASE],label(getString(R.string.desktop_page_unported),15,ORANGE),-2);
        buildCommandHosts();
        buildParityPages();
        // Selecting an offline ECU changes only the presentation, never a request.
        family.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){
                if(!active&&pending==null&&!simulationActive)displayEngineFamily(position);
            }
            @Override public void onNothingSelected(AdapterView<?> parent){}
        });
        displayEngineFamily(family.getSelectedItemPosition());
        showDesktopPage(OVERVIEW);
        controls(false);
    }
    private void createDesktopPages(FrameLayout host){
        for(int i=0;i<DESKTOP_TITLES.length;i++){
            ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(palette.background);
            LinearLayout page=column();page.setPadding(dp(12),dp(6),dp(12),dp(10));
            TextView heading=label(getString(DESKTOP_TITLES[i]),18,palette.heading);
            heading.setTypeface(null,android.graphics.Typeface.BOLD);
            LinearLayout.LayoutParams headingLayout=new LinearLayout.LayoutParams(-1,-2);headingLayout.bottomMargin=dp(4);
            page.addView(heading,headingLayout);scroll.addView(page);
            desktopPages[i]=scroll;pageRoots[i]=page;scroll.setVisibility(View.GONE);
            host.addView(scroll,new FrameLayout.LayoutParams(-1,-1));
        }
    }
    private LinearLayout newNavRow(int iconRank,String title,Runnable onClick){
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setOrientation(LinearLayout.HORIZONTAL);
        row.setPadding(dp(6),0,dp(6),0);row.setMinimumHeight(dp(44));row.setClickable(true);row.setFocusable(true);
        row.setContentDescription(title);row.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
        ImageView icon=new ImageView(this);icon.setImageDrawable(new DesktopNavIcon(iconRank,0xffff8a1c,dp(24)));
        icon.setScaleType(ImageView.ScaleType.FIT_CENTER);icon.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        row.addView(icon,new LinearLayout.LayoutParams(dp(24),dp(24)));
        TextView text=label(title,13,palette.text);text.setMaxLines(2);text.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_NO);
        LinearLayout.LayoutParams textLayout=new LinearLayout.LayoutParams(0,-2,1);textLayout.leftMargin=dp(7);
        row.addView(text,textLayout);row.setOnClickListener(v->onClick.run());
        return row;
    }
    private void addDesktopNavigation(){
        navToggle=newNavRow(DesktopNavIcon.COLLAPSE,getString(R.string.desktop_nav_collapse),()->{
            navCollapsed=!navCollapsed;updateNavigationAppearance();
        });
        navToggleIcon=(ImageView)navToggle.getChildAt(0);navToggleLabel=(TextView)navToggle.getChildAt(1);
        LinearLayout.LayoutParams toggleLayout=new LinearLayout.LayoutParams(-1,dp(44));toggleLayout.setMargins(dp(4),dp(4),dp(4),dp(2));
        navShell.addView(navToggle,toggleLayout);
        navScroll=new ScrollView(this);navScroll.setFillViewport(true);navScroll.setVerticalScrollBarEnabled(false);
        LinearLayout navigation=column();navigation.setPadding(dp(4),0,dp(4),dp(4));navScroll.addView(navigation);
        navShell.addView(navScroll,new LinearLayout.LayoutParams(-1,0,1));
        for(int i=0;i<DESKTOP_TITLES.length;i++){
            // Hide IA MEMS and Database until ported; keep all Windows ranks stable.
            if(i==IA||i==DATABASE)continue;
            final int rank=i;LinearLayout row=newNavRow(i,getString(DESKTOP_TITLES[i]),()->showDesktopPage(rank));
            navRows[i]=row;navLabels[i]=(TextView)row.getChildAt(1);
            LinearLayout.LayoutParams item=new LinearLayout.LayoutParams(-1,dp(46));item.bottomMargin=dp(2);navigation.addView(row,item);
        }
        updateNavigationAppearance();
    }
    private android.graphics.drawable.GradientDrawable navBackground(boolean selected){
        android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();
        bg.setColor(selected?palette.plot:palette.panel);bg.setStroke(dp(1),selected?palette.accent:palette.track);bg.setCornerRadius(dp(5));return bg;
    }
    private void updateNavigationAppearance(){
        if(navShell==null)return;
        android.view.ViewGroup.LayoutParams lp=navShell.getLayoutParams();lp.width=dp(navCollapsed?48:expandedNavWidth);navShell.setLayoutParams(lp);
        navToggleLabel.setText(getString(navCollapsed?R.string.desktop_nav_expand:R.string.desktop_nav_collapse));
        navToggle.setContentDescription(navToggleLabel.getText());
        navToggleIcon.setImageDrawable(new DesktopNavIcon(navCollapsed?DesktopNavIcon.EXPAND:DesktopNavIcon.COLLAPSE,0xffff8a1c,dp(24)));
        navToggleLabel.setVisibility(navCollapsed?View.GONE:View.VISIBLE);
        navToggle.setGravity(navCollapsed?Gravity.CENTER:Gravity.CENTER_VERTICAL);navToggle.setBackground(navBackground(false));
        for(int i=0;i<navRows.length;i++){
            if(navRows[i]==null)continue;
            navLabels[i].setVisibility(navCollapsed?View.GONE:View.VISIBLE);
            navRows[i].setGravity(navCollapsed?Gravity.CENTER:Gravity.CENTER_VERTICAL);
            navRows[i].setSelected(i==currentPage);navRows[i].setBackground(navBackground(i==currentPage));
        }
    }
    private void addDesktopPageLink(LinearLayout page,int destination,int title){
        Button b=button(getString(title));b.setOnClickListener(v->showDesktopPage(destination));margin(page,b,-2);
    }
    private void buildCommandHosts(){
        // A single instance of each command panel, moved only between relevant
        // pages, preserves selection, confirmation and stop controls. No command
        // lists or eligibility checks are duplicated or changed.
        for(int rank:new int[]{ACTUATORS,DIAGNOSTIC,WORKSHOP,INTERACTIVE,CONNECTION_TESTS}){
            LinearLayout host=column();commandHosts[rank]=host;margin(pageRoots[rank],host,-2);
        }
        moveCommandPanel(workshopPanel,commandHosts[WORKSHOP]);
        moveCommandPanel(workshop2jPanel,commandHosts[WORKSHOP]);
    }
    private void moveCommandPanel(View panel,LinearLayout host){
        if(panel==null||host==null||panel.getParent()==host)return;
        if(panel.getParent() instanceof android.view.ViewGroup)((android.view.ViewGroup)panel.getParent()).removeView(panel);
        margin(host,panel,-2);
    }
    private void showDesktopPage(int rank){
        // A saved selection from an earlier build must not reopen a hidden page.
        if(rank==IA||rank==DATABASE)rank=OVERVIEW;
        if(rank<0||rank>=desktopPages.length||desktopPages[rank]==null)return;
        currentPage=rank;acquiredPage.set(rank);overviewSelected.set(rank==OVERVIEW);
        if(commandHosts[rank]!=null){
            moveCommandPanel(workshopPanel,commandHosts[rank]);
            moveCommandPanel(workshop2jPanel,commandHosts[rank]);
        }
        for(int i=0;i<desktopPages.length;i++)desktopPages[i].setVisibility(i==rank?View.VISIBLE:View.GONE);
        updateNavigationAppearance();
        refreshParityReadouts();
    }

    // Windows-style read-only projections and grouped entry points. All commands
    // are still dispatched by the existing confirmation and serial-owner paths.
    private void parityColumn(LinearLayout row,View child,float weight){
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,weight);
        lp.rightMargin=dp(5);row.addView(child,lp);
    }
    private void parityInsert(int page,View view){
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-1,-2);lp.bottomMargin=dp(6);
        pageRoots[page].addView(view,1,lp);
    }
    private Button parityButton(String caption){
        Button b=button(caption);b.setTextSize(12);b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(dp(44));b.setPadding(dp(4),dp(3),dp(4),dp(3));return b;
    }
    private void parityHeading(LinearLayout parent,int title){margin(parent,label(getString(title),15,ORANGE),-2);}
    private void buildParityPages(){
        parityActuators=column();parityInsert(ACTUATORS,parityActuators);
        parityWorkshop=column();parityInsert(WORKSHOP,parityWorkshop);
        // Keep the original ECU-specific selectors, RAM group controls and live plot
        // inside a disclosure; the main measurement page is the compact table.
        LinearLayout original=column();LinearLayout measurements=pageRoots[MEASUREMENTS];
        while(measurements.getChildCount()>1){View child=measurements.getChildAt(1);android.view.ViewGroup.LayoutParams lp=child.getLayoutParams();measurements.removeViewAt(1);original.addView(child,lp);}
        parityMeasureTables=column();margin(measurements,parityMeasureTables,-2);
        CheckBox details=new CheckBox(this);details.setText(R.string.parity_measure_details);details.setTextColor(WHITE);margin(measurements,details,-2);
        original.setVisibility(View.GONE);margin(measurements,original,-2);
        details.setOnCheckedChangeListener((v,checked)->original.setVisibility(checked?View.VISIBLE:View.GONE));
        parityHeading(parityLiveFaults,R.string.parity_live_signals);
        float[] faultWidths={1.7f,1};
        otherTableRow(parityLiveFaults,new String[]{getString(R.string.other_parameter),getString(R.string.other_state)},faultWidths,true);
        for(String key:new String[]{"lambda_fault","closed_loop","throttle_closed","crank_signal","fan_request","ac_active"})
            parityLiveFaultCells.put(key,otherTableRow(parityLiveFaults,new String[]{measurementTitles.getOrDefault(key,key),"--"},faultWidths,false)[1]);
        margin(parityLiveFaults,label(getString(R.string.parity_live_notice),12,GREY),-2);
        LinearLayout diagnostic=column();parityInsert(DIAGNOSTIC,diagnostic);
        parityHeading(diagnostic,R.string.parity_received_check);
        parityDiagStatus=label("--",14,WHITE);margin(diagnostic,parityDiagStatus,-2);
        parityDiagFault=label("--",14,WHITE);margin(diagnostic,parityDiagFault,-2);
        LinearLayout table=column();float[] weights={1.5f,1f,1f,1.8f};
        otherTableRow(table,new String[]{getString(R.string.other_parameter),getString(R.string.other_value),getString(R.string.other_state),getString(R.string.other_description)},weights,true);
        for(String key:new String[]{"rpm","battery_v","coolant_c","map_kpa","throttle_deg","lambda_mv","idle_steps"}){
            TextView[] cells=otherTableRow(table,new String[]{measurementTitles.getOrDefault(key,key),"--","--","--"},weights,false);
            parityDiagnosticCells.put(key,cells);
        }
        margin(diagnostic,table,-2);
        parityReportButton=parityButton(getString(R.string.report_session));margin(diagnostic,parityReportButton,-2);
        parityReportButton.setOnClickListener(v->{if(analysisAvailable()){showDesktopPage(ANALYSIS);chooseReportSession();}});
        margin(diagnostic,label(getString(R.string.parity_report_notice),12,GREY),-2);
        parityUsbTable=column();parityInsert(USB_CABLE,parityUsbTable);
        LinearLayout cableActions=new LinearLayout(this);cableActions.setBaselineAligned(false);
        for(Button b:new Button[]{refreshCable,cableMonitorButton,cableOpenButton}){
            ((android.view.ViewGroup)b.getParent()).removeView(b);b.setTextSize(12);b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(dp(44));parityColumn(cableActions,b,1);
        }
        pageRoots[USB_CABLE].addView(cableActions,2,new LinearLayout.LayoutParams(-1,-2));
        // Analysis actions remain the same; expose them in a two-row toolbar.
        LinearLayout analysisActions=column();LinearLayout row=null;int n=0;
        for(Button b:new Button[]{analyzeSession,reportSession,communicationSession,importMeasurements,exportSession}){
            ((android.view.ViewGroup)b.getParent()).removeView(b);b.setTextSize(12);b.setMinWidth(0);b.setMinimumWidth(0);b.setMinHeight(dp(44));
            if(n++%3==0){row=new LinearLayout(this);row.setBaselineAligned(false);margin(analysisActions,row,-2);}
            parityColumn(row,b,1);
        }
        // Keep the session heading and result above the toolbar, including
        // small landscape screens (API 24): users see the outcome immediately.
        LinearLayout analysisPage=pageRoots[ANALYSIS];
        LinearLayout.LayoutParams analysisToolbarLayout=new LinearLayout.LayoutParams(-1,-2);
        analysisToolbarLayout.bottomMargin=dp(6);
        analysisPage.addView(analysisActions,analysisPage.indexOfChild(analysisStatus)+1,analysisToolbarLayout);
        parityConnection=column();parityInsert(CONNECTION_TESTS,parityConnection);
        parityBuilt=true;
        for(TextView result:new TextView[]{workshopStatus,workshop2jStatus,workshop3Status})result.addTextChangedListener(new android.text.TextWatcher(){
            @Override public void beforeTextChanged(CharSequence value,int start,int count,int after){}
            @Override public void onTextChanged(CharSequence value,int start,int before,int count){refreshParityCommandResults();}
            @Override public void afterTextChanged(android.text.Editable value){}
        });
    }
    private void addParityCommandStatus(LinearLayout panel){
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);
        TextView result=label("--",13,WHITE);parityCommandResults.add(result);parityColumn(row,result,2);
        Button stopAction=parityButton(getString(R.string.workshop_stop));Button finishAction=parityButton(getString(R.string.cycle_done));
        parityStopControls.put(stopAction,false);parityStopControls.put(finishAction,true);
        parityColumn(row,stopAction,1);parityColumn(row,finishAction,1);
        stopAction.setOnClickListener(v->{Button original=parityCommandControl(false);if(original!=null&&original.isEnabled())original.performClick();refreshParityActions();});
        finishAction.setOnClickListener(v->{Button original=parityCommandControl(true);if(original!=null&&original.isEnabled()&&original.getVisibility()==View.VISIBLE)original.performClick();refreshParityActions();});
        margin(panel,row,-2);
    }
    private Button parityCommandControl(boolean finish){
        if(parityFamily==2)return finish?workshop2jFinishButton:workshop2jStopButton;
        if(parityFamily==3)return finish?workshop3Finish:workshop3Stop;
        return finish?null:workshopStopButton;
    }
    private void refreshParityCommandResults(){
        if(!parityBuilt)return;
        TextView source=parityFamily==2?workshop2jStatus:parityFamily==3?workshop3Status:workshopStatus;
        for(TextView result:parityCommandResults)result.setText(source==null?"--":source.getText());
    }
    private int parityCategory(Object command){
        if(command instanceof RoscoWorkshop.Action){
            RoscoWorkshop.Action a=(RoscoWorkshop.Action)command;
            if(a==RoscoWorkshop.Action.STEPPER||a.manualIac())return 1;
            if(a.instrument()||a.lamp())return 2;
            if(a.pulse())return 3;
            if(a.restartEcu()||a.mode4Bench()||a.mode4Live()||a.mode4Rapid())return 5;
            if(a.hotMaintenance()||a.adjustment()||a.singleCorrection()||a.trimExercise()||a.temperatureRecurrence()||a.legacySignal())return 6;
            return 0;
        }
        if(command instanceof Mems2jWorkshop.Action){
            Mems2jWorkshop.Action a=(Mems2jWorkshop.Action)command;
            if(a.instrument())return 2;
            if(a.iacMove()||a==Mems2jWorkshop.Action.IAC_OBSERVE||a.idleActive()||a==Mems2jWorkshop.Action.STEPPER_CIRCUIT)return 1;
            if(a.pulse()||a.pulseSequence()||a==Mems2jWorkshop.Action.COIL_RESULT)return 3;
            if(a.restartLink())return 5;
            if(a.timed()||a.valveSequence()||a==Mems2jWorkshop.Action.RELEASE)return 0;
            if(a.readOnly()||a==Mems2jWorkshop.Action.ROM_TEST)return 4;
            return 6;
        }
        return 4;
    }
    private final int[] parityCategoryTitles={R.string.parity_outputs,R.string.parity_iac,R.string.parity_instruments,R.string.parity_ignition,R.string.parity_sensors,R.string.parity_link,R.string.parity_other};
    private ArrayList<Object> parityCommands(int selected){
        ArrayList<Object> commands=new ArrayList<>();
        if(selected<=1){for(RoscoWorkshop.Action a:RoscoWorkshop.Action.values())if(a.supportedBy(selected==0))commands.add(a);}
        else if(selected==2){for(Mems2jWorkshop.Action a:Mems2jWorkshop.Action.values())if(a!=Mems2jWorkshop.Action.CURRENT_REPORT)commands.add(a);}
        else Collections.addAll(commands,Mems3Workshop.Mode.values());
        return commands;
    }
    private void parityAddButtons(LinearLayout parent,List<Object> commands,int columns){
        LinearLayout row=null;int n=0;
        for(Object command:commands){
            if(n++%columns==0){row=new LinearLayout(this);row.setBaselineAligned(false);margin(parent,row,-2);}
            Button b=parityButton(command.toString());b.setEnabled(false);parityActionButtons.put(b,command);
            b.setOnClickListener(v->runParityAction(command));parityColumn(row,b,1);
        }
    }
    private void forgetParityButtons(LinearLayout container){
        parityActionButtons.entrySet().removeIf(entry->{
            android.view.ViewParent p=entry.getKey().getParent();while(p instanceof View){if(p==container)return true;p=p.getParent();}return false;
        });
    }
    private void rebuildParityFamily(int selected){
        parityFamily=selected;parityLastRaw="";parityGroup=selected==3?4:0;parityActionButtons.clear();parityStopControls.clear();parityCommandResults.clear();
        parityActuators.removeAllViews();parityWorkshop.removeAllViews();
        ArrayList<Object> actions=parityCommands(selected);
        if(selected<3){
            addParityCommandStatus(parityActuators);
            LinearLayout halves=new LinearLayout(this);halves.setBaselineAligned(false);
            LinearLayout outputs=column(),instruments=column();parityColumn(halves,outputs,1);parityColumn(halves,instruments,1);
            parityHeading(outputs,R.string.parity_outputs);
            ArrayList<Object> left=new ArrayList<>(),right=new ArrayList<>();
            for(Object action:actions){
                int group=parityCategory(action);
                if(group==0||group==3)left.add(action);
                else if(group==1||group==2)right.add(action);
            }
            parityAddButtons(outputs,left,2);parityHeading(instruments,R.string.parity_iac_instruments);parityAddButtons(instruments,right,2);
            margin(parityActuators,halves,-2);
        }
        // Group buttons above the selected group; every original command remains
        // reachable through its original selector as well.
        addParityCommandStatus(parityWorkshop);
        LinearLayout groupRows=column();margin(parityWorkshop,groupRows,-2);
        final ArrayList<Button> tabs=new ArrayList<>();
        LinearLayout row=null;int n=0;
        parityWorkshopList=column();
        for(int category=0;category<parityCategoryTitles.length;category++){
            final int group=category;
            boolean found=false;for(Object action:actions)if(parityCategory(action)==group){found=true;break;}
            if(!found)continue;
            if(n++%4==0){row=new LinearLayout(this);row.setBaselineAligned(false);margin(groupRows,row,-2);}
            Button tab=parityButton(getString(parityCategoryTitles[group]));tab.setTag(group);tabs.add(tab);parityColumn(row,tab,1);
            tab.setOnClickListener(v->{parityGroup=group;for(Button other:tabs)palette.styleButton(other,((Integer)other.getTag())==parityGroup);showParityGroup(actions);});
        }
        margin(parityWorkshop,parityWorkshopList,-2);
        for(Button tab:tabs)palette.styleButton(tab,((Integer)tab.getTag())==parityGroup);
        showParityGroup(actions);
        rebuildParityMeasurements();
        rebuildParityConnection();
        refreshParityReadouts();refreshParityActions();
    }
    private void showParityGroup(List<Object> actions){
        forgetParityButtons(parityWorkshopList);parityWorkshopList.removeAllViews();
        ArrayList<Object> visible=new ArrayList<>();for(Object action:actions)if(parityCategory(action)==parityGroup)visible.add(action);
        parityHeading(parityWorkshopList,parityCategoryTitles[parityGroup]);parityAddButtons(parityWorkshopList,visible,3);refreshParityActions();
    }
    private boolean parityActionReady(Object command){
        if(simulationActive||!active||stop==null||stop.get())return false;
        if(command instanceof RoscoWorkshop.Action){
            RoscoWorkshop.Action a=(RoscoWorkshop.Action)command;
            if(activeFamily<0||activeFamily>1||!a.supportedBy(activeFamily==0))return false;
            if(a==RoscoWorkshop.Action.STEPPER)return stepperButton.isEnabled();
            if(a==RoscoWorkshop.Action.RELEASE_ALL)return releaseAllButton.isEnabled();
            if(a.legacySignal())return engineSecurityButton!=null&&engineSecurityButton.isEnabled();
            boolean free=!clearWaiting&&!workshopWaiting&&!(sensorObservation!=null&&sensorObservation.active())&&!contactCycle.active();
            boolean ready=a==RoscoWorkshop.Action.MODE4_RAPID_2?roscoSampleReady&&rapidPhase1Ready:(a.hotReadOnly()||a.mode4Live()||a==RoscoWorkshop.Action.MODE4_RAPID_1)?roscoSampleReady:a.hotMaintenance()?workshopHotReady:a.manualIac()?workshopReady:workshopStationary;
            return free&&ready;
        }
        if(command instanceof Mems2jWorkshop.Action)return activeFamily==2&&workshop2jButton.isEnabled();
        return activeFamily==3&&workshop3Start.isEnabled();
    }
    private void runParityAction(Object command){
        if(!parityActionReady(command))return;
        if(command instanceof RoscoWorkshop.Action){
            RoscoWorkshop.Action a=(RoscoWorkshop.Action)command;
            if(a!=RoscoWorkshop.Action.STEPPER&&a!=RoscoWorkshop.Action.RELEASE_ALL){
                for(int i=0;i<outputActions.length;i++)if(outputActions[i]==a){outputSelector.setSelection(i,false);break;}
                updateRoscoActions();
            }
            if(parityActionReady(a))askWorkshop(a);
        }else if(command instanceof Mems2jWorkshop.Action){
            Mems2jWorkshop.Action a=(Mems2jWorkshop.Action)command;
            for(int i=0;i<workshop2jSelector.getCount();i++)if(workshop2jSelector.getItemAtPosition(i)==a){workshop2jSelector.setSelection(i,false);break;}
            askMems2jWorkshop(a);
        }else if(command instanceof Mems3Workshop.Mode){
            workshop3Selector.setSelection(((Mems3Workshop.Mode)command).ordinal(),false);askMems3Workshop();
        }
    }
    private void refreshParityActions(){
        if(!parityBuilt)return;
        for(Map.Entry<Button,Object> e:parityActionButtons.entrySet())e.getKey().setEnabled(parityActionReady(e.getValue()));
        for(Map.Entry<Button,Boolean> e:parityStopControls.entrySet()){
            Button original=parityCommandControl(e.getValue());boolean visible=original!=null&&original.getVisibility()==View.VISIBLE;
            e.getKey().setVisibility(!e.getValue()||visible?View.VISIBLE:View.GONE);
            e.getKey().setEnabled(visible&&original.isEnabled()&&!simulationActive);
            if(e.getValue()&&visible)e.getKey().setText(original.getText());
        }
        refreshParityCommandResults();
        for(Button b:parityUsbChoices)b.setEnabled(adapter.isEnabled()&&!cableBusy());
        if(parityReportButton!=null)parityReportButton.setEnabled(reportSession.isEnabled());
        if(parityConnectionStart!=null){
            parityConnectionStart.setEnabled(connect.isEnabled()&&!simulationActive&&!contactCycle.active());
            parityConnectionStop.setEnabled(activeFamily==parityTestFamily&&disconnect.isEnabled()&&!simulationActive);
        }
    }
    private void rebuildParityMeasurements(){
        parityMeasureTables.removeAllViews();parityMeasurementCells.clear();
        // Keep each displayed key exactly once. The existing controls and all
        // ECU-specific acquired groups are still available in the details panel.
        LinkedHashMap<String,TextView> keys=new LinkedHashMap<>(live);
        if(parityFamily==2)keys.putAll(live2j);
        if(parityFamily!=3){keys.remove("coil1_us");keys.remove("coil2_us");keys.remove("rpm_deviation_raw");}
        int columns=getResources().getConfiguration().screenWidthDp>=900?3:2;
        LinearLayout lists=new LinearLayout(this);lists.setBaselineAligned(false);
        LinearLayout[] tables=new LinearLayout[columns];float[] widths={1.9f,.85f,1.2f};
        for(int i=0;i<columns;i++){
            tables[i]=column();parityColumn(lists,tables[i],1);
            otherTableRow(tables[i],new String[]{getString(R.string.other_parameter),getString(R.string.parity_raw),getString(R.string.other_value)},widths,true);
        }
        int per=(keys.size()+columns-1)/columns,i=0;
        for(String key:keys.keySet()){
            TextView[] cells=otherTableRow(tables[Math.min(columns-1,i++/Math.max(1,per))],new String[]{measurementTitles.getOrDefault(key,key),"--","--"},widths,false);
            parityMeasurementCells.put(key,cells);
            TextView name=cells[0];name.setOnClickListener(v->showHelpText(measurementTitles.getOrDefault(key,key),getString(R.string.parity_measure_help,measurementUnits.getOrDefault(key,""))+"\n"+key));
            name.setContentDescription(name.getText()+" · ?");
        }
        margin(parityMeasureTables,lists,-2);
        margin(parityMeasureTables,label(getString(R.string.parity_measure_notice),12,GREY),-2);
    }
    private String parityRawKey(String key){
        if(parityFamily>1)return key.endsWith("_raw")?key:null;
        switch(key){
            case "battery_v":return "battery_raw";
            case "coolant_c":return "coolant_raw";
            case "intake_c":return "intake_raw";
            case "ambient_c":return "ambient_raw";
            case "fuel_temp_c":return "fuel_temp_raw";
            case "crank_signal":return "crank_signal_raw";
            case "fan_request":return "fan_request_raw";
            default:return key.endsWith("_raw")?key:null;
        }
    }
    private TextView paritySource(String key){
        TextView v=parityFamily==2?live2j.get(key):null;return v==null?live.get(key):v;
    }
    private String parityValue(String key){
        if(activeFamily>=4)return "--";TextView v=paritySource(key);return v==null?"--":v.getText().toString();
    }
    private void rebuildParityConnection(){
        forgetParityButtons(parityConnection);parityConnection.removeAllViews();
        if(parityFamily==0||parityFamily==2)parityTestFamily=parityFamily;
        LinearLayout tabs=new LinearLayout(this);
        for(int f:new int[]{0,2}){
            Button tab=parityButton(f==0?"MEMS 1.9":"MEMS 2J");palette.styleButton(tab,f==parityTestFamily);
            tab.setOnClickListener(v->{parityTestFamily=f;renderParityConnection();});parityColumn(tabs,tab,1);
        }
        // Keep selected tab independent from the default ECU until the user
        // explicitly starts a normal connection through the existing controls.
        margin(parityConnection,tabs,-2);renderParityConnection();
    }
    private void renderParityConnection(){
        while(parityConnection.getChildCount()>1){
            View child=parityConnection.getChildAt(1);
            if(child instanceof LinearLayout)forgetParityButtons((LinearLayout)child);
            parityConnection.removeViewAt(1);
        }
        LinearLayout tabs=(LinearLayout)parityConnection.getChildAt(0);
        palette.styleButton((Button)tabs.getChildAt(0),parityTestFamily==0);palette.styleButton((Button)tabs.getChildAt(1),parityTestFamily==2);
        LinearLayout info=column();margin(parityConnection,info,-2);
        parityHeading(info,R.string.parity_link);
        parityConnectionStatus=label("--",15,WHITE);margin(info,parityConnectionStatus,-2);
        parityConnectionIdentity=label("--",14,WHITE);margin(info,parityConnectionIdentity,-2);
        parityConnectionRx=label("--",13,GREY);margin(info,parityConnectionRx,-2);
        LinearLayout buttons=new LinearLayout(this);
        parityConnectionStart=parityButton(getString(R.string.connect));parityConnectionStop=parityButton(getString(R.string.disconnect));
        parityColumn(buttons,parityConnectionStart,1);parityColumn(buttons,parityConnectionStop,1);margin(info,buttons,-2);
        parityConnectionStart.setOnClickListener(v->{if(!connect.isEnabled()||simulationActive||contactCycle.active())return;int selected=parityTestFamily;family.setSelection(selected,false);displayEngineFamily(selected);requestConnection(selected);});
        parityConnectionStop.setOnClickListener(v->{if(activeFamily==parityTestFamily&&disconnect.isEnabled()&&!simulationActive)disconnect.performClick();});
        if(parityTestFamily==2){
            ArrayList<Object> commands=new ArrayList<>();Collections.addAll(commands,Mems2jWorkshop.Action.LINK_RESTART,Mems2jWorkshop.Action.IGNITION_SWITCH,Mems2jWorkshop.Action.IGNITION_CYCLE);
            parityAddButtons(info,commands,3);
        }else {
            ArrayList<Object> commands=new ArrayList<>();commands.add(RoscoWorkshop.Action.RESTART_ECU);parityAddButtons(info,commands,1);
        }
        margin(info,label(getString(R.string.parity_link_notice),12,GREY),-2);
        refreshParityActions();refreshParityReadouts();
    }
    private void rebuildParityUsb(){
        if(parityUsbTable==null)return;parityUsbTable.removeAllViews();parityUsbChoices.clear();
        float[] weights={1.4f,1f,1.4f};
        otherTableRow(parityUsbTable,new String[]{"USB", "VID:PID / "+getString(R.string.other_slot),getString(R.string.other_cable)},weights,true);
        for(int i=0;i<ports.size();i++){
            final int index=i;UsbSerialPort p=ports.get(i);UsbDevice d=p.getDriver().getDevice();
            otherTableRow(parityUsbTable,new String[]{p.getDriver().getClass().getSimpleName(),String.format(Locale.ROOT,"%04X:%04X / %d",d.getVendorId(),d.getProductId(),p.getDriver().getPorts().indexOf(p)+1),d.getDeviceName()},weights,false);
            Button select=parityButton(getString(R.string.adapter_usb)+" "+(index+1)+(adapter.getSelectedItemPosition()==index?" ✓":""));
            parityUsbChoices.add(select);margin(parityUsbTable,select,-2);
            select.setOnClickListener(v->{if(adapter.isEnabled()&&!cableBusy()&&index<ports.size()&&ports.get(index)==p){adapter.setSelection(index,false);for(int j=0;j<parityUsbChoices.size();j++)parityUsbChoices.get(j).setText(getString(R.string.adapter_usb)+" "+(j+1)+(j==index?" ✓":""));}});
        }
    }
    private void refreshParityReadouts(){
        if(!parityBuilt)return;
        if(currentPage==MEASUREMENTS){
            for(Map.Entry<String,TextView[]> e:parityMeasurementCells.entrySet()){
                String key=e.getKey();TextView[] cells=e.getValue();String rawKey=parityRawKey(key);
                Double received=simulationActive||activeFamily>=4||rawKey==null?null:parityValues.get(rawKey);
                cells[1].setText(received==null?"--":formatAnalysis(received));
                cells[2].setText(parityValue(key));
            }
        }
        if(currentPage==DIAGNOSTIC){
            boolean engine=simulationActive||activeFamily>=0&&activeFamily<4;
            parityDiagStatus.setText(engine?status.getText()+" · "+identity.getText():"--");
            parityDiagFault.setText(engine?getString(R.string.parity_fault_indicator)+" · "+(parityFaultColor==RED?getString(R.string.parity_fault_seen):parityFaultColor==GREEN?getString(R.string.parity_fault_none):"--"):"--");
            parityDiagFault.setTextColor(engine?parityFaultColor:GREY);
            for(Map.Entry<String,TextView[]> e:parityDiagnosticCells.entrySet()){
                TextView[] cells=e.getValue();String value=engine?parityValue(e.getKey()):"--";
                boolean received=!value.startsWith("--");
                cells[1].setText(value);cells[2].setText(getString(received?R.string.parity_received:R.string.parity_missing));
                cells[2].setTextColor(received?WHITE:GREY);cells[3].setText(getString(received?R.string.parity_not_assessed:R.string.parity_missing));
            }
        }
        if(currentPage==ERRORS){
            for(Map.Entry<String,TextView> e:parityLiveFaultCells.entrySet())e.getValue().setText(parityValue(e.getKey()));
        }
        if(currentPage==DATA){
            String evidence=raw.getText().toString();
            if(!evidence.equals(parityLastRaw)){parityLastRaw=evidence;showParityRaw(evidence);}
        }
        if(currentPage==CONNECTION_TESTS&&parityConnectionStatus!=null){
            boolean match=!simulationActive&&activeFamily==parityTestFamily;
            parityConnectionStatus.setText(match?status.getText():getString(R.string.state_disconnected));
            parityConnectionIdentity.setText(match?identity.getText():"--");
            parityConnectionRx.setText(match?detail.getText()+"\n"+raw.getText():"--");
        }
    }
    private void showParityRaw(String evidence){
        parityRawTable.removeAllViews();
        if(simulationActive)return;
        // Exact received bytes only, including KWP payloads; the original evidence
        // text is retained below (including unanswered requests).
        for(String line:evidence.split("\n")){
            String frame,hex;
            if(line.matches("(?i)^(80|7D) : (?:[0-9A-F]{2}\\s*)+$")){
                frame=line.substring(0,2);hex=line.substring(5).replaceAll("\\s+","");
            }else if(line.matches("(?i)^(?:[0-9A-F]{2}\\s*)+ → (?:[0-9A-F]{2}\\s*)+$")){
                int arrow=line.indexOf(" → ");frame=line.substring(0,arrow);hex=line.substring(arrow+3).replaceAll("\\s+","");
            }else continue;
            margin(parityRawTable,label(frame,14,ORANGE),-2);
            StringBuilder rows=new StringBuilder("Offset HEX DEC     Offset HEX DEC\n");
            for(int i=0;i<hex.length()/2;i++){
                String value=hex.substring(i*2,i*2+2);
                rows.append(String.format(Locale.ROOT,"%04X   %s  %3d",i,value,Integer.parseInt(value,16)));
                rows.append(i%2==0?"     ":"\n");
            }
            TextView table=label(rows.toString(),12,WHITE);table.setTypeface(android.graphics.Typeface.MONOSPACE);table.setTextIsSelectable(true);margin(parityRawTable,table,-2);
        }
    }
    private void projectValue(LinearLayout page,Map<String,TextView> source,String key){
        TextView original=source.get(key);if(original==null)return;
        // A read-only second view of the same received value, including its
        // formatted unavailable marker and unit. No independent acquisition.
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setPadding(dp(10),dp(8),dp(10),dp(8));row.setBackgroundColor(palette.panel);
        row.addView(label(measurementTitles.getOrDefault(key,key),15,WHITE),new LinearLayout.LayoutParams(0,-2,1));
        TextView mirror=label(original.getText().toString(),16,WHITE);row.addView(mirror);margin(page,row,-2);
        original.addTextChangedListener(new android.text.TextWatcher(){
            @Override public void beforeTextChanged(CharSequence value,int start,int count,int after){}
            @Override public void onTextChanged(CharSequence value,int start,int before,int count){mirror.setText(value);}
            @Override public void afterTextChanged(android.text.Editable value){}
        });
    }
    private void addDesktopProjections(){
        desktopEnginePages=new DesktopEnginePages(this,pageRoots[INJECTION],pageRoots[SETTINGS],this::desktopEngineCommand,()->{
            if(desktopMode4Requested&&workshopStopButton.isEnabled()&&workshopCancel!=null){workshopStopButton.performClick();desktopEnginePages.stopMode4.setEnabled(false);}
        });
        // Keep the existing confirmed command paths and status, but not a second selector UI.
        settings2jPanel.setVisibility(View.GONE);
        mirrorEngineStatus(workshopStatus,false);mirrorEngineStatus(settings2jStatus,true);
        addDesktopPageLink(pageRoots[INJECTION],MEASUREMENTS,R.string.desktop_page_measurements);
        addDesktopPageLink(pageRoots[INJECTION],WORKSHOP,R.string.desktop_page_workshop);
        actuator2jPanel=column();
        for(String k:live2j.keySet())if(k.startsWith("output_request_")||k.equals("purge_requested_percent"))projectValue(actuator2jPanel,live2j,k);
        margin(pageRoots[ACTUATORS],actuator2jPanel,-2);
        for(String k:new String[]{"idle_steps","fan_request","canister_duty_percent"})projectValue(pageRoots[ACTUATORS],live,k);
        addDesktopPageLink(pageRoots[ACTUATORS],WORKSHOP,R.string.desktop_page_workshop);
        addInteractivePage(pageRoots[INTERACTIVE]);
        addDesktopPageLink(pageRoots[INTERACTIVE],WORKSHOP,R.string.desktop_page_workshop);
    }
    private void mirrorEngineStatus(TextView source,boolean twoJ){
        source.addTextChangedListener(new android.text.TextWatcher(){
            @Override public void beforeTextChanged(CharSequence value,int start,int count,int after){}
            @Override public void onTextChanged(CharSequence value,int start,int before,int count){
                if(desktopEnginePages!=null&&(twoJ?activeFamily==2:activeFamily>=0&&activeFamily<=1))
                    desktopEnginePages.result(value.toString(),!twoJ&&desktopMode4Requested);
            }
            @Override public void afterTextChanged(android.text.Editable value){}
        });
    }
    private void desktopEngineCommand(int index,Button button){
        if(!button.isEnabled()||simulationActive)return;
        if(activeFamily==2){
            Mems2jLearnedSettings.Action[] a={Mems2jLearnedSettings.Action.LEANER,Mems2jLearnedSettings.Action.RICHER,null,null,
                Mems2jLearnedSettings.Action.RPM_DOWN,Mems2jLearnedSettings.Action.RPM_UP,Mems2jLearnedSettings.Action.ADVANCE_DOWN,Mems2jLearnedSettings.Action.ADVANCE_UP,
                Mems2jLearnedSettings.Action.SAVE,Mems2jLearnedSettings.Action.RESET_CORRECTIONS,Mems2jLearnedSettings.Action.RESET};
            if(index<a.length&&a[index]!=null)askMems2jSettings(a[index]);
        }else if(activeFamily>=0&&activeFamily<=1){
            RoscoWorkshop.Action[] a={RoscoWorkshop.Action.FUEL_TRIM_MINUS,RoscoWorkshop.Action.FUEL_TRIM_PLUS,RoscoWorkshop.Action.HOT_DECREMENT,RoscoWorkshop.Action.HOT_INCREMENT,
                RoscoWorkshop.Action.IDLE_SPEED_MINUS,RoscoWorkshop.Action.IDLE_SPEED_PLUS,RoscoWorkshop.Action.IGNITION_ADVANCE_MINUS,RoscoWorkshop.Action.IGNITION_ADVANCE_PLUS,
                RoscoWorkshop.Action.SAVE_ADAPTATIONS,RoscoWorkshop.Action.RESET_ADAPTATIONS,RoscoWorkshop.Action.RESTART_ECU,RoscoWorkshop.Action.MODE4_LIVE};
            if(index<a.length)confirmRoscoWorkshop(a[index],null,-1,button);
        }
    }
    private void refreshDesktopEngineActions(){
        if(desktopEnginePages==null)return;
        boolean rosco=active&&!simulationActive&&activeFamily>=0&&activeFamily<=1&&stop!=null&&!stop.get();
        boolean free=rosco&&!clearWaiting&&!workshopWaiting&&!(sensorObservation!=null&&sensorObservation.active())&&!contactCycle.active();
        desktopEnginePages.setControls(free&&workshopStationary,free&&workshopHotReady,
            !simulationActive&&activeFamily==2&&settings2jButton.isEnabled(),free&&roscoSampleReady,
            rosco&&desktopMode4Requested&&workshopWaiting&&workshopCancel!=null&&!workshopCancel.get());
    }
    private void addInteractivePage(LinearLayout page){
        margin(page,label(getString(R.string.interactive_scope),14,WHITE),-2);
        interactiveSecure=new CheckBox(this);interactiveSecure.setText(R.string.interactive_secure);interactiveSecure.setTextColor(WHITE);interactiveSecure.setChecked(true);margin(page,interactiveSecure,-2);
        margin(page,label(getString(R.string.interactive_command),15,WHITE),-2);
        interactiveHex=new EditText(this);interactiveHex.setSingleLine(false);interactiveHex.setMinLines(2);interactiveHex.setMaxLines(4);
        interactiveHex.setTextColor(WHITE);interactiveHex.setHint("21 09");interactiveHex.setHintTextColor(GREY);
        interactiveHex.setTypeface(android.graphics.Typeface.MONOSPACE);interactiveHex.setInputType(android.text.InputType.TYPE_CLASS_TEXT|android.text.InputType.TYPE_TEXT_FLAG_MULTI_LINE|android.text.InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);margin(page,interactiveHex,-2);
        EditText commandTitle=new EditText(this);commandTitle.setSingleLine(true);commandTitle.setHint(R.string.parity_button_title);commandTitle.setTextColor(WHITE);commandTitle.setHintTextColor(GREY);
        commandTitle.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(60)});margin(page,commandTitle,-2);
        interactiveSend=button(getString(R.string.interactive_send));margin(page,interactiveSend,-2);interactiveSend.setOnClickListener(v->askInteractive());
        margin(page,label(getString(R.string.interactive_response),15,WHITE),-2);interactiveReply=label("--",14,WHITE);interactiveReply.setTextIsSelectable(true);margin(page,interactiveReply,-2);
        commandTitle.addTextChangedListener(new android.text.TextWatcher(){
            @Override public void beforeTextChanged(CharSequence value,int start,int count,int after){}
            @Override public void onTextChanged(CharSequence value,int start,int before,int count){String title=value.toString().trim();interactiveSend.setText(title.isEmpty()?getString(R.string.interactive_send):title);}
            @Override public void afterTextChanged(android.text.Editable value){}
        });
        Button copy=button(getString(R.string.parity_copy));margin(page,copy,-2);
        copy.setOnClickListener(v->{android.content.ClipboardManager clipboard=(android.content.ClipboardManager)getSystemService(Context.CLIPBOARD_SERVICE);if(clipboard!=null)clipboard.setPrimaryClip(android.content.ClipData.newPlainText(getString(R.string.interactive_response),interactiveReply.getText()));});
    }
    private boolean interactiveAvailable(){return !interactiveWaiting&&!simulationActive&&!contactCycle.active()&&!changingTheme&&(analysisAvailable()&&!ports.isEmpty()||active&&activeFamily==2&&stop!=null&&!stop.get()&&interactiveSessionReady&&interactiveQueue!=null&&!clear2jWaiting&&!settings2jWaiting&&!workshop2jWaiting);}
    private void updateInteractiveControls(){
        if(interactiveSend==null)return;boolean available=interactiveAvailable();
        if(active&&activeFamily==2&&interactiveSessionReady&&!interactiveWaiting)interactiveSecure.setChecked(true);
        interactiveSecure.setEnabled(available&&!active);interactiveHex.setEnabled(available);interactiveSend.setEnabled(available);
    }
    private void askInteractive(){
        if(!interactiveAvailable())return;byte[] payload;Interactive2j.Kind kind;
        try{payload=Interactive2j.parse(interactiveHex.getText().toString());kind=Interactive2j.classify(payload);if(kind==null)throw new IllegalArgumentException();}
        catch(IllegalArgumentException e){interactiveReply.setText(R.string.interactive_invalid);return;}
        boolean secured=active||interactiveSecure.isChecked();
        if(Interactive2j.maintenance(kind)&&!secured){interactiveReply.setText(R.string.interactive_requires_secure);return;}
        if(kind==Interactive2j.Kind.PULSE)new android.app.AlertDialog.Builder(this).setTitle(R.string.interactive_topology).setItems(new String[]{"4","6"},(d,i)->confirmInteractive(payload,secured,i==0?4:6)).setNegativeButton(android.R.string.cancel,null).show();
        else confirmInteractive(payload,secured,0);
    }
    private void confirmInteractive(byte[] payload,boolean secured,int topology){
        if(!interactiveAvailable())return;final Interactive2j.Request request;
        try{request=new Interactive2j.Request(payload,secured,topology);}catch(IllegalArgumentException e){interactiveReply.setText(R.string.interactive_invalid);return;}
        String detail=getString(R.string.interactive_confirm,Hex.of(payload));
        if(Interactive2j.maintenance(request.kind)||request.kind==Interactive2j.Kind.EXPERIMENTAL)detail+="\n\n"+getString(R.string.interactive_precaution);
        boolean connected=active;AtomicBoolean token=stop;AtomicReference<Interactive2j.Request> queue=interactiveQueue;
        new android.app.AlertDialog.Builder(this).setTitle(R.string.interactive_send).setMessage(detail).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
            if(!interactiveAvailable()||active!=connected||connected&&(stop!=token||queue!=interactiveQueue))return;
            interactiveWaiting=true;interactiveResultReceived=false;interactiveReply.setText(R.string.interactive_wait);
            if(connected){queue.set(request);update2jControls();}
            else{family.setSelection(2);interactiveOneShot=request;requestConnection(2);if(!active&&pending==null){interactiveOneShot=null;interactiveWaiting=false;interactiveReply.setText(R.string.interactive_not_sent);}}
            updateInteractiveControls();
        }).show();
    }
    private void publishInteractive(Interactive2j.Request request,Interactive2j.Result result,AtomicBoolean token,boolean standalone){
        post(()->{
            if(stop!=token||!interactiveWaiting)return;int resource;
            switch(result.status){case POSITIVE:resource=R.string.interactive_positive;break;case NEGATIVE:resource=R.string.interactive_negative;break;case UNCLASSIFIED:resource=R.string.interactive_unclassified;break;case NO_RESPONSE:resource=R.string.interactive_no_reply;break;default:resource=R.string.interactive_not_sent;}
            String text=getString(resource)+"\n"+getString(R.string.interactive_command)+" : "+Hex.of(request.payload())+"\nRX : "+(result.reply==null?"--":Hex.of(result.reply));
            if(result.cleanup!=null)text+="\n"+getString(R.string.interactive_cleanup)+": "+Hex.of(result.cleanup);
            if(!result.detail.isEmpty())text+="\n"+result.detail;if(result.reconnect)text+="\n"+getString(R.string.interactive_reconnect);
            interactiveReply.setText(text);interactiveResultReceived=true;
            if(!standalone&&!result.reconnect){interactiveWaiting=false;update2jControls();}
        });
    }
    private void resetInteractiveOnClose(){
        interactiveOneShot=null;if(interactiveWaiting&&!interactiveResultReceived)interactiveReply.setText(R.string.interactive_interrupted);
        interactiveWaiting=false;interactiveResultReceived=false;interactiveSessionReady=false;updateInteractiveControls();
    }
    private void displayEngineFamily(int selectedFamily){
        if(selectedFamily<0||selectedFamily>3)return;
        if(engineInstruments!=null)engineInstruments.setFamily(selectedFamily);
        if(desktopEnginePages!=null)desktopEnginePages.setFamily(selectedFamily);
        boolean rosco=selectedFamily<=1, is2j=selectedFamily==2, is3=selectedFamily==3;
        mems2jPanel.setVisibility(is2j?View.VISIBLE:View.GONE);
        mems3Panel.setVisibility(is3?View.VISIBLE:View.GONE);
        mems3WorkshopPanel.setVisibility(is3?View.VISIBLE:View.GONE);
        settings2jPanel.setVisibility(View.GONE);
        workshop2jPanel.setVisibility(is2j?View.VISIBLE:View.GONE);
        workshopPanel.setVisibility(rosco?View.VISIBLE:View.GONE);
        roscoSensorPanel.setVisibility(rosco?View.VISIBLE:View.GONE);
        roscoCyclePanel.setVisibility(rosco||contactCycle.active()?View.VISIBLE:View.GONE);
        roscoDiagnosticPanel.setVisibility(rosco?View.VISIBLE:View.GONE);
        actuator2jPanel.setVisibility(is2j?View.VISIBLE:View.GONE);
        dtcTitle.setText(rosco?getString(R.string.dtc_groups):getString(R.string.dtc_received));
        for(LinearLayout row:dtcRows)row.setVisibility(rosco?View.VISIBLE:View.GONE);
        kwpFaults.setVisibility(rosco?View.GONE:View.VISIBLE);
        clearRosco.setVisibility(rosco?View.VISIBLE:View.GONE);clearStatus.setVisibility(rosco?View.VISIBLE:View.GONE);
        clear2j.setVisibility(is2j?View.VISIBLE:View.GONE);clear2jStatus.setVisibility(is2j?View.VISIBLE:View.GONE);
        clear3.setVisibility(is3?View.VISIBLE:View.GONE);clear3Status.setVisibility(is3?View.VISIBLE:View.GONE);
        if(parityBuilt&&parityFamily!=selectedFamily)rebuildParityFamily(selectedFamily);
    }
    private void addLivePlot(LinearLayout root){
        CheckBox show=new CheckBox(this);show.setText(getString(R.string.live_curve));show.setTextColor(WHITE);margin(root,show,-2);
        livePlotPanel=column();livePlotPanel.setVisibility(View.GONE);
        livePlotSelector=new Spinner(this);String[] labels=new String[LIVE_KEYS.length];
        for(int i=0;i<labels.length;i++)labels[i]=measurementTitles.getOrDefault(LIVE_KEYS[i],LIVE_KEYS[i]);
        livePlotSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,labels));margin(livePlotPanel,livePlotSelector,-2);
        livePlotStatus=label("Attente d’une mesure fraîche",14,GREY);margin(livePlotPanel,livePlotStatus,-2);
        livePlot=new SessionPlotView(this);margin(livePlotPanel,livePlot,215);
        margin(livePlotPanel,label("60 dernières secondes au maximum, 600 points reçus. Pas de ligne inventée entre les points.",12,GREY),-2);
        margin(root,livePlotPanel,-2);
        livePlotSelector.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){resetLivePlot();}
            @Override public void onNothingSelected(AdapterView<?> parent){resetLivePlot();}
        });
        show.setOnCheckedChangeListener((v,checked)->{livePlotPanel.setVisibility(checked?View.VISIBLE:View.GONE);resetLivePlot();});
    }
    private void addMode4LivePanel(LinearLayout parent){
        mode4LivePanel=column();mode4LivePanel.setVisibility(View.GONE);
        String[] labels={"Durée finale calculée","Durée de base calculée","Correction / durée asynchrone","Régime Mode 4"};
        for(int i=0;i<MODE4_KEYS.length;i++){measurementTitles.put(MODE4_KEYS[i],labels[i]);measurementUnits.put(MODE4_KEYS[i],i==3?"tr/min":"ms");}
        measurementTitles.put("mode4_transient_active","Mode 4 — activité transitoire indiquée");measurementUnits.put("mode4_transient_active","0/1");
        String[] rapidKeys={"mode4_rapid_reads","mode4_rapid_elapsed_ms","mode4_rapid_reads_per_s","mode4_rapid_base_ms","mode4_rapid_transient_ms","mode4_rapid_additive_ms"};
        String[] rapidLabels={"Capture rapide — lectures","Capture rapide — durée","Capture rapide — cadence","Capture rapide — base calculée","Capture rapide — transitoire calculé","Capture rapide — somme candidate"};
        String[] rapidUnits={"lectures","ms","lectures/s","ms","ms","ms"};
        for(int i=0;i<rapidKeys.length;i++){measurementTitles.put(rapidKeys[i],rapidLabels[i]);measurementUnits.put(rapidKeys[i],rapidUnits[i]);}
        mode4LiveSelector=new Spinner(this);mode4LiveSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,labels));margin(mode4LivePanel,mode4LiveSelector,-2);
        mode4LiveStatus=label("--",14,WHITE);margin(mode4LivePanel,mode4LiveStatus,-2);
        mode4LivePlot=new SessionPlotView(this);margin(mode4LivePanel,mode4LivePlot,200);
        mode4LiveSelector.setOnItemSelectedListener(new android.widget.AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){resetMode4Plot();}
            @Override public void onNothingSelected(AdapterView<?> parent){resetMode4Plot();}
        });
        margin(mode4LivePanel,label("Calculs ECU, non mesures électriques. 60 s / 600 points au plus.",12,GREY),-2);
        margin(parent,mode4LivePanel,-2);
    }
    private void resetMode4Plot(){mode4Trace=null;if(mode4LivePlot!=null)mode4LivePlot.setTimeline(null,"");}
    private void displayMode4(RoscoMode4Live.Sample sample,String familyName){
        if(desktopEnginePages!=null)desktopEnginePages.mode4(sample);
        if(mode4LivePanel==null||mode4LivePanel.getVisibility()!=View.VISIBLE)return;
        mode4LiveStatus.setText(sample.describe());
        int n=mode4LiveSelector.getSelectedItemPosition();if(n<0||n>=MODE4_KEYS.length)return;
        String key=MODE4_KEYS[n];if(mode4Trace==null)mode4Trace=new SessionAnalysis.LiveTrace(new SessionAnalysis.Key(familyName,key));
        mode4Trace.observe(sample.receivedAtMs,sample.values().get(key));
        mode4LivePlot.setTimeline(mode4Trace.snapshot(),measurementUnits.getOrDefault(key,""));
    }
    private void resetLivePlot(){
        liveTrace=null;if(livePlot!=null){livePlot.setTimeline(null,"");livePlotStatus.setText("Attente d’une mesure fraîche");}
    }
    private void plotLive(long receivedAt,Map<String,Double> values){
        int plottedFamily=simulationActive?simulationFamily:activeFamily;
        if(livePlotPanel==null||livePlotPanel.getVisibility()!=View.VISIBLE||plottedFamily<0||plottedFamily>3)return;
        int n=livePlotSelector.getSelectedItemPosition();if(n<0||n>=LIVE_KEYS.length)return;
        String key=LIVE_KEYS[n];
        if(liveTrace==null)liveTrace=new SessionAnalysis.LiveTrace(new SessionAnalysis.Key(simulationActive?"SIMULATION":new String[]{"MEMS_19","ROSCO_DIRECT","MEMS_2J","MEMS_3"}[plottedFamily],key));
        liveTrace.observe(receivedAt,values.get(key));SessionAnalysis.Timeline data=liveTrace.snapshot();
        livePlot.setTimeline(data,measurementUnits.getOrDefault(key,""));
        String text=liveTrace.fresh()&&data!=null?"Dernière mesure : "+formatAnalysis(data.summary.last)+" "+measurementUnits.getOrDefault(key,""):"Aucune valeur fraîche pour cette mesure";
        if(data!=null)text+=" · "+data.summary.count+" point(s)";
        if(liveTrace.clockResets()>0)text+=" · horloge réinitialisée";
        livePlotStatus.setText(simulationActive?getString(R.string.simulation_button)+" — "+text:text);
    }
    private void showAbout(){
        String version="—";
        try{String installed=getPackageManager().getPackageInfo(getPackageName(),0).versionName;if(installed!=null)version=installed;}
        catch(android.content.pm.PackageManager.NameNotFoundException ignored){}
        String text=getString(R.string.about_version,version)+"\n\n"
            +getString(R.string.about_compatible)+"\nRover MEMS 1.3 / 1.6 / 1.9 / 2J / 3\nLucas 5AS / SRS RC5 / EC5\n"
            +getString(R.string.about_validation)+"\n\n"
            +getString(R.string.about_protocol)+" ROSCO / K-Line (USB OTG)\n\n"
            +getString(R.string.about_development)+" Claude Lespagnol\n\n"
            +getString(R.string.about_thanks)+"\n"
            +"Andrew Revill — MEMS Mapper / MEMSTools\n"
            +"Leopold Gunther — mems-rosco\n"
            +"Colin Bourassa — memsgauge / memsreader\n"
            +"haro78 — MEMSScan\n"
            +"James Portman — rovermems.com\n\n"
            +getString(R.string.about_research);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this)
            .setTitle(getString(R.string.about_title)).setIcon(R.drawable.ecu_manager_icon)
            .setMessage(text).setPositiveButton(android.R.string.ok,null).create();
        dialog.show();palette.styleButton(dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE),true);
    }
    private void showHelpText(String title,String content){
        new android.app.AlertDialog.Builder(this).setTitle(title).setMessage(content)
            .setPositiveButton(getString(R.string.help_close),null).show();
    }
    private void showHelpIndex(){
        AndroidHelp.Topic[] topics=AndroidHelp.Topic.values();
        String[] names=new String[topics.length+8];
        for(int i=0;i<topics.length;i++)names[i]=helpTopicName(topics[i]);
        names[topics.length]=getString(R.string.help_commands_catalog);
        names[topics.length+1]=getString(R.string.help_sensors_catalog);
        names[topics.length+2]=getString(R.string.theme_help_title);
        names[topics.length+3]=getString(R.string.landscape_help_title);
        names[topics.length+4]=getString(R.string.options_title);
        names[topics.length+5]=getString(R.string.simulation_button);
        names[topics.length+6]=getString(R.string.file_help_title);
        names[topics.length+7]=getString(R.string.file_pages_help_title);
        new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.help_index)).setItems(names,(d,i)->{
            if(i<topics.length)showHelpText(helpTopicName(topics[i]),helpTopicContent(topics[i]));
            else if(i==topics.length){
                RoscoWorkshop.Action[] actions=RoscoWorkshop.Action.values();String[] labels=new String[actions.length];
                for(int j=0;j<actions.length;j++)labels[j]=actions[j].label;
                new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.help_commands_title)).setItems(labels,(a,j)->showHelpText(actions[j].label,AndroidHelp.action(actions[j]))).setNegativeButton(getString(R.string.help_back),(a,j)->showHelpIndex()).show();
            }else if(i==topics.length+1){
                RoscoSensorObservation.Mode[] modes=RoscoSensorObservation.Mode.values();String[] labels=new String[modes.length];
                for(int j=0;j<modes.length;j++)labels[j]=modes[j].label;
                new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.help_sensors_title)).setItems(labels,(a,j)->showHelpText(modes[j].label,AndroidHelp.observation(modes[j]))).setNegativeButton(getString(R.string.help_back),(a,j)->showHelpIndex()).show();
            }else if(i==topics.length+2)showHelpText(getString(R.string.theme_help_title),getString(R.string.theme_help_body));
            else if(i==topics.length+3)showHelpText(getString(R.string.landscape_help_title),getString(R.string.landscape_help_body)+"\n\n"+getString(R.string.desktop_nav_help));
            else if(i==topics.length+4)showHelpText(getString(R.string.options_title),getString(R.string.options_help));
            else if(i==topics.length+5)showHelpText(getString(R.string.simulation_button),getString(R.string.simulation_help));
            else if(i==topics.length+6)showHelpText(getString(R.string.file_help_title),getString(R.string.file_help_body));
            else showHelpText(getString(R.string.file_pages_help_title),getString(R.string.file_pages_help_body));
        }).setNeutralButton(getString(R.string.help_search),(d,i)->showHelpSearch())
            .setNegativeButton(getString(R.string.help_close),null).show();
    }
    private void showHelpSearch(){
        EditText query=new EditText(this);
        query.setSingleLine(true);query.setHint(getString(R.string.help_search_hint));
        new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.help_search)).setView(query)
            .setNegativeButton(getString(R.string.help_back),(d,i)->showHelpIndex())
            .setPositiveButton(getString(R.string.help_search),(d,i)->showHelpResults(query.getText().toString())).show();
    }
    private void showHelpResults(String query){
        List<OfflineHelpSearch.Entry> entries=new ArrayList<>();
        for(AndroidHelp.Topic t:AndroidHelp.Topic.values()){
            String body=helpTopicContent(t);
            entries.add(new OfflineHelpSearch.Entry(helpTopicName(t),body,t.label+" "+AndroidHelp.topic(t)));
        }
        for(RoscoWorkshop.Action a:RoscoWorkshop.Action.values())entries.add(new OfflineHelpSearch.Entry(a.label,AndroidHelp.action(a),""));
        for(RoscoSensorObservation.Mode m:RoscoSensorObservation.Mode.values())entries.add(new OfflineHelpSearch.Entry(m.label,AndroidHelp.observation(m),""));
        entries.add(new OfflineHelpSearch.Entry("Lucas 5AS",auxHelp(false),"configuration télécommande plip"));
        entries.add(new OfflineHelpSearch.Entry("SRS RC5 / EC5",auxHelp(true),""));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.simulation_button),getString(R.string.simulation_help),"demo simulation"));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.file_help_title),getString(R.string.file_help_body),"capture screenshot record recording csv png export enregistrement"));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.file_pages_help_title),getString(R.string.file_pages_help_body),"Injection Réglages Settings gauges dials cadrans"));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.theme_help_title),getString(R.string.theme_help_body),""));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.landscape_help_title),getString(R.string.landscape_help_body)+"\n\n"+getString(R.string.desktop_nav_help),"sidebar menu navigation"));
        entries.add(new OfflineHelpSearch.Entry(getString(R.string.options_title),getString(R.string.options_help),"options settings"));
        List<OfflineHelpSearch.Entry> result=OfflineHelpSearch.find(entries,query);
        android.app.AlertDialog.Builder dialog=new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.help_search))
            .setNegativeButton(getString(R.string.help_back),(d,i)->showHelpIndex())
            .setNeutralButton(getString(R.string.help_search),(d,i)->showHelpSearch());
        if(result.isEmpty())dialog.setMessage(getString(R.string.help_search_empty));
        else{
            String[] labels=new String[result.size()];for(int i=0;i<result.size();i++)labels[i]=result.get(i).title;
            dialog.setItems(labels,(d,i)->showHelpText(result.get(i).title,result.get(i).body));
        }
        dialog.show();
    }
    private void addMems2jDetails(LinearLayout root){
        mems2jPanel=column();mems2jPanel.setVisibility(View.GONE);
        margin(mems2jPanel,label("Mesures complémentaires MEMS 2J",17,WHITE),-2);
        Spinner select=new Spinner(this);select.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,Mems2jMeasurements.Group.values()));margin(mems2jPanel,select,-2);
        LinearLayout common=column();
        addValue2j(common,"coolant_acquired_c","Liquide acquis","°C");
        addValue2j(common,"oil_acquired_c","Huile acquise","°C");
        addValue2j(common,"intake_acquired_c","Air acquis","°C");
        addValue2j(common,"ambient_acquired_c","Ambiante acquise","°C");
        addValue2j(common,"fuel_acquired_c","Carburant acquis","°C");
        addValue2j(common,"map_acquired_kpa","MAP acquis","kPa");
        addValue2j(common,"battery_acquired_v","Batterie acquise","V");
        addValue2j(common,"lambda_acquired_v","Lambda acquise","V");
        addValue2j(common,"lambda_other_correction_percent","Autre correction lambda (non attribuée)","%");
        addValue2j(common,"lambda2_acquired_v","Seconde acquisition lambda","V");
        addValue2j(common,"lambda_bank2_feedback_percent","Correction banc 2 (qualifiée)","%");
        addValue2j(common,"lambda_bank2_voltage_v","Tension banc 2 (qualifiée)","V");
        addValue2j(common,"lambda_bank1_average_percent","Correction moyenne banc 1 (qualifiée)","%");
        for(int i=1;i<=3;i++)addValue2j(common,"coil"+i+"_ms","Charge bobine "+i,"ms");
        for(int i=1;i<=6;i++)addValue2j(common,"ignition_calculated"+i+"_deg","Angle calculé "+i+" (non avance PMH)","°");
        margin(mems2jPanel,common,-2);
        LinearLayout injection=column(),inputs=column(),outputs=column(),adaptations=column();
        addValue2j(injection,"injection_interval_deg","Intervalle injection","°");
        for(int i=1;i<=6;i++)addValue2j(injection,"injection_calculated"+i+"_ms","Durée calculée "+i,"ms");
        addValue2j(injection,"injection_deadtime_ms","Temps mort injecteur","ms");addValue2j(injection,"vehicle_speed_kmh","Vitesse reçue","km/h");
        addValue2j(inputs,"throttle_closed","Papillon fermé","0/1");
        addValue2j(inputs,"ignition_on","Contact établi","0/1");
        addValue2j(inputs,"fan_request_input","Entrée ventilateur","0/1");
        addValue2j(inputs,"ac_requested","Demande climatisation","0/1");
        addValue2j(inputs,"drive_neutral_input","Entrée boîte","0/1");
        addValue2j(inputs,"security_input_high","Entrée sécurité haute (non autorisation)","0/1");
        addValue2j(inputs,"kick_down_request","Demande kickdown","0/1");
        addValue2j(inputs,"primary_sync","Synchro primaire","0/1");
        addValue2j(inputs,"secondary_sync","Synchro secondaire","0/1");
        addValue2j(inputs,"sync_loss_logged","Perte synchro mémorisée","0/1");
        addValue2j(inputs,"cam_position","Position AAC","");
        addValue2j(inputs,"crank_position_deg","Position vilebrequin","°");
        addValue2j(inputs,"closed_loop","Boucle lambda","0/1");
        addValue2j(inputs,"lambda_feedback_bit1","Bit seconde régulation (non attribué)","0/1");
        addValue2j(inputs,"lambda_bank2_closed_loop","Boucle banc 2 (qualifiée)","0/1");
        addValue2j(inputs,"idle_control_closed_loop","Boucle ralenti","0/1");
        addValue2j(inputs,"engine_cranking","Démarrage","0/1");
        addValue2j(inputs,"engine_started","Moteur démarré","0/1");
        addValue2j(inputs,"engine_stopped","Moteur arrêté (état ECU)","0/1");
        addValue2j(inputs,"fuel_overrun_cutoff","Coupure à la décélération","0/1");
        addValue2j(inputs,"fuel_high_speed_cutoff","Coupure haut régime","0/1");
        addValue2j(outputs,"output_request_extended_powerdown","Demande Maintien alimentation","0/1");
        addValue2j(outputs,"output_request_fuel_pump","Demande Pompe carburant","0/1");
        addValue2j(outputs,"output_request_mil","Demande MIL","0/1");
        addValue2j(outputs,"output_request_ac","Demande Climatisation","0/1");
        addValue2j(outputs,"output_request_radiator_fan","Demande Ventilateur radiateur","0/1");
        addValue2j(outputs,"output_request_auxiliary_fan","Demande Ventilateur auxiliaire","0/1");
        addValue2j(outputs,"output_request_oxygen_heater1","Demande Chauffage lambda","0/1");
        addValue2j(outputs,"output_request_vis1","Demande VIS/VVT 1","0/1");
        addValue2j(outputs,"output_request_vis2","Demande VIS/VVT 2","0/1");
        addValue2j(outputs,"output_request_engine_bay_fan","Demande Ventilateur compartiment","0/1");
        addValue2j(outputs,"output_request_cruise_disable","Demande Inhibition régulateur","0/1");
        addValue2j(outputs,"purge_requested_percent","Purge demandée","%");addValue2j(outputs,"features_raw","Configuration brute (32 bits)","");
        addValue2j(adaptations,"rpm_error","Erreur régime","tr/min");
        addValue2j(adaptations,"vvc_requested_period_deg","Période VVC demandée","°");
        addValue2j(adaptations,"vvc_measured_period_deg","Période VVC mesurée","°");
        addValue2j(adaptations,"vvc_start_angle_deg","Angle VVC début","°");
        addValue2j(adaptations,"vvc_end_angle_deg","Angle VVC fin","°");
        addValue2j(adaptations,"purge_diag_v","Diagnostic purge","V");
        addValue2j(adaptations,"vis1_diag_v","Diagnostic VIS1","V");
        addValue2j(adaptations,"ignition_correction_deg","Correction allumage","°");
        addValue2j(adaptations,"idle_target_correction_rpm","Correction cible ralenti","tr/min");
        addValue2j(adaptations,"injection_adaptation_us","Adaptation injection 1","µs");
        addValue2j(adaptations,"injection_adaptation2_us","Adaptation injection 2","µs");
        LinearLayout ramPower=column();
        for(Mems2jRamMeasurements.Field f:Mems2jRamMeasurements.fields(Mems2jMeasurements.Group.RAM_POWERTRAIN))addValue2j(ramPower,f.key,f.label,f.unit);
        LinearLayout ramStrategies=column();
        for(Mems2jRamMeasurements.Field f:Mems2jRamMeasurements.fields(Mems2jMeasurements.Group.RAM_STRATEGIES))addValue2j(ramStrategies,f.key,f.label,f.unit);
        LinearLayout ramIdle=column();
        for(Mems2jRamMeasurements.Field f:Mems2jRamMeasurements.fields(Mems2jMeasurements.Group.RAM_IDLE))addValue2j(ramIdle,f.key,f.label,f.unit);
        ram2jStatus=label("--",14,GREY);ram2jStatus.setVisibility(View.GONE);margin(mems2jPanel,ram2jStatus,-2);
        LinearLayout[] groups={common,injection,inputs,outputs,adaptations,ramPower,ramStrategies,ramIdle};
        for(int i=1;i<groups.length;i++){groups[i].setVisibility(View.GONE);margin(mems2jPanel,groups[i],-2);}
        select.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
            @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){
                if(position<0||position>=groups.length)return;
                mems2jGroup.set(Mems2jMeasurements.Group.values()[position]);ram2jStatus.setVisibility(mems2jGroup.get().ram()?View.VISIBLE:View.GONE);ram2jStatus.setText("--");showValues(java.util.Collections.emptyMap(),live2j);
                for(int i=0;i<groups.length;i++)groups[i].setVisibility(i==position?View.VISIBLE:View.GONE);
            }
            @Override public void onNothingSelected(AdapterView<?> parent){}
        });
        margin(root,mems2jPanel,-2);
    }
    /** Localised quick guide plus complete original French instructions. */
    private String auxHelp(boolean srs){
        return getString(R.string.other_layout_help)+"\n\n"+getString(srs?R.string.aux_rc5_quick_help:R.string.aux_quick_help)+(srs?"":"\n\n"+getString(R.string.engine_5as_quick_help)+"\n"+getString(R.string.fiveas_read)+" / "+getString(R.string.fiveas_pause)+" / "+getString(R.string.fiveas_resume)+"\n"+getString(R.string.fiveas_legacy))+"\n\n"+getString(R.string.aux_detail_fr)+"\n\n"+(srs?AndroidHelp.rc5():AndroidHelp.lucas5as())+(srs?"\n\n"+getString(R.string.rc5_followup_save_log)+" / "+getString(R.string.rc5_followup_history_local)+"\n"+getString(R.string.rc5_followup_log_help)+"\n"+getString(R.string.rc5_followup_declared_only)+"\n"+getString(R.string.rc5_followup_clear_limit):"\n\n"+getString(R.string.five_documents)+"\n"+getString(R.string.five_local_only)+"\n"+getString(R.string.five_image_import)+"\n"+getString(R.string.five_image_warning)+"\n"+getString(R.string.five_pair_choose)+"\n"+getString(R.string.five_pair_confirm)+"\n"+getString(R.string.five_verify)+" / "+getString(R.string.five_recovery)+"\n"+getString(R.string.five_recovery_limit)+"\n"+getString(R.string.five_history_limit)+"\n"+getString(R.string.five_log_verified_save)+"\n"+getString(R.string.five_log_verified_help)+"\n\n"+getString(R.string.replace_title)+"\n"+getString(R.string.replace_idle)+"\n"+getString(R.string.replace_reconnect)+"\n"+getString(R.string.replace_legacy)+"\n"+getString(R.string.replace_legacy_direct)+" / "+getString(R.string.replace_legacy_arm)+" / "+getString(R.string.replace_legacy_disarm)+" / "+getString(R.string.legacy5as_compare_before)+" / "+getString(R.string.legacy5as_followup_external_check)+"\n"+getString(R.string.legacy5as_compare_job_note)+"\n"+getString(R.string.legacy5as_followup_external_help)+"\n"+getString(R.string.replace_reset_note));
    }
    // Keep the enum object selected by the diagnostic code; translate only the displayed caption.
    private <T> ArrayAdapter<T> localizedSpinner(T[] items,java.util.function.Function<T,String> caption){
        return new ArrayAdapter<T>(this,android.R.layout.simple_spinner_dropdown_item,items){
            private View render(View view,int position){T item=getItem(position);if(item!=null&&view instanceof TextView)((TextView)view).setText(caption.apply(item));return view;}
            @Override public View getView(int position,View convertView,android.view.ViewGroup parent){return render(super.getView(position,convertView,parent),position);}
            @Override public View getDropDownView(int position,View convertView,android.view.ViewGroup parent){return render(super.getDropDownView(position,convertView,parent),position);}
        };
    }
    private int output5asTextId(Lucas5AsOutput output){
        switch(output){case HORN:return R.string.output_horn;case LED:return R.string.output_led;case HAZARDS:return R.string.output_hazards;default:throw new IllegalArgumentException();}
    }
    private int input5asTextId(Lucas5AsStatusSample.Input input){
        switch(input){
            case IGNITION:return R.string.input_ignition;case LOCK_BARREL:return R.string.input_lock_barrel;
            case DRIVER_DOOR:return R.string.input_driver_door;case PASSENGER_DOOR:return R.string.input_passenger_door;
            case DRIVER_SILL_UP:return R.string.input_driver_up;case DRIVER_SILL_DOWN:return R.string.input_driver_down;
            case PASSENGER_SILL_UP:return R.string.input_passenger_up;case BONNET:return R.string.input_bonnet;
            case BOOT:return R.string.input_boot;case INERTIA:return R.string.input_inertia;case VOLUMETRIC:return R.string.input_volumetric;
            default:throw new IllegalArgumentException();
        }
    }
    private String helpTopicName(AndroidHelp.Topic t){
        switch(t){
            case USB:return getString(R.string.help_usb_topic);case MEASURES:return getString(R.string.help_measures_topic);
            case WORKSHOP:return getString(R.string.help_workshop_topic);case OBSERVATION:return getString(R.string.help_observation_topic);
            case CYCLE:return getString(R.string.help_cycle_topic);case CURRENT:return getString(R.string.help_current_topic);
            case EXPORT:return getString(R.string.help_export_topic);case LIMITS:return getString(R.string.help_limits_topic);
            default:return t.label;
        }
    }
    private String helpTopicContent(AndroidHelp.Topic t){
        String cableHelp=t==AndroidHelp.Topic.USB?getString(R.string.cable_scope)+"\n"+getString(R.string.cable_confirm)+"\n\n":t==AndroidHelp.Topic.EXPORT?getString(R.string.file_help_body)+"\n\n"+getString(R.string.comm_help)+"\n"+getString(R.string.windows_help)+"\n\n":t==AndroidHelp.Topic.MEASURES?getString(R.string.file_pages_help_body)+"\n\n":"";
        if(t==AndroidHelp.Topic.MEASURES)cableHelp+=getString(R.string.parity_measure_notice)+"\n"+getString(R.string.parity_measure_details)+"\n"+getString(R.string.parity_live_notice)+"\n\n";
        if(t==AndroidHelp.Topic.EXPORT)cableHelp+=getString(R.string.parity_series)+" · "+getString(R.string.parity_series_limit)+"\n"+getString(R.string.parity_plot_notice)+"\n\n";
        if(t==AndroidHelp.Topic.WORKSHOP)cableHelp+=getString(R.string.parity_outputs)+" / "+getString(R.string.parity_iac_instruments)+" / "+getString(R.string.parity_sensors)+"\n\n";
        if(t==AndroidHelp.Topic.CYCLE)cableHelp+=getString(R.string.parity_link_notice)+"\n\n";
        if("fr".equals(getResources().getConfiguration().getLocales().get(0).getLanguage()))return cableHelp+AndroidHelp.topic(t);
        return cableHelp+(t==AndroidHelp.Topic.USB?getString(R.string.help_usb_summary)+"\n\n":"")+getString(R.string.aux_detail_fr)+"\n\n"+AndroidHelp.topic(t);
    }
    /** Windows order: SRS, immobiliser, key programming. One shared USB session. */
    private LinearLayout buildOtherEcuColumns(LinearLayout root){
        LinearLayout row=new LinearLayout(this);
        row.setOrientation(LinearLayout.HORIZONTAL);row.setBaselineAligned(false);
        LinearLayout srs=otherEcuColumn(row,R.string.other_airbag,true);
        LinearLayout fiveAs=otherEcuColumn(row,R.string.other_immobiliser,false);
        LinearLayout keys=otherEcuColumn(row,R.string.other_keys,false);
        addAuxBlock(srs,1,"SRS RC5 / EC5",keys);
        addAuxBlock(fiveAs,0,"Lucas 5AS",keys);
        compactAuxButtons(srs);compactAuxButtons(fiveAs);compactAuxButtons(keys);
        root.addView(row,new LinearLayout.LayoutParams(-1,dp(300)));
        ScrollView viewport=desktopPages[OTHER_ECUS];
        // Keep the three headings and cable guides visible; scroll each body independently.
        viewport.addOnLayoutChangeListener((v,l,t,r,b,ol,ot,orr,ob)->{
            View heading=root.getChildAt(0);
            int header=heading.getHeight();
            if(heading.getLayoutParams() instanceof LinearLayout.LayoutParams)
                header+=((LinearLayout.LayoutParams)heading.getLayoutParams()).bottomMargin;
            int available=b-t-root.getPaddingTop()-root.getPaddingBottom()-header;
            if(available>0){
                // On low-resolution landscape screens the fixed title and cable
                // footer can consume essentially the whole viewport (API 24).
                // Move both into the same column scroll area when height is short.
                boolean compact=available<dp(245);
                for(int i=0;i<row.getChildCount();i++)layoutOtherEcuColumn((LinearLayout)row.getChildAt(i),compact);
                if(row.getLayoutParams().height!=available){row.getLayoutParams().height=available;row.requestLayout();}
            }
        });
        return fiveAs;
    }
    private LinearLayout otherEcuColumn(LinearLayout row,int title,boolean srs){
        LinearLayout frame=column();frame.setPadding(dp(7),dp(6),dp(7),dp(5));
        android.graphics.drawable.GradientDrawable bg=new android.graphics.drawable.GradientDrawable();
        bg.setColor(palette.panel);bg.setStroke(dp(1),palette.track);bg.setCornerRadius(dp(5));frame.setBackground(bg);
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-1,1);
        if(row.getChildCount()>0)lp.leftMargin=dp(6);
        row.addView(frame,lp);
        TextView heading=label(getString(title),15,palette.heading);
        heading.setGravity(Gravity.CENTER);heading.setTypeface(null,android.graphics.Typeface.BOLD);
        frame.addView(heading,new LinearLayout.LayoutParams(-1,-2));
        View line=new View(this);line.setBackgroundColor(palette.track);
        LinearLayout.LayoutParams lineLp=new LinearLayout.LayoutParams(-1,dp(1));lineLp.setMargins(0,dp(4),0,dp(3));frame.addView(line,lineLp);
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setNestedScrollingEnabled(true);
        LinearLayout body=column();scroll.addView(body);frame.addView(scroll,new LinearLayout.LayoutParams(-1,0,1));
        Button help=button(getString(R.string.other_cable));help.setMinWidth(0);help.setMinimumWidth(0);help.setTextSize(12);
        frame.addView(help,new LinearLayout.LayoutParams(-1,-2));
        help.setOnClickListener(v->showHelpText(getString(title),auxHelp(srs)));
        frame.setTag(new View[]{heading,line,scroll,body,help});
        return body;
    }
    private void layoutOtherEcuColumn(LinearLayout frame,boolean compact){
        View[] views=(View[])frame.getTag();
        LinearLayout body=(LinearLayout)views[3];ScrollView scroll=(ScrollView)views[2];
        View heading=views[0],line=views[1],help=views[4];
        if(compact==(heading.getParent()==body))return;
        if(compact){
            frame.removeView(heading);frame.removeView(line);frame.removeView(help);
            body.addView(heading,0);body.addView(line,1);body.addView(help);
        }else{
            body.removeView(heading);body.removeView(line);body.removeView(help);
            frame.addView(heading,0);frame.addView(line,1);frame.addView(help);
        }
        scroll.scrollTo(0,0);
    }
    private void compactAuxButtons(View view){
        if(view instanceof Button){Button b=(Button)view;b.setMinWidth(0);b.setMinimumWidth(0);b.setTextSize(12);b.setPadding(dp(4),dp(4),dp(4),dp(4));}
        else if(view instanceof android.view.ViewGroup){android.view.ViewGroup group=(android.view.ViewGroup)view;for(int i=0;i<group.getChildCount();i++)compactAuxButtons(group.getChildAt(i));}
    }
    private TextView[] otherTableRow(LinearLayout table,String[] cells,float[] weights,boolean header){
        LinearLayout row=new LinearLayout(this);row.setOrientation(LinearLayout.HORIZONTAL);row.setBaselineAligned(false);
        row.setBackgroundColor(header?palette.track:palette.plot);
        TextView[] result=new TextView[cells.length];
        for(int i=0;i<cells.length;i++){
            TextView value=label(cells[i],12,WHITE);value.setPadding(dp(3),dp(4),dp(3),dp(4));
            if(header)value.setTypeface(null,android.graphics.Typeface.BOLD);
            LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(0,-2,weights[i]);lp.rightMargin=dp(1);
            row.addView(value,lp);result[i]=value;
        }
        LinearLayout.LayoutParams rowLp=new LinearLayout.LayoutParams(-1,-2);rowLp.bottomMargin=dp(1);
        table.addView(row,rowLp);return result;
    }
    private void build5asTable(LinearLayout panel){
        LinearLayout table=column();float[] weights={1.4f,1f};
        otherTableRow(table,new String[]{getString(R.string.other_parameter),getString(R.string.other_value)},weights,true);
        Lucas5AsStatusSample.Input[] inputs=Lucas5AsStatusSample.Input.values();
        fiveAsValues=new TextView[inputs.length];
        for(int i=0;i<inputs.length;i++)fiveAsValues[i]=otherTableRow(table,new String[]{getString(input5asTextId(inputs[i])),"--"},weights,false)[1];
        margin(panel,table,-2);
    }
    private void show5asTable(Lucas5AsStatusSample sample){
        if(fiveAsValues==null)return;
        Lucas5AsStatusSample.Input[] inputs=Lucas5AsStatusSample.Input.values();
        for(int i=0;i<inputs.length;i++){
            Double value=sample==null?null:sample.values().get(inputs[i].key);
            fiveAsValues[i].setText(value==null?"--":getString(value==0?R.string.other_level0:R.string.other_level1));
        }
    }
    private void showRc5Table(Rc5Diagnostic.Report report){
        if(rc5FaultRows==null)return;
        rc5FaultRows.removeAllViews();
        float[] weights={1f,1.2f,2.4f};
        otherTableRow(rc5FaultRows,new String[]{getString(R.string.other_code),getString(R.string.other_state),getString(R.string.other_description)},weights,true);
        if(report==null||report.faults.isEmpty()){
            otherTableRow(rc5FaultRows,new String[]{"--","--",report==null?"--":getString(report.complete?R.string.rc5_empty:R.string.rc5_partial)},weights,false);return;
        }
        for(Rc5Diagnostic.Fault fault:report.faults){
            int state=fault.key==16880?16833:fault.code>=0x2000&&fault.code<=0x2fff?16832:16831;
            String description=Rc5Text.label(this,fault.key)+(fault.supplementary==null?"":"\n3C : "+fault.supplementary+" "+getString(R.string.rc5_unknown_unit));
            otherTableRow(rc5FaultRows,new String[]{String.format(java.util.Locale.ROOT,"%04X",fault.code),Rc5Text.label(this,state),description},weights,false);
        }
    }
    private void buildPlipTable(LinearLayout panel){
        LinearLayout table=column();float[] weights={1.15f,1f,1f};
        otherTableRow(table,new String[]{getString(R.string.other_slot),getString(R.string.plip_raw),getString(R.string.plip_changes)},weights,true);
        plipRawValues=new TextView[4];plipChangeValues=new TextView[4];
        for(int i=0;i<4;i++){TextView[] cells=otherTableRow(table,new String[]{"PLIP "+(i+1),"--","--"},weights,false);plipRawValues[i]=cells[1];plipChangeValues[i]=cells[2];}
        margin(panel,table,-2);
    }
    // Snapshot the worker-owned monitor before posting to the UI thread.
    private String[][] plipSnapshot(Lucas5AsPlipMonitor monitor){
        String[][] result=new String[4][2];
        for(int i=0;i<4;i++){Integer raw=monitor==null?null:monitor.raw(i+1);result[i][0]=raw==null?"--":String.format(java.util.Locale.ROOT,"0x%02X",raw);result[i][1]=monitor==null?"--":String.valueOf(monitor.changes(i+1));}
        return result;
    }
    private void showPlipTable(String[][] values){
        if(plipRawValues==null)return;
        for(int i=0;i<4;i++){plipRawValues[i].setText(values==null?"--":values[i][0]);plipChangeValues[i].setText(values==null?"--":values[i][1]);}
    }
    private void addAuxBlock(LinearLayout panel,int index,String name,LinearLayout keys){
        TextView model=label(name,14,WHITE);model.setGravity(Gravity.CENTER);margin(panel,model,-2);
        auxStatus[index]=label(getString(R.string.state_disconnected),16,GREY);margin(panel,auxStatus[index],-2);
        auxBar[index]=new View(this);auxBar[index].setBackgroundColor(GREY);margin(panel,auxBar[index],5);
        auxDetail[index]=label("USB OTG",14,GREY);margin(panel,auxDetail[index],-2);
        LinearLayout buttons=new LinearLayout(this);
        auxConnect[index]=button(getString(R.string.connect));palette.styleButton(auxConnect[index],true);auxDisconnect[index]=button(getString(R.string.disconnect));
        buttons.addView(auxConnect[index],new LinearLayout.LayoutParams(0,-2,1));
        buttons.addView(auxDisconnect[index],new LinearLayout.LayoutParams(0,-2,1));
        margin(panel,buttons,-2);
        auxData[index]=label("--",12,WHITE);
        if(index==0){
            LinearLayout statusButtons=new LinearLayout(this);manual5asRead=button(getString(R.string.fiveas_read));live5asToggle=button(getString(R.string.fiveas_pause));
            for(Button b:new Button[]{manual5asRead,live5asToggle}){b.setEnabled(false);statusButtons.addView(b,new LinearLayout.LayoutParams(0,-2,1));}margin(panel,statusButtons,-2);
            live5asStatus=label(getString(R.string.state_disconnected),14,GREY);margin(panel,live5asStatus,-2);
            manual5asRead.setOnClickListener(v->{if(manual5asRead.isEnabled()&&manual5asRequested!=null){manual5asWaiting=true;live5asStatus.setText(getString(R.string.fiveas_pending));update5asConfiguration();manual5asRequested.set(true);}});
            live5asToggle.setOnClickListener(v->{if(live5asToggle.isEnabled()&&live5asEnabled!=null){boolean enabled=!live5asEnabled.get();live5asEnabled.set(enabled);live5asStatus.setText(getString(enabled?R.string.fiveas_pending:R.string.fiveas_paused));update5asConfiguration();}});
            Button help=button(getString(R.string.aux_help));margin(panel,help,-2);help.setOnClickListener(v->showHelpText("Lucas 5AS",auxHelp(false)));
            config5asButton=button(getString(R.string.aux_configuration));config5asButton.setEnabled(false);margin(panel,config5asButton,-2);
            config5asStatus=label("--",14,WHITE);margin(panel,config5asStatus,-2);
            config5asButton.setOnClickListener(v->ask5asConfiguration());
            config5asEdit=button(getString(R.string.aux_edit));config5asEdit.setEnabled(false);margin(panel,config5asEdit,-2);config5asEdit.setOnClickListener(v->edit5asConfiguration());
            config5asCompare=button(getString(R.string.aux_compare));config5asCompare.setEnabled(false);margin(panel,config5asCompare,-2);config5asCompare.setOnClickListener(v->compare5asReference());
            verify5as=button(getString(R.string.five_verify));verify5as.setEnabled(false);margin(panel,verify5as,-2);
            verify5as.setOnClickListener(v->{if(verify5as.isEnabled()&&reference5as!=null)ask5asRead(new FiveAsRead(reference5as,null));});
            recover5as=button(getString(R.string.five_recovery));recover5as.setEnabled(false);margin(panel,recover5as,-2);
            recover5as.setOnClickListener(v->{if(recover5as.isEnabled()&&reference5as!=null&&target5as!=null)ask5asRead(new FiveAsRead(reference5as,target5as));});
            apply5asTarget=button(getString(R.string.five_prepare_target));apply5asTarget.setEnabled(false);margin(panel,apply5asTarget,-2);
            apply5asTarget.setOnClickListener(v->prepare5asTarget());
            margin(panel,label(getString(R.string.aux_outputs),16,WHITE),-2);
            output5asSelector=new Spinner(this);output5asSelector.setAdapter(localizedSpinner(Lucas5AsOutput.values(),v->getString(output5asTextId(v))));margin(panel,output5asSelector,-2);
            LinearLayout outputs=new LinearLayout(this);
            output5asStart=button(getString(R.string.aux_test));output5asStop=button(getString(R.string.aux_stop));
            outputs.addView(output5asStart,new LinearLayout.LayoutParams(0,-2,1));outputs.addView(output5asStop,new LinearLayout.LayoutParams(0,-2,1));margin(panel,outputs,-2);
            output5asStart.setEnabled(false);output5asStop.setEnabled(false);output5asSelector.setEnabled(false);
            output5asStatus=label("--",14,WHITE);margin(panel,output5asStatus,-2);
            output5asStart.setOnClickListener(v->ask5asOutput());
            output5asStop.setOnClickListener(v->{if(output5asCancel!=null){output5asCancel.set(true);output5asStatus.setText(getString(R.string.stop_pending));update5asConfiguration();}});
            margin(panel,label(getString(R.string.lock_title),16,WHITE),-2);
            lock5asSelector=new Spinner(this);String[] lockLabels=Arrays.stream(Lucas5AsLockCycle.Output.values()).map(v->getString(lockTextId(v))).toArray(String[]::new);lock5asSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,lockLabels));margin(panel,lock5asSelector,-2);
            LinearLayout lockButtons=new LinearLayout(this);lock5asStart=button(getString(R.string.aux_start));lock5asStop=button(getString(R.string.lock_stop));
            lockButtons.addView(lock5asStart,new LinearLayout.LayoutParams(0,-2,1));lockButtons.addView(lock5asStop,new LinearLayout.LayoutParams(0,-2,1));margin(panel,lockButtons,-2);
            lock5asSelector.setEnabled(false);lock5asStart.setEnabled(false);lock5asStop.setEnabled(false);
            lock5asStatus=label(getString(R.string.lock_hint),14,ORANGE);margin(panel,lock5asStatus,-2);
            lock5asStart.setOnClickListener(v->ask5asLock());
            lock5asStop.setOnClickListener(v->{if(lock5asStopRequested!=null&&lock5asStop.isEnabled()){lock5asStopRequested.set(true);lock5asWaiting=true;lock5asStatus.setText(getString(R.string.lock_pending_stop));update5asConfiguration();}});
            margin(panel,label(getString(R.string.aux_observe),16,WHITE),-2);
            observe5asSelector=new Spinner(this);observe5asSelector.setAdapter(localizedSpinner(Lucas5AsStatusSample.Input.values(),v->getString(input5asTextId(v))));margin(panel,observe5asSelector,-2);
            LinearLayout observeButtons=new LinearLayout(this);
            observe5asStart=button(getString(R.string.aux_observe15));observe5asFinish=button(getString(R.string.aux_finish));
            observeButtons.addView(observe5asStart,new LinearLayout.LayoutParams(0,-2,1));observeButtons.addView(observe5asFinish,new LinearLayout.LayoutParams(0,-2,1));margin(panel,observeButtons,-2);
            observe5asSelector.setEnabled(false);observe5asStart.setEnabled(false);observe5asFinish.setEnabled(false);
            observe5asStatus=label("--",14,WHITE);margin(panel,observe5asStatus,-2);
            observe5asStart.setOnClickListener(v->ask5asObservation());
            observe5asFinish.setOnClickListener(v->{if(observe5asStop!=null){observe5asStop.set(true);observe5asStatus.setText(getString(R.string.finish_requested));update5asConfiguration();}});
            keysConnection=label(getString(R.string.state_disconnected),14,GREY);margin(keys,keysConnection,-2);
            keysBar=new View(this);keysBar.setBackgroundColor(GREY);margin(keys,keysBar,5);
            buildPlipTable(keys);
            margin(keys,label(getString(R.string.other_keys_shared),12,palette.muted),-2);
            margin(keys,label(getString(R.string.plip_guide),16,WHITE),-2);
            LinearLayout plipButtons=new LinearLayout(this);
            plip5asStart=button(getString(R.string.plip_start));plip5asStop=button(getString(R.string.plip_stop));plip5asReset=button(getString(R.string.plip_reset));
            for(Button b:new Button[]{plip5asStart,plip5asStop}){b.setEnabled(false);plipButtons.addView(b,new LinearLayout.LayoutParams(0,-2,1));}
            margin(keys,plipButtons,-2);plip5asReset.setEnabled(false);margin(keys,plip5asReset,-2);
            plip5asStatus=label(getString(R.string.plip_inactive)+"\n"+getString(R.string.plip_warning),14,WHITE);margin(keys,plip5asStatus,-2);
            plip5asStart.setOnClickListener(v->requestPlip5as(Lucas5AsPlipMonitor.Command.START));
            plip5asStop.setOnClickListener(v->requestPlip5as(Lucas5AsPlipMonitor.Command.STOP));
            plip5asReset.setOnClickListener(v->requestPlip5as(Lucas5AsPlipMonitor.Command.RESET));
            margin(keys,label(getString(R.string.aux_learning),16,WHITE),-2);
            LinearLayout learningButtons=new LinearLayout(this);
            learning5asStart=button(getString(R.string.aux_start));learning5asFinish=button(getString(R.string.aux_finish));
            learningButtons.addView(learning5asStart,new LinearLayout.LayoutParams(0,-2,1));learningButtons.addView(learning5asFinish,new LinearLayout.LayoutParams(0,-2,1));margin(keys,learningButtons,-2);
            learning5asStart.setEnabled(false);learning5asFinish.setEnabled(false);
            learning5asStatus=label(getString(R.string.aux_learning_warning),14,ORANGE);margin(keys,learning5asStatus,-2);
            learning5asStart.setOnClickListener(v->ask5asLearning());
            learning5asFinish.setOnClickListener(v->finish5asLearning());
            margin(panel,label(getString(R.string.engine_5as_heading),16,WHITE),-2);
            engineSecurityButton=button(getString(R.string.engine_5as_signal));enginePairButton=button(getString(R.string.replace_title));engineSecurityStop=button(getString(R.string.control_stop));
            for(Button b:new Button[]{engineSecurityButton,enginePairButton,engineSecurityStop}){b.setEnabled(false);margin(panel,b,-2);}
            engineSecurityStatus=label(getString(R.string.engine_5as_needs_2j),14,WHITE);margin(panel,engineSecurityStatus,-2);
            engineSecurityButton.setOnClickListener(v->{if(activeFamily>=0&&activeFamily<=1)askWorkshop(RoscoWorkshop.Action.LEGACY_5AS_SIGNAL);else askMems2jWorkshop(Mems2jWorkshop.Action.SECURITY_SIGNAL);});
            enginePairButton.setOnClickListener(v->askReplacement());
            replacementVerify=button(getString(R.string.replace_verify));
            replacementFinish=button(getString(R.string.replace_physical));
            replacementReset=button(getString(R.string.replace_reset));
            for(Button b:new Button[]{replacementVerify,replacementFinish,replacementReset}){b.setEnabled(false);margin(panel,b,-2);}
            replacementStatus=label(getString(R.string.replace_idle),14,WHITE);margin(panel,replacementStatus,-2);
            replacementVerify.setOnClickListener(v->askReplacementVerification());
            replacementFinish.setOnClickListener(v->askReplacementPhysical());
            replacementReset.setOnClickListener(v->new android.app.AlertDialog.Builder(this).setTitle(R.string.replace_reset).setMessage(R.string.replace_reset_note).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{if(!replacement.inFlight()){replacement.reset();replacementRequest=null;replacementTrace=null;persistReplacementTracking();refreshReplacement(false);}}).show());
            engineSecurityStop.setOnClickListener(v->{if(engineSecurityStop.isEnabled()&&activeFamily<=1&&legacy5asRunning&&workshopCancel!=null){workshopCancel.set(true);engineSecurityStatus.setText(getString(R.string.stop_uncertain));updateRoscoActions();return;}if(engineSecurityStop.isEnabled()&&workshop2jCancel!=null){workshop2jCancel.set(true);engineSecurityStatus.setText(getString(R.string.stop_uncertain));workshop2jStatus.setText(getString(R.string.stop_uncertain));update2jControls();}});

        }
        if(index==0){build5asTable(panel);margin(panel,auxData[0],-2);}
        if(index==1){
            Button help=button(getString(R.string.rc5_help));margin(panel,help,-2);help.setOnClickListener(v->showHelpText("RC5 / EC5",auxHelp(true)));
            rc5IdentityView=label("--",14,WHITE);margin(panel,rc5IdentityView,-2);
            LinearLayout queries=new LinearLayout(this);
            rc5IdentityButton=button(getString(R.string.rc5_read_identity));rc5ReadButton=button(getString(R.string.rc5_read_faults));
            queries.addView(rc5IdentityButton,new LinearLayout.LayoutParams(0,-2,1));queries.addView(rc5ReadButton,new LinearLayout.LayoutParams(0,-2,1));margin(panel,queries,-2);
            rc5IdentityButton.setEnabled(false);rc5ReadButton.setEnabled(false);
            rc5IdentityButton.setOnClickListener(v->requestRc5Read(true));rc5ReadButton.setOnClickListener(v->requestRc5Read(false));
            rc5ReadStatus=label("--",14,GREY);margin(panel,rc5ReadStatus,-2);
            rc5ClearButton=button(getString(R.string.rc5_clear));rc5ClearButton.setEnabled(false);margin(panel,rc5ClearButton,-2);rc5ClearButton.setOnClickListener(v->askRc5Clear());
            rc5ClearStatus=label("--",14,GREY);margin(panel,rc5ClearStatus,-2);
            LinearLayout journalButtons=new LinearLayout(this);
            rc5LogButton=button(getString(R.string.rc5_followup_save_log));rc5HistoryButton=button(getString(R.string.rc5_followup_history_local));
            for(Button b:new Button[]{rc5LogButton,rc5HistoryButton}){b.setEnabled(false);journalButtons.addView(b,new LinearLayout.LayoutParams(0,-2,1));}
            margin(panel,journalButtons,-2);rc5LogButton.setOnClickListener(v->chooseRc5Journal(true));rc5HistoryButton.setOnClickListener(v->chooseRc5Journal(false));
            rc5FaultRows=column();showRc5Table(null);margin(panel,rc5FaultRows,-2);margin(panel,auxData[1],-2);
        }
        auxConnect[index].setOnClickListener(v->requestConnection(index+4));
        auxDisconnect[index].setOnClickListener(v->stopSession(getString(R.string.stop_requested)));
    }
    private void addValue2j(LinearLayout root,String key,String caption,String unit){addValue(root,key,caption,unit,live2j);}
    private void addValue(LinearLayout root,String key,String caption,String unit){addValue(root,key,caption,unit,live);}
    private void addValue(LinearLayout root,String key,String caption,String unit,Map<String,TextView> target){
        measurementTitles.putIfAbsent(key,caption);measurementUnits.putIfAbsent(key,unit);
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setPadding(dp(10),dp(8),dp(10),dp(8));row.setBackgroundColor(palette.panel);
        row.addView(label(caption,15,WHITE),new LinearLayout.LayoutParams(0,-2,1));
        TextView value=label("-- "+AppPreferences.displayUnit(unit,AppPreferences.fahrenheit(this)),16,WHITE);value.setTag(unit);row.addView(value);target.put(key,value);margin(root,row,-2);
    }
    private Button fileButton(int label,int kind,Runnable action){
        String title=getString(label);Button b=button(getResources().getConfiguration().screenWidthDp>=1100?title:"");b.setContentDescription(title);b.setCompoundDrawablePadding(dp(5));
        if(Build.VERSION.SDK_INT>=26)b.setTooltipText(title);
        b.setGravity(Gravity.CENTER);setFileIcon(b,kind,palette.accent);b.setOnClickListener(v->action.run());return b;
    }
    private void setFileIcon(Button b,int kind,int color){
        FileToolbarIcon icon=new FileToolbarIcon(kind,color);icon.setBounds(0,0,dp(24),dp(24));
        b.setCompoundDrawables(icon,null,null,null);
    }
    private void refreshFileToolbar(){
        if(recordStart==null)return;
        SessionJournal j=currentJournal;boolean recording=j!=null&&j.recording().active();
        boolean ready=recordingReady&&!simulationActive&&j!=null&&!recordingBusy&&!destroyed;
        recordStart.setEnabled(ready&&!recording);recordStop.setEnabled(ready&&recording);
        setFileIcon(recordStart,FileToolbarIcon.RECORD,recording?GREEN:ready?palette.accent:GREY);
        setFileIcon(recordStop,FileToolbarIcon.STOP,ready&&recording?palette.accent:GREY);
        captureScreen.setEnabled(!captureBusy&&!destroyed);captureGallery.setEnabled(!destroyed);
        if(j!=null&&j.recording().error()!=null&&!Objects.equals(reportedRecordingError,j.recording().error())){
            reportedRecordingError=j.recording().error();Toast.makeText(this,getString(R.string.file_record_error),Toast.LENGTH_LONG).show();
        }
    }
    private void recordingAction(boolean start){
        final SessionJournal journal=currentJournal;final AtomicBoolean token=stop;
        if(!recordingReady||simulationActive||journal==null||recordingBusy||token==null||token.get())return;
        if(journal.recording().active()==start)return;
        recordingBusy=true;if(!start)journal.recording().requestStop();reportedRecordingError=null;refreshFileToolbar();
        fileWorker.execute(()->{
            java.io.File file=null;String error=null;
            try{
                if(start&&(currentJournal!=journal||token.get()))throw new IOException("Session fermée");
                file=start?journal.recording().start():journal.recording().stop();
            }catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            final java.io.File result=file;final String failure=error;
            post(()->{
                recordingBusy=false;if(failure!=null)reportedRecordingError=journal.recording().error();refreshFileToolbar();
                if(failure!=null)Toast.makeText(this,getString(R.string.file_record_error),Toast.LENGTH_LONG).show();
                else if(start&&journal.recording().active())Toast.makeText(this,R.string.file_record_active,Toast.LENGTH_SHORT).show();
                else if(result!=null)Toast.makeText(this,getString(R.string.file_record_saved,result.getName()),Toast.LENGTH_LONG).show();
                fileUi.removeCallbacks(recordingTick);if(journal.recording().active())fileUi.postDelayed(recordingTick,500);
            });
        });
    }
    private void takeAppCapture(){
        if(captureBusy||captureRoot==null||captureRoot.getWidth()==0||captureRoot.getHeight()==0)return;
        final boolean simulated=simulationActive;
        final SessionJournal journal=currentJournal;
        final java.io.File directory=!simulated&&recordingReady&&journal!=null?journal.directory():new java.io.File(getFilesDir(),"captures");
        android.graphics.Bitmap image;
        try{
            int w=captureRoot.getWidth(),h=captureRoot.getHeight();
            double scale=Math.min(1,Math.sqrt(10000000d/((double)w*h)));
            image=android.graphics.Bitmap.createBitmap(Math.max(1,(int)Math.round(w*scale)),Math.max(1,(int)Math.round(h*scale)),android.graphics.Bitmap.Config.ARGB_8888);
            android.graphics.Canvas canvas=new android.graphics.Canvas(image);canvas.scale((float)scale,(float)scale);captureRoot.draw(canvas);
        }catch(RuntimeException|OutOfMemoryError e){Toast.makeText(this,R.string.file_capture_error,Toast.LENGTH_LONG).show();return;}
        captureBusy=true;refreshFileToolbar();
        final android.graphics.Bitmap bitmap=image;fileWorker.execute(()->{
            java.io.File target=null,temp=null;String error=null;
            try{
                target=CaptureFiles.newFile(directory,simulated);temp=java.io.File.createTempFile("capture-",".tmp",directory);
                try(java.io.OutputStream out=new java.io.FileOutputStream(temp)){if(!bitmap.compress(android.graphics.Bitmap.CompressFormat.PNG,100,out))throw new IOException("PNG incomplet");}
                if(target.exists()||!temp.renameTo(target))throw new IOException("Écriture impossible");
            }catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            finally{bitmap.recycle();if(temp!=null&&temp.exists())temp.delete();}
            final java.io.File result=target;final String failure=error;
            post(()->{captureBusy=false;refreshFileToolbar();Toast.makeText(this,failure==null?getString(R.string.file_capture_saved,result.getName()):getString(R.string.file_capture_error),Toast.LENGTH_LONG).show();});
        });
    }
    private void showCaptures(){
        fileWorker.execute(()->{
            List<java.io.File> files;try{files=CaptureFiles.list(getFilesDir());}catch(IOException|RuntimeException e){post(()->Toast.makeText(this,R.string.file_capture_error,Toast.LENGTH_LONG).show());return;}
            post(()->{
                if(files.isEmpty()){showHelpText(getString(R.string.file_gallery),getString(R.string.file_gallery_empty));return;}
                String[] names=new String[files.size()];for(int i=0;i<names.length;i++){java.io.File f=files.get(i);names[i]=f.getName()+"\n"+f.getParentFile().getName();}
                new android.app.AlertDialog.Builder(this).setTitle(R.string.file_gallery).setItems(names,(d,i)->previewCapture(files.get(i))).setNegativeButton(android.R.string.cancel,null).show();
            });
        });
    }
    private void previewCapture(java.io.File file){
        fileWorker.execute(()->{
            android.graphics.Bitmap bitmap=null;
            try{
                java.io.File safe=CaptureFiles.resolve(getFilesDir(),file.getPath());
                android.graphics.BitmapFactory.Options options=new android.graphics.BitmapFactory.Options();options.inJustDecodeBounds=true;android.graphics.BitmapFactory.decodeFile(safe.getPath(),options);
                int sample=1;while(options.outWidth/sample>2048||options.outHeight/sample>2048)sample*=2;
                options.inJustDecodeBounds=false;options.inSampleSize=sample;bitmap=android.graphics.BitmapFactory.decodeFile(safe.getPath(),options);
            }catch(IOException|RuntimeException|OutOfMemoryError e){/* Cannot decode a missing/invalid capture. */}
            final android.graphics.Bitmap image=bitmap;
            if(destroyed){if(image!=null)image.recycle();return;}
            post(()->{
                if(image==null){Toast.makeText(this,R.string.file_capture_error,Toast.LENGTH_LONG).show();return;}
                ImageView preview=new ImageView(this);preview.setImageBitmap(image);preview.setAdjustViewBounds(true);preview.setScaleType(ImageView.ScaleType.FIT_CENTER);
                LinearLayout container=column();container.addView(preview,new LinearLayout.LayoutParams(-1,Math.max(dp(140),Math.min(dp(320),getResources().getDisplayMetrics().heightPixels*2/3))));
                android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(file.getName()).setView(container)
                    .setNegativeButton(R.string.help_back,(d,i)->showCaptures()).setPositiveButton(R.string.file_export_capture,(d,i)->exportCapture(file)).create();
                dialog.setOnDismissListener(d->{preview.setImageDrawable(null);image.recycle();});dialog.show();
                dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setEnabled(analysisAvailable());
            });
        });
    }
    private void exportCapture(java.io.File file){
        if(!analysisAvailable())return;
        try{pendingCaptureExport=CaptureFiles.resolve(getFilesDir(),file.getPath()).getPath();controls(false);
            Intent intent=new Intent(Intent.ACTION_CREATE_DOCUMENT);intent.addCategory(Intent.CATEGORY_OPENABLE);intent.setType("image/png");intent.putExtra(Intent.EXTRA_TITLE,file.getName());startActivityForResult(intent,EXPORT_CAPTURE);
        }catch(IOException|RuntimeException e){pendingCaptureExport=null;controls(false);Toast.makeText(this,R.string.file_capture_error,Toast.LENGTH_LONG).show();}
    }
    private void finishCaptureExport(int resultCode,Intent data){
        String source=pendingCaptureExport;pendingCaptureExport=null;
        if(source==null||resultCode!=RESULT_OK||data==null||data.getData()==null){controls(active||pending!=null);return;}
        final android.net.Uri uri=data.getData();exporting=true;controls(false);
        fileWorker.execute(()->{
            boolean ok=false;
            try(java.io.InputStream in=new java.io.FileInputStream(CaptureFiles.resolve(getFilesDir(),source));java.io.OutputStream out=getContentResolver().openOutputStream(uri,"w")){
                if(out==null)throw new IOException("Destination inaccessible");byte[] bytes=new byte[8192];int count;while((count=in.read(bytes))!=-1)out.write(bytes,0,count);out.flush();ok=true;
            }catch(IOException|RuntimeException e){/* Do not claim successful export. */}
            final boolean saved=ok;post(()->{exporting=false;controls(active||pending!=null);Toast.makeText(this,saved?R.string.file_capture_exported:R.string.file_capture_error,Toast.LENGTH_LONG).show();});
        });
    }
    private void controls(boolean busy){
        refreshFileToolbar();
        boolean cableIdle=!busy&&!simulationActive&&!exporting&&!analysisBusy&&pendingExport==null&&pendingCaptureExport==null&&!pending5asImport&&pending5asNamedExport==null&&!pendingCommunicationImport&&!pendingMeasurementImport&&!contactCycle.active();
        busy=busy||simulationActive||exporting||analysisBusy||pendingExport!=null||pendingCaptureExport!=null||pending5asImport||pending5asNamedExport!=null||pendingCommunicationImport||pendingMeasurementImport||cableBusy();
        if(simulationButton!=null)simulationButton.setEnabled(simulationActive||!busy&&!changingTheme&&!contactCycle.active());
        adapter.setEnabled(!busy);family.setEnabled(!busy);refresh.setEnabled(!busy);refreshCable.setEnabled(!busy||cableMonitoring);themeButton.setEnabled(!busy&&!changingTheme);
        cableMonitorButton.setEnabled(cableIdle&&!cableBusy());cableOpenButton.setEnabled(cableIdle&&!cableBusy()&&!ports.isEmpty());
        exportSession.setEnabled(!busy);analyzeSession.setEnabled(!busy);reportSession.setEnabled(!busy);communicationSession.setEnabled(!busy);if(importMeasurements!=null)importMeasurements.setEnabled(!busy);reference5asChoose.setEnabled(!busy);reference5asClear.setEnabled(!busy&&reference5as!=null);update5asDocumentControls(!busy);if(rc5LogButton!=null){boolean local=!busy&&analysisAvailable();rc5LogButton.setEnabled(local);rc5HistoryButton.setEnabled(local);}
        connect.setEnabled(!busy&&!ports.isEmpty());disconnect.setEnabled(simulationActive||busy&&activeFamily>=0);
        for(int i=0;i<2;i++){
            auxConnect[i].setEnabled(!busy&&!ports.isEmpty());
            auxDisconnect[i].setEnabled(busy&&activeFamily==i+4);
        }
        updateInteractiveControls();
        refreshParityActions();
    }
    // A simulation owns only the screen. It never sets active/activeFamily,
    // opens USB, creates protocol samples, invokes ECU actions or creates journals.
    private void toggleSimulation(){
        if(simulationActive){stopSimulation();return;}
        if(!analysisAvailable()||contactCycle.active()||changingTheme||activeFamily>=0)return;
        int selected=family.getSelectedItemPosition();
        if(selected<0||selected>3)return;
        clearValues();
        simulationFamily=selected;simulationConnectedAt=-1;simulationActive=true;
        simulationBanner.setVisibility(View.VISIBLE);
        palette.styleButton(simulationButton,true);
        simulationButton.setSelected(true);
        simulationButton.setContentDescription(getString(R.string.simulation_stop));
        engineInstruments.setFamily(selected);
        engineInstruments.setSimulation(true);
        showInstruments.setChecked(true);
        showDesktopPage(OVERVIEW);desktopPages[OVERVIEW].scrollTo(0,0);
        setFamilyStatus(selected,getString(R.string.simulation_connecting),ORANGE,getString(R.string.simulation_notice));
        raw.setText(getString(R.string.simulation_no_frames));
        controls(true);updateRoscoActions();update2jControls();update3Controls();
        simulationHandler.removeCallbacks(simulationTimer);
        simulationHandler.postDelayed(simulationTimer,900L);
    }
    private void renderSimulation(long elapsed){
        if(!simulationActive||destroyed)return;
        Map<String,Double> values=EcuSimulation.sample(simulationFamily,elapsed);
        long now=System.currentTimeMillis();
        showValues(values);if(simulationFamily==2)showValues(values,live2j);
        engineInstruments.setSample(values,now);
        if(desktopEnginePages!=null)desktopEnginePages.sample(values,now,"",true,true,true);
        plotLive(now,values);
        boolean fault=EcuSimulation.exampleFault(elapsed);
        for(int i=0;i<6;i++){
            boolean example=fault&&i==2;
            dtc[i].setText("DTC "+i+" : "+getString(example?R.string.simulation_fault:R.string.simulation_no_fault));
            setDtcColor(i,example?RED:GREEN);
        }
        kwpFaults.setText(getString(fault?R.string.simulation_fault:R.string.simulation_no_fault));
        setFaultIndicator(fault?RED:GREEN);
        // No real DTC decoder, no fault alarm, no command enablement and no archive.
    }
    private void stopSimulation(){
        if(!simulationActive)return;
        int selected=simulationFamily;
        simulationActive=false;simulationFamily=-1;simulationConnectedAt=-1;
        simulationHandler.removeCallbacks(simulationTimer);
        clearValues();engineInstruments.setSimulation(false);
        setFamilyStatus(selected,getString(R.string.state_disconnected),GREY,"USB OTG");
        simulationBanner.setVisibility(View.GONE);
        palette.styleButton(simulationButton,false);
        simulationButton.setSelected(false);
        simulationButton.setContentDescription(getString(R.string.simulation_button));
        refreshAdapters();updateRoscoActions();update2jControls();update3Controls();
    }
    private void setLamp(View lamp,int color){
        if(lamp==null)return;
        android.graphics.drawable.GradientDrawable d=new android.graphics.drawable.GradientDrawable();
        d.setShape(android.graphics.drawable.GradientDrawable.OVAL);d.setColor(color);d.setStroke(dp(1),palette.track);lamp.setBackground(d);
    }
    private void setDtcColor(int index,int color){dtc[index].setTextColor(color);setLamp(dtcLamps[index],color);}
    private void setFaultIndicator(int color){
        setLamp(faultLamp,color);parityFaultColor=color;
        refreshParityReadouts();
        if(engineInstruments!=null)engineInstruments.setFaultState(color==RED?EngineInstrumentsView.FAULT_PRESENT:color==GREEN?EngineInstrumentsView.FAULT_CLEAR:EngineInstrumentsView.FAULT_UNKNOWN);
    }
    private void setStatus(String s,int color,String message){status.setText(s);status.setTextColor(color);bar.setBackgroundColor(color);detail.setText(message);setLamp(connectionLamp,color);refreshParityReadouts();}
    private void setFamilyStatus(int index,String s,int color,String message){
        setStatus(s,color,message);
        if(index<4){if(engineInstruments!=null)engineInstruments.setConnection(color==GREEN,color==ORANGE);return;}
        int n=index-4;auxStatus[n].setText(s);auxStatus[n].setTextColor(color);auxBar[n].setBackgroundColor(color);auxDetail[n].setText(message);
        if(n==0&&keysConnection!=null){keysConnection.setText(s);keysConnection.setTextColor(color);keysBar.setBackgroundColor(color);}
    }
    private void clearFamily(int index){if(index<4)clearValues();else auxData[index-4].setText("--");if(index==4){show5asTable(null);showPlipTable(null);manual5asWaiting=false;if(manual5asRead!=null){manual5asRead.setEnabled(false);live5asToggle.setEnabled(false);live5asStatus.setText(getString(R.string.state_disconnected));}config5asReady=false;config5asWaiting=false;config5asApplyWaiting=false;config5asVerified=null;output5asWaiting=false;lock5asActive=false;lock5asWaiting=false;getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);observe5asWaiting=false;plip5asWaiting=false;plip5asActive=false;learning5asWaiting=false;learning5asActive=false;if(config5asButton!=null){config5asButton.setEnabled(false);config5asEdit.setEnabled(false);config5asCompare.setEnabled(false);verify5as.setEnabled(false);recover5as.setEnabled(false);apply5asTarget.setEnabled(false);output5asStart.setEnabled(false);output5asStop.setEnabled(false);output5asSelector.setEnabled(false);lock5asSelector.setEnabled(false);lock5asStart.setEnabled(false);lock5asStop.setEnabled(false);observe5asSelector.setEnabled(false);observe5asStart.setEnabled(false);observe5asFinish.setEnabled(false);plip5asStart.setEnabled(false);plip5asStop.setEnabled(false);plip5asReset.setEnabled(false);learning5asStart.setEnabled(false);learning5asFinish.setEnabled(false);}}if(index==5){showRc5Table(null);rc5ClearReady=false;rc5ClearWaiting=false;rc5Busy=false;if(rc5ClearButton!=null){rc5ClearButton.setEnabled(false);rc5ReadButton.setEnabled(false);rc5IdentityButton.setEnabled(false);rc5IdentityView.setText("--");rc5ReadStatus.setText("--");}}}
    private void clearValues(){
        desktopMode4Requested=false;if(desktopEnginePages!=null)desktopEnginePages.clear();
        legacy5asRunning=false;
        faultAlertHistory.reset();setFaultIndicator(GREY);if(faultTone!=null)faultTone.stopTone();
        resetLivePlot();resetMode4Plot();if(mode4LivePanel!=null)mode4LivePanel.setVisibility(View.GONE);if(engineInstruments!=null)engineInstruments.setSample(null);closePulsePrompt();
        if(ram2jStatus!=null)ram2jStatus.setText("--");
        if(mems3Vin!=null)mems3Vin.setText("VIN : --");
        clear3Waiting=false;clear3Ready=false;if(clear3!=null)clear3.setEnabled(false);
        workshop3Waiting=false;workshop3FinishReady=false;workshop3Running=null;
        if(workshop3Start!=null){workshop3Start.setEnabled(false);workshop3Stop.setEnabled(false);workshop3Finish.setEnabled(false);workshop3Finish.setVisibility(View.GONE);}
        clearRosco.setEnabled(false);clearWaiting=false;clear2jWaiting=false;clear2jReady=false;clear2j.setEnabled(false);settings2jWaiting=false;settings2jReady=false;settings2jButton.setEnabled(false);workshop2jWaiting=false;workshop2jReady=false;workshop2jButton.setEnabled(false);workshop2jStopButton.setEnabled(false);workshop2jFinishButton.setEnabled(false);workshop2jFinishButton.setVisibility(View.GONE);getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);workshop2jRunning=null;workshop2jRunningRequest=null;workshop2jFinishReady=false;workshopWaiting=false;rapidPhase1Ready=false;pendingRoscoCurrent=null;workshopReady=false;workshopStationary=false;roscoDtcReady=false;roscoSampleReady=false;workshopHotReady=false;
        if(engineSecurityButton!=null){engineSecurityButton.setEnabled(false);enginePairButton.setEnabled(false);engineSecurityStop.setEnabled(false);}
        if(replacement.inFlight()){replacement.interrupted();persistReplacementTracking();}replacementRequest=null;replacementTrace=null;replacementRom="";refreshReplacement(false);
        releaseAllButton.setEnabled(false);outputButton.setEnabled(false);stepperButton.setEnabled(false);workshopStopButton.setEnabled(false);
        sensorStart.setEnabled(false);sensorAdvance.setEnabled(false);sensorFinish.setEnabled(false);sensorCancel.setEnabled(false);
        if(currentButton!=null)currentButton.setEnabled(false);
        identity.setText(getString(R.string.ecu_identity,"--"));
        for(TextView t:live.values())t.setText("-- "+AppPreferences.displayUnit(String.valueOf(t.getTag()),AppPreferences.fahrenheit(this)));
        for(TextView t:live2j.values())t.setText("-- "+AppPreferences.displayUnit(String.valueOf(t.getTag()),AppPreferences.fahrenheit(this)));
        for(int i=0;i<6;i++){dtc[i].setText("DTC "+i+" : --");setDtcColor(i,GREY);}
        raw.setText("--");kwpFaults.setText("--");parityValues.clear();refreshParityReadouts();refreshParityActions();
    }
    private void refreshAdapters(){
        if(active||pending!=null||simulationActive||cablePending!=null||cableTesting)return;
        int previous=adapter.getSelectedItemPosition();String preferred=previous>=0&&previous<ports.size()?usbKey(ports.get(previous)):null;
        ports.clear();ArrayList<String> names=new ArrayList<>();
        if(manager!=null){
            try{
                for(UsbSerialDriver driver:UsbSerialProber.getDefaultProber().findAllDrivers(manager)){
                    List<UsbSerialPort> p=driver.getPorts();
                    for(int i=0;i<p.size();i++){
                        ports.add(p.get(i));UsbDevice d=driver.getDevice();
                        names.add(usbDescription(p.get(i)));
                    }
                }
            }catch(RuntimeException e){setStatus(getString(R.string.state_disconnected),GREY,getString(R.string.usb_enum_error));}
        }
        if(names.isEmpty())names.add(getString(R.string.usb_no_adapter));
        ArrayList<String> cableNames=new ArrayList<>();
        for(UsbSerialPort p:ports)cableNames.add(cableDescription(p));
        usbTestStatus.setText(android.text.TextUtils.join("\n",cableNames.isEmpty()?names:cableNames));
        adapter.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,names));
        boolean restored=false;
        if(preferred!=null)for(int i=0;i<ports.size();i++)if(preferred.equals(usbKey(ports.get(i)))){adapter.setSelection(i);restored=true;break;}
        if(!restored)selectPreferredUsb();
        rebuildParityUsb();
        controls(false);
    }
    private void startCableMonitor(){
        if(!analysisAvailable()||contactCycle.active())return;
        refreshAdapters();initialCablePorts.clear();
        for(UsbSerialPort p:ports)initialCablePorts.add(usbKey(p));
        cableStarted=android.os.SystemClock.elapsedRealtime();cableMonitoring=true;
        controls(false);cableTick.run();
    }
    private void finishCableMonitor(String message){
        cableMonitoring=false;cableHandler.removeCallbacks(cableTick);
        cableResult.setText(message);controls(active||pending!=null);
    }
    private void requestCableTest(){
        if(!analysisAvailable()||contactCycle.active())return;
        int n=adapter.getSelectedItemPosition();if(n<0||n>=ports.size())return;
        UsbSerialPort selected=ports.get(n);
        new android.app.AlertDialog.Builder(this).setTitle(R.string.cable_open).setMessage(R.string.cable_confirm)
            .setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                if(!analysisAvailable()||contactCycle.active())return;
                UsbSerialPort current=null;
                for(UsbSerialPort p:ports)if(usbKey(p).equals(usbKey(selected))){current=p;break;}
                if(current==null){cableResult.setText(getString(R.string.cable_removed));return;}
                UsbDevice usb=current.getDriver().getDevice();
                if(manager.hasPermission(usb)){beginCableTest(current);return;}
                cablePending=current;cableApproved=false;controls(false);cableResult.setText(getString(R.string.usb_opening));
                PendingIntent permission=PendingIntent.getBroadcast(this,2,new Intent(CABLE_PERMISSION).setPackage(getPackageName()),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
                try{manager.requestPermission(usb,permission);}
                catch(RuntimeException e){cablePending=null;cableResult.setText(getString(R.string.usb_permission_error));refreshAdapters();}
            }).show();
    }
    private void finishCablePermission(){
        if(!cableForeground||!cableApproved||cablePending==null)return;
        UsbSerialPort selected=cablePending;cablePending=null;cableApproved=false;
        if(!analysisAvailable()||contactCycle.active()){refreshAdapters();return;}
        beginCableTest(selected);
    }
    private void beginCableTest(UsbSerialPort selected){
        if(!analysisAvailable()||contactCycle.active())return;
        cableTesting=true;controls(false);cableResult.setText(getString(R.string.usb_opening));
        worker.execute(()->{
            String description=cableDescription(selected);
            String message;
            try{
                CableDiagnostic.probe(UsbSerialLink.open(manager,selected));
            }catch(IOException|RuntimeException e){
                lastClosed=Wire.now();
                message=getString(R.string.cable_failure,description,String.valueOf(e.getMessage()));
                final String failure=message;
                post(()->{cableTesting=false;cableResult.setText(failure);refreshAdapters();});
                return;
            }
            lastClosed=Wire.now();
            message=getString(R.string.cable_success,description);
            final String result=message;
            post(()->{cableTesting=false;cableResult.setText(result);refreshAdapters();});
        });
    }
    private static String cableDescription(UsbSerialPort port){
        UsbDevice d=port.getDriver().getDevice();
        return CableDiagnostic.chipName(d.getVendorId(),d.getProductId(),port.getDriver().getClass().getSimpleName())
            +" — "+String.format(Locale.ROOT,"%04X:%04X / %d",d.getVendorId(),d.getProductId(),port.getDriver().getPorts().indexOf(port)+1)
            +" — "+d.getDeviceName();
    }
    private static String usbDescription(UsbSerialPort port){
        UsbSerialDriver driver=port.getDriver();UsbDevice d=driver.getDevice();
        return String.format(Locale.ROOT,"%s — %04X:%04X / %d",driver.getClass().getSimpleName(),d.getVendorId(),d.getProductId(),driver.getPorts().indexOf(port)+1);
    }
    private static String usbPreferenceKey(UsbSerialPort port){return usbDescription(port);}
    private void selectPreferredUsb(){
        if(active||pending!=null||simulationActive||ports.isEmpty())return;
        String wanted=AppPreferences.usb(this);int match=-1,count=0;
        for(int i=0;i<ports.size();i++)if(wanted.equals(usbPreferenceKey(ports.get(i)))){match=i;count++;}
        // Identical adapters cannot be distinguished without stable serial identity.
        adapter.setSelection(count==1?match:0,false);
    }
    private static String usbKey(UsbSerialPort port){UsbDevice d=port.getDriver().getDevice();return d.getDeviceName()+":"+d.getDeviceId()+":"+port.getDriver().getPorts().indexOf(port);}
    private void requestConnection(int selectedFamily){
        if(active||pending!=null||simulationActive||exporting||analysisBusy||pendingExport!=null||pendingCaptureExport!=null||pending5asImport||pending5asNamedExport!=null||pendingCommunicationImport||pendingMeasurementImport||cableBusy()||ports.isEmpty())return;
        int n=adapter.getSelectedItemPosition();if(n<0||n>=ports.size())return;
        UsbSerialPort selected=ports.get(n);UsbDevice d=selected.getDriver().getDevice();
        if(contactCycle.active()&&(contactCycle.phase()!=RoscoContactCycle.Phase.AWAIT_RECONNECT||!contactCycle.matches(selectedFamily,usbKey(selected)))){cycleStatus.setText("Cycle en cours : conserver le même calculateur et port, ou annuler le cycle.");return;}
        clearFamily(selectedFamily);activeFamily=selectedFamily;
        if(selectedFamily<=1){clearStatus.setText("--");workshopStatus.setText(getString(R.string.engine_stopped_required));}
        activeDevice=d.getDeviceId();controls(true);setFamilyStatus(selectedFamily,getString(R.string.state_connecting),ORANGE,getString(R.string.usb_opening));
        if(manager.hasPermission(d)){begin(selected,selectedFamily);return;}
        pending=selected;pendingFamily=selectedFamily;updateInteractiveControls();
        PendingIntent permission=PendingIntent.getBroadcast(this,1,new Intent(USB_PERMISSION).setPackage(getPackageName()),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        try{manager.requestPermission(d,permission);}
        catch(RuntimeException e){pending=null;activeDevice=-1;setFamilyStatus(selectedFamily,getString(R.string.state_disconnected),GREY,getString(R.string.usb_permission_error));activeFamily=-1;resetInteractiveOnClose();controls(false);}
    }
    private void begin(UsbSerialPort selected,int selectedFamily){
        if(active||destroyed||simulationActive)return;
        active=true;stop=new AtomicBoolean(false);AtomicBoolean cancelled=stop;
        if(selectedFamily==2){replacementSession++;replacementRom="";}
        Interactive2j.Request singleInteractive=selectedFamily==2?interactiveOneShot:null;interactiveOneShot=null;
        AtomicReference<Interactive2j.Request> interactiveRequests=new AtomicReference<>();interactiveQueue=interactiveRequests;
        boolean rosco=selectedFamily<=1;
        AtomicBoolean request=new AtomicBoolean(false);clearRequested=request;
        AtomicBoolean request2j=new AtomicBoolean(false);clear2jRequested=request2j;
        AtomicBoolean request3=new AtomicBoolean(false);clear3Requested=request3;
        AtomicBoolean manual5asRequest=new AtomicBoolean(false),live5asPoll=new AtomicBoolean(true);manual5asRequested=manual5asRequest;live5asEnabled=live5asPoll;
        AtomicReference<FiveAsRead> config5asRequest=new AtomicReference<>();config5asRequested=config5asRequest;
        AtomicReference<Named5asChange> config5asApplyRequest=new AtomicReference<>();config5asApplyRequested=config5asApplyRequest;
        AtomicReference<Lucas5AsOutput> output5asRequest=new AtomicReference<>();output5asRequested=output5asRequest;
        AtomicBoolean output5asAbort=new AtomicBoolean(false);output5asCancel=output5asAbort;
        AtomicReference<Lucas5AsLockCycle.Output> lock5asRequest=new AtomicReference<>();lock5asRequested=lock5asRequest;
        AtomicBoolean lock5asEnd=new AtomicBoolean(false);lock5asStopRequested=lock5asEnd;
        AtomicReference<Lucas5AsStatusSample.Input> observe5asRequest=new AtomicReference<>();observe5asRequested=observe5asRequest;
        AtomicBoolean observe5asDone=new AtomicBoolean(false);observe5asStop=observe5asDone;
        AtomicReference<Lucas5AsPlipMonitor.Command> plip5asRequest=new AtomicReference<>();plip5asRequested=plip5asRequest;
        AtomicBoolean learn5asStart=new AtomicBoolean(false),learn5asFinish=new AtomicBoolean(false);learning5asStartRequest=learn5asStart;learning5asFinishRequest=learn5asFinish;
        if(selectedFamily==4){live5asStatus.setText(getString(R.string.fiveas_pending));config5asStatus.setText("--");output5asStatus.setText("--");lock5asStatus.setText(getString(R.string.lock_hint));observe5asStatus.setText("--");plip5asStatus.setText(getString(R.string.plip_inactive)+"\n"+getString(R.string.plip_warning));learning5asStatus.setText(getString(R.string.aux_learning_warning));}
        AtomicBoolean rc5Request=new AtomicBoolean(false),rc5Read=new AtomicBoolean(true),rc5Identify=new AtomicBoolean(false);rc5ClearRequested=rc5Request;rc5ReadRequested=rc5Read;rc5IdentityRequested=rc5Identify;if(selectedFamily==5){rc5ClearStatus.setText("--");rc5Busy=true;rc5ReadStatus.setText(getString(R.string.rc5_reading));}
        AtomicReference<Mems3Workshop.Mode> test3=new AtomicReference<>();workshop3Requested=test3;
        AtomicBoolean cancel3=new AtomicBoolean(false),finish3=new AtomicBoolean(false);workshop3Cancel=cancel3;workshop3Confirmed=finish3;
        AtomicReference<Mems2jLearnedSettings.Action> settingsRequest=new AtomicReference<>();settings2jRequested=settingsRequest;
        AtomicReference<Mems2jWorkshop.Request> testRequest=new AtomicReference<>();workshop2jRequested=testRequest;
        AtomicBoolean testCancel=new AtomicBoolean(false);workshop2jCancel=testCancel;
        AtomicBoolean testFinish=new AtomicBoolean(false);workshop2jFinish=testFinish;
        AtomicReference<RoscoWorkshop.Action> workshopRequest=new AtomicReference<>();
        java.util.concurrent.atomic.AtomicInteger legacyObservationMode=new java.util.concurrent.atomic.AtomicInteger(0);legacy5asObservationMode=legacyObservationMode;
        AtomicReference<String> legacyObservationJob=new AtomicReference<>("");legacy5asObservationJob=legacyObservationJob;
        java.util.concurrent.atomic.AtomicInteger iacTarget=new java.util.concurrent.atomic.AtomicInteger(-1);roscoIacTarget=iacTarget;
        AtomicBoolean stepperCancel=new AtomicBoolean(false);
        workshopRequested=workshopRequest;workshopCancel=stepperCancel;
        RoscoSensorObservation observation=new RoscoSensorObservation();sensorObservation=observation;
        sensorStatus.setText(observation.status());
        currentStatus.setText("DDBC6901 — mesures relevées manuellement");
        if(selectedFamily==2&&engineSecurityStatus!=null)engineSecurityStatus.setText(getString(R.string.engine_5as_wait));
        if(rosco&&engineSecurityStatus!=null)engineSecurityStatus.setText(getString(R.string.fiveas_legacy));
        if(selectedFamily<4)displayEngineFamily(selectedFamily);
        mems3Vin.setText("VIN : --");workshop3Status.setText(getString(R.string.select_check));
        clear3Status.setText("--");clear2jStatus.setText("--");settings2jStatus.setText("--");workshop2jStatus.setText("--");
        if(selectedFamily<4){
            if(rosco){outputActions=Arrays.stream(RoscoWorkshop.Action.values()).filter(action->action!=RoscoWorkshop.Action.STEPPER&&action!=RoscoWorkshop.Action.RELEASE_ALL&&action.supportedBy(selectedFamily==0)).toArray(RoscoWorkshop.Action[]::new);
                outputSelector.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,outputActions));}
        }
        worker.execute(()->{
            String reason=getString(R.string.state_disconnecting);boolean dialogueLoss=false;
            String familyName=new String[]{"MEMS_19","ROSCO_DIRECT","MEMS_2J","MEMS_3","LUCAS_5AS","SRS_RC5"}[selectedFamily];
            SessionJournal journal=new SessionJournal(new java.io.File(getFilesDir(),"sessions"),familyName);currentJournal=journal;
            if(rosco){cycleLog=new java.io.File(journal.directory(),"communication.log");for(String note:contactCycle.drainNotes())journal.accept(note);}
            try(UsbSerialLink link=UsbSerialLink.open(manager,selected)){
                if(rosco){
                    boolean is19=selectedFamily==0;
                    try(RoscoSession ecu=new RoscoSession(link,is19,cancelled::get,journal)){
                        long since=lastClosed<0?-1:Wire.now()-lastClosed;
                        byte[] id=ecu.connect(since);
                        contactCycle.connected(selectedFamily,selected.getDriver().getDevice().getDeviceId(),usbKey(selected),Hex.of(id),Wire.now());
                        journal.identity(Hex.of(id));connected(cancelled,selectedFamily,Hex.of(id),is19?"MEMS 1.9 / K-Line USB":"ROSCO direct USB");
                        while(!cancelled.get()){
                            try{
                                RoscoSample sample=ecu.readSample();String firmware=ecu.firmwareName();
                                if(!firmware.isEmpty())journal.identity(Hex.of(id)+" · "+firmware);
                                long receiptTime=Wire.now();observation.record(sample,receiptTime);contactCycle.receipt(sample,receiptTime);
                                for(String note:contactCycle.drainNotes())journal.accept(note);
                                for(String note:observation.drainNotes())journal.accept("CAPTEURS "+note);
                                journal.sample(familyName,sample.receivedAtMs,sample.values());journal.diagnostic(sample.receivedAtMs,roscoDiagnostic(sample));
                                post(()->{if(!cancelled.get()){
                                    if(!firmware.isEmpty())identity.setText(getString(R.string.ecu_identity,Hex.of(id)+" · "+firmware));
                                    showSample(sample);refreshSensor();refreshContactCycle();
                                }});
                                if(!cancelled.get()&&request.getAndSet(false)){
                                    observation.invalidate();
                                    boolean acknowledged=false;
                                    try{
                                        ecu.invalidateRapidPhase();ecu.clearFaults();acknowledged=true;
                                        RoscoSample after=ecu.readAfterClear();
                                        journal.sample(familyName,after.receivedAtMs,after.values());journal.diagnostic(after.receivedAtMs,roscoDiagnostic(after));
                                        String result=RoscoClearReport.compare(sample,after).description();
                                        journal.accept(result);journal.outcome(result);
                                        post(()->{if(!cancelled.get()){showSample(after);clearStatus.setText(result);clearWaiting=false;updateRoscoActions();}});
                                    }catch(IOException e){
                                        String detail=acknowledged?"Réponse CC reçue ; relecture interrompue, effacement non confirmé":"Émission/réponse CC non confirmée ; aucune répétition";
                                        journal.accept(detail);journal.outcome(detail);
                                        post(()->{clearStatus.setText(detail);clearWaiting=false;clearRosco.setEnabled(false);});
                                        throw e;
                                    }
                                }
                                RoscoWorkshop.Action action=workshopRequest.getAndSet(null);
                                if(!cancelled.get()&&action!=null){
                                    observation.invalidate();
                                    String message;boolean uncertain;boolean askVisual=false;boolean finishSession=false;
                                    if(!action.mode4Rapid())ecu.invalidateRapidPhase();
                                    if(action.mode4Bench()||action.mode4Live()||action.mode4Rapid()){
                                        post(()->{
                                            if(cancelled.get())return;
                                            setFamilyStatus(selectedFamily,"Mode 4",ORANGE,action.mode4Live()?"Lectures normales suspendues · injection en direct":action.mode4Rapid()?"Lectures normales suspendues · capture rapide":"Lectures normales suspendues · lecture RAM sur banc");
                                            for(TextView t:live.values())t.setText("-- "+t.getTag());
                                            for(int i=0;i<6;i++){dtc[i].setText("DTC "+i+" : lecture suspendue");setDtcColor(i,GREY);}
                                            if(engineInstruments!=null)engineInstruments.setSample(null);
                                            resetLivePlot();raw.setText("Mode 4 — lecture exclusive");workshopStatus.setText("Mode 4 : acquisition et restauration contrôlée");
                                            if(action.mode4Live()){resetMode4Plot();mode4LivePanel.setVisibility(View.VISIBLE);mode4LiveStatus.setText("Attente des lectures RAM");}
                                        });
                                        if(action.mode4Live()){
                                            RoscoMode4Live.Result result=ecu.liveMode4(()->cancelled.get()||stepperCancel.get(),
                                                entry->journal.sample(familyName,entry.receivedAtMs,java.util.Collections.singletonMap(entry.key(),(double)entry.value)),
                                                received->{
                                                    Map<String,Double> values=received.values();if(!values.isEmpty())journal.sample(familyName,received.receivedAtMs,values);
                                                    post(()->{if(!cancelled.get()&&workshopWaiting)displayMode4(received,familyName);});
                                                });
                                            message=result.description();uncertain=result.uncertain();
                                        }else if(action.mode4Rapid()){
                                            RoscoRapidInjection.Result result=ecu.rapidInjection(action==RoscoWorkshop.Action.MODE4_RAPID_2,()->cancelled.get()||stepperCancel.get());
                                            for(RoscoMode4Probe.Reading entry:result.readings())journal.sample(familyName,entry.receivedAtMs,java.util.Collections.singletonMap(entry.key(),(double)entry.value));
                                            Map<String,Double> summary=new LinkedHashMap<>();
                                            summary.put("mode4_rapid_reads",(double)result.reads);summary.put("mode4_rapid_elapsed_ms",(double)result.elapsedMs);
                                            if(result.elapsedMs>0)summary.put("mode4_rapid_reads_per_s",result.reads*1000.0/result.elapsedMs);
                                            if(result.baseMs!=null)summary.put("mode4_rapid_base_ms",result.baseMs);
                                            if(result.transientMs!=null)summary.put("mode4_rapid_transient_ms",result.transientMs);
                                            if(result.additiveMs!=null)summary.put("mode4_rapid_additive_ms",result.additiveMs);
                                            if(result.reads>0)journal.sample(familyName,System.currentTimeMillis(),summary);
                                            message=result.describe();uncertain=result.uncertain();
                                            post(()->{if(!cancelled.get())rapidPhase1Ready=result.phase1Ready;});
                                        }else{
                                            RoscoMode4Probe.Result result=ecu.probeMode4(()->cancelled.get()||stepperCancel.get());
                                            for(RoscoMode4Probe.Reading entry:result.readings())journal.sample(familyName,entry.receivedAtMs,java.util.Collections.singletonMap(entry.key(),(double)entry.value));
                                            message=result.description();uncertain=result.uncertain();
                                        }
                                        if(!uncertain)post(()->{if(!cancelled.get())setFamilyStatus(selectedFamily,getString(R.string.state_connected),GREEN,"Mode normal · attente de nouvelles mesures USB");});
                                    }else if(action==RoscoWorkshop.Action.STEPPER){
                                        RoscoWorkshop.StepperResult result=ecu.testStepper(()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.manualIac()){
                                        RoscoIacMove.Result result=ecu.moveIac(action,iacTarget.getAndSet(-1),()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.instrument()){
                                        RoscoWorkshop.InstrumentResult result=ecu.testInstrument(action,()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();askVisual=result.complete();
                                    }else if(action.pulse()){
                                        RoscoWorkshop.PulseResult result=ecu.testPulse(action,()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();askVisual=result.complete()&&action!=RoscoWorkshop.Action.IGNITION_COIL;
                                    }else if(action.legacySignal()){
                                        RoscoSignalObservation.Result result=ecu.observe5asSignal(()->cancelled.get()||stepperCancel.get());
                                        int mode=legacyObservationMode.getAndSet(0);
                                        String observationMessage=getString(legacyObservationLabel(mode))+"\n"+result.description()+"\n"+getString(legacyStatusLabel(result.observedState()));
                                        message=(mode==3||mode==4)?observationMessage+"\n"+legacyVerificationEvidence(mode,selectedFamily,legacyObservationJob.getAndSet(""),journal.directory().getName(),result.observedState()):observationMessage;
                                        uncertain=false;finishSession=result.mustClose;
                                    }else if(action.restartEcu()){
                                        RoscoRestart.Result result=ecu.restartEcu(()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();finishSession=result.attempted;
                                    }else if(action.temperatureRecurrence()){
                                        RoscoTemperatureRecurrence.Result result=ecu.temperatureRecurrence(()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.singleCorrection()){
                                        RoscoSingleCorrection.Result result=ecu.singleCorrection(action,()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.trimExercise()){
                                        RoscoTrimExercise.Result result=ecu.trimExercise(()->cancelled.get()||stepperCancel.get(),()->!cancelled.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.hotMaintenance()){
                                        RoscoHotAdjustment.Result result=ecu.hotAdjustment(action,()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action.adjustment()){
                                        RoscoAdjustment.Result result=ecu.adjust(action,sample,()->cancelled.get()||stepperCancel.get());
                                        if(result.after!=null){
                                            RoscoSample after=result.after;
                                            journal.sample(familyName,after.receivedAtMs,after.values());journal.diagnostic(after.receivedAtMs,roscoDiagnostic(after));
                                            post(()->{if(!cancelled.get())showSample(after);});
                                        }
                                        message=result.description();uncertain=result.uncertain();
                                    }else if(action==RoscoWorkshop.Action.RELEASE_ALL){
                                        boolean released=ecu.releaseAllActuators();
                                        message=released?"Libération générale F4 : acquittement 00 ; état physique à vérifier":"Libération générale F4 : acquittement non confirmé ; état physique à vérifier";
                                        uncertain=!released;
                                    }else{
                                        RoscoWorkshop.OutputResult result=ecu.testOutput(action,()->cancelled.get()||stepperCancel.get());
                                        message=result.description();uncertain=result.uncertain();askVisual=result.complete();
                                    }
                                    journal.accept("ATELIER "+message+(askVisual?" · Observation physique ou acoustique à renseigner":""));journal.outcome("ATELIER "+message+(askVisual?" · Observation physique ou acoustique à renseigner":""));
                                    final boolean visual=askVisual;
                                    post(()->{workshopStatus.setText(message);if(action.legacySignal()){legacy5asRunning=false;engineSecurityStatus.setText(message);}workshopWaiting=false;desktopMode4Requested=false;if(desktopEnginePages!=null)desktopEnginePages.endMode4();workshopReady=false;workshopStationary=false;roscoDtcReady=false;roscoSampleReady=false;workshopHotReady=false;updateRoscoActions();
                                        RoscoCurrentMeasurement.Trial trial=pendingRoscoCurrent;pendingRoscoCurrent=null;
                                        if(trial!=null&&trial.action==action){
                                            if(visual&&!cancelled.get())askRoscoCurrentAfter(observation,cancelled,trial);
                                            else currentStatus.setText("DDBC6901 : échange/libération non qualifiés ; aucun résultat de courant.");
                                        }else if(visual&&!cancelled.get())askRoscoVisual(observation,cancelled,action);
                                    });
                                    if(uncertain)throw new IOException("Commande atelier non confirmée : "+message);
                                    if(finishSession){reason=action.legacySignal()?"Session terminée après observation D2 · reconnexion manuelle":"Session terminée après demande FA · reconnexion manuelle";break;}
                                }
                            }
                            catch(RoscoSession.PartialReadException e){
                                RoscoSample sample=e.sample;observation.terminalPartial();for(String note:observation.drainNotes())journal.accept("CAPTEURS "+note);journal.sample(familyName,sample.receivedAtMs,sample.values());journal.diagnostic(sample.receivedAtMs,"Réception partielle terminale\n"+roscoDiagnostic(sample));post(()->{if(!cancelled.get())showSample(sample);});throw e;
                            }
                            Thread.sleep(250);
                        }
                    }
                }else if(selectedFamily<4){
                    boolean is3=selectedFamily==3;
                    try(KwpSession ecu=new KwpSession(link,is3,cancelled::get,journal)){
                        String id=singleInteractive==null?ecu.connect():ecu.connectInteractive(singleInteractive.secure);journal.identity(id);
                        connected(cancelled,selectedFamily,id,is3?"MEMS 3 / K-Line USB":"MEMS 2J / K-Line USB");
                        if(singleInteractive!=null){Interactive2j.Result result=ecu.interactive(singleInteractive);journal.outcome("INTERACTIVE "+result.status+" "+result.detail);publishInteractive(singleInteractive,result,cancelled,true);reason=getString(R.string.interactive_finished);}
                        while(singleInteractive==null&&!cancelled.get()){
                            Interactive2j.Request rawRequest=interactiveRequests.getAndSet(null);
                            if(!is3&&rawRequest!=null){Interactive2j.Result result=ecu.interactive(rawRequest);journal.outcome("INTERACTIVE "+result.status+" "+result.detail);publishInteractive(rawRequest,result,cancelled,false);if(result.reconnect){reason=getString(R.string.interactive_reconnect);break;}}
                            boolean overview=!is3&&overviewSelected.get();
                            int page=acquiredPage.get();
                            KwpSample sample=ecu.readSample(is3||overview?Mems2jMeasurements.Group.BASIC:mems2jGroup.get(),overview&&overviewEnabled.get(),!is3&&page==INJECTION,!is3&&page==SETTINGS);journal.accept("DTC "+sample.faults().replace('\n','|'));journal.sample(familyName,sample.receivedAtMs,sample.values());journal.diagnostic(sample.receivedAtMs,sample.faults());
                            post(()->{if(!cancelled.get())showKwpSample(sample);});
                            if(is3&&!cancelled.get()&&request3.getAndSet(false)){
                                Mems3FaultClear.Result result=ecu.clearMems3Faults();String message=result.description();journal.accept(message);journal.outcome(message);
                                post(()->{
                                    if(clear3Requested!=request3)return;
                                    clear3Status.setText(message);clear3Waiting=false;clear3Ready=false;update3Controls();
                                    kwpFaults.setText(result.refused?KwpDtc.mems3(result.before).text:KwpDtc.mems3(result.after).text);
                                });
                                if(result.uncertain())throw new IOException("Effacement MEMS 3 non confirmé");
                            }
                            if(!is3&&!cancelled.get()&&request2j.getAndSet(false)){
                                Mems2jFaultClear.Result result=ecu.clearMems2jFaults(sample.faultPayload());
                                String message=result.description();journal.accept(message);journal.outcome(message);
                                post(()->{
                                    clear2jStatus.setText(message);clear2jWaiting=false;clear2jReady=false;settings2jReady=false;workshop2jReady=false;update2jControls();
                                    kwpFaults.setText(result.after==null?"Relecture DTC indisponible":KwpDtc.mems2j(result.after).text);
                                });
                                if(result.uncertain())throw new IOException("Historique 2J non confirmé ; reconnexion manuelle requise");
                            }
                            Mems3Workshop.Mode testMode3=test3.getAndSet(null);
                            if(is3&&!cancelled.get()&&testMode3!=null){
                                Mems3Workshop.Result result=ecu.workshop3(testMode3,cancel3::get,finish3::get,live->post(()->{
                                    if(workshop3Requested!=test3||stop!=cancelled||cancelled.get()||!workshop3Waiting||cancel3.get()||finish3.get())return;
                                    workshop3Status.setText(live.text);workshop3FinishReady=live.canFinish;update3Controls();
                                }));
                                String message=result.description();journal.accept("ATELIER "+message);journal.outcome("ATELIER "+message);
                                post(()->{
                                    if(workshop3Requested!=test3)return;
                                    workshop3Status.setText(message);workshop3Waiting=false;workshop3FinishReady=false;workshop3Running=null;clear3Ready=false;
                                    getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);update3Controls();
                                });
                                if(result.lost)throw new IOException("Observation MEMS 3 interrompue ; reconnexion manuelle");
                            }
                            Mems2jLearnedSettings.Action setting=settingsRequest.getAndSet(null);
                            if(!is3&&!cancelled.get()&&setting!=null){
                                Mems2jLearnedSettings.Result result=ecu.learnedSettings(setting);
                                String message=result.description();journal.accept(message);journal.outcome(message);
                                post(()->{
                                    settings2jStatus.setText(message);settings2jWaiting=false;settings2jReady=false;clear2jReady=false;workshop2jReady=false;update2jControls();
                                    if(setting.affectsFaults()&&result.attempted)kwpFaults.setText(result.afterFaults==null?"Relecture DTC indisponible":KwpDtc.mems2j(result.afterFaults).text);
                                    show2jAdaptations(result.afterAdaptations);
                                });
                                if(result.uncertain())throw new IOException("Échange adaptations 2J non confirmé ; reconnexion manuelle requise");
                            }
                            Mems2jWorkshop.Request test=testRequest.getAndSet(null);
                            if(!is3&&!cancelled.get()&&test!=null){
                                ReplacementTrace replacementEvent=replacementTrace;
                                if(replacementEvent!=null&&replacementEvent.request==test)journal.outcome("REMPLACEMENT 5AS · "+replacementEvent.note);
                                Mems2jWorkshop.Result result=ecu.workshop(test,testCancel::get,testFinish::get,live->post(()->{
                                    if(workshop2jRequested==testRequest&&workshop2jWaiting&&!testCancel.get()&&!testFinish.get()&&!cancelled.get()){
                                        workshop2jFinishReady=test.action==Mems2jWorkshop.Action.IDLE_B5||test.action==Mems2jWorkshop.Action.WARM_GUIDED?live.startsWith("DDBR5203 ·")&&live.contains("Dans la cible :") : !test.action.restartLink()||test.restartGate.pending();workshop2jStatus.setText(live);if(test.action.security())engineSecurityStatus.setText(live);
                                        if(test.action.restartLink()){
                                            setFamilyStatus(2,"Réinitialisation",ORANGE,live);showValues(java.util.Collections.emptyMap());showValues(java.util.Collections.emptyMap(),live2j);identity.setText(getString(R.string.ecu_identity,"--"));kwpFaults.setText("--");raw.setText("--");
                                        }update2jControls();if(test.action.valveSequence()||test.action.pulseSequence()||test.action==Mems2jWorkshop.Action.INITIAL_CHECK||test.action==Mems2jWorkshop.Action.WARM_GUIDED||test.action==Mems2jWorkshop.Action.CURRENT_GUIDED)offerPulsePrompt(test,testRequest,cancelled);
                                    }
                                }));String message=result.description();journal.accept(message);journal.outcome(message);
                                post(()->{if(pulseDialogRequest==test)closePulsePrompt();getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);workshop2jStatus.setText(message);if(test.action.security()){engineSecurityStatus.setText(message);finishReplacementResult(test,result,cancelled);}workshop2jWaiting=false;workshop2jFinishReady=false;workshop2jRunning=null;workshop2jRunningRequest=null;workshop2jReady=false;settings2jReady=false;clear2jReady=false;update2jControls();if(test.action.restartLink()&&stop==cancelled&&!cancelled.get()&&!result.uncertain())setFamilyStatus(2,getString(R.string.state_connected),GREEN,"MEMS 2J / USB · "+message);if(result.readyForMeasuredCurrent()&&stop==cancelled&&!cancelled.get())askMems2jMeasured(testRequest,cancelled,test);if(result.idleAdvice!=Mems2jIdleFollowUp.Advice.NONE&&!result.interrupted&&!result.uncertain()&&stop==cancelled&&!cancelled.get())offerIdleFollowUp(testRequest,cancelled,result.idleAdvice);if(result.valveLastPost&&!result.interrupted&&!result.uncertain()&&stop==cancelled&&!cancelled.get())new android.app.AlertDialog.Builder(this).setTitle("DDBR5501 — clics non confirmés").setMessage("Ouvrir les relevés électriques externes LASTPOST ?").setPositiveButton("Ouvrir",(d,n)->{if(current2jContext(testRequest,cancelled))askLastPost(testRequest,cancelled,"DDBR5501 purge");}).setNegativeButton("Terminer",null).show();if(test.action==Mems2jWorkshop.Action.STEPPER_CIRCUIT&&!result.interrupted&&!result.uncertain()&&stop==cancelled&&!cancelled.get())offerStepperLastPost(testRequest,cancelled);if(result.schedulerReady&&!result.uncertain()&&stop==cancelled&&!cancelled.get())offerSchedulerTarget(testRequest,cancelled,result);if(result.initialComplete&&!result.uncertain()&&stop==cancelled&&!cancelled.get())offerInitialFollowUp(testRequest,cancelled,result);if(result.guidance!=null&&!result.uncertain()&&stop==cancelled&&!cancelled.get())offerLastPost(testRequest,cancelled,result.guidance);});
                                if(result.uncertain())throw new IOException("Test atelier 2J non confirmé ; reconnexion manuelle requise");
                                if(result.mustClose()){reason="Fin de session 2J demandée · reconnexion manuelle";break;}
                            }
                            Thread.sleep(250);
                        }
                    }
                }else if(selectedFamily==4){
                    try(Lucas5AsSession ecu=new Lucas5AsSession(link,cancelled::get,journal)){
                        String first=ecu.connect();
                        Lucas5AsStatusSample initial5as=ecu.lastStatus();journal.sample(familyName,initial5as.receivedAtMs,initial5as.values());journal.diagnostic(initial5as.receivedAtMs,first);journal.identity("Dialogue normal Lucas 5AS confirmé ; identité éventuelle dans la lecture d’état");
                        connected(cancelled,4,first,"Lucas 5AS / USB");
                        post(()->{if(!cancelled.get()){show5asTable(initial5as);config5asReady=true;update5asConfiguration();}});
                        Lucas5AsInputObservation observe5as=null;
                        Lucas5AsPlipMonitor plipMonitor=null;
                        try{while(!cancelled.get()){
                            Lucas5AsLockCycle.Output lockOutput=lock5asRequest.getAndSet(null);
                            if(lockOutput!=null){
                                boolean sent=ecu.startLockOutput(lockOutput,lock5asEnd::get);
                                boolean possible=ecu.activeLockOutput()!=null;
                                String note=lockOutput+" : "+(sent?"START transmis ; STOP manuel nécessaire.":"START annulé ou incertain ; "+(possible?"STOP nécessaire.":"contrôler l’état physique."));
                                journal.accept(note);journal.outcome(note);
                                post(()->{
                                    if(cancelled.get()||lock5asRequested!=lock5asRequest)return;
                                    lock5asWaiting=false;lock5asActive=possible;lock5asStatus.setText(getString(lockTextId(lockOutput))+" : "+getString(sent?R.string.lock_started:possible?R.string.lock_uncertain:R.string.lock_start_uncertain));
                                    if(possible){setFamilyStatus(4,"Verrouillage",ORANGE,"Lectures normales suspendues");auxData[0].setText("STOP manuel nécessaire");show5asTable(null);}
                                    else getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                                    update5asConfiguration();
                                });
                            }
                            if(lock5asEnd.getAndSet(false)&&ecu.activeLockOutput()!=null){
                                boolean sent=ecu.stopLockOutput();
                                String note=sent?"STOP transmis ; contrôler physiquement l’arrêt.":"STOP incertain ; réessayer Arrêter et sécuriser physiquement la sortie.";
                                journal.accept(note);journal.outcome(note);
                                if(sent&&!cancelled.get()){
                                    Lucas5AsStatusSample fresh=ecu.readStatusSample();journal.sample(familyName,fresh.receivedAtMs,fresh.values());journal.diagnostic(fresh.receivedAtMs,fresh.describe());
                                    post(()->{
                                        if(cancelled.get()||lock5asRequested!=lock5asRequest)return;
                                        lock5asWaiting=false;lock5asActive=false;lock5asStatus.setText(getString(R.string.lock_stopped));auxData[0].setText(fresh.describe());show5asTable(fresh);
                                        setFamilyStatus(4,getString(R.string.state_connected),GREEN,"Lucas 5AS / USB — lecture normale reçue");
                                        getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);update5asConfiguration();
                                    });
                                }else if(!cancelled.get())post(()->{if(lock5asRequested==lock5asRequest){lock5asWaiting=false;lock5asActive=true;lock5asStatus.setText(getString(R.string.lock_uncertain));update5asConfiguration();}});
                            }
                            if(ecu.activeLockOutput()!=null){Thread.sleep(100);continue;}
                            if(learn5asStart.getAndSet(false)){
                                boolean sent=ecu.startLearning();
                                String note=sent?"Démarrage transmis ; suivre la procédure constructeur pour toutes les télécommandes compatibles, puis terminer. Association non confirmée.":"Démarrage incertain ; le 5AS peut avoir reçu la commande. Ne pas redémarrer. Utiliser Terminer.";
                                journal.accept("APPRENTISSAGE 5AS "+note);journal.outcome("APPRENTISSAGE 5AS "+note);
                                boolean possible=ecu.learningPossiblyActive();
                                post(()->{
                                    if(cancelled.get()||learning5asStartRequest!=learn5asStart)return;
                                    learning5asWaiting=false;learning5asActive=possible;learning5asStatus.setText(note);auxData[0].setText("Lectures d’état suspendues");show5asTable(null);
                                    setFamilyStatus(4,"Apprentissage",ORANGE,"Transmission uniquement — état non confirmé");update5asConfiguration();
                                });
                            }
                            if(learn5asFinish.getAndSet(false)){
                                boolean sent=ecu.finishLearning();
                                String note=sent?"Commande de fin transmise. Vérifier chaque télécommande physiquement ; association non confirmée.":"Fin incertaine ; réessayer Terminer ou déconnecter pour tenter la sortie.";
                                journal.accept("APPRENTISSAGE 5AS "+note);journal.outcome("APPRENTISSAGE 5AS "+note);
                                if(sent&&!cancelled.get()){
                                    Lucas5AsStatusSample fresh5as=ecu.readStatusSample();
                                    journal.sample(familyName,fresh5as.receivedAtMs,fresh5as.values());journal.diagnostic(fresh5as.receivedAtMs,fresh5as.describe());
                                    post(()->{
                                        if(cancelled.get()||learning5asFinishRequest!=learn5asFinish)return;
                                        learning5asWaiting=false;learning5asActive=false;learning5asStatus.setText(note);auxData[0].setText(fresh5as.describe());show5asTable(fresh5as);
                                        setFamilyStatus(4,getString(R.string.state_connected),GREEN,"Lucas 5AS / USB — lecture normale reçue");update5asConfiguration();
                                    });
                                }else if(!cancelled.get())post(()->{
                                    if(learning5asFinishRequest!=learn5asFinish)return;
                                    learning5asWaiting=false;learning5asActive=true;learning5asStatus.setText(note);update5asConfiguration();
                                });
                            }
                            if(ecu.learningPossiblyActive()){Thread.sleep(150);continue;}
                            Lucas5AsPlipMonitor.Command plipCommand=plip5asRequest.getAndSet(null);
                            if(plipCommand!=null){
                                if(plipCommand==Lucas5AsPlipMonitor.Command.START)plipMonitor=new Lucas5AsPlipMonitor();
                                else if(plipCommand==Lucas5AsPlipMonitor.Command.RESET&&plipMonitor!=null)plipMonitor.reset();
                                String note=plipMonitor==null?"Contrôle inactif":plipMonitor.describe(plipCommand==Lucas5AsPlipMonitor.Command.STOP?"contrôle arrêté":plipCommand==Lucas5AsPlipMonitor.Command.RESET?"compteurs locaux remis à zéro":"contrôle en cours");
                                String display=plipMonitor==null?getString(R.string.plip_inactive):localizedPlip(plipMonitor,plipCommand==Lucas5AsPlipMonitor.Command.STOP?R.string.plip_stopped:R.string.plip_running);
                                String[][] snapshot=plipSnapshot(plipMonitor);
                                if(plipCommand==Lucas5AsPlipMonitor.Command.STOP){journal.accept(note);journal.outcome(note);plipMonitor=null;}
                                else journal.accept(note);
                                final boolean watching=plipMonitor!=null;
                                post(()->{
                                    if(cancelled.get()||plip5asRequested!=plip5asRequest)return;
                                    plip5asWaiting=false;plip5asActive=watching;plip5asStatus.setText(display);showPlipTable(snapshot);update5asConfiguration();
                                });
                            }
                            Lucas5AsStatusSample.Input chosen=observe5asRequest.getAndSet(null);
                            if(chosen!=null){observe5as=new Lucas5AsInputObservation(chosen,Wire.now());journal.accept("OBSERVATION 5AS "+chosen.label+" : début");}
                            FiveAsRead read5as=config5asRequest.getAndSet(null);
                            if(read5as!=null){
                                post(()->{if(!cancelled.get()){setFamilyStatus(4,"Configuration",ORANGE,"Lecture exclusive USB");auxData[0].setText("Lecture d’état suspendue");show5asTable(null);}});
                                Lucas5AsSession.ConfigurationResult result=ecu.readConfiguration();
                                Lucas5AsNamedSettings actual5as=result.configuration==null?null:result.configuration.namedSettings();
                                String inspection5as=describe5asRead(read5as,actual5as);
                                journal.accept("CONFIGURATION 5AS "+result.message+inspection5as);journal.outcome("CONFIGURATION 5AS "+result.message+inspection5as);
                                Lucas5AsStatusSample recovered5as=ecu.lastStatus();if(recovered5as!=null){journal.sample(familyName,recovered5as.receivedAtMs,recovered5as.values());journal.diagnostic(recovered5as.receivedAtMs,recovered5as.describe());}
                                String saved=result.configuration==null?"":journal.save5asSettings(result.configuration)?"\nSauvegarde des six paramètres dans la session.":"\nSauvegarde locale impossible.";
                                post(()->{
                                    if(cancelled.get()||config5asRequested!=config5asRequest)return;
                                    config5asStatus.setText(result.message+saved+inspection5as);auxData[0].setText(result.normalStatus);show5asTable(recovered5as);
                                    setFamilyStatus(4,getString(R.string.state_connected),GREEN,"Lucas 5AS / USB — état normal rétabli");
                                    config5asVerified=result.configuration==null?null:result.configuration.namedSettings();
                                    config5asWaiting=false;config5asReady=true;update5asConfiguration();
                                });
                            }
                            Named5asChange change5as=config5asApplyRequest.getAndSet(null);
                            if(change5as!=null&&!cancelled.get()){
                                String backup=journal.save5asPreparation(change5as.original,change5as.target);
                                if(backup==null){
                                    String message="Sauvegarde originale et cible incomplète ; aucune écriture envoyée.";
                                    journal.accept(message);journal.outcome(message);
                                    post(()->{
                                        if(cancelled.get()||config5asApplyRequested!=config5asApplyRequest)return;
                                        config5asStatus.setText(message);config5asWaiting=false;config5asApplyWaiting=false;config5asReady=true;update5asConfiguration();
                                    });
                                }else{
                                    String intent="APPLICATION 5AS demandée ; paire de documents avant/cible "+backup+" ; cible : "+change5as.source+"\n"+change5as.original.differencesTo(change5as.target);
                                    journal.accept(intent);journal.outcome(intent);
                                    post(()->{if(!cancelled.get()){setFamilyStatus(4,"Configuration",ORANGE,"Application des paramètres nommés");auxData[0].setText("Lecture d’état suspendue");show5asTable(null);}});
                                    Lucas5AsSession.ApplyConfigurationResult applied;
                                    try{applied=ecu.applyConfiguration(change5as.original,change5as.target);}
                                    catch(IOException interrupted){journal.outcome("Application interrompue ; résultat non confirmé : "+interrupted.getMessage());throw interrupted;}
                                    String saved=applied.confirmed==null?"":journal.save5asNamedSettings(applied.confirmed)?"\nConfiguration confirmée sauvegardée.":"\nÉchec de sauvegarde du nouvel état confirmé.";
                                    String message=applied.result.describe()+"\nRetour normal confirmé. Référence : "+backup+saved+"\nRelire avant toute nouvelle modification.";
                                    journal.accept(message);journal.outcome(message);
                                    Lucas5AsStatusSample normal5as=ecu.lastStatus();
                                    if(normal5as!=null){journal.sample(familyName,normal5as.receivedAtMs,normal5as.values());journal.diagnostic(normal5as.receivedAtMs,normal5as.describe());}
                                    post(()->{
                                        if(cancelled.get()||config5asApplyRequested!=config5asApplyRequest)return;
                                        config5asStatus.setText(message);auxData[0].setText(applied.normalStatus);show5asTable(normal5as);
                                        setFamilyStatus(4,getString(R.string.state_connected),GREEN,"Lucas 5AS / USB — état normal rétabli");
                                        config5asWaiting=false;config5asApplyWaiting=false;config5asReady=true;update5asConfiguration();
                                    });
                                }
                            }
                            Lucas5AsOutput output=output5asRequest.getAndSet(null);
                            if(output!=null&&!cancelled.get()){
                                post(()->{if(!cancelled.get()&&!output5asAbort.get())output5asStatus.setText("Essai "+output+" — 900 ms nominales");});
                                String outcome=ecu.pulseOutput(output,output5asAbort::get);
                                journal.accept("SORTIE 5AS "+outcome);journal.outcome("SORTIE 5AS "+outcome);
                                Lucas5AsStatusSample after5as=ecu.readStatusSample();journal.sample(familyName,after5as.receivedAtMs,after5as.values());String fresh=after5as.describe();journal.diagnostic(after5as.receivedAtMs,fresh);
                                post(()->{
                                    if(cancelled.get()||output5asRequested!=output5asRequest)return;
                                    output5asStatus.setText(outcome);auxData[0].setText(fresh);show5asTable(after5as);output5asWaiting=false;update5asConfiguration();
                                });
                            }
                            Thread.sleep(800);if(cancelled.get())break;
                            boolean manualRead=manual5asRequest.getAndSet(false);if(!manualRead&&!live5asPoll.get()&&plipMonitor==null&&observe5as==null)continue;
                            Lucas5AsStatusSample status5as=ecu.readStatusSample();String data=status5as.describe();journal.accept(data);journal.sample(familyName,status5as.receivedAtMs,status5as.values());journal.diagnostic(status5as.receivedAtMs,data);
                            post(()->{if(!cancelled.get()&&manual5asRequested==manual5asRequest){if(!config5asWaiting){auxData[0].setText(data);show5asTable(status5as);}if(manualRead){manual5asWaiting=false;update5asConfiguration();}live5asStatus.setText(getString(live5asPoll.get()?R.string.fiveas_live:R.string.fiveas_paused)+" · "+new java.text.SimpleDateFormat("HH:mm:ss",java.util.Locale.getDefault()).format(new java.util.Date(status5as.receivedAtMs)));}});
                            if(plipMonitor!=null){
                                plipMonitor.observe(status5as);String plipText=localizedPlip(plipMonitor,R.string.plip_running);String[][] snapshot=plipSnapshot(plipMonitor);
                                post(()->{if(!cancelled.get()&&plip5asRequested==plip5asRequest&&plip5asActive&&!plip5asWaiting){plip5asStatus.setText(plipText);showPlipTable(snapshot);}});
                            }
                            if(observe5as!=null){
                                long now=Wire.now();boolean ended=observe5asDone.get()||observe5as.expired(now);
                                if(!observe5asDone.get())observe5as.observe(status5as,now);
                                String note=observe5as.describe(ended?(observe5asDone.get()?"fin opérateur":"fenêtre terminée"):"observation en cours");
                                if(ended){journal.accept("OBSERVATION 5AS "+note);journal.outcome("OBSERVATION 5AS "+note);observe5as=null;}
                                post(()->{
                                    if(cancelled.get()||observe5asRequested!=observe5asRequest)return;
                                    observe5asStatus.setText(note);if(ended){observe5asWaiting=false;update5asConfiguration();}
                                });
                            }
                        }}finally{
                            if(ecu.activeLockOutput()!=null){boolean sent=ecu.stopLockOutput();String note=sent?"STOP verrouillage transmis à la fermeture ; vérifier physiquement.":"STOP verrouillage incertain à la fermeture ; sécuriser physiquement la sortie.";journal.accept(note);journal.outcome(note);post(()->lock5asStatus.setText(note));}
                            if(plipMonitor!=null){String result=plipMonitor.describe("contrôle interrompu"),display=localizedPlip(plipMonitor,R.string.plip_interrupted);journal.accept(result);journal.outcome(result);post(()->plip5asStatus.setText(display));}
                            if(observe5as!=null){String interrupted=observe5as.describe("interrompue");journal.accept("OBSERVATION 5AS "+interrupted);journal.outcome("OBSERVATION 5AS "+interrupted);}
                            if(ecu.learningPossiblyActive()){
                                boolean sent=ecu.finishLearning();String note=sent?"Fin transmise lors de la fermeture ; association non confirmée.":"Fin incertaine lors de la fermeture ; nouvelle tentative de sortie à la clôture du port.";
                                journal.accept("APPRENTISSAGE 5AS "+note);journal.outcome("APPRENTISSAGE 5AS "+note);
                            }
                        }
                    }
                }else{
                    try(Rc5Session ecu=new Rc5Session(link,cancelled::get,journal)){
                        String id=ecu.connect();journal.identity(id);Rc5Identification first=ecu.identification();
                        connected(cancelled,5,"--","SRS RC5/EC5 / USB");
                        post(()->{if(!cancelled.get())rc5IdentityView.setText(first==null?getString(R.string.rc5_no_identity):rc5IdentificationText(first));});
                        int missed=0;
                        while(!cancelled.get()){
                            if(rc5Request.getAndSet(false)){
                                Rc5Clear.Result result=ecu.clearFaults();String message=result.description();journal.accept("SRS "+message);journal.outcome("SRS "+message);
                                if(result.after!=null)journal.diagnostic(System.currentTimeMillis(),result.after.describe());
                                post(()->{
                                    if(rc5ClearRequested!=rc5Request||cancelled.get())return;
                                    if(result.after!=null)setFamilyStatus(5,getString(R.string.state_connected),GREEN,"SRS RC5/EC5 / USB");
                                    rc5ClearStatus.setText(rc5ClearUi(result));rc5ClearWaiting=false;rc5Busy=false;rc5ClearReady=!result.uncertain()&&result.after!=null&&result.after.complete;
                                    // A pre-read may be shown only when no erase was sent; never reuse it as a post-erase result.
                                    Rc5Diagnostic.Report displayed=result.after!=null?result.after:!result.attempted?result.before:null;
                                    showRc5Table(displayed);auxData[1].setText(displayed==null?getString(R.string.rc5_no_reread):Rc5Diagnostic.localized(displayed,key->Rc5Text.label(this,key)));
                                    rc5ReadStatus.setText(getString(displayed!=null&&displayed.complete?R.string.rc5_read_complete:R.string.rc5_read_unconfirmed));updateRc5Clear();
                                });
                                if(result.uncertain())throw new IOException("Effacement SRS non confirmé");
                                if(result.before!=null||result.after!=null)missed=0;
                            }else if(rc5Identify.getAndSet(false)){
                                Rc5Identification fresh=null;
                                try{fresh=ecu.readIdentification();journal.identity(fresh.describe());missed=0;}
                                catch(java.net.SocketTimeoutException e){journal.identity("Identification EE non confirmée");}
                                Rc5Identification observed=fresh;
                                post(()->{
                                    if(cancelled.get())return;
                                    if(observed!=null)setFamilyStatus(5,getString(R.string.state_connected),GREEN,"SRS RC5/EC5 / USB");
                                    rc5IdentityView.setText(observed==null?getString(R.string.rc5_no_identity):rc5IdentificationText(observed));
                                    showRc5Table(null);auxData[1].setText(getString(R.string.rc5_request_faults));rc5ReadStatus.setText(getString(R.string.rc5_request_faults));rc5ClearReady=false;rc5Busy=false;updateRc5Clear();
                                });
                            }else if(rc5Read.getAndSet(false)){
                                Rc5Diagnostic.Report report=null;
                                try{report=ecu.readReport();journal.accept(report.describe());journal.diagnostic(System.currentTimeMillis(),report.describe());missed=0;}
                                catch(java.net.SocketTimeoutException e){journal.diagnostic(System.currentTimeMillis(),"Lecture 33 non confirmée");}
                                Rc5Diagnostic.Report observed=report;
                                post(()->{
                                    if(cancelled.get())return;
                                    if(observed!=null)setFamilyStatus(5,getString(R.string.state_connected),GREEN,"SRS RC5/EC5 / USB");
                                    showRc5Table(observed);auxData[1].setText(observed==null?getString(R.string.rc5_read_unconfirmed):Rc5Diagnostic.localized(observed,key->Rc5Text.label(this,key)));
                                    rc5ReadStatus.setText(getString(observed!=null&&observed.complete?R.string.rc5_read_complete:R.string.rc5_read_unconfirmed));
                                    rc5ClearReady=observed!=null&&observed.complete;rc5Busy=false;updateRc5Clear();
                                });
                            }else{
                                boolean ok=ecu.ping();
                                if(ok){if(missed>0)post(()->{if(!cancelled.get()){setFamilyStatus(5,getString(R.string.state_connected),GREEN,"SRS RC5/EC5 / USB");updateRc5Clear();}});missed=0;}
                                else{
                                    missed++;post(()->{if(!cancelled.get()){setFamilyStatus(5,getString(R.string.rc5_link_pending),ORANGE,"SRS RC5/EC5 / USB");rc5ClearReady=false;rc5ReadStatus.setText(getString(R.string.rc5_request_faults));updateRc5Clear();}});
                                    if(missed>=2)throw new IOException("Deux pings SRS non confirmés");
                                }
                            }
                            Thread.sleep(500);
                        }
                    }
                }
            }catch(InterruptedException e){Thread.currentThread().interrupt();reason=getString(R.string.stop_requested);}
            catch(IOException e){dialogueLoss=!cancelled.get();reason=cancelled.get()?getString(R.string.stop_requested):"Échange interrompu : "+e.getMessage();}
            catch(RuntimeException e){reason=cancelled.get()?getString(R.string.stop_requested):"Échange interrompu : "+e.getMessage();}
            finally{
                lastClosed=Wire.now();
                if(rosco){contactCycle.closed(dialogueLoss,lastClosed);for(String note:contactCycle.drainNotes())journal.accept(note);}
                observation.close();for(String note:observation.drainNotes())journal.accept("CAPTEURS "+note);
                journal.accept(reason);journal.ending(reason);journal.close();
                currentJournal=null;
                final String result=reason+(journal.error()==null?" · Journal "+journal.directory().getName():" · Erreur journal : "+journal.error());
                post(()->{recordingReady=false;recordingBusy=false;refreshFileToolbar();active=false;activeDevice=-1;resetInteractiveOnClose();if(selectedFamily==2&&workshop2jWaiting){workshop2jStatus.setText("Test interrompu ; état final non confirmé");if(workshop2jRunning!=null&&workshop2jRunning.security())engineSecurityStatus.setText(getString(R.string.engine_5as_interrupted));}if(selectedFamily==2&&settings2jWaiting)settings2jStatus.setText("Demande interrompue ; état final non confirmé");if(selectedFamily==2&&clear2jWaiting)clear2jStatus.setText("Demande interrompue ; effacement non confirmé");if(selectedFamily==3&&clear3Waiting)clear3Status.setText("Demande interrompue ; effacement non confirmé");if(selectedFamily==3&&workshop3Waiting)workshop3Status.setText("Observation interrompue");if(selectedFamily==4&&(learning5asActive||learning5asWaiting))learning5asStatus.setText("Cycle interrompu ; état final et association non confirmés. Vérifier le boîtier et les télécommandes.");if(selectedFamily==4&&observe5asWaiting)observe5asStatus.setText("Observation interrompue ; voir journal");if(selectedFamily==4&&output5asWaiting)output5asStatus.setText("Essai interrompu ; état physique et arrêt non confirmés");if(selectedFamily==4&&config5asWaiting)config5asStatus.setText(config5asApplyWaiting?"Application interrompue ; état final non confirmé. Reconnecter et relire, sans répétition automatique.":"Lecture interrompue ; configuration non confirmée");if(selectedFamily==5&&rc5ClearWaiting)rc5ClearStatus.setText("Demande interrompue ; effacement non confirmé");if(rosco&&clearWaiting)clearStatus.setText("Demande interrompue ; effacement non confirmé");if(rosco&&workshopWaiting)workshopStatus.setText("Test interrompu ; état final non confirmé");clearFamily(selectedFamily);if(rosco)sensorStatus.setText(observation.status());setFamilyStatus(selectedFamily,getString(R.string.state_disconnected),GREY,result);activeFamily=-1;refreshAdapters();refreshContactCycle();updateRoscoActions();});
            }
        });
    }
    private void connected(AtomicBoolean cancelled,int selectedFamily,String id,String name){
        post(()->{if(!cancelled.get()){recordingReady=true;refreshFileToolbar();if(selectedFamily<4)identity.setText(getString(R.string.ecu_identity,id));else auxData[selectedFamily-4].setText(id);setFamilyStatus(selectedFamily,getString(R.string.state_connected),GREEN,name);if(selectedFamily==2){interactiveSessionReady=true;updateInteractiveControls();}}});
    }
    private void post(Runnable action){runOnUiThread(()->{if(!destroyed)action.run();});}
    private void showValues(Map<String,Double> values){showValues(values,live);}
    private void showValues(Map<String,Double> values,Map<String,TextView> target){
        for(Map.Entry<String,TextView> pair:target.entrySet()){
            TextView t=pair.getValue();Double value=values.get(pair.getKey());
            String canonicalUnit=String.valueOf(t.getTag());boolean fahrenheit=AppPreferences.fahrenheit(this);
            String unit=AppPreferences.displayUnit(canonicalUnit,fahrenheit);
            Double shown=value==null?null:AppPreferences.displayValue(value,canonicalUnit,fahrenheit);
            int precision=Mems2jRamMeasurements.precision(pair.getKey());
            String format=precision>=0?"%."+precision+"f %s":Math.abs(shown==null?0:shown-Math.rint(shown))<1e-8?"%.0f %s":"%.1f %s";
            t.setText(shown==null?"-- "+unit:String.format(Locale.FRANCE,format,shown,unit));
        }
        if(target==live){parityValues.clear();parityValues.putAll(values);}
        refreshParityReadouts();
    }
    private void showKwpSample(KwpSample sample){
        if(desktopEnginePages!=null)desktopEnginePages.sample(sample.values(),sample.receivedAtMs,sample.identityReport(),false,currentPage==SETTINGS,currentPage==INJECTION);
        showValues(sample.values());if(engineInstruments!=null)engineInstruments.setSample(sample.values(),sample.receivedAtMs);plotLive(sample.receivedAtMs,sample.values());
        if(activeFamily==2){replacementRom=sample.consistentRom();showValues(sample.values(),live2j);if(ram2jStatus!=null&&sample.ramGroup()==mems2jGroup.get())ram2jStatus.setText(sample.ramStatus());if(!sample.identityReport().isEmpty())identity.setText(getString(R.string.ecu_identity,sample.identityReport()));}
        if(activeFamily==3&&!sample.mems3VinReport().isEmpty())mems3Vin.setText(sample.mems3VinReport());
        raw.setText(sample.evidence());refreshParityReadouts();
        if(activeFamily!=2&&activeFamily!=3||activeFamily==2&&!clear2jWaiting&&!(settings2jWaiting&&settings2jAffectsFaults)||activeFamily==3&&!clear3Waiting){
            kwpFaults.setText(sample.faults());
            KwpDtc.Result report=activeFamily==3?KwpDtc.mems3(sample.faultPayload()):KwpDtc.mems2j(sample.faultPayload());
            setFaultIndicator(!report.received?GREY:report.recognized>0?RED:report.complete&&!report.unknown?GREEN:ORANGE);
            if(activeFamily==2?faultAlertHistory.observeKwp2j(sample.faultPayload()):activeFamily==3&&faultAlertHistory.observeKwp3(sample.faultPayload()))notifyNewFault();
        }
        if(activeFamily==3){clear3Ready=true;update3Controls();}
        if(activeFamily==2){clear2jReady=Mems2jFaultClear.complete(sample.faultPayload());settings2jReady=!sample.values().isEmpty();workshop2jReady=settings2jReady;update2jControls();if(settings2jWaiting)show2jAdaptations(null);}
    }
    private void update2jControls(){
        boolean free=active&&activeFamily==2&&stop!=null&&!stop.get()&&!clear2jWaiting&&!settings2jWaiting&&!workshop2jWaiting&&!interactiveWaiting;
        updateInteractiveControls();
        clear2j.setEnabled(free&&clear2jReady);settings2jButton.setEnabled(free&&settings2jReady);settings2jSelector.setEnabled(free);workshop2jButton.setEnabled(free&&workshop2jReady);workshop2jSelector.setEnabled(free);workshop2jStopButton.setEnabled(active&&activeFamily==2&&workshop2jWaiting&&workshop2jCancel!=null&&!workshop2jCancel.get());
        if(engineSecurityButton!=null){
            engineSecurityButton.setEnabled(free&&workshop2jReady);refreshReplacement(free&&workshop2jReady);
            engineSecurityStop.setEnabled(active&&activeFamily==2&&workshop2jWaiting&&workshop2jRunning!=null&&workshop2jRunning.security()&&workshop2jCancel!=null&&!workshop2jCancel.get());
        }
        boolean finishing=active&&activeFamily==2&&workshop2jWaiting&&workshop2jRunning!=null&&workshop2jRunning.operatorFinish()&&(workshop2jRunning!=Mems2jWorkshop.Action.WARM_GUIDED||workshop2jRunningRequest!=null&&Mems2jWarmGuided.b5(workshop2jRunningRequest.channel));
        workshop2jFinishButton.setText(workshop2jRunning!=null&&workshop2jRunning.restartLink()?(workshop2jRunningRequest!=null&&workshop2jRunningRequest.restartGate.stage()==1?"Contact OFF confirmé":"Contact II confirmé — réinitialiser"):workshop2jRunning==Mems2jWorkshop.Action.CRANK?"Rotation réelle confirmée — terminer":workshop2jRunning==Mems2jWorkshop.Action.AC_SWITCH?"Climatisation coupée — confirmer":workshop2jRunning==Mems2jWorkshop.Action.LAMBDA?"Terminer l’observation":workshop2jRunning==Mems2jWorkshop.Action.IDLE_B5||workshop2jRunning==Mems2jWorkshop.Action.WARM_GUIDED?"Terminer le réglage":getString(R.string.cycle_done));
        workshop2jFinishButton.setVisibility(finishing?View.VISIBLE:View.GONE);workshop2jFinishButton.setEnabled(finishing&&workshop2jFinishReady&&workshop2jFinish!=null&&!workshop2jFinish.get()&&!workshop2jCancel.get());
        refreshDesktopEngineActions();refreshParityActions();
    }
    private void show2jAdaptations(byte[] payload){
        Map<String,Double> values=new LinkedHashMap<>();
        Mems2jMeasurements.decode(0x3a,payload,values);
        if(desktopEnginePages!=null)desktopEnginePages.adaptations(values);
        for(String key:new String[]{"ignition_correction_deg","idle_target_correction_rpm","injection_adaptation_us","injection_adaptation2_us"}){
            TextView target=live2j.get(key);if(target==null)continue;Double value=values.get(key);
            target.setText(value==null?"-- "+target.getTag():String.format(Locale.FRANCE,"%.1f %s",value,target.getTag()));
        }
    }
    private void askMems2jWorkshop(){
        if(!workshop2jButton.isEnabled()||workshop2jRequested==null||stop==null||stop.get())return;
        askMems2jWorkshop((Mems2jWorkshop.Action)workshop2jSelector.getSelectedItem());
    }
    private void askMems2jWorkshop(Mems2jWorkshop.Action action){
        if(action==null||!workshop2jButton.isEnabled()||workshop2jRequested==null||stop==null||stop.get())return;
        AtomicReference<Mems2jWorkshop.Request> request=workshop2jRequested;AtomicBoolean token=stop;
        if(action==Mems2jWorkshop.Action.SECURITY_SIGNAL){
            new android.app.AlertDialog.Builder(this).setTitle("Contrôle du signal 5AS").setItems(new String[]{"Contrôle direct","Après armement par la télécommande associée","Après désarmement par la télécommande associée"},(d,i)->{
                if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirm2jSecurity(request,token,new Mems2jWorkshop.Request(action,0,i));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.SECURITY_ASSOCIATE){askReplacement();return;}
        if(action==Mems2jWorkshop.Action.SUBSYSTEM_MENU){askSubsystem(request,token);return;}
        if(action==Mems2jWorkshop.Action.SCHEDULER_K){
            new android.app.AlertDialog.Builder(this).setTitle("DDBR8002 — sélection manuelle").setItems(Mems2jSchedulerMenu.labels(),(d,index)->{
                if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
                Mems2jSchedulerMenu item=Mems2jSchedulerMenu.values()[index];
                if(item.kIndex>=0){
                    Runnable next=()->{if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,item.kIndex));};
                    if(item==Mems2jSchedulerMenu.AC)new android.app.AlertDialog.Builder(this).setTitle("Climatisation réellement équipée ?").setPositiveButton("Oui",(a,n)->next.run()).setNegativeButton("Non / arrêter",null).show();else next.run();
                }else if(item==Mems2jSchedulerMenu.PUMP_CURRENT){
                    new android.app.AlertDialog.Builder(this).setTitle("Pompe carburant — véhicule réel").setItems(Mems2jCurrent.PROFILES,(a,profile)->{
                        if(current2jContext(request,token)&&workshop2jButton.isEnabled())enterMems2jBaseline(request,token,profile,0,false);
                    }).setNegativeButton("Annuler",null).show();
                }else askMems2jWorkshop(item.direct);
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.IDLE_CORRECTION){
            new android.app.AlertDialog.Builder(this).setTitle("Boîte de vitesses réellement équipée — DDBR5202").setItems(Mems2jIdleCorrection.GEARBOX,(d,gearbox)->{
                if(!current2jContext(request,token))return;
                new android.app.AlertDialog.Builder(this).setTitle("Correction absolue du régime").setItems(Mems2jIdleCorrection.options(gearbox),(d2,i)->{
                    if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,gearbox,i*25));
                }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.WARM_GUIDED){
            new android.app.AlertDialog.Builder(this).setTitle("Motorisation réelle — parcours moteur chaud").setItems(Mems2jVehicleReferences.PROFILES,(d,profile)->{
                if(!current2jContext(request,token))return;
                String[] targets=Arrays.copyOf(Mems2jWarmGuided.TARGETS,profile==2?4:5);
                new android.app.AlertDialog.Builder(this).setTitle("Test final DDBR2907").setItems(targets,(d2,target)->{
                    if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmWarmTarget(request,token,profile,target);
                }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.REFERENCE_3902){
            new android.app.AlertDialog.Builder(this).setTitle("Motorisation réelle — DDBR3902").setItems(Mems2jVehicleReferences.PROFILES,(d,profile)->{
                if(!current2jContext(request,token))return;
                new android.app.AlertDialog.Builder(this).setTitle("Kilométrage constructeur (miles)").setItems(Mems2jVehicleReferences.BANDS,(d2,band)->{
                    if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,profile,band));
                }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.CRUISE_EXTERNAL){askCruiseExternal(request,token);return;}
        if(action==Mems2jWorkshop.Action.STEPPER_CIRCUIT){askStepperCircuit(request,token);return;}
        if(action==Mems2jWorkshop.Action.LASTPOST_REPORT){
            String[] circuits=Arrays.copyOf(Mems2jFaultGuidance.CIRCUITS,Mems2jFaultGuidance.CIRCUITS.length+1);circuits[circuits.length-1]="Autre circuit selon schéma";
            new android.app.AlertDialog.Builder(this).setTitle("Circuit des mesures externes").setItems(circuits,(d,i)->{if(current2jContext(request,token))askLastPost(request,token,circuits[i]);}).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.FAULT_GUIDANCE){
            new android.app.AlertDialog.Builder(this).setTitle("Circuit à orienter — DDBR3600").setItems(Mems2jFaultGuidance.CIRCUITS,(d,index)->{
                if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,index));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action.valveSequence()){confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,0));return;}
        if(action.pulseSequence()){askPulseSequence(request,token,action);return;}
        if(action==Mems2jWorkshop.Action.CURRENT_TEST||action==Mems2jWorkshop.Action.CURRENT_GUIDED){askMems2jCurrent(request,token,action==Mems2jWorkshop.Action.CURRENT_GUIDED);return;}
        if(action==Mems2jWorkshop.Action.IAC_ABSOLUTE||action==Mems2jWorkshop.Action.IAC_RENEW_ABSOLUTE){
            android.widget.EditText target=new android.widget.EditText(this);target.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);target.setHint("Nombre entier de demi-pas");
            android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Cible absolue estimée en demi-pas")
                .setMessage("Consulter d’abord la course calibrée avec Observer moteur pas à pas. 2 demi-pas = 1 pas. Le logiciel relit la calibration avant toute commande. Essai court sans maintien.")
                .setView(target).setNegativeButton("Annuler",null).setPositiveButton("Suivant",null).create();
            dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
                int halfSteps;try{halfSteps=Integer.parseInt(target.getText().toString().trim());}catch(NumberFormatException e){target.setError("Saisir un entier");return;}
                if(halfSteps<0||halfSteps>32767){target.setError("Valeur hors plage numérique");return;}
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get()){
                    dialog.dismiss();confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,halfSteps));
                }else dialog.dismiss();
            }));dialog.show();return;
        }
        if(action==Mems2jWorkshop.Action.IAC_QUARTER||action==Mems2jWorkshop.Action.IAC_MAINTAIN){
            new android.app.AlertDialog.Builder(this).setTitle(action==Mems2jWorkshop.Action.IAC_MAINTAIN?"Fraction de course calibrée (maintien)":"Fraction de course calibrée (sans maintien)").setItems(new String[]{"0 %","25 %","50 %","75 %","100 %"},(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.IAC_MOVE||action==Mems2jWorkshop.Action.IAC_RENEW_RELATIVE){
            int[] deltas={-10,-5,-2,2,5,10};String[] choices={"−5 pas","−2,5 pas","−1 pas","+1 pas","+2,5 pas","+5 pas"};
            new android.app.AlertDialog.Builder(this).setTitle("Déplacement relatif demandé").setItems(choices,(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,deltas[i]));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.LAMBDA){
            new android.app.AlertDialog.Builder(this).setTitle("Moteur et sondes réellement équipés").setItems(new String[]{"4 cylindres — une sonde","6 cylindres — deux sondes"},(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,i==0?4:6,0));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.IDLE_STEPPER||action==Mems2jWorkshop.Action.IDLE_B5){
            boolean adjustment=action==Mems2jWorkshop.Action.IDLE_B5;
            String[] options=adjustment?new String[]{"Mini MPI","PR3 / MGF","Sans référence, uniquement si butée réglable confirmée"}:new String[]{"Mini MPI","PR3 / MGF","R17 / KV6","Limite de course manuelle (sans référence de position)"};
            new android.app.AlertDialog.Builder(this).setTitle("Véhicule réel — référence constructeur").setItems(options,(d,profile)->{
                if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
                if(profile==options.length-1){
                    if(adjustment){confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,0));return;}
                    int[] limits={13,25,50};new android.app.AlertDialog.Builder(this).setTitle("Limite de course documentée").setItems(new String[]{"13 pas","25 pas","50 pas"},(a,j)->{
                        if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,limits[j]));
                    }).setNegativeButton("Annuler",null).show();return;
                }
                new android.app.AlertDialog.Builder(this).setTitle("Kilométrage réel (miles)").setItems(Mems2jVehicleReferences.BANDS,(a,band)->{
                    if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,Mems2jVehicleReferences.encode(profile,band),adjustment?0:Mems2jVehicleReferences.stepLimit(profile)));
                }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action.thermal()){
            new android.app.AlertDialog.Builder(this).setTitle("Choisir le véhicule réellement équipé").setItems(Mems2jThermal.PROFILES,(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action==Mems2jWorkshop.Action.MAP){
            new android.app.AlertDialog.Builder(this).setTitle("Véhicule réel et kilométrage (mi)").setItems(Mems2jSensors.MAP_PROFILES,(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action.instrument()){
            if(action==Mems2jWorkshop.Action.TACH_CYCLE){confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,2000));return;}
            new android.app.AlertDialog.Builder(this).setTitle("Intervalle du cycle jauge température").setItems(new String[]{"2 secondes par phase","45 secondes par phase"},(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i==0?2000:45000));
            }).setNegativeButton("Annuler",null).show();return;
        }
        if(action.timed()){
            if(action==Mems2jWorkshop.Action.PURGE){
                String[] choices=new String[101];for(int i=0;i<choices.length;i++)choices[i]=i+" %";
                new android.app.AlertDialog.Builder(this).setTitle("Rapport cyclique de purge").setItems(choices,(d,i)->{if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i*100));}).setNegativeButton("Annuler",null).show();
            }else new android.app.AlertDialog.Builder(this).setTitle(action.label).setItems(new String[]{"Forcer arrêt","Forcer marche"},(d,i)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,i));
            }).setNegativeButton("Annuler",null).show();
            return;
        }
        if(!action.pulse()){confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,0,0));return;}
        new android.app.AlertDialog.Builder(this).setTitle("Topologie réellement équipée").setItems(new String[]{"4 cylindres","6 cylindres"},(d,i)->{
            if(!workshop2jButton.isEnabled()||request!=workshop2jRequested||token!=stop||token.get())return;
            int topology=i==0?4:6,limit=action==Mems2jWorkshop.Action.IGNITION?topology/2:topology;
            String[] channels=new String[limit];for(int j=0;j<limit;j++)channels[j]="Voie logique "+(j+1);
            new android.app.AlertDialog.Builder(this).setTitle(action.label).setItems(channels,(a,j)->{
                if(workshop2jButton.isEnabled()&&request==workshop2jRequested&&token==stop&&!token.get())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,topology,j+1));
            }).setNegativeButton("Annuler",null).show();
        }).setNegativeButton("Annuler",null).show();
    }
    private void confirmWarmTarget(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,int profile,int target){
        if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
        if(target==3||target==4){
            new android.app.AlertDialog.Builder(this).setTitle("Kilométrage réel du véhicule (miles)").setItems(Mems2jVehicleReferences.BANDS,(d,band)->{
                if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,profile,Mems2jWarmGuided.withMileage(target,band)));
            }).setNegativeButton("Annuler",null).show();
        }else confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,profile,target));
    }
    private void askSubsystem(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        new android.app.AlertDialog.Builder(this).setTitle("Sous-systèmes DDBR2907").setItems(Mems2jSubsystem.LABELS,(d,index)->{
            if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
            int k=Mems2jSubsystem.kIndex(index),warm=Mems2jSubsystem.warmIndex(index);
            if(k>=0){
                Runnable next=()->{if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.SCHEDULER_K,0,k));};
                if(index==1)new android.app.AlertDialog.Builder(this).setTitle("Climatisation réellement équipée ?").setPositiveButton("Oui",(a,n)->next.run()).setNegativeButton("Non / arrêter",null).show();else next.run();
                return;
            }
            if(warm!=-1){
                new android.app.AlertDialog.Builder(this).setTitle("Motorisation réelle — DDBR2907").setItems(Mems2jVehicleReferences.PROFILES,(d2,profile)->{
                    if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
                    if(warm==-2){
                        new android.app.AlertDialog.Builder(this).setTitle("Kilométrage constructeur (miles)").setItems(Mems2jVehicleReferences.BANDS,(d3,band)->{
                            if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(Mems2jWorkshop.Action.WARM_GUIDED,profile,band));
                        }).setNegativeButton("Annuler",null).show();return;
                    }
                    if(!Mems2jWarmGuided.valid(profile,warm)){new android.app.AlertDialog.Builder(this).setTitle("Butée réglable non prévue dans ce parcours pour ce profil").setPositiveButton("Terminer",null).show();return;}
                    confirmWarmTarget(request,token,profile,warm);
                }).setNegativeButton("Annuler",null).show();return;
            }
            Mems2jWorkshop.Action direct=Mems2jSubsystem.direct(index);
            if(direct==Mems2jWorkshop.Action.LAMBDA){
                new android.app.AlertDialog.Builder(this).setTitle("Sonde(s) lambda réellement équipée(s) ?").setPositiveButton("Oui",(a,n)->{if(current2jContext(request,token))askMems2jWorkshop(direct);}).setNegativeButton("Non / arrêter",null).show();
            }else if(direct==Mems2jWorkshop.Action.SELF_TEST_READ){
                new android.app.AlertDialog.Builder(this).setTitle("DDBR4406 — résultat ou checksum ROM").setItems(new String[]{"Lire résultat mémorisé","Demander checksum ROM C8"},(a,n)->{if(current2jContext(request,token))askMems2jWorkshop(n==0?Mems2jWorkshop.Action.SELF_TEST_READ:Mems2jWorkshop.Action.ROM_TEST);}).setNegativeButton("Annuler",null).show();
            }else if(direct!=null)askMems2jWorkshop(direct);
        }).setNegativeButton("Annuler",null).show();
    }
    private void askCruiseExternal(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        if(!current2jContext(request,token))return;
        new android.app.AlertDialog.Builder(this).setTitle("DDBR5604 — banc isolé et protégé uniquement, jamais en circulation")
            .setItems(new String[]{"Comparer les mesures externes (aucune commande ECU)","Essai actif AA sur banc isolé"},(d,mode)->{
                if(!current2jContext(request,token))return;
                new android.app.AlertDialog.Builder(this).setTitle("Véhicule réel du relais identifié").setItems(Mems2jCurrent.PROFILES,(d2,profile)->{
                    if(!current2jContext(request,token))return;
                    if(mode==1){enterMems2jBaseline(request,token,profile,6,false);return;}
                    LinearLayout form=column();form.setPadding(dp(18),dp(8),dp(18),dp(8));
                    EditText before=new EditText(this),during=new EditText(this);
                    for(EditText f:new EditText[]{before,during}){f.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);margin(form,f,-2);}
                    before.setHint("I0 réellement mesuré avant (A)");during.setHint("I1 stable réellement mesuré pendant (A)");
                    CheckBox verified=new CheckBox(this);verified.setText("Je confirme deux mesures réelles sur banc isolé, protégé et revenu hors tension.");margin(form,verified,-2);
                    android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Consigner sans forçage AA").setView(form).setNegativeButton("Annuler",null).setPositiveButton("Consigner",null).create();
                    dialog.setOnShowListener(x->{Button button=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);button.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->button.setEnabled(checked));
                        button.setOnClickListener(v->{
                            if(!verified.isChecked()||!current2jContext(request,token)){dialog.dismiss();return;}
                            int i0,i1;try{i0=Mems2jCurrent.parse(before.getText().toString());}catch(IllegalArgumentException ex){before.setError(ex.getMessage());return;}
                            try{i1=Mems2jCurrent.parse(during.getText().toString());}catch(IllegalArgumentException ex){during.setError(ex.getMessage());return;}
                            Mems2jWorkshop.Request report=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CRUISE_EXTERNAL,profile,0xaa,i0,i1);
                            workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;workshop2jRunning=report.action;workshop2jRunningRequest=report;workshop2jWaiting=true;workshop2jReady=false;
                            update2jControls();workshop2jStatus.setText("Comparaison DDBR5604 (aucune commande ECU)");request.set(report);dialog.dismiss();
                        });});dialog.show();
                }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();
    }
    private void askStepperCircuit(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        if(!current2jContext(request,token))return;
        LinearLayout form=column();form.setPadding(dp(18),dp(8),dp(18),dp(8));
        margin(form,label("Consigner uniquement des mesures précédemment réalisées selon le schéma exact, véhicule immobilisé et ECU/moteur pas à pas isolés. Ne pas débrancher ni intervenir sur le faisceau durant la connexion USB. Référence nominale 12 V, aucune tolérance établie.",14,WHITE),-2);
        EditText voltage=new EditText(this);voltage.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL|android.text.InputType.TYPE_NUMBER_FLAG_SIGNED);voltage.setHint("Tension mesurée (V) — vide si non vérifiée");margin(form,voltage,-2);
        margin(form,label("Continuité des autres fils (hors tension, circuit isolé)",14,WHITE),-2);
        Spinner continuity=new Spinner(this);continuity.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,Mems2jStepperCircuit.CONTINUITY));margin(form,continuity,-2);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("DDBR9200 — relevés externes").setView(form).setNegativeButton("Annuler",null).setPositiveButton("Consigner",null).create();
        dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            if(!current2jContext(request,token)){dialog.dismiss();return;}
            Mems2jStepperCircuit.Report data;try{data=new Mems2jStepperCircuit.Report(voltage.getText().toString(),continuity.getSelectedItemPosition());}catch(IllegalArgumentException ex){voltage.setError(ex.getMessage());return;}
            Mems2jWorkshop.Request report=new Mems2jWorkshop.Request(data);workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;workshop2jRunning=report.action;workshop2jRunningRequest=report;workshop2jWaiting=true;workshop2jReady=false;
            update2jControls();workshop2jStatus.setText("Consignation DDBR9200 (aucune commande ECU)");request.set(report);dialog.dismiss();
        }));dialog.show();
    }
    private void offerIdleFollowUp(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jIdleFollowUp.Advice advice){
        if(!current2jContext(request,token))return;
        android.app.AlertDialog.Builder d=new android.app.AlertDialog.Builder(this).setTitle(advice==Mems2jIdleFollowUp.Advice.STEPPER_CIRCUIT?"DDBR5201 — CORRECTIVESERV":advice==Mems2jIdleFollowUp.Advice.CLOSED_THROTTLE?"DDBR5203 — MEMSREJECT3":"DDBR5203 — contrôle après réglage")
            .setMessage(Mems2jIdleFollowUp.description(advice)).setNegativeButton("Terminer",null);
        if(advice==Mems2jIdleFollowUp.Advice.STEPPER_CIRCUIT)d.setPositiveButton("Sélectionner DDBR9200",(a,n)->{
            if(!current2jContext(request,token))return;
            for(int j=0;j<workshop2jSelector.getCount();j++)if(workshop2jSelector.getItemAtPosition(j)==Mems2jWorkshop.Action.STEPPER_CIRCUIT){workshop2jSelector.setSelection(j);break;}
            workshop2jStatus.setText("DDBR9200 proposé : effectuer les contrôles selon la documentation, moteur arrêté et alimentation isolée, puis consigner les relevés. Aucun test lancé.");
        });
        if(advice==Mems2jIdleFollowUp.Advice.CHECK_AND_ADAPTATIONS)d.setPositiveButton("Sélectionner C9",(a,n)->{
            if(!current2jContext(request,token))return;
            for(int j=0;j<settings2jSelector.getCount();j++)if(settings2jSelector.getItemAtPosition(j)==Mems2jLearnedSettings.Action.RESET){settings2jSelector.setSelection(j);break;}
            settings2jStatus.setText("C9 proposé après vérification mécanique ; lancer séparément avec confirmation explicite.");
        });
        d.show();
    }
    private void offerStepperLastPost(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        if(!current2jContext(request,token))return;
        new android.app.AlertDialog.Builder(this).setTitle("DDBR9200 — suite externe")
            .setMessage("Rapport consigné. Ouvrir la fiche LASTPOST complémentaire ? Les mesures sont uniquement des observations externes déjà réalisées en sécurité. Aucune commande ECU.")
            .setPositiveButton("Ouvrir LASTPOST",(d,n)->{if(current2jContext(request,token))askLastPost(request,token,"DDBR9200 moteur pas à pas");}).setNegativeButton("Terminer",null).show();
    }
    private void askLastPost(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,String circuit){
        LinearLayout form=column();form.setPadding(dp(18),dp(8),dp(18),dp(8));
        Spinner[] choice=new Spinner[4];EditText[] value=new EditText[4];
        margin(form,label("Consigner uniquement des contrôles déjà réalisés en sécurité selon le schéma du véhicule. Ne pas modifier le câblage pendant la connexion. Les mesures de résistance nécessitent un circuit isolé et sans tension. Rien ne sera envoyé à l’ECU.",14,WHITE),-2);
        for(int i=0;i<4;i++){
            int index=i;boolean numeric=i==1||i==3;
            margin(form,label(Mems2jExternalChecks.LABELS[i],15,WHITE),-2);
            choice[i]=new Spinner(this);String[] options=Arrays.copyOf(Mems2jExternalChecks.STATUS,numeric?4:3);
            choice[i].setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,options));margin(form,choice[i],-2);
            if(numeric){
                value[i]=new EditText(this);value[i].setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL|(i==1?android.text.InputType.TYPE_NUMBER_FLAG_SIGNED:0));
                value[i].setHint(i==1?"Minimum relevé (V)":"Minimum relevé (kΩ)");value[i].setVisibility(View.GONE);margin(form,value[i],-2);
                choice[i].setOnItemSelectedListener(new AdapterView.OnItemSelectedListener(){
                    @Override public void onItemSelected(AdapterView<?> parent,View view,int position,long id){value[index].setVisibility(position==3?View.VISIBLE:View.GONE);}
                    @Override public void onNothingSelected(AdapterView<?> parent){value[index].setVisibility(View.GONE);}
                });
            }
        }
        ScrollView scroll=new ScrollView(this);scroll.addView(form);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("LASTPOST — "+circuit).setView(scroll)
            .setPositiveButton("Consigner",null).setNegativeButton("Annuler",null).create();
        dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            if(!current2jContext(request,token)){dialog.dismiss();return;}
            Mems2jExternalChecks.Entry[] entries=new Mems2jExternalChecks.Entry[4];
            for(int i=0;i<4;i++){
                try{entries[i]=Mems2jExternalChecks.entry(i,choice[i].getSelectedItemPosition(),value[i]==null?"":value[i].getText().toString());}
                catch(IllegalArgumentException ex){if(value[i]!=null)value[i].setError(ex.getMessage());else workshop2jStatus.setText(ex.getMessage());return;}
            }
            Mems2jWorkshop.Request report=new Mems2jWorkshop.Request(new Mems2jExternalChecks.Report(circuit,entries));
            workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;workshop2jRunning=report.action;workshop2jRunningRequest=report;workshop2jWaiting=true;workshop2jReady=false;
            update2jControls();workshop2jStatus.setText("Consignation LASTPOST (aucune commande ECU)");request.set(report);dialog.dismiss();
        }));dialog.show();
    }
    private void offerLastPost(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jFaultGuidance.Observation guidance){
        if(guidance==null||!guidance.offerLastPost()||!current2jContext(request,token))return;
        String circuit=Mems2jFaultGuidance.CIRCUITS[guidance.circuit];
        new android.app.AlertDialog.Builder(this).setTitle("Orientation électrique — "+circuit).setMessage(guidance.description()+"\n\nConsigner des mesures externes déjà réalisées conformément au schéma ? Aucun contrôle électrique automatique.")
            .setPositiveButton("Consigner",(d,n)->{if(current2jContext(request,token))askLastPost(request,token,circuit);}).setNegativeButton("Terminer",null).show();
    }
    private void offerSchedulerTarget(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Result result){
        if(!current2jContext(request,token))return;
        Mems2jWorkshop.Action action=Mems2jSchedulerK.target(result.request.channel);
        new android.app.AlertDialog.Builder(this).setTitle("DDBR8002 — test final proposé")
            .setMessage(result.detail+"\n\n"+(action==Mems2jWorkshop.Action.AC_SWITCH?"Confirmer que la climatisation est réellement présente. ":"")+"Après sélection, lancer manuellement le test et respecter ses propres confirmations ; aucun actionnement maintenant.")
            .setPositiveButton("Sélectionner le test",(d,n)->{
                if(!current2jContext(request,token))return;
                for(int i=0;i<workshop2jSelector.getCount();i++)if(workshop2jSelector.getItemAtPosition(i)==action){
                    workshop2jSelector.setSelection(i);workshop2jStatus.setText("DDBR8002 : "+action.label+" · lancement manuel après nouvelle acquisition.");break;
                }
            }).setNegativeButton("Terminer",null).show();
    }
    private void offerInitialFollowUp(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Result result){
        if(!current2jContext(request,token))return;
        Mems2jWorkshop.Action[] actions=Mems2jInitialCheck.followUps();
        String[] labels=new String[actions.length];for(int i=0;i<actions.length;i++)labels[i]=actions[i].label;
        new android.app.AlertDialog.Builder(this).setTitle("Bilan reçu — suite manuelle facultative")
            .setMessage(result.detail+"\n\nChoisir un test réellement applicable parmi les fonctions portées. Aucun test ne démarrera automatiquement.")
            .setPositiveButton("Choisir un test",(d,n)->{
                if(!current2jContext(request,token))return;
                new android.app.AlertDialog.Builder(this).setTitle("Test complémentaire").setItems(labels,(choice,index)->{
                    if(!current2jContext(request,token))return;
                    for(int i=0;i<workshop2jSelector.getCount();i++)if(workshop2jSelector.getItemAtPosition(i)==actions[index]){
                        workshop2jSelector.setSelection(i);workshop2jStatus.setText("Suite proposée : "+labels[index]+" · lancer manuellement après nouvelle acquisition et vérification des conditions.");break;
                    }
                }).setNegativeButton("Terminer",null).show();
            }).setNegativeButton("Terminer",null).show();
    }
    private void askPulseSequence(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Action action){
        new android.app.AlertDialog.Builder(this).setTitle("Topologie réellement équipée").setItems(new String[]{"4 cylindres","6 cylindres"},(dialog,index)->{
            if(!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
            int topology=index==0?4:6;
            if(action==Mems2jWorkshop.Action.COIL_SEQUENCE){
                confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,topology,0));return;
            }
            String[] channels=new String[topology+1];channels[0]="Toutes les voies logiques";for(int n=1;n<=topology;n++)channels[n]="Voie logique "+n;
            new android.app.AlertDialog.Builder(this).setTitle("Sélection injection DDBR4101").setItems(channels,(d,ch)->{
                if(current2jContext(request,token)&&workshop2jButton.isEnabled())confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(action,topology,ch));
            }).setNegativeButton("Annuler",null).show();
        }).setNegativeButton("Annuler",null).show();
    }
    private void closePulsePrompt(){
        if(pulse2jDialog!=null){pulse2jDialog.dismiss();pulse2jDialog=null;}
        pulseDialogRequest=null;pulsePromptId=0;
    }
    private void offerPulsePrompt(Mems2jWorkshop.Request test,AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        if(!active||activeFamily!=2||stop!=token||token.get()||workshop2jRequested!=request||!workshop2jWaiting||workshop2jRunningRequest!=test)return;
        Mems2jPulseSequence.Prompt prompt=test.pulseGate.pending();if(prompt==null)return;
        if(pulseDialogRequest==test&&pulsePromptId==prompt.id)return;
        closePulsePrompt();pulseDialogRequest=test;pulsePromptId=prompt.id;
        java.util.function.Consumer<Mems2jPulseSequence.Choice> answer=choice->{
            if(stop==token&&!token.get()&&workshop2jRequested==request&&workshop2jRunningRequest==test&&workshop2jWaiting)test.pulseGate.respond(prompt.id,choice);
        };
        android.app.AlertDialog.Builder b=new android.app.AlertDialog.Builder(this);
        if(prompt.stage==Mems2jPulseSequence.Stage.CONFIRM&&test.action.valveSequence()){
            b.setTitle(prompt.detail).setMessage(prompt.detail.startsWith("Retour logique")?"Libération acquittée mais état logique non relu. Confirmer seulement après observation physique sûre du retour normal. Arrêter si non confirmé.":"Moteur arrêté, véhicule immobilisé, sortie équipée et montage vérifié, aucune fuite de carburant, protection et coupure indépendante prêtes. Confirmer pour commencer ; écouter sans toucher les organes.")
                .setPositiveButton("Confirmer",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CONFIRM)).setNegativeButton("Arrêter",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.CONFIRM&&test.action==Mems2jWorkshop.Action.CURRENT_GUIDED){
            b.setTitle(prompt.detail).setMessage("Tension batterie et arrêt moteur observés. Confirmer que I0 est toujours valide, pince CC externe en place et prête à enregistrer I1, sortie réellement équipée et protégée, moteur arrêté, zone dégagée, coupure indépendante. Forçage bref puis libération ; ne pas toucher au câblage.")
                .setPositiveButton("Confirmer l’essai court",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CONFIRM)).setNegativeButton("Arrêter",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.CONFIRM&&test.action==Mems2jWorkshop.Action.WARM_GUIDED){
            b.setTitle(prompt.detail).setMessage("Synchronisation et températures cibles observées. Maintenir le véhicule immobilisé, frein serré, point mort/P, ventilation et zone moteur dégagée, climatisation et consommateurs arrêtés. "+(test.channel>=3?"Confirmer le montage et les précautions du test actif de ralenti ; prêt à arrêter manuellement et à sécuriser le moteur.":"Observation MAP sans commande.")+" Les conditions seront relues avant le test.")
                .setPositiveButton("Confirmer le test final",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CONFIRM)).setNegativeButton("Arrêter",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.CONFIRM&&test.action==Mems2jWorkshop.Action.INITIAL_CHECK){
            b.setTitle("DDBR4406 — checksum ROM").setMessage("Tension et arrêt moteur observés. Confirmer une demande C8 puis lecture du résultat mémorisé. Ce contrôle ne démontre pas un autotest complet récent.")
                .setPositiveButton("Confirmer C8",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CONFIRM)).setNegativeButton("Arrêter",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.CONFIRM){
            b.setTitle(test.action.label+" · voie "+prompt.channel)
                .setMessage("Contrôler le montage de cette voie avant chaque impulsion. Moteur arrêté, véhicule immobilisé, alimentation carburant neutralisée, charge de test et protection indépendantes adaptées, coupure électrique sûre. Ne pas toucher la haute tension. Une seule demande après confirmation.")
                .setPositiveButton("Confirmer cette impulsion",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CONFIRM))
                .setNegativeButton("Arrêter",(d,n)->answer.accept(Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.AUDIBLE){
            b.setTitle(prompt.detail).setItems(new String[]{"Clic réellement entendu","Clic non confirmé","Impossible de déterminer — arrêter"},(d,n)->answer.accept(n==0?Mems2jPulseSequence.Choice.HEARD:n==1?Mems2jPulseSequence.Choice.NOT_HEARD:Mems2jPulseSequence.Choice.CANCEL));
        }else if(prompt.stage==Mems2jPulseSequence.Stage.INJECTOR_NEXT){
            b.setTitle(prompt.detail).setItems(new String[]{"Répéter la même voie",prompt.last?"Terminer":"Voie suivante","Arrêter"},(d,n)->answer.accept(n==0?Mems2jPulseSequence.Choice.REPEAT:n==1?(prompt.last?Mems2jPulseSequence.Choice.FINISH:Mems2jPulseSequence.Choice.NEXT):Mems2jPulseSequence.Choice.CANCEL));
        }else{
            b.setTitle(test.action.valveSequence()?"Observation acoustique":"Résultats de charge reçus").setMessage(prompt.detail)
                .setPositiveButton("Reprendre la séquence",(d,n)->answer.accept(Mems2jPulseSequence.Choice.REPEAT))
                .setNegativeButton("Terminer",(d,n)->answer.accept(Mems2jPulseSequence.Choice.FINISH));
        }
        b.setOnCancelListener(d->answer.accept(Mems2jPulseSequence.Choice.CANCEL));pulse2jDialog=b.create();pulse2jDialog.show();
    }
    private boolean current2jContext(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token){
        return active&&activeFamily==2&&stop==token&&!token.get()&&request==workshop2jRequested&&!workshop2jWaiting&&!settings2jWaiting&&!clear2jWaiting&&!interactiveWaiting;
    }
    private void askMems2jCurrent(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,boolean guided){
        new android.app.AlertDialog.Builder(this).setTitle(guided?"Véhicule réel — DDBR3913":"Véhicule réel — DDBR6901").setItems(Mems2jCurrent.PROFILES,(d,i)->{
            if(!current2jContext(request,token))return;
            new android.app.AlertDialog.Builder(this).setTitle("Sortie réellement équipée").setItems(Mems2jCurrent.OUTPUTS,(a,j)->{
                if(current2jContext(request,token))enterMems2jBaseline(request,token,i,j,guided);
            }).setNegativeButton("Annuler",null).show();
        }).setNegativeButton("Annuler",null).show();
    }
    private void enterMems2jBaseline(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,int profile,int output,boolean guided){
        LinearLayout form=column();form.setPadding(dp(20),dp(8),dp(20),dp(8));
        EditText before=new EditText(this);before.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);before.setHint("I0 réellement relevé (A)");margin(form,before,-2);
        CheckBox verified=new CheckBox(this);verified.setText("Je confirme une pince CC externe 500 A adaptée, orientée et zéro fait sur un seul conducteur, les précautions du montage et l’enregistrement prêt."+ (Mems2jCurrent.IDS[output]==0xaa?" Banc isolé et protégé ; aucune liaison à un régulateur de vitesse en service, coupure indépendante.":""));margin(form,verified,-2);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(Mems2jCurrent.OUTPUTS[output])
            .setMessage("Moteur arrêté, véhicule immobilisé, frein serré, point mort/P. Montage, voie et protection vérifiés, circuit carburant étanche, pièces mobiles dégagées. Ne pas modifier le câblage sous tension. Consommateurs coupés ; mesurer I0 avant activation. La sortie sera commandée environ une seconde après confirmation suivante.")
            .setView(form).setNegativeButton("Annuler",null).setPositiveButton("Suivant",null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));
            positive.setOnClickListener(v->{
                if(!verified.isChecked()||!current2jContext(request,token)||!workshop2jButton.isEnabled()){dialog.dismiss();return;}
                int baseline;try{baseline=Mems2jCurrent.parse(before.getText().toString());}catch(IllegalArgumentException ex){before.setError(ex.getMessage());return;}
                dialog.dismiss();confirmMems2jWorkshop(request,token,new Mems2jWorkshop.Request(guided?Mems2jWorkshop.Action.CURRENT_GUIDED:Mems2jWorkshop.Action.CURRENT_TEST,profile,Mems2jCurrent.IDS[output],baseline,-1));
            });
        });dialog.show();
    }
    private void askMems2jMeasured(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Request prior){
        if(!current2jContext(request,token))return;
        LinearLayout form=column();form.setPadding(dp(20),dp(8),dp(20),dp(8));
        EditText measured=new EditText(this);measured.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);measured.setHint("I1 réellement enregistré (A)");margin(form,measured,-2);
        CheckBox verified=new CheckBox(this);verified.setText("Je confirme le courant stable réellement enregistré pendant le test ET le retour physique normal de la sortie.");margin(form,verified,-2);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("DDBR6901 — mesure externe")
            .setMessage("Saisir seulement la mesure réellement enregistrée. Annuler si elle manque ou si le retour physique normal n’est pas confirmé.")
            .setView(form).setNegativeButton("Annuler",null).setPositiveButton("Consigner",null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));
            positive.setOnClickListener(v->{
                if(!verified.isChecked()||!current2jContext(request,token)){dialog.dismiss();return;}
                int activeMa;try{activeMa=Mems2jCurrent.parse(measured.getText().toString());}catch(IllegalArgumentException ex){measured.setError(ex.getMessage());return;}
                workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jWaiting=true;workshop2jReady=false;workshop2jRunning=Mems2jWorkshop.Action.CURRENT_REPORT;update2jControls();
                request.set(new Mems2jWorkshop.Request(Mems2jWorkshop.Action.CURRENT_REPORT,prior.topology,prior.channel,prior.baselineMa,activeMa));dialog.dismiss();
            });
        });dialog.show();
    }
    private void loadReplacementTracking(){
        try{
            String encoded=getSharedPreferences(REPLACEMENT_PREFS,MODE_PRIVATE).getString(REPLACEMENT_RECORD,null);
            if(encoded==null)return;
            if(encoded.length()>3000)throw new IOException("Replacement record too large");
            replacement=Mems2jReplacement.restore(android.util.Base64.decode(encoded,android.util.Base64.NO_WRAP));
            replacementSession=replacement.lastSession();
            // The restore method converts a pending exchange into a conservative result.
            persistReplacementTracking();
        }catch(IOException|RuntimeException ex){replacementStorageFailed=true;}
    }
    private boolean persistReplacementTracking(){
        try{
            String encoded=android.util.Base64.encodeToString(replacement.snapshot(),android.util.Base64.NO_WRAP);
            replacementStorageFailed=!getSharedPreferences(REPLACEMENT_PREFS,MODE_PRIVATE).edit().putString(REPLACEMENT_RECORD,encoded).commit();
        }catch(IOException|RuntimeException ex){replacementStorageFailed=true;}
        return !replacementStorageFailed;
    }
    private String replacementEvidence(boolean value){return getString(value?R.string.replace_yes:R.string.replace_no);}
    private void refreshReplacement(boolean ready){
        if(replacementStatus==null)return;
        boolean live=!replacementStorageFailed&&ready&&active&&activeFamily==2&&stop!=null&&!stop.get();
        enginePairButton.setEnabled(live&&replacement.idle());
        replacementVerify.setEnabled(live&&replacement.canVerify(replacementSession,replacementRom));
        replacementFinish.setEnabled(!replacementStorageFailed&&!replacement.inFlight()&&replacement.stage()==Mems2jReplacement.Stage.SIGNAL_OBSERVED&&!workshop2jWaiting&&!settings2jWaiting&&!clear2jWaiting&&!interactiveWaiting);
        replacementReset.setEnabled((replacementStorageFailed||!replacement.idle())&&!replacement.inFlight());
        int res;
        switch(replacement.stage()){
            case ASSOCIATING:res=R.string.replace_associating;break;
            case CHECK_REQUIRED:res=R.string.replace_reconnect;break;
            case VERIFYING:res=R.string.replace_checking;break;
            case SIGNAL_OBSERVED:res=R.string.replace_signal_ok;break;
            case COMPLETE:res=R.string.replace_complete;break;
            case UNCONFIRMED:res=R.string.replace_unconfirmed;break;
            default:res=R.string.replace_idle;
        }
        String text=getString(res);
        if(replacement.stage()==Mems2jReplacement.Stage.CHECK_REQUIRED&&live&&!replacement.canVerify(replacementSession,replacementRom))text+="\n"+getString(R.string.replace_context);
        if(!replacement.idle()){
            text+="\n"+replacement.reference()+" · "+replacement.compatibility();
            text+="\n"+getString(R.string.replace_electronic_record,replacementEvidence(replacement.learningObserved()),replacementEvidence(replacement.signalObserved()));
            if(replacement.physicalReported())text+="\n"+getString(R.string.replace_physical_record,replacementEvidence(replacement.normalStart()),replacementEvidence(replacement.normalProtection()));
            if(replacement.updatedAt()>0)text+="\n"+getString(R.string.replace_saved_at,java.text.DateFormat.getDateTimeInstance().format(new java.util.Date(replacement.updatedAt())));
        }
        if(replacement.idle()&&activeFamily>=0&&activeFamily<=1)text=getString(R.string.legacy5as_followup_external_help);
        if(replacementStorageFailed)text+="\n"+getString(R.string.replace_storage_error);
        replacementStatus.setText(text);
        replacementStatus.setTextColor(!replacementStorageFailed&&replacement.stage()==Mems2jReplacement.Stage.COMPLETE?GREEN:replacement.idle()&&!replacementStorageFailed?palette.muted:ORANGE);
    }
    private CheckBox replacementCheck(LinearLayout form,int label){
        CheckBox check=new CheckBox(this);check.setText(label);margin(form,check,-2);return check;
    }
    private EditText replacementField(LinearLayout form,int hint){
        EditText field=new EditText(this);field.setSingleLine(true);field.setHint(hint);field.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(80)});margin(form,field,-2);return field;
    }
    private void askReplacement(){
        if(enginePairButton==null||!enginePairButton.isEnabled()||!replacement.idle())return;
        AtomicReference<Mems2jWorkshop.Request> queue=workshop2jRequested;AtomicBoolean token=stop;
        if(queue==null||token==null||!current2jContext(queue,token))return;
        long session=replacementSession;
        LinearLayout form=new LinearLayout(this);form.setOrientation(LinearLayout.VERTICAL);
        EditText reference=replacementField(form,R.string.replace_part);
        EditText proof=replacementField(form,R.string.replace_proof);
        CheckBox authorization=replacementCheck(form,R.string.replace_owner);
        CheckBox compatible=replacementCheck(form,R.string.replace_compatible);
        CheckBox remote=replacementCheck(form,R.string.replace_remote);
        android.widget.ScrollView scroll=new android.widget.ScrollView(this);scroll.addView(form);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(R.string.replace_title)
            .setMessage(getString(R.string.replace_intro)+"\n"+getString(R.string.replace_rom,replacementRom.isEmpty()?"—":replacementRom))
            .setView(scroll).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,null).create();
        dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            if(!current2jContext(queue,token)||session!=replacementSession||!enginePairButton.isEnabled()){dialog.dismiss();return;}
            if(!replacement.begin(session,replacementRom,reference.getText().toString(),proof.getText().toString(),authorization.isChecked(),compatible.isChecked(),remote.isChecked())){
                reference.setError(getString(R.string.replace_required));return;
            }
            Mems2jWorkshop.Request test=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.SECURITY_ASSOCIATE,0,0);
            startReplacementRequest(queue,test,"Association normale · "+replacement.reference()+" · "+replacement.compatibility());
            dialog.dismiss();
        }));dialog.show();
    }
    private void askReplacementVerification(){
        if(replacementVerify==null||!replacementVerify.isEnabled())return;
        AtomicReference<Mems2jWorkshop.Request> queue=workshop2jRequested;AtomicBoolean token=stop;
        if(queue==null||token==null||!current2jContext(queue,token))return;
        long session=replacementSession;
        LinearLayout form=new LinearLayout(this);form.setOrientation(LinearLayout.VERTICAL);
        CheckBox cycle=replacementCheck(form,R.string.replace_cycle);
        CheckBox same=replacementCheck(form,R.string.replace_same);
        CheckBox remote=replacementCheck(form,R.string.replace_verify_remote);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(R.string.replace_verify).setMessage(R.string.replace_verify_intro)
            .setView(form).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);
            android.widget.CompoundButton.OnCheckedChangeListener listener=(v,c)->positive.setEnabled(cycle.isChecked()&&same.isChecked()&&remote.isChecked());
            cycle.setOnCheckedChangeListener(listener);same.setOnCheckedChangeListener(listener);remote.setOnCheckedChangeListener(listener);
            positive.setOnClickListener(v->{
                if(!current2jContext(queue,token)||session!=replacementSession||!replacementVerify.isEnabled()||!replacement.verify(session,replacementRom,cycle.isChecked(),same.isChecked(),remote.isChecked())){dialog.dismiss();return;}
                Mems2jWorkshop.Request test=new Mems2jWorkshop.Request(Mems2jWorkshop.Action.SECURITY_SIGNAL,0,2);
                startReplacementRequest(queue,test,"Contrôle indépendant après cycle · "+replacement.reference());dialog.dismiss();
            });
        });dialog.show();
    }
    private void startReplacementRequest(AtomicReference<Mems2jWorkshop.Request> queue,Mems2jWorkshop.Request test,String note){
        // Commit the intent before the serial owner can see any request.
        if(!persistReplacementTracking()){
            replacement.interrupted();refreshReplacement(false);
            showHelpText(getString(R.string.replace_title),getString(R.string.replace_storage_error));return;
        }
        replacementRequest=test;replacementTrace=new ReplacementTrace(test,note);
        workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;
        workshop2jRunning=test.action;workshop2jRunningRequest=test;workshop2jWaiting=true;workshop2jReady=false;
        getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        workshop2jStatus.setText(getString(R.string.engine_5as_pending));engineSecurityStatus.setText(getString(R.string.engine_5as_pending));
        update2jControls();queue.set(test);
    }
    private void finishReplacementResult(Mems2jWorkshop.Request test,Mems2jWorkshop.Result result,AtomicBoolean token){
        if(test!=replacementRequest||stop!=token)return;
        replacementRequest=null;replacementTrace=null;
        Mems2jSecurity.Result security=result.securityResult;
        boolean valid=!token.get()&&security!=null&&!result.uncertain()&&!result.interrupted;
        if(test.action==Mems2jWorkshop.Action.SECURITY_ASSOCIATE)replacement.associationResult(replacementSession,valid&&security.associationObserved());
        else replacement.signalResult(replacementSession,valid&&security.protectionObserved());
        persistReplacementTracking();
    }
    private void askReplacementPhysical(){
        if(replacementFinish==null||!replacementFinish.isEnabled())return;
        LinearLayout form=new LinearLayout(this);form.setOrientation(LinearLayout.VERTICAL);
        CheckBox start=replacementCheck(form,R.string.replace_start_ok);
        CheckBox protectedNormally=replacementCheck(form,R.string.replace_protection_ok);
        new android.app.AlertDialog.Builder(this).setTitle(R.string.replace_physical).setMessage(R.string.replace_physical_intro)
            .setView(form).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                if(replacementFinish.isEnabled()&&replacement.physicalResult(start.isChecked(),protectedNormally.isChecked())){persistReplacementTracking();refreshReplacement(active&&activeFamily==2&&workshop2jReady&&!workshop2jWaiting&&!settings2jWaiting&&!clear2jWaiting&&!interactiveWaiting);}
            }).show();
    }
    private void confirm2jSecurity(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Request test){
        if(!current2jContext(request,token)||!workshop2jButton.isEnabled()||!test.valid()||!test.action.security())return;
        boolean pairing=test.action==Mems2jWorkshop.Action.SECURITY_ASSOCIATE;
        CheckBox verified=new CheckBox(this);
        verified.setText(pairing?"Je confirme être propriétaire ou réparateur autorisé, avoir identifié les modules de remplacement à associer et vérifié les conditions constructeur.":"Je confirme le moteur arrêté, le véhicule immobilisé, la présence du 5AS et le contact coupé avec alimentation permanente de l’ECU maintenue.");
        String operation=test.channel==1?"Armer normalement avec la télécommande déjà associée, puis confirmer.\n\n":test.channel==2?"Désarmer normalement avec la télécommande déjà associée, puis confirmer.\n\n":"";
        String message=pairing?"Association normale d’un ECU moteur MEMS 2J de remplacement au 5AS physiquement raccordé et opérationnel. Moteur arrêté, véhicule immobilisé, télécommande associée, contact mis et alimentation stable. Une seule demande d’apprentissage, aucun code saisi ni désactivation de sécurité. L’état reçu ne garantit pas la persistance : contrôler séparément après cycle de contact. En cas d’échec, ne pas répéter automatiquement.":operation+"Moteur arrêté, conserver l’alimentation permanente et couper le contact. Confirmer après l’action réelle. Lecture de l’état sécurité et du signal 5AS, puis résultat temporisé de l’ECU. Aucune modification de configuration. Une perte de dialogue laisse l’état indéterminé.";
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(test.action.label).setMessage(message).setView(verified).setNegativeButton("Annuler",null).setPositiveButton("Confirmer",(d,i)->{
            if(!verified.isChecked()||!current2jContext(request,token)||!workshop2jButton.isEnabled())return;
            workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;workshop2jRunning=test.action;workshop2jRunningRequest=test;workshop2jWaiting=true;workshop2jReady=false;
            getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);workshop2jStatus.setText(getString(R.string.engine_5as_pending));engineSecurityStatus.setText(getString(R.string.engine_5as_pending));update2jControls();request.set(test);
        }).create();
        dialog.setOnShowListener(d->{Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});dialog.show();
    }
    private void confirmMems2jWorkshop(AtomicReference<Mems2jWorkshop.Request> request,AtomicBoolean token,Mems2jWorkshop.Request test){
        if(test.action==Mems2jWorkshop.Action.SECURITY_ASSOCIATE){askReplacement();return;}if(test.action.security()){confirm2jSecurity(request,token,test);return;}
        boolean release=test.action==Mems2jWorkshop.Action.RELEASE;
        CheckBox verified=new CheckBox(this);verified.setText(release?"Je confirme la demande de fin de session et le contrôle physique des sorties.":test.action.pulse()||test.action.pulseSequence()||test.action.timed()||test.action.iacMove()||test.action.idleActive()?"Je confirme le montage, la sortie réellement équipée et les précautions physiques.":"Je confirme les conditions de l’observation sélectionnée.");
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(test.action.label)
            .setMessage(release?"Une demande 20 termine le dialogue diagnostic. Ne démontre pas une coupure d’alimentation ni un arrêt électrique. Reconnexion manuelle après la tentative.":test.action==Mems2jWorkshop.Action.REFERENCE_3902?Mems2jVehicleReferences.description(test.topology,test.channel):test.action==Mems2jWorkshop.Action.FAULT_GUIDANCE?"Lecture complète et fraîche 61/19 du circuit "+Mems2jFaultGuidance.CIRCUITS[test.channel]+". Les rôles présent, détecté et historique restent distincts. Aucune commande active ni effacement.":test.action.valveSequence()?"Véhicule immobilisé, frein serré, point mort/P, moteur arrêté, local ventilé, aucune fuite de carburant, montage et charge réellement équipés, zone dégagée et coupure électrique indépendante. "+(test.action==Mems2jWorkshop.Action.VIS_ACOUSTIC?"Les deux sorties VIS/VVC doivent être présentes ; une activation confirmée à la fois.":test.action==Mems2jWorkshop.Action.PURGE_ACOUSTIC?"Cinq activations successives de purge à 50 %, avec libération après chacune et observation des clics.":"Une demande de purge à 50 %, puis libération.")+" Arrêt manuel disponible.":test.action==Mems2jWorkshop.Action.SCHEDULER_K?"Véhicule immobilisé, frein serré, point mort/P, moteur arrêté. Vérification tension DDBR3907 et moteur arrêté DDBR3905 avant de proposer : "+Mems2jSchedulerK.target(test.channel).label+". Aucun test final envoyé automatiquement.":test.action==Mems2jWorkshop.Action.IDLE_CORRECTION?"Véhicule immobilisé, frein serré, point mort/P, local ventilé. Correction non nulle réservée aux résonances ou charges électriques supplémentaires selon procédure. Boîte réelle : "+Mems2jIdleCorrection.GEARBOX[test.topology]+". Cible absolue "+test.channel+" tr/min (0 = remise à zéro). Une seule écriture C6 après lecture initiale 61/3A, suivie d’une relecture. Ne pas répéter si non confirmée.":test.action==Mems2jWorkshop.Action.WARM_GUIDED?"Véhicule immobilisé, frein serré, point mort/P, local ventilé, zone moteur dégagée. Moteur au ralenti, surveiller la température. Synchronisation puis mise en température, avant confirmation distincte du test final : "+Mems2jWarmGuided.label(test.channel)+". Arrêt manuel à chaque étape.":test.action==Mems2jWorkshop.Action.INITIAL_CHECK?"Bilan guidé : mesurer tension, confirmer moteur arrêté, demander le checksum ROM C8 uniquement après nouvelle confirmation, puis lire les défauts. Aucun effacement ni verdict global. Maintenir le véhicule immobilisé et le moteur arrêté.":test.action.pulseSequence()?"Parcours guidé : chaque impulsion sera confirmée séparément. Immobiliser le véhicule, neutraliser démarrage et alimentation en carburant, vérifier la charge de test, la protection indépendante et la voie logique. La haute tension et les éléments mobiles doivent rester hors de portée. Les mesures de charge et le clic rapporté sont distincts du fonctionnement physique. Annulation possible à chaque étape.":test.action.restartLink()?(test.action==Mems2jWorkshop.Action.LINK_RESTART?"Véhicule immobilisé, frein serré, point mort/P, moteur arrêté. Le port USB série sera fermé, puis rouvert sur le même adaptateur. Ne pas débrancher le câble. Sur la consigne de reprise, confirmer le contact en position II sans démarrer. Aucune commande précédente n’est rejouée. Annulation après fermeture impose une reconnexion manuelle.":"Véhicule immobilisé, frein serré, point mort/P, moteur arrêté et contact mis. Attendre la consigne avant de couper le contact puis confirmer immédiatement. "+(test.action==Mems2jWorkshop.Action.IGNITION_CYCLE?"Garder le contact coupé pendant les 10 s imposées après fermeture USB. ":"")+"Remettre le contact II seulement sur la consigne, sans démarrer, et confirmer. Une perte de dialogue OFF n’est pas assimilée à un zéro. Le câble reste branché."):test.action==Mems2jWorkshop.Action.CURRENT_GUIDED?"Pince CC externe adaptée, orientée, mise à zéro et prête à enregistrer, I0 réel saisi. Moteur arrêté, véhicule immobilisé, montage et protection indépendants. D’abord contrôle tension et arrêt moteur. Une confirmation séparée sera demandée avant toute activation de la sortie réellement équipée.":test.action==Mems2jWorkshop.Action.CURRENT_TEST?"Pince CC externe prête à enregistrer, mesure I0 réelle saisie. Moteur arrêté, sortie réellement équipée, montage sûr et coupure indépendante. Le logiciel vérifie le niveau 3 et le régime nul puis demande un forçage marche d’environ une seconde, suivi de libération. Enregistrer I1 pendant le test. Après retour normal physique confirmé, saisir I1.":test.action.instrument()?"Véhicule immobilisé, frein serré, point mort/P, moteur arrêté, contact mis. Ne pas démarrer. Vérifier la compatibilité de l’instrument, rester prêt à sécuriser son alimentation selon le constructeur. Observer l’aiguille : attente initiale, F0 puis FF, "+(test.channel/1000)+" secondes par phase, libération individuelle et relecture logique finale. Arrêt manuel disponible. Ces modes ne garantissent pas un régime ou une température nominale.":test.action==Mems2jWorkshop.Action.CRUISE_DISABLE?"Banc isolé et protégé uniquement, aucune liaison à un régulateur de vitesse en service, moteur arrêté, protection et coupure électrique indépendantes. Forçage bref puis libération ; ne pas effectuer en circulation.":test.action.timed()?"Moteur arrêté, véhicule immobilisé, organe équipé et zone de travail dégagée. Niveau 3 et régime nul relus. Forçage borné à une seconde côté logiciel puis demande de libération, avec arrêt manuel. La réponse ne garantit pas la durée ni l’arrêt physique ; ne pas débrancher le câble pendant le test.":test.action==Mems2jWorkshop.Action.IDLE_STEPPER?"Moteur chaud au ralenti, véhicule immobilisé, frein serré, point mort/P, local ventilé, zone moteur dégagée. Sélection de la limite "+test.channel+" pas conforme à la procédure du véhicule. Dix mesures du régime de référence puis ouverture progressive B2 dans la course calibrée, surveillance exclusive et limite de 15 s de forçage. Arrêt manuel, libération et dix mesures de retour si les conditions le permettent. Contrôler physiquement et couper le contact si nécessaire.":test.action.idleActive()?"Moteur au ralenti, véhicule immobilisé, frein serré, point mort/P, local ventilé, zone moteur dégagée. Climatisation et autres consommateurs concernés arrêtés. Le test B5 ne doit être demandé que sur un véhicule équipé conformément à la procédure constructeur. Surveillance exclusive du régime, position et demandes de sorties, 15 s maximum. Arrêt manuel, demande de libération, relecture du masque puis du ralenti. Ne pas débrancher le câble ; rester prêt à couper le contact si l’arrêt physique devient nécessaire.":test.action.iacMove()?("Moteur arrêté, véhicule immobilisé, pas à pas réellement branché, zone dégagée. Vérification de la course calibrée, état stable et aucun autre forçage. "+(test.action==Mems2jWorkshop.Action.IAC_MAINTAIN?"Maintien expérimental, 3 s maximum et 8 renouvellements au plus, uniquement si les nouvelles lectures de position, régime, masque et compteur le permettent.":(test.action==Mems2jWorkshop.Action.IAC_RENEW_RELATIVE||test.action==Mems2jWorkshop.Action.IAC_RENEW_ABSOLUTE)?"Fenêtre hôte maximale 1 s, au plus un renouvellement selon compteur, progression réelle estimée et régime nul.":"Une seule demande, fenêtre hôte maximale 1 s sans renouvellement.")+" Arrêt manuel, libération longue puis relecture du retour normal. Contrôler physiquement et reconnecter si incertain."):test.action==Mems2jWorkshop.Action.LAMBDA?"Véhicule immobilisé, frein serré, point mort/P, local ventilé. Moteur tournant, LDR >20°C et régulation lambda active. Confirmer le nombre réel de sondes et la topologie. Observer les variations puis Terminer l’observation (30 s maximum). Tension interne ECM, pas aux bornes de la sonde.":test.action==Mems2jWorkshop.Action.DRIVE_SWITCH?"Boîte automatique uniquement. Véhicule immobilisé sur sol plat, frein de stationnement serré, pied sur le frein, moteur arrêté, contact mis. Ne déplacer le sélecteur que si le constructeur l’autorise moteur arrêté, sans forcer le verrouillage. Revenir en P. Lecture seule, 15 s maximum. Confirmer seulement si boîte automatique réellement équipée.":test.action==Mems2jWorkshop.Action.FAN_REQUEST?"Véhicule immobilisé, frein serré, point mort/P, contact mis. Rester éloigné des ventilateurs. Observer uniquement la demande électrique du pressostat trinaire ; ne pas shunter ni modifier le circuit frigorifique.":test.action==Mems2jWorkshop.Action.MAIN_RELAY?"Lecture passive de la demande ECU. Ne pas modifier le contact pendant la lecture. Aucun test actif du relais.":test.action==Mems2jWorkshop.Action.CAM_CHECK?"Véhicule immobilisé, frein serré, point mort/P, zone ventilée. Faire tourner le moteur au ralenti, sans conduire. Lire le bit de synchronisation 4050.":test.action==Mems2jWorkshop.Action.STOPPED_CHECK?"Véhicule immobilisé, frein serré, point mort/P. Arrêter le moteur, laisser le contact mis et ne pas démarrer pendant le contrôle.":test.action==Mems2jWorkshop.Action.AC_SWITCH?"Confirmer climatisation réellement équipée. Véhicule immobilisé, frein serré, point mort/P, local ventilé. Allumer la climatisation, soufflerie sur 1 (Rover 800 KV6 : température LO), puis confirmer. Attendre la lecture ON ; ensuite couper climatisation et soufflerie et confirmer la deuxième phase. Aucune commande active.":test.action==Mems2jWorkshop.Action.FAULT_SUMMARY?"Lire une nouvelle réponse 61/19 et afficher la synthèse. Aucun effacement.":test.action==Mems2jWorkshop.Action.WARMUP?"Véhicule immobilisé, frein serré, point mort/P, zone ventilée. Faire tourner le moteur au ralenti, surveiller la température réelle et arrêter en cas d’anomalie. Si l’huile est trop froide après le seuil LDR, attente constructeur de 240 s. Arrêter permet d’interrompre à tout moment. Aucune commande active.":test.action==Mems2jWorkshop.Action.IDLE_OBSERVE?"Véhicule immobilisé, frein serré, point mort/P, zone ventilée. Moteur chaud au ralenti, papillon fermé, consommateurs et climatisation coupés. Observation seule des températures, défauts et correction de ralenti.":test.action==Mems2jWorkshop.Action.IAC_OBSERVE?"Contact mis, moteur arrêté, véhicule immobilisé. Lecture de position estimée et, si la disposition mémoire est corroborée, course et état logique du calculateur. Aucun déplacement demandé.":test.action==Mems2jWorkshop.Action.CRANK?"Véhicule immobilisé, frein serré, point mort/P, zone ventilée. Attendre la première mesure puis effectuer un démarrage normal. Si le moteur ne part pas, ne pas maintenir le démarreur plus de 3 secondes. Confirmer Rotation réelle après l’essai seulement si le moteur a réellement tourné ; sinon arrêter. Aucune commande active.":test.action==Mems2jWorkshop.Action.TPS?"Contact mis, moteur arrêté, véhicule immobilisé. Après la première mesure, enfoncer lentement la pédale à fond puis la relâcher. Appuyer sur Cycle terminé après le cycle réel complet, ou Arrêter pour annuler. 30 s maximum. Aucune commande active.":test.action==Mems2jWorkshop.Action.MAP?"Véhicule immobilisé, frein serré, point mort/P, zone ventilée. Moteur au ralenti, papillon fermé, climatisation et consommateurs coupés pendant au moins 10 secondes. Le profil doit correspondre au véhicule réel. Acquisition exclusive, aucune commande active.":test.action==Mems2jWorkshop.Action.BATTERY?"Contact mis, véhicule immobilisé. Trois lectures de tension sur au moins 500 ms, référence minimale 11 V. Aucune commande active.":test.action==Mems2jWorkshop.Action.ROM_TEST?"Moteur arrêté, véhicule immobilisé. Une demande de checksum ROM C8 suivie d’une lecture du résultat mémorisé ; aucun zéro ne certifie un autotest récent ou le bon état complet de l’ECU.":test.action.readOnly()?"Lire le résultat mémorisé, sans déclencher le test. Ne pas interpréter le résultat comme récent.":"Moteur arrêté, véhicule immobilisé. Respecter les procédures atelier de sécurité carburant et haute tension ; sélectionner la voie logique réellement confirmée. Une seule demande, niveau de session 3 et régime nul vérifiés avant envoi. Un acquittement ne prouve pas une étincelle ou une injection physique.")
            .setView(verified).setNegativeButton("Annuler",null).setPositiveButton("Confirmer",(d,i)->{
                if(!verified.isChecked()||!workshop2jButton.isEnabled()||request!=workshop2jRequested||token!=stop||token.get()||!test.valid())return;
                workshop2jCancel.set(false);workshop2jFinish.set(false);workshop2jFinishReady=false;workshop2jRunning=test.action;workshop2jRunningRequest=test;if(test.action==Mems2jWorkshop.Action.WARMUP||test.action.instrument()||test.action.restartLink())getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);workshop2jWaiting=true;workshop2jReady=false;update2jControls();workshop2jStatus.setText("Demande "+test.action.label);request.set(test);
            }).create();
        dialog.setOnShowListener(d->{Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});dialog.show();
    }
    private void askMems2jSettings(){askMems2jSettings((Mems2jLearnedSettings.Action)settings2jSelector.getSelectedItem());}
    private void askMems2jSettings(Mems2jLearnedSettings.Action action){
        if(!settings2jButton.isEnabled()||settings2jRequested==null||stop==null||stop.get()||action==null)return;
        AtomicReference<Mems2jLearnedSettings.Action> request=settings2jRequested;AtomicBoolean sessionStop=stop;
        new android.app.AlertDialog.Builder(this).setTitle(action.label)
            .setMessage(action.precautions())
            .setNegativeButton("Annuler",null).setPositiveButton("Confirmer",(d,i)->{
                if(!settings2jButton.isEnabled()||settings2jRequested!=request||stop!=sessionStop||sessionStop.get())return;
                settings2jWaiting=true;settings2jAffectsFaults=action.affectsFaults();settings2jReady=false;update2jControls();show2jAdaptations(null);
                if(settings2jAffectsFaults)kwpFaults.setText("Relecture DTC en attente");settings2jStatus.setText("Demande "+action.label+" · confirmation en attente");request.set(action);
            }).show();
    }
    private void update5asConfiguration(){
        boolean liveSession=active&&activeFamily==4&&stop!=null&&!stop.get();
        boolean free=liveSession&&config5asReady&&!manual5asWaiting&&!config5asWaiting&&!output5asWaiting&&!observe5asWaiting&&!learning5asWaiting&&!learning5asActive&&!plip5asWaiting&&!plip5asActive&&!lock5asActive&&!lock5asWaiting;
        manual5asRead.setEnabled(free);live5asToggle.setEnabled(free);live5asToggle.setText(getString(live5asEnabled!=null&&live5asEnabled.get()?R.string.fiveas_pause:R.string.fiveas_resume));
        config5asButton.setEnabled(free);config5asEdit.setEnabled(free&&config5asVerified!=null);config5asCompare.setEnabled(free&&config5asVerified!=null&&reference5as!=null);verify5as.setEnabled(free&&reference5as!=null);recover5as.setEnabled(free&&reference5as!=null&&target5as!=null);apply5asTarget.setEnabled(free&&config5asVerified!=null&&target5as!=null);output5asSelector.setEnabled(free);output5asStart.setEnabled(free);
        output5asStop.setEnabled(liveSession&&output5asWaiting&&output5asCancel!=null&&!output5asCancel.get());
        lock5asSelector.setEnabled(free);lock5asStart.setEnabled(free);lock5asStop.setEnabled(liveSession&&(lock5asActive||lock5asWaiting)&&lock5asStopRequested!=null&&!lock5asStopRequested.get());
        observe5asSelector.setEnabled(free);observe5asStart.setEnabled(free);observe5asFinish.setEnabled(liveSession&&observe5asWaiting&&observe5asStop!=null&&!observe5asStop.get());
        plip5asStart.setEnabled(free);plip5asStop.setEnabled(liveSession&&plip5asActive&&!plip5asWaiting);plip5asReset.setEnabled(liveSession&&plip5asActive&&!plip5asWaiting);
        learning5asStart.setEnabled(free);learning5asFinish.setEnabled(liveSession&&learning5asActive&&!learning5asWaiting);
    }
    private String localizedPlip(Lucas5AsPlipMonitor monitor,int state){
        StringBuilder text=new StringBuilder(getString(state));
        text.append('\n').append(monitor.lastChanged()<0?getString(R.string.plip_unchanged):getString(R.string.plip_last)+" "+monitor.lastChanged());
        return text.append('\n').append(getString(R.string.plip_warning)).toString();
    }
    private void requestPlip5as(Lucas5AsPlipMonitor.Command command){
        Button b=command==Lucas5AsPlipMonitor.Command.START?plip5asStart:command==Lucas5AsPlipMonitor.Command.STOP?plip5asStop:plip5asReset;
        if(!b.isEnabled()||plip5asRequested==null||stop==null||stop.get())return;
        if(plip5asRequested.compareAndSet(null,command)){plip5asWaiting=true;plip5asStatus.setText(getString(R.string.plip_pending));update5asConfiguration();}
    }
    private void ask5asLearning(){
        if(!learning5asStart.isEnabled()||learning5asStartRequest==null||stop==null||stop.get())return;
        AtomicBoolean token=stop,request=learning5asStartRequest;
        CheckBox verified=new CheckBox(this);verified.setText(getString(R.string.aux_learning_check));
        android.app.AlertDialog confirmation=new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.aux_learning_title))
            .setMessage(getString(R.string.aux_learning_confirm))
            .setView(verified).setNegativeButton(getString(R.string.aux_cancel),null).setPositiveButton(getString(R.string.aux_start),(d,i)->{
                if(!verified.isChecked()||request!=learning5asStartRequest||token!=stop||token.get()||!learning5asStart.isEnabled())return;
                config5asVerified=null;config5asStatus.setText("Configuration à relire après l’apprentissage.");learning5asWaiting=true;learning5asStatus.setText("Démarrage demandé — dialogue normal suspendu");update5asConfiguration();request.set(true);
            }).create();
        confirmation.setOnShowListener(d->{Button positive=confirmation.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});confirmation.show();
    }
    private void finish5asLearning(){
        if(!learning5asFinish.isEnabled()||learning5asFinishRequest==null||stop==null||stop.get())return;
        learning5asWaiting=true;learning5asStatus.setText("Fin demandée — transmission en attente");update5asConfiguration();learning5asFinishRequest.set(true);
    }
    private void ask5asObservation(){
        if(!observe5asStart.isEnabled()||observe5asRequested==null||stop==null||stop.get())return;
        Lucas5AsStatusSample.Input input=(Lucas5AsStatusSample.Input)observe5asSelector.getSelectedItem();if(input==null)return;
        AtomicBoolean token=stop,finish=observe5asStop;AtomicReference<Lucas5AsStatusSample.Input> request=observe5asRequested;
        new android.app.AlertDialog.Builder(this).setTitle("Observer : "+input.label)
            .setMessage("Véhicule immobilisé ou banc sécurisé. Observer les niveaux électriques pendant 15 secondes sur les réponses normales du boîtier. Ne provoquer aucun déclenchement de contact de sécurité, ni choc ; n’effectuer que des manipulations ordinaires et sans risque. Aucune commande ni modification n’est émise.")
            .setNegativeButton("Annuler",null).setPositiveButton("Observer",(d,i)->{
                if(token!=stop||request!=observe5asRequested||token.get()||!observe5asStart.isEnabled())return;
                finish.set(false);observe5asWaiting=true;observe5asStatus.setText("Attente de la première lecture");update5asConfiguration();request.set(input);
            }).show();
    }
    private int lockTextId(Lucas5AsLockCycle.Output output){
        switch(output){case UNLOCK:return R.string.lock_unlock;case LOCK:return R.string.lock_lock;default:return R.string.lock_superlock;}
    }
    private void ask5asLock(){
        if(!lock5asStart.isEnabled()||lock5asRequested==null||stop==null||stop.get())return;
        int index=lock5asSelector.getSelectedItemPosition();Lucas5AsLockCycle.Output[] choices=Lucas5AsLockCycle.Output.values();if(index<0||index>=choices.length)return;Lucas5AsLockCycle.Output output=choices[index];
        AtomicBoolean token=stop;AtomicReference<Lucas5AsLockCycle.Output> request=lock5asRequested;
        CheckBox verified=new CheckBox(this);verified.setText(getString(R.string.lock_check));
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(getString(lockTextId(output)))
            .setMessage(getString(R.string.lock_warning))
            .setView(verified).setNegativeButton(getString(R.string.aux_cancel),null).setPositiveButton(getString(R.string.aux_start),(d,i)->{
                if(!verified.isChecked()||stop!=token||token.get()||lock5asRequested!=request||!lock5asStart.isEnabled())return;
                lock5asStopRequested.set(false);lock5asWaiting=true;getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                lock5asStatus.setText(getString(R.string.lock_pending_start));update5asConfiguration();request.set(output);
            }).create();
        dialog.setOnShowListener(d->{Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});dialog.show();
    }
    private void ask5asOutput(){
        if(!output5asStart.isEnabled()||output5asRequested==null||stop==null||stop.get())return;
        Lucas5AsOutput output=(Lucas5AsOutput)output5asSelector.getSelectedItem();if(output==null)return;
        AtomicBoolean token=stop,abort=output5asCancel;AtomicReference<Lucas5AsOutput> request=output5asRequested;
        new android.app.AlertDialog.Builder(this).setTitle("Tester : "+output)
            .setMessage("Confirmer que le véhicule est immobilisé ou que le banc est sécurisé, que la sortie est réellement présente, et que son activation ne présente pas de risque. Impulsion de 900 ms nominales, arrêt manuel possible. Aucune confirmation ECU de l’activation ou de l’arrêt n’est établie.")
            .setNegativeButton("Annuler",null).setPositiveButton("Tester",(d,i)->{
                if(token!=stop||request!=output5asRequested||token.get()||!output5asStart.isEnabled())return;
                abort.set(false);output5asWaiting=true;output5asStatus.setText("Test demandé");update5asConfiguration();request.set(output);
            }).show();
    }
    private void prepare5asTarget(){
        if(!apply5asTarget.isEnabled()||config5asVerified==null||target5as==null||stop==null||stop.get())return;
        if(config5asVerified.same(target5as)){showHelpText(getString(R.string.five_prepare_target),getString(R.string.five_match));return;}
        confirm5asChange(stop,config5asApplyRequested,config5asVerified,target5as,target5asName);
    }
    private void compare5asReference(){
        if(!config5asCompare.isEnabled()||config5asVerified==null||reference5as==null||stop==null||stop.get())return;
        final Lucas5AsNamedSettings original=config5asVerified,target=reference5as;final String source=reference5asName;
        final AtomicBoolean token=stop;final AtomicReference<Named5asChange> request=config5asApplyRequested;
        android.app.AlertDialog.Builder comparison=new android.app.AlertDialog.Builder(this).setTitle("Comparer les paramètres nommés")
            .setMessage("Référence locale : "+source+"\n\nActuel → référence :\n"+original.differencesTo(target)+"\n\nComparaison en lecture seule. La sauvegarde ne contient ni identité ECU ni télécommande. La compatibilité du boîtier de remplacement doit être établie séparément.")
            .setNegativeButton(getString(R.string.help_close),null);
        if(!original.same(target))comparison.setPositiveButton("Préparer l’application",(d,i)->{
            if(token==stop&&!token.get()&&request==config5asApplyRequested&&original==config5asVerified&&target==reference5as&&config5asCompare.isEnabled())
                confirm5asChange(token,request,original,target,source);
        });
        comparison.show();
    }
    private void edit5asConfiguration(){
        if(!config5asEdit.isEnabled()||config5asVerified==null||stop==null||stop.get()||config5asApplyRequested==null)return;
        final Lucas5AsNamedSettings original=config5asVerified;final AtomicBoolean token=stop;final AtomicReference<Named5asChange> request=config5asApplyRequested;
        show5asNamedForm(original,()->token==stop&&!token.get()&&request==config5asApplyRequested&&original==config5asVerified&&config5asEdit.isEnabled(),target->{
            if(original.same(target)){showHelpText(getString(R.string.aux_configuration),getString(R.string.five_match));return;}
            confirm5asChange(token,request,original,target,"édition manuelle");
        });
    }
    private void show5asNamedForm(Lucas5AsNamedSettings original,java.util.function.BooleanSupplier available,java.util.function.Consumer<Lucas5AsNamedSettings> callback){
        ScrollView scroll=new ScrollView(this);LinearLayout form=column();form.setPadding(dp(16),dp(10),dp(16),dp(6));scroll.addView(form);
        CheckBox hazards=new CheckBox(this);hazards.setText(R.string.five_hazards);hazards.setChecked(original.flashHazards);
        CheckBox lowLed=new CheckBox(this);lowLed.setText(R.string.five_low_led);lowLed.setChecked(original.lowBatteryLed);
        CheckBox doublePress=new CheckBox(this);doublePress.setText(R.string.five_double_press);doublePress.setChecked(original.lowBatteryDoublePress);
        CheckBox bonnet=new CheckBox(this);bonnet.setText(R.string.five_bonnet);bonnet.setChecked(original.bonnetGroundedWhenOpen);
        for(CheckBox check:new CheckBox[]{hazards,lowLed,doublePress,bonnet})margin(form,check,-2);
        TextView disarmedLabel=new TextView(this);disarmedLabel.setText(R.string.five_led_off);margin(form,disarmedLabel,-2);
        EditText disarmed=new EditText(this);disarmed.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);disarmed.setText(Integer.toString(original.disarmedPattern));margin(form,disarmed,-2);
        TextView armedLabel=new TextView(this);armedLabel.setText(R.string.five_led_on);margin(form,armedLabel,-2);
        EditText armed=new EditText(this);armed.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);armed.setText(Integer.toString(original.armedPattern));margin(form,armed,-2);
        TextView hint=new TextView(this);hint.setText(R.string.five_local_only);margin(form,hint,-2);
        android.app.AlertDialog edit=new android.app.AlertDialog.Builder(this).setTitle(R.string.aux_configuration).setView(scroll).setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,null).create();
        edit.setOnShowListener(d->edit.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            if(!available.getAsBoolean()){edit.dismiss();return;}
            int off,on;
            try{off=Integer.parseInt(disarmed.getText().toString());if(off<0||off>255)throw new NumberFormatException();}
            catch(NumberFormatException ex){disarmed.setError("0–255");return;}
            try{on=Integer.parseInt(armed.getText().toString());if(on<0||on>255)throw new NumberFormatException();}
            catch(NumberFormatException ex){armed.setError("0–255");return;}
            Lucas5AsNamedSettings target=new Lucas5AsNamedSettings(hazards.isChecked(),lowLed.isChecked(),doublePress.isChecked(),bonnet.isChecked(),off,on);
            edit.dismiss();callback.accept(target);
        }));edit.show();
    }
    private void confirm5asChange(AtomicBoolean token,AtomicReference<Named5asChange> request,Lucas5AsNamedSettings original,Lucas5AsNamedSettings target,String source){
        CheckBox verified=new CheckBox(this);verified.setText("Je confirme le montage, la compatibilité des réglages, un véhicule immobilisé et une alimentation stable. Je ne coupe pas le contact ni l’USB pendant l’application.");
        android.app.AlertDialog confirmation=new android.app.AlertDialog.Builder(this).setTitle("Confirmer l’application au 5AS")
            .setMessage("Cible : "+source+"\n\n"+original.differencesTo(target)+"\n\nMotif désarmé cible : "+Lucas5AsConfiguration.ledTiming(target.disarmedPattern).describe()
                +"\nMotif armé cible : "+Lucas5AsConfiguration.ledTiming(target.armedPattern).describe()
                +"\n\nDeux sauvegardes nommées (avant et cible) sont créées, la référence est relue deux fois, les bits non concernés sont conservés et chaque écriture est vérifiée. Aucune répétition automatique si une réponse manque. Retour normal et nouvelle lecture avant toute autre modification.")
            .setView(verified).setNegativeButton("Annuler",null).setPositiveButton("Appliquer",(d,i)->{
                if(!verified.isChecked()||token!=stop||token.get()||request!=config5asApplyRequested||original!=config5asVerified||!config5asEdit.isEnabled())return;
                config5asVerified=null;config5asWaiting=true;config5asApplyWaiting=true;config5asReady=false;config5asStatus.setText("Application demandée — sauvegarde et vérification en attente");
                update5asConfiguration();request.set(new Named5asChange(original,target,source));
            }).create();
        confirmation.setOnShowListener(d->{Button positive=confirmation.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});confirmation.show();
    }
    private void ask5asConfiguration(){ask5asRead(new FiveAsRead(null,null));}
    private void ask5asRead(FiveAsRead operation){
        if(!config5asButton.isEnabled()||config5asRequested==null||stop==null||stop.get())return;
        AtomicBoolean token=stop;AtomicReference<FiveAsRead> request=config5asRequested;
        int title=operation.original==null?R.string.aux_configuration:operation.target==null?R.string.five_verify:R.string.five_recovery;
        new android.app.AlertDialog.Builder(this).setTitle(title)
            .setMessage(getString(R.string.five_fresh_read))
            .setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                if(token!=stop||request!=config5asRequested||token.get()||!config5asButton.isEnabled())return;
                config5asVerified=null;config5asWaiting=true;config5asReady=false;config5asStatus.setText(getString(R.string.fiveas_pending));update5asConfiguration();request.set(operation);
            }).show();
    }
    private String describe5asRead(FiveAsRead operation,Lucas5AsNamedSettings actual){
        if(operation.original==null)return "";
        StringBuilder text=new StringBuilder("\n\n");
        if(actual==null)return text.append(getString(R.string.five_unavailable)).toString();
        if(operation.target==null){
            text.append(getString(operation.original.same(actual)?R.string.five_match:R.string.five_mismatch));
            return text.append('\n').append(operation.original.differencesTo(actual)).toString();
        }
        Lucas5AsRecovery.State state=Lucas5AsRecovery.classify(operation.original,operation.target,actual);
        int[] states={R.string.five_unavailable,R.string.five_original,R.string.five_target_match,R.string.five_mixed,R.string.five_unexpected,R.string.five_identical};
        text.append(getString(states[state.ordinal()])).append("\n\n");
        String[] names={getString(R.string.five_hazards),getString(R.string.five_low_led),getString(R.string.five_double_press),getString(R.string.five_bonnet),getString(R.string.five_led_off),getString(R.string.five_led_on)};
        String[][] rows=Lucas5AsRecovery.rows(operation.original,operation.target,actual);
        text.append(getString(R.string.five_recovery_columns)).append('\n');
        for(int i=0;i<rows.length;i++)text.append(names[i]).append(" : ").append(android.text.TextUtils.join(" / ",rows[i])).append('\n');
        return text.append(getString(R.string.five_recovery_limit)).toString();
    }
    private void updateRc5Clear(){
        boolean free=active&&activeFamily==5&&stop!=null&&!stop.get()&&!rc5ClearWaiting&&!rc5Busy;
        rc5ClearButton.setEnabled(free&&rc5ClearReady);rc5ReadButton.setEnabled(free);rc5IdentityButton.setEnabled(free);
    }
    private void requestRc5Read(boolean identification){
        AtomicBoolean request=identification?rc5IdentityRequested:rc5ReadRequested;
        if(request==null||stop==null||stop.get()||!(identification?rc5IdentityButton:rc5ReadButton).isEnabled())return;
        rc5Busy=true;rc5ClearReady=false;rc5ReadStatus.setText(getString(R.string.rc5_reading));updateRc5Clear();request.set(true);
    }
    private String rc5IdentificationText(Rc5Identification id){
        String missing=getString(R.string.rc5_unavailable);
        StringBuilder text=new StringBuilder();
        if(id.payloadLength<15)text.append(getString(R.string.rc5_identity_partial,id.payloadLength)).append('\n');
        text.append(getString(R.string.rc5_type,id.variant==1?"EC5":id.variant==2?"RC5":getString(R.string.rc5_text_16833)));
        text.append('\n').append(getString(R.string.rc5_barcode,id.barcode==null?missing:id.barcode));
        String cfg=missing;
        if(id.configuration!=null){
            List<String> names=new ArrayList<>();
            int[] labels={R.string.rc5_driver,R.string.rc5_passenger1,R.string.rc5_passenger2,R.string.rc5_right,R.string.rc5_left};
            for(int i=0;i<5;i++)if((id.circuitMask&(1<<i))!=0)names.add(getString(labels[i]));
            cfg=names.isEmpty()?getString(R.string.rc5_no_circuits):TextJoin.join(", ",names);
            if(id.configuration<0xe0)cfg=id.configuration==1?cfg+" ("+getString(R.string.rc5_legacy)+")":getString(R.string.rc5_all_circuits);
            cfg+=" ("+String.format(Locale.ROOT,"%02X",id.configuration)+")";
        }
        return text.append('\n').append(getString(R.string.rc5_config,cfg)).append("\n").append(getString(R.string.rc5_followup_identity_payload,id.payloadHex())).append("\nEE : ").append(id.packetHex()).append("\n").append(getString(R.string.rc5_followup_declared_only)).toString();
    }
    private String rc5ClearUi(Rc5Clear.Result result){
        int state=!result.attempted?R.string.rc5_followup_clear_not_sent:!result.acknowledged?R.string.rc5_followup_clear_no_ack:
            result.after==null||!result.after.complete?R.string.rc5_followup_clear_incomplete:R.string.rc5_followup_clear_ack;
        StringBuilder text=new StringBuilder(getString(state));
        if(result.interrupted)text.append("\n").append(getString(R.string.rc5_followup_clear_interrupted));
        Rc5DtcComparison.Result delta=result.comparison();
        if(delta.complete){
            text.append("\n").append(getString(R.string.rc5_followup_delta_summary,delta.beforeCount,delta.afterCount,delta.retained,delta.noLongerReceived,delta.newlyReceived));
            for(Rc5DtcComparison.Entry entry:delta.entries)text.append("\n").append(String.format(Locale.ROOT,"%04X",entry.code)).append(" : ").append(entry.before).append(" → ").append(entry.after);
        }else text.append("\n").append(getString(R.string.rc5_followup_delta_unavailable));
        return text.append("\n").append(getString(R.string.rc5_followup_clear_limit)).toString();
    }
    private void askRc5Clear(){
        if(!rc5ClearButton.isEnabled()||rc5ClearRequested==null||stop==null||stop.get())return;
        AtomicBoolean token=stop,request=rc5ClearRequested;
        CheckBox verified=new CheckBox(this);verified.setText(getString(R.string.rc5_clear_check));
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.rc5_clear_question))
            .setMessage(getString(R.string.rc5_clear_explanation))
            .setView(verified).setNegativeButton(getString(android.R.string.cancel),null).setPositiveButton(getString(R.string.rc5_clear),(d,i)->{
                if(!verified.isChecked()||request!=rc5ClearRequested||token!=stop||token.get()||!rc5ClearButton.isEnabled())return;
                rc5ClearWaiting=true;rc5Busy=true;rc5ClearReady=false;rc5ClearStatus.setText(getString(R.string.rc5_clear_pending));updateRc5Clear();request.set(true);
            }).create();
        dialog.setOnShowListener(d->{Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));});dialog.show();
    }
    private void update3Controls(){
        boolean liveSession=active&&activeFamily==3&&stop!=null&&!stop.get();
        boolean free=liveSession&&!clear3Waiting&&!workshop3Waiting;
        clear3.setEnabled(free&&clear3Ready);
        workshop3Start.setEnabled(free&&clear3Ready);workshop3Selector.setEnabled(free);
        boolean running=liveSession&&workshop3Waiting&&workshop3Cancel!=null&&!workshop3Cancel.get();
        workshop3Stop.setEnabled(running);
        boolean tps=running&&workshop3Running==Mems3Workshop.Mode.TPS;
        workshop3Finish.setVisibility(tps?View.VISIBLE:View.GONE);workshop3Finish.setEnabled(tps&&workshop3FinishReady&&!workshop3Confirmed.get());
        refreshParityActions();
    }
    private void askMems3Workshop(){
        if(!workshop3Start.isEnabled()||workshop3Requested==null||stop==null||stop.get())return;
        Mems3Workshop.Mode mode=(Mems3Workshop.Mode)workshop3Selector.getSelectedItem();if(mode==null)return;
        AtomicReference<Mems3Workshop.Mode> request=workshop3Requested;AtomicBoolean token=stop;
        new android.app.AlertDialog.Builder(this).setTitle(mode.label).setMessage(AndroidHelp.mems3(mode))
            .setNegativeButton("Annuler",null).setPositiveButton("Démarrer",(d,i)->{
                if(request!=workshop3Requested||token!=stop||token.get()||!workshop3Start.isEnabled()||mode!=workshop3Selector.getSelectedItem())return;
                workshop3Cancel.set(false);workshop3Confirmed.set(false);workshop3Waiting=true;workshop3FinishReady=false;workshop3Running=mode;
                getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
                workshop3Status.setText("Acquisition en cours · attendre les nouvelles mesures");update3Controls();request.set(mode);
            }).show();
    }
    private void askMems3Clear(){
        if(!clear3.isEnabled()||clear3Requested==null||stop==null||stop.get())return;
        AtomicBoolean request=clear3Requested,token=stop;
        new android.app.AlertDialog.Builder(this).setTitle("Effacer les défauts MEMS 3 ?")
            .setMessage("Les historiques peuvent être perdus. Immobiliser le véhicule selon la procédure du constructeur. Une lecture initiale, une seule demande 14 0000, puis relecture distincte après acquittement. Les défauts actifs peuvent persister.")
            .setNegativeButton("Annuler",null).setPositiveButton("Effacer",(d,i)->{
                if(request!=clear3Requested||token!=stop||token.get()||!clear3.isEnabled())return;
                clear3Waiting=true;clear3Ready=false;update3Controls();clear3Status.setText("Effacement demandé · relecture en attente");kwpFaults.setText("Relecture DTC en attente");request.set(true);
            }).show();
    }
    private void askMems2jClear(){
        if(!active||activeFamily!=2||clear2jWaiting||settings2jWaiting||!clear2jReady||clear2jRequested==null||stop==null||stop.get())return;
        AtomicBoolean request=clear2jRequested,sessionStop=stop;
        new android.app.AlertDialog.Builder(this).setTitle("Effacer les historiques MEMS 2J ?")
            .setMessage("Les historiques ciblés seront perdus. Immobiliser le véhicule selon la procédure atelier. Le logiciel renouvelle la session de diagnostic, envoie CB une seule fois puis relit les groupes historiques. Les défauts présents peuvent persister.")
            .setNegativeButton("Annuler",null).setPositiveButton("Effacer",(d,i)->{
                if(!active||activeFamily!=2||clear2jRequested!=request||stop!=sessionStop||sessionStop.get()||!clear2j.isEnabled())return;
                clear2jWaiting=true;clear2jReady=false;update2jControls();kwpFaults.setText("Relecture DTC en attente");
                clear2jStatus.setText("Effacement demandé · ne pas interrompre le dialogue");request.set(true);
            }).show();
    }
    private void askRoscoClear(){
        if(!active||activeFamily<0||activeFamily>1||clearWaiting||workshopWaiting||clearRequested==null||stop==null||stop.get())return;
        AtomicBoolean request=clearRequested,cancelled=stop;
        new android.app.AlertDialog.Builder(this).setTitle("Effacer les défauts ?")
            .setMessage("Les historiques peuvent être perdus. La commande sera envoyée une seule fois, puis les défauts seront relus.")
            .setNegativeButton("Annuler",null)
            .setPositiveButton("Effacer",(dialog,which)->{
                if(!active||clearRequested!=request||stop!=cancelled||cancelled.get()||clearWaiting||!clearRosco.isEnabled())return;
                clearWaiting=true;rapidPhase1Ready=false;updateRoscoActions();clearStatus.setText("Effacement demandé · relecture en attente");
                request.set(true);
            }).show();
    }
    private void updateRoscoActions(){
        boolean liveSession=active&&activeFamily>=0&&activeFamily<=1&&stop!=null&&!stop.get();
        boolean observing=sensorObservation!=null&&sensorObservation.active();
        boolean free=liveSession&&!clearWaiting&&!workshopWaiting&&!observing&&!contactCycle.active();
        if(cycleStart!=null)cycleStart.setEnabled(free&&contactCycle.canStart(Wire.now()));
        if(currentButton!=null)currentButton.setEnabled(free&&roscoSampleReady);
        if(referenceButton!=null)referenceButton.setEnabled(free&&roscoSampleReady);
        if(guidedRoscoButton!=null)guidedRoscoButton.setEnabled(free&&roscoSampleReady);
        clearRosco.setEnabled(free&&roscoDtcReady);
        stepperButton.setEnabled(free&&workshopReady);
        outputSelector.setEnabled(free);
        RoscoWorkshop.Action selected=(RoscoWorkshop.Action)outputSelector.getSelectedItem();
        boolean outputReady=selected!=null&&(selected==RoscoWorkshop.Action.MODE4_RAPID_2?roscoSampleReady&&rapidPhase1Ready:(selected.hotReadOnly()||selected.mode4Live()||selected==RoscoWorkshop.Action.MODE4_RAPID_1)?roscoSampleReady:selected.hotMaintenance()?workshopHotReady:selected.manualIac()?workshopReady:workshopStationary);
        outputButton.setEnabled(free&&outputReady);
        if(engineSecurityButton!=null&&activeFamily>=0&&activeFamily<=1){engineSecurityButton.setEnabled(free&&workshopStationary&&RoscoWorkshop.Action.LEGACY_5AS_SIGNAL.supportedBy(activeFamily==0));refreshReplacement(false);engineSecurityStop.setEnabled(liveSession&&legacy5asRunning&&workshopCancel!=null&&!workshopCancel.get());}
        releaseAllButton.setEnabled(free&&roscoSampleReady);
        workshopStopButton.setEnabled(liveSession&&workshopWaiting&&workshopCancel!=null&&!workshopCancel.get());
        refreshDesktopEngineActions();
        if(sensorSelector!=null){
            sensorSelector.setEnabled(free);
            RoscoSensorObservation.Mode mode=(RoscoSensorObservation.Mode)sensorSelector.getSelectedItem();
            sensorStart.setEnabled(free&&sensorObservation!=null&&mode!=null&&sensorObservation.canStart(mode,Wire.now()));
            boolean stagedInput=mode==RoscoSensorObservation.Mode.PN||mode==RoscoSensorObservation.Mode.AC;
            sensorAdvance.setVisibility(mode==RoscoSensorObservation.Mode.MAP||(stagedInput&&observing)?View.VISIBLE:View.GONE);
            sensorAdvance.setText(stagedInput&&observing?sensorObservation.advanceLabel():"Démarrer la mesure transitoire MAP");
            sensorAdvance.setEnabled(liveSession&&observing&&sensorObservation.canAdvance(Wire.now()));
            sensorFinish.setText(mode==RoscoSensorObservation.Mode.MIL?"Déclarer l’état du MIL":mode==RoscoSensorObservation.Mode.CONTACT||mode==RoscoSensorObservation.Mode.WARMUP?"Terminer et enregistrer":mode==RoscoSensorObservation.Mode.TEMPERATURE||mode==RoscoSensorObservation.Mode.BATTERY||mode==RoscoSensorObservation.Mode.LAMBDA||mode==RoscoSensorObservation.Mode.LAMBDA_REGULATION?"Terminer et enregistrer":"Cycle ou tentative effectué(e)");
            sensorFinish.setEnabled(liveSession&&observing&&sensorObservation.ready(Wire.now()));
            sensorCancel.setEnabled(liveSession&&observing);
        }
        refreshParityActions();
    }
    private void refreshContactCycle(){
        if(simulationButton!=null)simulationButton.setEnabled(simulationActive||analysisAvailable()&&!changingTheme&&!contactCycle.active());
        if(cycleStatus==null)return;
        cycleStatus.setText(contactCycle.status());
        RoscoContactCycle.Phase phase=contactCycle.phase();
        boolean off=phase==RoscoContactCycle.Phase.AWAIT_OFF,reconnect=phase==RoscoContactCycle.Phase.AWAIT_RECONNECT;
        cycleNext.setText(reconnect?"Contact II remis — reconnecter":"Confirmer l’extinction physique");
        cycleNext.setEnabled(!active&&pending==null&&(off||reconnect));cycleCancel.setEnabled(contactCycle.active());
        if(!active&&pending==null){
            final java.io.File log=cycleLog;final java.util.List<String> notes=contactCycle.drainNotes();
            if(log!=null&&!notes.isEmpty()&&!destroyed)worker.execute(()->{
                try(java.io.Writer out=new java.io.OutputStreamWriter(new java.io.FileOutputStream(log,true),java.nio.charset.StandardCharsets.UTF_8)){
                    for(String note:notes)out.write(System.currentTimeMillis()+" "+note+"\n");
                }catch(IOException e){post(()->cycleStatus.setText(contactCycle.status()+" · Erreur journal du cycle"));}
            });
        }
    }
    private final Runnable cycleTimer=new Runnable(){@Override public void run(){
        if(destroyed)return;contactCycle.expire(Wire.now());refreshContactCycle();updateRoscoActions();
        if(contactCycle.active())cycleStatus.postDelayed(this,500);
    }};
    private void askContactCycle(){
        AtomicBoolean token=stop;
        if(!cycleStart.isEnabled()||token==null)return;
        new android.app.AlertDialog.Builder(this).setTitle("Cycle de contact DDBC4702")
            .setMessage("Moteur arrêté, véhicule immobilisé. Conserver le même calculateur et adaptateur. Attendre la fin de la mesure initiale avant de couper le contact. Le programme ne déclenche aucun autotest mémoire.")
            .setNegativeButton("Annuler",null).setPositiveButton("Acquérir avant coupure",(d,i)->{
                if(stop!=token||token.get()||!cycleStart.isEnabled())return;
                if(contactCycle.start(Wire.now())){refreshContactCycle();updateRoscoActions();cycleStatus.removeCallbacks(cycleTimer);cycleStatus.post(cycleTimer);}
            }).show();
    }
    private void advanceContactCycle(){
        if(!cycleNext.isEnabled()||active||pending!=null)return;
        if(contactCycle.phase()==RoscoContactCycle.Phase.AWAIT_OFF){contactCycle.confirmOff(Wire.now());refreshContactCycle();return;}
        if(contactCycle.phase()!=RoscoContactCycle.Phase.AWAIT_RECONNECT||contactCycle.expire(Wire.now())){refreshContactCycle();return;}
        int f=contactCycle.family();
        for(int i=0;i<ports.size();i++)if(contactCycle.matches(f,usbKey(ports.get(i)))){
            adapter.setSelection(i,false);family.setSelection(f,false);requestConnection(f);cycleNext.setEnabled(false);return;
        }
        contactCycle.cancel("Même port USB introuvable");refreshContactCycle();updateRoscoActions();
    }
    private void refreshSensor(){
        if(sensorObservation!=null)sensorStatus.setText(sensorObservation.status());
        updateRoscoActions();
    }
    private void finishSensor(){
        RoscoSensorObservation observation=sensorObservation;
        if(observation==null||!sensorFinish.isEnabled())return;
        if(sensorSelector.getSelectedItem()!=RoscoSensorObservation.Mode.MIL){observation.finish(Wire.now());refreshSensor();return;}
        AtomicBoolean token=stop;final int[] selected={0};
        new android.app.AlertDialog.Builder(this).setTitle("Témoin MIL : état constaté")
            .setSingleChoiceItems(RoscoContactObservation.LAMP_STATES,0,(d,i)->selected[0]=i)
            .setNegativeButton("Annuler",null).setPositiveButton("Enregistrer",(d,i)->{
                if(sensorObservation!=observation||stop!=token||token==null||token.get())return;
                if(observation.finishLamp(Wire.now(),selected[0]))refreshSensor();
            }).show();
    }
    private void askRoscoVisual(RoscoSensorObservation observation,AtomicBoolean token,RoscoWorkshop.Action action){
        if(sensorObservation!=observation||stop!=token||token.get())return;
        final int[] selected={0};
        String[] choices=RoscoActuationObservation.choices(action);
        new android.app.AlertDialog.Builder(this).setTitle(action.label)
            .setSingleChoiceItems(choices,0,(d,i)->selected[0]=i)
            .setNegativeButton("Non renseigné",(d,i)->recordRoscoVisual(observation,token,action,0))
            .setOnCancelListener(d->recordRoscoVisual(observation,token,action,0))
            .setPositiveButton("Enregistrer",(d,i)->recordRoscoVisual(observation,token,action,selected[0])).show();
    }
    private void recordRoscoVisual(RoscoSensorObservation observation,AtomicBoolean token,RoscoWorkshop.Action action,int selected){
        if(sensorObservation!=observation||stop!=token||token.get())return;
        String note=RoscoActuationObservation.note(action,selected);
        if(observation.note(note))workshopStatus.setText(workshopStatus.getText()+"\n"+note);
    }
    private boolean currentSession(RoscoSensorObservation observation,AtomicBoolean token){
        return observation!=null&&sensorObservation==observation&&stop==token&&token!=null&&!token.get()&&currentButton.isEnabled();
    }
    private boolean guidedRoscoSession(RoscoSensorObservation observation,AtomicBoolean token){
        return observation!=null&&observation==sensorObservation&&token!=null&&token==stop&&!token.get()&&guidedRoscoButton.isEnabled();
    }
    private void askRoscoGuided(){
        RoscoSensorObservation observation=sensorObservation;AtomicBoolean token=stop;
        if(!guidedRoscoSession(observation,token))return;
        RoscoGuided[] choices=RoscoGuided.values();
        String[] labels=Arrays.stream(choices).map(c->c.label).toArray(String[]::new);
        new android.app.AlertDialog.Builder(this).setTitle("DDBC2906 — sélection manuelle des sous-tests identifiés")
            .setItems(labels,(d,index)->{
                if(!guidedRoscoSession(observation,token))return;
                RoscoGuided choice=choices[index];
                observation.note("DDBC2906 sélection manuelle — "+choice.label);
                if(choice==RoscoGuided.REFERENCES){askRoscoReferences();return;}
                if(choice.mode!=null){
                    sensorSelector.setSelection(choice.mode.ordinal());updateRoscoActions();
                    if(sensorStart.isEnabled())askSensor();
                    else showHelpText(choice.label,"Conditions initiales non réunies. "+AndroidHelp.observation(choice.mode));
                    return;
                }
                RoscoWorkshop.Action[] actions=choice.actions();
                String[] names=Arrays.stream(actions).map(a->a.label).toArray(String[]::new);
                new android.app.AlertDialog.Builder(this).setTitle("Équipement réel — "+choice.label)
                    .setItems(names,(a,i)->{
                        if(!guidedRoscoSession(observation,token))return;
                        int pos=Arrays.asList(outputActions).indexOf(actions[i]);if(pos<0)return;
                        outputSelector.setSelection(pos);updateRoscoActions();
                        if(outputButton.isEnabled())askWorkshop(actions[i]);
                        else showHelpText(actions[i].label,"Moteur arrêté et réception fraîche requis. Aucun ordre envoyé.");
                    }).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();
    }
    private boolean referenceSession(RoscoSensorObservation observation,AtomicBoolean token){
        return observation!=null&&observation==sensorObservation&&token!=null&&token==stop&&!token.get()&&referenceButton.isEnabled();
    }
    private void askRoscoReferences(){
        RoscoSensorObservation observation=sensorObservation;AtomicBoolean token=stop;
        if(!referenceSession(observation,token))return;
        new android.app.AlertDialog.Builder(this).setTitle("Référence exacte du véhicule — DDBC3902")
            .setItems(RoscoIdleObservation.REFERENCES,(d,ref)->{
                if(!referenceSession(observation,token))return;
                if(ref==0){showRoscoReference(observation,token,0,0);return;}
                new android.app.AlertDialog.Builder(this).setTitle("Tranche du CD : km et miles non équivalents ; en cas de doute, non établie")
                    .setItems(RoscoIdleObservation.BANDS,(a,band)->showRoscoReference(observation,token,ref,band)).setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();
    }
    private void showRoscoReference(RoscoSensorObservation observation,AtomicBoolean token,int ref,int band){
        if(!referenceSession(observation,token))return;
        String description=RoscoVehicleReferences.describe(ref,band);
        if(observation.note("DDBC3902 — "+description))showHelpText("Références véhicule",description);
    }
    private void askCurrentOutput(){
        RoscoSensorObservation observation=sensorObservation;AtomicBoolean token=stop;
        if(!currentSession(observation,token))return;
        RoscoCurrentMeasurement.Output[] outputs=RoscoCurrentMeasurement.Output.values();
        String[] names=new String[outputs.length];for(int i=0;i<outputs.length;i++)names[i]=outputs[i].label;
        new android.app.AlertDialog.Builder(this).setTitle("Sortie réellement équipée — DDBC6901")
            .setItems(names,(d,i)->{
                if(!currentSession(observation,token))return;
                RoscoCurrentMeasurement.Output selected=outputs[i];
                RoscoCurrentMeasurement.Reference[] refs=Arrays.stream(RoscoCurrentMeasurement.Reference.values()).filter(r->RoscoCurrentMeasurement.applicable(selected,r)).toArray(RoscoCurrentMeasurement.Reference[]::new);
                String[] labels=new String[refs.length];for(int j=0;j<refs.length;j++)labels[j]=refs[j].label;
                new android.app.AlertDialog.Builder(this).setTitle("Référence réellement applicable")
                    .setItems(labels,(a,j)->{if(currentSession(observation,token))askRoscoCurrentMode(observation,token,selected,refs[j]);})
                    .setNegativeButton("Annuler",null).show();
            }).setNegativeButton("Annuler",null).show();
    }
    private void askRoscoCurrentMode(RoscoSensorObservation observation,AtomicBoolean token,RoscoCurrentMeasurement.Output output,RoscoCurrentMeasurement.Reference reference){
        if(!currentSession(observation,token))return;
        if(RoscoCurrentMeasurement.action(output)==null){enterCurrent(observation,token,output,reference);return;}
        new android.app.AlertDialog.Builder(this).setTitle("DDBC6901 — type de relevé")
            .setItems(new String[]{"Comparer des mesures déjà relevées (sans commande)","Essai court de la sortie + mesure externe"},(d,i)->{
                if(!currentSession(observation,token))return;
                if(i==0)enterCurrent(observation,token,output,reference);else askRoscoCurrentBefore(observation,token,output,reference);
            }).setNegativeButton("Annuler",null).show();
    }
    private void askRoscoCurrentBefore(RoscoSensorObservation observation,AtomicBoolean token,RoscoCurrentMeasurement.Output output,RoscoCurrentMeasurement.Reference reference){
        if(!currentSession(observation,token))return;
        if(!workshopStationary){showHelpText("DDBC6901","Moteur arrêté et réception fraîche requis. Aucun ordre envoyé.");return;}
        LinearLayout form=column();form.setPadding(dp(20),dp(8),dp(20),dp(8));
        EditText before=new EditText(this);before.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);before.setHint("I0 stabilisé réellement mesuré (A)");margin(form,before,-2);
        CheckBox verified=new CheckBox(this);verified.setText("Montage réel et procédure vérifiés ; pince CC adaptée mise à zéro, câble négatif batterie et sens correct, autres charges coupées, enregistrement prêt, protection et coupure électrique indépendantes.");margin(form,verified,-2);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(output.label+" — "+reference.label)
            .setMessage("Moteur arrêté, véhicule immobilisé ou banc sécurisé, aucun changement de câblage sous tension. Relever I0 avant l’essai court (1 s). Se tenir à distance des pièces mobiles. La commande nécessitera une autre confirmation.")
            .setView(form).setNegativeButton("Annuler",null).setPositiveButton("Suivant",null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));
            positive.setOnClickListener(v->{
                if(!verified.isChecked()||!currentSession(observation,token)||!workshopStationary){dialog.dismiss();return;}
                RoscoCurrentMeasurement.Trial trial;
                try{trial=new RoscoCurrentMeasurement.Trial(output,reference,RoscoCurrentMeasurement.parse(before.getText().toString()));}
                catch(IllegalArgumentException ex){before.setError(ex.getMessage());return;}
                int pos=Arrays.asList(outputActions).indexOf(trial.action);if(pos<0){dialog.dismiss();return;}
                dialog.dismiss();outputSelector.setSelection(pos);updateRoscoActions();
                if(outputButton.isEnabled())askWorkshop(trial.action,trial);
            });
        });dialog.show();
    }
    private void askRoscoCurrentAfter(RoscoSensorObservation observation,AtomicBoolean token,RoscoCurrentMeasurement.Trial trial){
        if(sensorObservation!=observation||stop!=token||token.get())return;
        LinearLayout form=column();form.setPadding(dp(20),dp(8),dp(20),dp(8));
        EditText active=new EditText(this);active.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL);active.setHint("I1 stabilisé enregistré pendant l’essai (A)");margin(form,active,-2);
        CheckBox verified=new CheckBox(this);verified.setText("Je confirme le relevé réel pendant la commande et le retour physique à l’arrêt.");margin(form,verified,-2);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("DDBC6901 — relevé après essai")
            .setMessage("Échanges et libération reçus ; saisir uniquement une mesure réellement enregistrée. Si non mesuré, annuler. Ne pas déduire le courant de l’acquittement.")
            .setView(form).setNegativeButton("Non mesuré",(d,i)->observation.note("DDBC6901 — I1 non renseigné")).setOnCancelListener(d->observation.note("DDBC6901 — I1 non renseigné")).setPositiveButton("Enregistrer",null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));
            positive.setOnClickListener(v->{
                if(!verified.isChecked()||sensorObservation!=observation||stop!=token||token.get()){dialog.dismiss();return;}
                String report;
                try{report=trial.report(RoscoCurrentMeasurement.parse(active.getText().toString()));}
                catch(IllegalArgumentException e){active.setError(e.getMessage());return;}
                if(observation.note(report))currentStatus.setText(report);
                dialog.dismiss();
            });
        });dialog.show();
    }
    private void enterCurrent(RoscoSensorObservation observation,AtomicBoolean token,RoscoCurrentMeasurement.Output output,RoscoCurrentMeasurement.Reference reference){
        LinearLayout form=column();form.setPadding(dp(20),dp(8),dp(20),dp(8));
        TextView instruction=new TextView(this);instruction.setText("Utiliser uniquement des mesures déjà relevées selon la procédure du véhicule : pince CC mise à zéro sur le câble négatif batterie, flèche vers la borne, autres consommateurs coupés. Courant stabilisé avant et pendant le fonctionnement confirmé, retour physique à l’arrêt vérifié. Cet assistant ne commande aucune sortie.");margin(form,instruction,-2);
        EditText before=new EditText(this),activeCurrent=new EditText(this);
        for(EditText field:new EditText[]{before,activeCurrent})field.setInputType(android.text.InputType.TYPE_CLASS_NUMBER|android.text.InputType.TYPE_NUMBER_FLAG_DECIMAL|android.text.InputType.TYPE_NUMBER_FLAG_SIGNED);
        before.setHint("I0 avant (A)");activeCurrent.setHint("I1 pendant (A)");margin(form,before,-2);margin(form,activeCurrent,-2);
        CheckBox verified=new CheckBox(this);verified.setText("Je confirme les mesures réelles et, le cas échéant, la référence et le montage sélectionnés.");margin(form,verified,-2);
        ScrollView scroll=new ScrollView(this);scroll.addView(form);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(output.label+" — "+reference.label).setView(scroll)
            .setNegativeButton("Annuler",null).setPositiveButton("Enregistrer",null).create();
        dialog.setOnShowListener(d->{
            Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);positive.setEnabled(false);
            verified.setOnCheckedChangeListener((v,checked)->positive.setEnabled(checked));
            positive.setOnClickListener(v->{
                if(!verified.isChecked()||!currentSession(observation,token)){dialog.dismiss();return;}
                int i0,i1;
                try{i0=RoscoCurrentMeasurement.parse(before.getText().toString());}catch(IllegalArgumentException ex){before.setError(ex.getMessage());return;}
                try{i1=RoscoCurrentMeasurement.parse(activeCurrent.getText().toString());}catch(IllegalArgumentException ex){activeCurrent.setError(ex.getMessage());return;}
                RoscoCurrentMeasurement.Result result=RoscoCurrentMeasurement.compare(output,reference,i0,i1);
                if(observation.note(result.description()))currentStatus.setText(result.description());
                dialog.dismiss();
            });
        });dialog.show();
    }
    private void askSensor(){
        RoscoSensorObservation observation=sensorObservation;
        RoscoSensorObservation.Mode mode=(RoscoSensorObservation.Mode)sensorSelector.getSelectedItem();
        AtomicBoolean token=stop;
        if(!sensorStart.isEnabled()||observation==null||mode==null||token==null)return;
        if(mode==RoscoSensorObservation.Mode.TPS){
            final int[] selected={0};
            new android.app.AlertDialog.Builder(this).setTitle("TPS : référence du véhicule")
                .setSingleChoiceItems(RoscoSensorObservation.TPS_REFERENCES,0,(d,i)->selected[0]=i)
                 .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(d,i)->confirmSensor(observation,token,mode,selected[0],0)).show();
        }else if(mode==RoscoSensorObservation.Mode.MAP){
            final int[] idle={0};
            new android.app.AlertDialog.Builder(this).setTitle("MAP : référence ralenti confirmée")
                .setSingleChoiceItems(RoscoMapObservation.IDLE_REFERENCES,0,(d,i)->idle[0]=i)
                .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(d,i)->{
                    final int[] transientRef={0};
                    new android.app.AlertDialog.Builder(this).setTitle("MAP : branche transitoire confirmée")
                        .setSingleChoiceItems(RoscoMapObservation.TRANSIENT_REFERENCES,0,(dd,j)->transientRef[0]=j)
                        .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(dd,j)->confirmSensor(observation,token,mode,idle[0],transientRef[0])).show();
                }).show();
        }else if(mode==RoscoSensorObservation.Mode.IDLE){
            final int[] ref={0};
            new android.app.AlertDialog.Builder(this).setTitle("Ralenti : référence confirmée du véhicule")
                .setSingleChoiceItems(RoscoIdleObservation.REFERENCES,0,(d,i)->ref[0]=i)
                .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(d,i)->{
                    if(ref[0]==0){confirmSensor(observation,token,mode,0,0);return;}
                    final int[] band={0};
                    new android.app.AlertDialog.Builder(this).setTitle("Tranche du CD (en cas de doute, non établie)")
                        .setSingleChoiceItems(RoscoIdleObservation.BANDS,0,(dd,j)->band[0]=j)
                        .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(dd,j)->confirmSensor(observation,token,mode,ref[0],band[0])).show();
                }).show();
        }else if(mode==RoscoSensorObservation.Mode.WARMUP){
            final int[] ref={0};
            new android.app.AlertDialog.Builder(this).setTitle("Montée en température : carte confirmée")
                .setSingleChoiceItems(RoscoWarmupObservation.REFERENCES,0,(d,i)->ref[0]=i)
                .setNegativeButton("Annuler",null).setPositiveButton("Suivant",(d,i)->confirmSensor(observation,token,mode,ref[0],0)).show();
        }else confirmSensor(observation,token,mode,0,0);
    }
    private void confirmSensor(RoscoSensorObservation observation,AtomicBoolean token,RoscoSensorObservation.Mode mode,int ref,int transientRef){
        String instruction=RoscoSensorObservation.receptionKind(mode)!=null?
            "Véhicule immobilisé, frein serré, point mort/P, local ventilé. Ne pas modifier le contact ni accélérer durant les mesures. "+(mode==RoscoSensorObservation.Mode.PRECHECK?"Contact mis, moteur arrêté.":mode==RoscoSensorObservation.Mode.RUNNING||mode==RoscoSensorObservation.Mode.IDLE_CONDITIONS?"Moteur déjà tournant au ralenti, pédale relâchée.":mode==RoscoSensorObservation.Mode.GAUGE?"Observer la jauge sans provoquer de surchauffe.":"Observer les réceptions, sans changement de contact.")+" Au moins trois réceptions successives pendant 500 ms ; aucune commande de sortie.":
            mode==RoscoSensorObservation.Mode.WARMUP?
            "Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Moteur déjà en marche, laisser au ralenti sans accélérer pour atteindre une cible. Surveiller la température réelle et les alertes du véhicule ; arrêter en cas d’anomalie. La fin automatique concerne uniquement l’acquisition, jamais le moteur. Cible 88 indicative si la référence est confirmée.":
            mode==RoscoSensorObservation.Mode.CONTACT||mode==RoscoSensorObservation.Mode.MIL?
            "Contact mis, moteur arrêté, véhicule immobilisé. Ne pas démarrer ni couper le contact pendant cette observation. Le programme contrôle la réception ECM, sans autotest interne. Pour le MIL, déclarer uniquement l’état visuel réellement constaté.":
            mode==RoscoSensorObservation.Mode.PN?
            "Boîte automatique uniquement. Véhicule immobilisé conformément à la procédure atelier, frein de stationnement et frein de service maintenus, contact mis, moteur arrêté. Confirmer successivement les positions P, D, P sans forcer ni contourner le verrouillage du sélecteur. Revenir en P après le test ou son interruption. Le programme ne commande pas la boîte.":
            mode==RoscoSensorObservation.Mode.AC?
            "Véhicule équipé de climatisation, immobilisé, contact mis, moteur arrêté. Confirmer successivement les positions arrêt, marche, arrêt du seul commutateur. Remettre à l’arrêt après le test ou son interruption. Le programme ne commande pas le compresseur.":
            mode==RoscoSensorObservation.Mode.IDLE?
            "Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Moteur déjà chaud au ralenti, pédale relâchée. Acquisition automatique d’au moins cinq secondes, sans commander le moteur pas à pas. Les références du CD sont indicatives ; aucun réglage automatique.":
            mode==RoscoSensorObservation.Mode.LAMBDA||mode==RoscoSensorObservation.Mode.LAMBDA_REGULATION?
            "Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Moteur en marche, conditions normales de fonctionnement. Observer les valeurs réellement reçues sur au moins cinq secondes. Le contrôle ne commande ni le moteur ni le chauffage de sonde. Une boucle ouverte ou une donnée non reçue peut rendre le résultat non concluant.":
            mode==RoscoSensorObservation.Mode.TEMPERATURE?
            "Contact mis, véhicule immobilisé. Observer les quatre voies de température lorsqu’elles sont reçues, ainsi que les historiques interprétables. Le contrôle ne commande rien et n’efface aucun défaut.":
            mode==RoscoSensorObservation.Mode.BATTERY?
            "Contact mis, moteur arrêté. Vérifier la tension mesurée par le calculateur sur au moins trois lectures espacées couvrant 500 ms. Comparaison indicative à 11–16 V. Ne pas utiliser ce résultat seul pour diagnostiquer la batterie.":
            mode==RoscoSensorObservation.Mode.MAP?
            "Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Moteur au ralenti, pédale relâchée. Attendre les lectures de ralenti, puis déclencher la mesure transitoire. Appliquer uniquement la procédure autorisée pour le véhicule et revenir au ralenti. Ne jamais dépasser le régime autorisé ; le logiciel relève le passage éventuel au-dessus de 3500 tr/min, sans commander le moteur. En cas de doute sur la référence ou ses tranches, sélectionner Référence non établie. Les cartes homologues restent indicatives.":
            mode==RoscoSensorObservation.Mode.TPS?
            "Contact mis, moteur arrêté et véhicule immobilisé. Pédale relâchée au départ. Démarrer l’observation, attendre une mesure puis effectuer un aller-retour complet et lent de la pédale. Confirmer le cycle effectué.":
            "Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Contact mis, moteur arrêté. Démarrer l’observation, effectuer une tentative normale de démarrage et confirmer immédiatement après. Le programme ne commande pas le démarreur.";
        new android.app.AlertDialog.Builder(this).setTitle(mode.label).setMessage(instruction)
            .setNegativeButton("Annuler",null).setPositiveButton("Démarrer",(d,i)->{
                if(sensorObservation!=observation||stop!=token||token.get()||!sensorStart.isEnabled()||sensorSelector.getSelectedItem()!=mode)return;
                if(!observation.start(mode,ref,transientRef,Wire.now()))sensorStatus.setText("Mesure initiale absente ou périmée ; attendre une lecture exploitable.");
                else refreshSensor();updateRoscoActions();
            }).show();
    }
    private void askWorkshop(RoscoWorkshop.Action action){askWorkshop(action,null);}
    private void askWorkshop(RoscoWorkshop.Action action,RoscoCurrentMeasurement.Trial trial){
        if(action==RoscoWorkshop.Action.IAC_TARGET){
            if(!outputButton.isEnabled()||stop==null||stop.get())return;
            AtomicBoolean token=stop;EditText field=new EditText(this);field.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);field.setHint("Position ECU 0–180");
            android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle("Cible absolue réellement nécessaire").setView(field)
                .setNegativeButton("Annuler",null).setPositiveButton("Suivant",null).create();
            dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
                int target;try{target=Integer.parseInt(field.getText().toString());}catch(NumberFormatException e){field.setError("Saisir un entier");return;}
                if(!RoscoIacMove.validTarget(target)){field.setError("Position 0–180");return;}
                dialog.dismiss();if(token==stop&&!token.get()&&outputButton.isEnabled())confirmRoscoWorkshop(action,null,target);
            }));dialog.show();return;
        }
        confirmRoscoWorkshop(action,trial,-1);
    }
    private void confirmRoscoWorkshop(RoscoWorkshop.Action action,RoscoCurrentMeasurement.Trial trial,int target){confirmRoscoWorkshop(action,trial,target,null);}
    private static int legacyObservationLabel(int mode){
        return mode==1?R.string.replace_legacy_arm:mode==2?R.string.replace_legacy_disarm:mode==3?R.string.legacy5as_followup_external_check:mode==4?R.string.legacy5as_compare_before:R.string.replace_legacy_direct;
    }
    private static int legacyStatusLabel(RoscoSignalObservation.ObservedState state){
        switch(state){
            case INVALID_SIGNAL:return R.string.legacy5as_followup_invalid_signal;
            case LINE_HIGH:return R.string.legacy5as_followup_line_high;
            case LINE_LOW:return R.string.legacy5as_followup_line_low;
            case CODE_RECOGNIZED:return R.string.legacy5as_followup_code_recognized;
            case CODE_DIFFERENT:return R.string.legacy5as_followup_code_different;
            case TEST_SIGNAL:return R.string.legacy5as_followup_test_signal;
            case RESERVED_SIGNAL:return R.string.legacy5as_followup_reserved_signal;
            case PENDING:return R.string.legacy5as_followup_pending;
            default:return R.string.legacy5as_followup_unavailable;
        }
    }
    // Only the operator's non-secret workshop reference is stored locally.
    private void askLegacyVerificationJob(int mode,Button directButton,AtomicBoolean token,AtomicReference<RoscoWorkshop.Action> owner,Button b){
        EditText field=new EditText(this);field.setSingleLine(true);field.setHint(R.string.legacy5as_compare_job);
        field.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(80)});
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(legacyObservationLabel(mode))
            .setMessage(R.string.legacy5as_compare_job_note).setView(field).setNegativeButton(android.R.string.cancel,null)
            .setPositiveButton(android.R.string.ok,null).create();
        dialog.setOnShowListener(d->dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE).setOnClickListener(v->{
            String job=field.getText().toString().trim();
            if(!Legacy5asVerification.validJob(job)){field.setError(getString(R.string.legacy5as_compare_job));return;}
            dialog.dismiss();if(token==stop&&!token.get()&&owner==workshopRequested&&b.isEnabled())
                confirmRoscoWorkshop(RoscoWorkshop.Action.LEGACY_5AS_SIGNAL,null,-1,directButton,mode,job);
        }));dialog.show();
    }
    private String legacyVerificationEvidence(int mode,int selectedFamily,String job,String session,RoscoSignalObservation.ObservedState state){
        try{
            Legacy5asVerification.Evidence current=new Legacy5asVerification.Evidence(selectedFamily,job,session,state);
            android.content.SharedPreferences prefs=getSharedPreferences("legacy5as_diagnostic_reference",MODE_PRIVATE);
            String key="family_"+selectedFamily;
            if(mode==4){
                android.content.SharedPreferences.Editor edit=prefs.edit();
                if(current.terminal())edit.putString(key,android.util.Base64.encodeToString(current.snapshot(),android.util.Base64.NO_WRAP));
                else edit.remove(key);
                if(!edit.commit())return getString(R.string.legacy5as_compare_storage);
                return getString(current.terminal()?R.string.legacy5as_compare_saved:R.string.legacy5as_compare_unavailable);
            }
            String encoded=prefs.getString(key,null);Legacy5asVerification.Evidence before=null;
            if(encoded!=null){if(encoded.length()>1800)throw new IOException("Reference too large");before=Legacy5asVerification.Evidence.restore(android.util.Base64.decode(encoded,android.util.Base64.NO_WRAP));}
            if(Legacy5asVerification.compare(before,current)!=Legacy5asVerification.Match.COMPARABLE)
                return getString(R.string.legacy5as_compare_unavailable);
            return getString(R.string.legacy5as_compare_result,getString(legacyStatusLabel(before.state)),getString(legacyStatusLabel(current.state)))+"\n"+before.session+" → "+current.session;
        }catch(IOException|RuntimeException ex){return getString(R.string.legacy5as_compare_storage);}
    }
    private void askLegacy5asObservation(Button directButton){
        Button b=directButton!=null?directButton:engineSecurityButton;
        if(b==null||!b.isEnabled()||stop==null||stop.get()||activeFamily<0||activeFamily>1)return;
        AtomicBoolean token=stop;AtomicReference<RoscoWorkshop.Action> owner=workshopRequested;
        String[] choices={getString(legacyObservationLabel(0)),getString(legacyObservationLabel(1)),getString(legacyObservationLabel(2)),getString(legacyObservationLabel(4)),getString(legacyObservationLabel(3))};
        new android.app.AlertDialog.Builder(this).setTitle(R.string.engine_5as_signal).setItems(choices,(d,i)->{
            if(token!=stop||token.get()||owner!=workshopRequested||!b.isEnabled())return;
            if(i>=3)askLegacyVerificationJob(i==3?4:3,directButton,token,owner,b);
            else confirmRoscoWorkshop(RoscoWorkshop.Action.LEGACY_5AS_SIGNAL,null,-1,directButton,i);
        }).setNegativeButton(android.R.string.cancel,null).show();
    }
    private void confirmRoscoWorkshop(RoscoWorkshop.Action action,RoscoCurrentMeasurement.Trial trial,int target,Button directButton){
        if(action.legacySignal()){askLegacy5asObservation(directButton);return;}
        confirmRoscoWorkshop(action,trial,target,directButton,0);
    }
    private void confirmRoscoWorkshop(RoscoWorkshop.Action action,RoscoCurrentMeasurement.Trial trial,int target,Button directButton,int legacyMode){confirmRoscoWorkshop(action,trial,target,directButton,legacyMode,"");}
    private void confirmRoscoWorkshop(RoscoWorkshop.Action action,RoscoCurrentMeasurement.Trial trial,int target,Button directButton,int legacyMode,String legacyJob){
        if(trial!=null&&trial.action!=action)return;
        boolean stepper=action==RoscoWorkshop.Action.STEPPER;
        Button selectedButton=directButton!=null?directButton:stepper?stepperButton:action==RoscoWorkshop.Action.RELEASE_ALL?releaseAllButton:action.legacySignal()?engineSecurityButton:outputButton;
        if(!selectedButton.isEnabled()||workshopRequested==null||workshopCancel==null||stop==null)return;
        AtomicReference<RoscoWorkshop.Action> requested=workshopRequested;
        AtomicBoolean cancel=workshopCancel,sessionStop=stop;
        String precautions=action.legacySignal()?(legacyMode==0?"":legacyMode==3?getString(R.string.legacy5as_followup_external_instruction)+"\n\n":legacyMode==4?getString(R.string.legacy5as_compare_before_instruction)+"\n\n":getString(R.string.replace_legacy_remote_instruction,getString(legacyObservationLabel(legacyMode)))+"\n\n")+getString(R.string.legacy5as_followup_scope)+"\n"+getString(R.string.replace_legacy_observe):action.mode4Rapid()?(action==RoscoWorkshop.Action.MODE4_RAPID_1?"Phase 1 : véhicule immobilisé, ventilation suffisante, moteur déjà au ralenti (fenêtre du programme PC 500–1500 tr/min). Capture rapide jusqu’à 1,5 s ou événement compteur ; retour normal puis nouvelle lecture.":"Phase 2 : seulement après la phase 1 confirmée dans cette même session. Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Faire varier le régime uniquement selon la procédure autorisée du véhicule ; aucune commande moteur. Capture jusqu’à 8 s ou événement compteur.")+" Le contact doit rester stable. Les lectures normales sont suspendues. L’arrêt demandé déclenche le retour contrôlé. Les durées calculées sont des valeurs de comparaison, pas des mesures électriques.":action.mode4Live()?"Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante, contact stable. Lecture RAM seule, aucune commande d’actionneur. Les mesures ordinaires sont suspendues. Le régime est lu dans le même cycle RAM si son adresse est établie, sinon retour contrôlé au mode normal pour actualisation. Les durées sont calculées uniquement pour un profil exact et un régime positif frais. Firmware inconnu ou moteur arrêté : données brutes uniquement. Arrêter manuellement avant de couper le contact ou de débrancher le câble.":action.mode4Bench()?"Moteur arrêté, véhicule immobilisé ou banc sécurisé, contact établi et alimentation stable. Ne pas démarrer, couper le contact ou débrancher le câble. Les lectures normales sont suspendues. Le test lit les adresses exactes du firmware connu ou le mot brut de référence 0000, sans écriture mémoire ni calcul de durée d’injection. Arrêt manuel possible. Si le retour F0 50 est incertain, les lectures seront arrêtées et une reconnexion manuelle sera nécessaire.":action.restartEcu()?"Moteur arrêté, véhicule immobilisé et alimentation stable. Une seule demande FA, distincte de 0F (adaptations) et CC (défauts). Le dialogue sera fermé après l’envoi même en cas d’acquittement ; reconnecter ensuite manuellement. Un acquittement ne prouve pas un redémarrage physique.":action.temperatureRecurrence()?"Moteur arrêté, véhicule immobilisé. Ce contrôle envoie une seule commande CC et efface les défauts mémorisés (pas uniquement ceux de température). Il conserve les valeurs avant effacement puis observe DTC0 pendant au moins 10 secondes. L’historique effacé ne pourra pas être restauré.":action.manualIac()?"Moteur arrêté, véhicule immobilisé, papillon et pièces mobiles dégagés. "+(action==RoscoWorkshop.Action.IAC_TARGET?"Cible ECU "+target+" (0–180).":"Un seul pas dans le sens choisi.")+" Contrôle de progression et du TPS, arrêt en cas d’écart ou demande d’arrêt, 30 s maximum puis libération. Aucune sauvegarde automatique.":action.singleCorrection()?"Moteur arrêté, véhicule immobilisé, alimentation stable. Une seule correction volontaire suivie d’une relecture brute. Aucune sauvegarde ni inversion automatique ; la modification peut rester appliquée.":action.trimExercise()?"Moteur arrêté, véhicule immobilisé. Une modification de correction suivie de son inverse uniquement si la variation a été relue et les conditions restent sûres. La restauration peut échouer ; ne pas couper le contact ni débrancher le câble. Aucune sauvegarde automatique.":action.hotReadOnly()?"Lecture uniquement de la position à chaud et de la position IAC, sans réglage ni sauvegarde.":action.hotAutomatic()?"Réglage automatique à chaud uniquement si le retour au ralenti n’est pas acceptable. Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Cible initiale bornée et direction fixe ; arrêt sur écart, absence de progression, annulation ou limite de 50 commandes/15 secondes. Aucun enregistrement automatique.":action.hotMaintenance()?"Réglage à chaud uniquement si le retour au ralenti n’est pas acceptable. Véhicule immobilisé conformément à la procédure atelier, ventilation suffisante. Confirmer les conditions matérielles. Une seule commande de réglage, suivie d’une relecture ; aucune sauvegarde automatique.":action.lamp()?"Moteur arrêté. Confirmer le témoin réellement équipé et observer ses deux états pendant le bref cycle de commande, suivi de la libération. Ne pas déduire une polarité physique des commandes.":action==RoscoWorkshop.Action.RESET_ADAPTATIONS?"Moteur arrêté, alimentation stable. Demander la remise à zéro des valeurs apprises ; opération distincte de l’effacement DTC. Les valeurs précédentes ne sont pas restaurées automatiquement.":action==RoscoWorkshop.Action.SAVE_ADAPTATIONS?"Moteur arrêté, alimentation stable. Demander la mémorisation des adaptations actuelles dans le calculateur. Ne pas interrompre l’alimentation pendant l’échange.":action==RoscoWorkshop.Action.RELEASE_ALL?"Demander la libération logicielle de toutes les sorties. Ceci ne coupe pas leur alimentation et ne garantit pas leur état physique.":action.pulse()?"Moteur arrêté. Respecter la topologie réelle et la procédure atelier. Vérifier la sécurité du montage de test, notamment les risques liés au carburant et à la haute tension. Une commande, puis libération.":stepper?"Moteur arrêté, zone du papillon dégagée. Trois pas au maximum dans chaque sens, vérification de position puis libération.":action.instrument()?"Moteur arrêté, contact établi. Observer l’instrument pendant la commande temporisée (1,5 s), le retour au mode normal sera demandé.":"Moteur arrêté, véhicule immobilisé et zone de la sortie dégagée. Vérifier les conditions matérielles avant l’activation (ventilateurs, carburant, pièces mobiles et chaudes). Temporisation logicielle d’une seconde puis demande d’arrêt et de libération.";
        android.app.AlertDialog.Builder builder=new android.app.AlertDialog.Builder(this).setTitle("Atelier : "+action.label)
            .setMessage(precautions)
            .setNegativeButton("Annuler",null);
        CheckBox verified=new CheckBox(this);
        boolean requiresConfirmation=trial!=null||action.legacySignal()||action.mode4Bench()||action.mode4Live()||action.mode4Rapid()||action.manualIac()||action.singleCorrection()||action.pulse()||action.restartEcu()||action.temperatureRecurrence()||action.trimExercise()||(action.hotMaintenance()&&!action.hotReadOnly());
        if(requiresConfirmation){
            verified.setText(action.legacySignal()?getString(legacyMode==0||legacyMode==4?R.string.replace_legacy_confirm:legacyMode==3?R.string.legacy5as_followup_external_confirm:R.string.replace_legacy_remote_confirm):action.mode4Rapid()?"Je confirme les conditions atelier, l’immobilisation, l’alimentation et la ventilation.":action.mode4Live()?"Je confirme les conditions atelier, l’immobilisation et la ventilation du véhicule.":action.mode4Bench()?"Je confirme que le moteur est arrêté, le montage sécurisé et le contact stable.":action.restartEcu()?"Je confirme la demande de réinitialisation FA et la fermeture du dialogue.":action.temperatureRecurrence()?"J’autorise l’effacement des défauts mémorisés avant l’observation.":action.trimExercise()?"Je confirme les conditions et le risque de restauration non confirmée.":action.hotMaintenance()?"Je confirme que le réglage est nécessaire et les conditions atelier sont sûres.":"Je confirme la topologie, le montage de test et les précautions physiques.");
            builder.setView(verified);
        }
        android.app.AlertDialog dialog=builder.setPositiveButton(action==RoscoWorkshop.Action.RELEASE_ALL?"Libérer":action.adjustment()?"Confirmer":"Démarrer",(d,which)->{
            if(requiresConfirmation&&!verified.isChecked())return;
            if(workshopRequested!=requested||workshopCancel!=cancel||stop!=sessionStop||sessionStop.get()||!selectedButton.isEnabled())return;
            if(action.legacySignal()&&legacyMode==4&&!getSharedPreferences("legacy5as_diagnostic_reference",MODE_PRIVATE).edit().remove("family_"+activeFamily).commit()){
                engineSecurityStatus.setText(getString(R.string.legacy5as_compare_storage));return;
            }
            cancel.set(false);pendingRoscoCurrent=trial;workshopWaiting=true;desktopMode4Requested=action.mode4Live();if(desktopMode4Requested&&desktopEnginePages!=null)desktopEnginePages.prepareMode4();if(action.legacySignal()){if(legacy5asObservationMode!=null)legacy5asObservationMode.set(legacyMode);if(legacy5asObservationJob!=null)legacy5asObservationJob.set(legacyJob);legacy5asRunning=true;engineSecurityStatus.setText(getString(legacyObservationLabel(legacyMode))+" · "+getString(R.string.fiveas_pending));}roscoIacTarget.set(target);
            rapidPhase1Ready=false;
            if(!action.mode4Live()&&mode4LivePanel!=null){mode4LivePanel.setVisibility(View.GONE);resetMode4Plot();}
            if(trial!=null){currentStatus.setText("DDBC6901 — essai et relevé en attente");if(sensorObservation!=null)sensorObservation.note("DDBC6901 — I0 réel "+trial.before+" mA ; "+trial.output.label+" ; "+trial.reference.label);}
            if(action.temperatureRecurrence()){for(int i=0;i<6;i++){dtc[i].setText("DTC "+i+" : relecture en attente");setDtcColor(i,GREY);}roscoDtcReady=false;}
            workshopStatus.setText("Commande demandée : "+action.label);updateRoscoActions();requested.set(action);
        }).create();
        dialog.setOnShowListener(d->{
            if(requiresConfirmation){
                Button positive=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);
                positive.setEnabled(false);
                verified.setOnCheckedChangeListener((button,checked)->positive.setEnabled(checked));
            }
        });
        dialog.show();
    }
    private void notifyNewFault(){
        Toast.makeText(this,R.string.options_new_fault,Toast.LENGTH_SHORT).show();
        if(!AppPreferences.alarm(this))return;
        try{
            if(faultTone==null)faultTone=new android.media.ToneGenerator(android.media.AudioManager.STREAM_NOTIFICATION,80);
            faultTone.startTone(android.media.ToneGenerator.TONE_PROP_BEEP,220);
        }catch(RuntimeException ignored){/* visual indication remains active if sound is unavailable */}
    }
    private void showSample(RoscoSample sample){
        if(desktopEnginePages!=null)desktopEnginePages.sample(sample.values(),sample.receivedAtMs,sample.firmwareName,false,currentPage==SETTINGS,currentPage==INJECTION);
        showValues(sample.values());if(engineInstruments!=null)engineInstruments.setSample(sample.values(),sample.receivedAtMs);plotLive(sample.receivedAtMs,sample.values());
        boolean newFault=false,anyDtc=false,anyFault=false,allDtc=true;
        for(int i=0;i<6;i++){
            RoscoDtc.Group result=sample.dtcGroup(i);
            newFault|=faultAlertHistory.observeRoscoGroup(i,result);
            dtc[i].setText("DTC "+i+" : "+result.description());
            setDtcColor(i,result.missing||result.notUsed?GREY:result.faultBits!=0?RED:result.verified?GREEN:ORANGE);
            anyDtc|=!result.missing&&!result.notUsed;anyFault|=result.faultBits!=0;
            allDtc&=result.notUsed||(!result.missing&&result.verified);
        }
        setFaultIndicator(anyFault?RED:!anyDtc?GREY:allDtc?GREEN:ORANGE);
        if(newFault)notifyNewFault();
        raw.setText("80 : "+sample.frame80+"\n7D : "+(sample.frame7d.isEmpty()?"--":sample.frame7d));refreshParityReadouts();
        roscoDtcReady=!sample.dtcBytes().isEmpty();
        roscoSampleReady=!sample.frame80.isEmpty();
        Double rpm=sample.values().get("rpm"),crank=sample.values().get("crank_signal"),tps=sample.values().get("throttle_pot_raw");
        workshopStationary=rpm!=null&&rpm==0.0&&crank!=null&&crank==0.0;
        workshopReady=workshopStationary&&tps!=null&&tps<255;
        workshopHotReady=RoscoHotAdjustment.Sample.fromSample(sample).safe();
        updateRoscoActions();
    }
    private java.io.File sessionsRoot(){return new java.io.File(getFilesDir(),"sessions");}
    private static String roscoDiagnostic(RoscoSample sample){
        StringBuilder text=new StringBuilder("Groupes DTC 0–5 :");
        for(int i=0;i<6;i++)text.append('\n').append("DTC ").append(i).append(" : ").append(sample.dtcGroup(i).description());
        return text.toString();
    }

    private void add5asDocumentControls(LinearLayout panel){
        margin(panel,label(getString(R.string.five_documents),16,ORANGE),-2);
        local5asPair=button(getString(R.string.five_pair_choose));margin(panel,local5asPair,-2);
        local5asPair.setOnClickListener(v->choose5asPair());
        target5asChoose=button(getString(R.string.five_choose_target));margin(panel,target5asChoose,-2);
        target5asChoose.setOnClickListener(v->choose5asReference(true));
        target5asStatus=label(getString(R.string.five_no_target),14,GREY);margin(panel,target5asStatus,-2);
        target5asClear=button(getString(R.string.five_remove_target));margin(panel,target5asClear,-2);
        target5asClear.setOnClickListener(v->{if(analysisAvailable()){target5as=null;target5asName=null;target5asUri=null;update5asDocumentStatus();controls(false);}});
        local5asCompare=button(getString(R.string.five_compare_local));margin(panel,local5asCompare,-2);
        local5asCompare.setOnClickListener(v->{if(analysisAvailable()&&reference5as!=null&&target5as!=null)showHelpText(getString(R.string.five_compare_local),
            reference5asName+" → "+target5asName+"\n\n"+reference5as.differencesTo(target5as)+"\n\n"+getString(R.string.five_local_only));});
        local5asEdit=button(getString(R.string.five_edit_local));margin(panel,local5asEdit,-2);
        local5asEdit.setOnClickListener(v->edit5asLocalTarget());
        LinearLayout exports=new LinearLayout(this);
        local5asExportOriginal=button(getString(R.string.five_save_original));local5asExport=button(getString(R.string.five_save_target));
        exports.addView(local5asExportOriginal,new LinearLayout.LayoutParams(0,-2,1));exports.addView(local5asExport,new LinearLayout.LayoutParams(0,-2,1));margin(panel,exports,-2);
        local5asExportOriginal.setOnClickListener(v->export5asNamedDocument(true));
        local5asExport.setOnClickListener(v->export5asNamedDocument(false));
        history5as=button(getString(R.string.five_history_local));margin(panel,history5as,-2);
        history5as.setOnClickListener(v->choose5asHistory());
        log5as=button(getString(R.string.five_log_verified_save));margin(panel,log5as,-2);
        log5as.setOnClickListener(v->choose5asLog());
        margin(panel,label(getString(R.string.five_history_limit),12,GREY),-2);
        margin(panel,label(getString(R.string.five_local_only),12,GREY),-2);
    }
    private void update5asDocumentControls(boolean idle){
        if(target5asChoose==null)return;
        boolean allowed=idle&&analysisAvailable();
        local5asPair.setEnabled(allowed);target5asChoose.setEnabled(allowed);target5asClear.setEnabled(allowed&&target5as!=null);
        local5asEdit.setEnabled(allowed&&(target5as!=null||reference5as!=null));
        local5asCompare.setEnabled(allowed&&reference5as!=null&&target5as!=null);
        local5asExportOriginal.setEnabled(allowed&&reference5as!=null);local5asExport.setEnabled(allowed&&target5as!=null);history5as.setEnabled(allowed);log5as.setEnabled(allowed);
    }
    private void update5asDocumentStatus(){
        reference5asStatus.setText(reference5as==null?getString(R.string.ref_5as_none):getString(R.string.five_reference_doc,reference5asName));
        target5asStatus.setText(target5as==null?getString(R.string.five_no_target):getString(R.string.five_target_doc,target5asName));
    }
    private void save5asDocuments(Bundle out){
        out.putString("fiveReference",reference5as==null?null:reference5as.snapshot());out.putString("fiveReferenceName",reference5asName);out.putString("fiveReferenceUri",reference5asUri);
        out.putString("fiveTarget",target5as==null?null:target5as.snapshot());out.putString("fiveTargetName",target5asName);out.putString("fiveTargetUri",target5asUri);
    }
    private void restore5asDocuments(Bundle in){
        try{String value=in.getString("fiveReference");if(value!=null){reference5as=Lucas5AsNamedSnapshot.parse(value);reference5asName=in.getString("fiveReferenceName");reference5asUri=in.getString("fiveReferenceUri");}}catch(IOException ignored){}
        try{String value=in.getString("fiveTarget");if(value!=null){target5as=Lucas5AsNamedSnapshot.parse(value);target5asName=in.getString("fiveTargetName");target5asUri=in.getString("fiveTargetUri");}}catch(IOException ignored){}
        update5asDocumentStatus();
    }
    private void set5asDocument(boolean target,Lucas5AsNamedSettings settings,String name,String uri){
        if(target){target5as=settings;target5asName=name;target5asUri=uri;}
        else{reference5as=settings;reference5asName=name;reference5asUri=uri;}
        update5asDocumentStatus();
    }
    private void choose5asReference(){choose5asReference(false);}
    private void choose5asReference(boolean target){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.listFamily(sessionsRoot(),"LUCAS_5AS");
        List<String> options=new ArrayList<>();options.add(getString(R.string.ref_5as_import));options.add(getString(R.string.five_image_import));options.addAll(sessions);
        new android.app.AlertDialog.Builder(this).setTitle(target?R.string.five_choose_target:R.string.ref_5as_choose)
            .setItems(options.toArray(new String[0]),(d,i)->{if(i==0)start5asImport(target,false);else if(i==1)confirm5asImageSource(target);else list5asReferences(sessions.get(i-2),target);})
            .setNegativeButton(android.R.string.cancel,null).show();
    }
    private void confirm5asImageSource(boolean target){
        if(!analysisAvailable())return;
        CheckBox identified=new CheckBox(this);identified.setText(R.string.five_image_confirm);
        android.app.AlertDialog dialog=new android.app.AlertDialog.Builder(this).setTitle(R.string.five_image_import)
            .setMessage(R.string.five_image_warning).setView(identified).setNegativeButton(android.R.string.cancel,null)
            .setPositiveButton(android.R.string.ok,(d,i)->{if(identified.isChecked()&&analysisAvailable())start5asImport(target,true);}).create();
        dialog.setOnShowListener(d->{Button yes=dialog.getButton(android.app.AlertDialog.BUTTON_POSITIVE);yes.setEnabled(false);identified.setOnCheckedChangeListener((v,checked)->yes.setEnabled(checked));});dialog.show();
    }
    private void start5asImport(boolean target,boolean image){
        if(!analysisAvailable())return;
        pending5asImport=true;pending5asImportTarget=target;pending5asImportImage=image;controls(false);
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*"); // The strict parser validates contents, not a provider MIME claim.
        try{startActivityForResult(intent,IMPORT_5AS);}
        catch(RuntimeException e){pending5asImport=false;pending5asImportTarget=false;pending5asImportImage=false;controls(false);showHelpText(getString(image?R.string.five_image_import:R.string.ref_5as_import),getString(image?R.string.five_image_invalid:R.string.ref_5as_import_failed));}
    }
    private void finish5asImport(int resultCode,Intent data){
        boolean requested=pending5asImport,target=pending5asImportTarget,image=pending5asImportImage;pending5asImport=false;pending5asImportTarget=false;pending5asImportImage=false;
        if(!requested||resultCode!=RESULT_OK||data==null||data.getData()==null||!analysisAvailable()){controls(active||pending!=null);return;}
        android.net.Uri uri=data.getData();
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            Lucas5AsNamedSettings settings=null;
            try(java.io.InputStream in=getContentResolver().openInputStream(uri)){settings=image?Lucas5AsImageImport.read(in,true):Lucas5AsNamedSnapshot.readDocument(in);}
            catch(IOException|RuntimeException e){/* Untrusted document; keep existing reference. */}
            final Lucas5AsNamedSettings result=settings;
            final String imageName=image&&result!=null?local5asSourceName(uri):"";
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch==analysisEpoch&&analysisAvailable()){
                    if(result==null)showHelpText(getString(image?R.string.five_image_import:R.string.ref_5as_import),getString(image?R.string.five_image_invalid:R.string.ref_5as_import_failed));
                    else if(image)preview5asImage(target,result,uri,imageName,epoch);
                    else{set5asDocument(target,result,getString(R.string.ref_5as_imported),uri.toString());controls(false);}
                }
            });
        });
    }
    private String local5asSourceName(android.net.Uri uri){
        try(android.database.Cursor cursor=getContentResolver().query(uri,new String[]{android.provider.OpenableColumns.DISPLAY_NAME},null,null,null)){
            if(cursor!=null&&cursor.moveToFirst()&&!cursor.isNull(0)){
                String name=cursor.getString(0).replaceAll("[\\p{Cntrl}]"," ").trim();
                if(!name.isEmpty())return name.length()>80?name.substring(0,77)+"…":name;
            }
        }catch(RuntimeException ignored){}
        return "";
    }
    private String imageFlag(boolean value){return getString(value?R.string.five_image_yes:R.string.five_image_no);}
    private void preview5asImage(boolean target,Lucas5AsNamedSettings settings,android.net.Uri uri,String name,long epoch){
        String source=getString(R.string.five_image_imported)+(name.isEmpty()?"":" · "+name);
        String summary=getString(R.string.five_hazards)+" : "+imageFlag(settings.flashHazards)+"\n"+
            getString(R.string.five_low_led)+" : "+imageFlag(settings.lowBatteryLed)+"\n"+
            getString(R.string.five_double_press)+" : "+imageFlag(settings.lowBatteryDoublePress)+"\n"+
            getString(R.string.five_bonnet)+" : "+imageFlag(settings.bonnetGroundedWhenOpen)+"\n"+
            getString(R.string.five_led_off)+" : "+settings.disarmedPattern+"\n"+
            getString(R.string.five_led_on)+" : "+settings.armedPattern;
        new android.app.AlertDialog.Builder(this).setTitle(R.string.five_image_preview)
             .setMessage(source+"\n\n"+summary+"\n\n"+getString(R.string.five_image_warning)+"\n"+getString(target?R.string.five_choose_target:R.string.ref_5as_choose))
            .setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                if(epoch!=analysisEpoch||!analysisAvailable())return;
                set5asDocument(target,settings,source,uri.toString());controls(false);
            }).show();
    }
    private void list5asReferences(String name,boolean target){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            List<String> files=null;String error=null;
            try{files=Lucas5AsNamedSnapshot.list(sessionsRoot(),name);}catch(IOException|RuntimeException ex){error=String.valueOf(ex.getMessage());}
            final List<String> result=files;final String failure=error;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch)return;
                if(result==null){showHelpText(getString(R.string.five_documents),failure);return;}
                if(result.isEmpty()){showHelpText(getString(R.string.five_documents),getString(R.string.five_no_documents));return;}
                new android.app.AlertDialog.Builder(this).setTitle(target?R.string.five_choose_target:R.string.ref_5as_choose)
                    .setItems(result.toArray(new String[0]),(d,i)->load5asReference(name,result.get(i),target)).setNegativeButton(android.R.string.cancel,null).show();
            });
        });
    }
    private void load5asReference(String name,String file,boolean target){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            Lucas5AsNamedSettings settings=null;String error=null;
            try{settings=Lucas5AsNamedSnapshot.read(sessionsRoot(),name,file);}catch(IOException|RuntimeException ex){error=String.valueOf(ex.getMessage());}
            final Lucas5AsNamedSettings result=settings;final String failure=error;
            post(()->{
                analysisBusy=false;
                if(epoch==analysisEpoch){
                    if(result==null)showHelpText(getString(R.string.five_documents),failure);
                    else set5asDocument(target,result,name+" / "+file,null);
                }
                controls(active||pending!=null);
            });
        });
    }
    private void edit5asLocalTarget(){
        if(!analysisAvailable())return;
        Lucas5AsNamedSettings initial=target5as!=null?target5as:reference5as;
        String initialUri=target5as!=null?target5asUri:reference5asUri;
        if(initial==null)return;
        show5asNamedForm(initial,()->analysisAvailable(),draft->{
            new android.app.AlertDialog.Builder(this).setTitle(R.string.five_edit_local)
                .setMessage(initial.differencesTo(draft)+"\n\n"+getString(R.string.five_local_only))
                .setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                    if(!analysisAvailable())return;
                    set5asDocument(true,draft,getString(R.string.five_draft),initialUri);controls(false);
                }).show();
        });
    }
    private void export5asNamedDocument(boolean original){
        Lucas5AsNamedSettings snapshot=original?reference5as:target5as;
        if(!analysisAvailable()||snapshot==null)return;
        int title=original?R.string.five_save_original:R.string.five_save_target;
        pending5asNamedExport=snapshot.snapshot();pending5asNamedExportOriginal=original;controls(false);
        Intent intent=new Intent(Intent.ACTION_CREATE_DOCUMENT);intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("application/json");intent.putExtra(Intent.EXTRA_TITLE,"Lucas5AS-"+(original?"original-":"cible-")+UUID.randomUUID().toString().substring(0,8)+".json");
        try{startActivityForResult(intent,EXPORT_5AS_NAMED);}
        catch(RuntimeException e){pending5asNamedExport=null;pending5asNamedExportOriginal=false;controls(false);showHelpText(getString(title),getString(R.string.five_save_failed));}
    }
    private boolean same5asSource(android.net.Uri destination,String source){
        if(source==null)return false;
        android.net.Uri original=android.net.Uri.parse(source);
        if(destination.equals(original)||destination.toString().equals(source))return true;
        try{
            return Objects.equals(destination.getAuthority(),original.getAuthority())&&
                android.provider.DocumentsContract.isDocumentUri(this,destination)&&android.provider.DocumentsContract.isDocumentUri(this,original)&&
                android.provider.DocumentsContract.getDocumentId(destination).equals(android.provider.DocumentsContract.getDocumentId(original));
        }catch(RuntimeException ignored){return false;}
    }
    private void finish5asNamedExport(int resultCode,Intent data){
        String snapshot=pending5asNamedExport;int title=pending5asNamedExportOriginal?R.string.five_save_original:R.string.five_save_target;pending5asNamedExport=null;pending5asNamedExportOriginal=false;
        if(snapshot==null||resultCode!=RESULT_OK||data==null||data.getData()==null||!analysisAvailable()){controls(active||pending!=null);return;}
        android.net.Uri uri=data.getData();
        if(same5asSource(uri,reference5asUri)||same5asSource(uri,target5asUri)){
            controls(false);showHelpText(getString(title),getString(R.string.five_save_failed));return;
        }
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            boolean saved=false;
            try{
                Lucas5AsNamedSettings valid=Lucas5AsNamedSnapshot.parse(snapshot);
                try(java.io.OutputStream out=getContentResolver().openOutputStream(uri,"wt")){
                    if(out==null)throw new IOException("Destination");
                    out.write(valid.snapshot().getBytes(java.nio.charset.StandardCharsets.UTF_8));out.flush();
                }
                try(java.io.InputStream in=getContentResolver().openInputStream(uri)){saved=valid.same(Lucas5AsNamedSnapshot.readDocument(in));}
            }catch(IOException|RuntimeException ignored){}
            final boolean ok=saved;post(()->{analysisBusy=false;controls(active||pending!=null);if(epoch==analysisEpoch)showHelpText(getString(title),getString(ok?R.string.five_saved:R.string.five_save_failed));});
        });
    }
    private void choose5asPair(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.listFamily(sessionsRoot(),"LUCAS_5AS");
        if(sessions.isEmpty()){showHelpText(getString(R.string.five_pair_choose),getString(R.string.five_pair_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle(R.string.five_pair_choose)
            .setItems(sessions.toArray(new String[0]),(d,i)->list5asPairs(sessions.get(i)))
            .setNegativeButton(android.R.string.cancel,null).show();
    }
    private void list5asPairs(String session){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            List<String> ids=null;
            try{ids=Lucas5AsNamedSnapshot.listPairs(sessionsRoot(),session);}catch(IOException|RuntimeException ignored){}
            final List<String> result=ids;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch||!analysisAvailable())return;
                if(result==null||result.isEmpty()){showHelpText(getString(R.string.five_pair_choose),getString(result==null?R.string.five_pair_invalid:R.string.five_pair_empty));return;}
                new android.app.AlertDialog.Builder(this).setTitle(R.string.five_pair_choose)
                    .setItems(result.toArray(new String[0]),(d,i)->load5asPair(session,result.get(i)))
                    .setNegativeButton(android.R.string.cancel,null).show();
            });
        });
    }
    private void load5asPair(String session,String id){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            Lucas5AsNamedSnapshot.PreparationPair pair=null;
            try{pair=Lucas5AsNamedSnapshot.readPair(sessionsRoot(),session,id);}catch(IOException|RuntimeException ignored){}
            final Lucas5AsNamedSnapshot.PreparationPair result=pair;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch||!analysisAvailable())return;
                if(result==null){showHelpText(getString(R.string.five_pair_choose),getString(R.string.five_pair_invalid));return;}
                new android.app.AlertDialog.Builder(this).setTitle(R.string.five_pair_choose)
                    .setMessage(session+" / "+id+"\n\n"+result.original.differencesTo(result.target)+"\n\n"+getString(R.string.five_pair_confirm))
                    .setNegativeButton(android.R.string.cancel,null).setPositiveButton(android.R.string.ok,(d,i)->{
                        if(epoch!=analysisEpoch||!analysisAvailable())return;
                        reference5as=result.original;reference5asName=session+" / configuration-5as-avant-"+id+".json";reference5asUri=null;
                        target5as=result.target;target5asName=session+" / configuration-5as-cible-"+id+".json";target5asUri=null;
                        update5asDocumentStatus();controls(false);
                    }).show();
            });
        });
    }
    private void chooseRc5Journal(boolean exportLog){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.listFamily(sessionsRoot(),"SRS_RC5");
        if(sessions.isEmpty()){showHelpText(getString(exportLog?R.string.rc5_followup_save_log:R.string.rc5_followup_history_local),getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle(exportLog?R.string.rc5_followup_save_log:R.string.rc5_followup_history_local)
            .setItems(sessions.toArray(new String[0]),(d,i)->{
                if(!analysisAvailable())return;
                if(exportLog)startAuxLogExport(sessions.get(i),true);
                else{showDesktopPage(ANALYSIS);loadReport(sessions.get(i));}
            }).setNegativeButton(android.R.string.cancel,null).show();
    }
    private void startAuxLogExport(String session,boolean rc5){
        final int title=rc5?R.string.rc5_followup_save_log:R.string.five_log_verified_save;
        if(!analysisAvailable())return;
        pendingExport=session;controls(false);
        Intent intent=new Intent(Intent.ACTION_CREATE_DOCUMENT);intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("text/plain");intent.putExtra(Intent.EXTRA_TITLE,(rc5?"SRS-RC5-":"Lucas-5AS-")+session+".log");
        try{startActivityForResult(intent,rc5?EXPORT_RC5_LOG:EXPORT_5AS_LOG);}
        catch(RuntimeException e){pendingExport=null;controls(false);showHelpText(getString(title),getString(rc5?R.string.rc5_followup_log_failed:R.string.five_log_verified_failed));}
    }
    private void finishAuxLogExport(int resultCode,Intent data,boolean rc5){
        final int title=rc5?R.string.rc5_followup_save_log:R.string.five_log_verified_save;
        final int saved=rc5?R.string.rc5_followup_log_saved:R.string.five_log_verified_saved;
        final int failed=rc5?R.string.rc5_followup_log_failed:R.string.five_log_verified_failed;
        String session=pendingExport;pendingExport=null;
        if(session==null||resultCode!=RESULT_OK||data==null||data.getData()==null||!analysisAvailable()){controls(active||pending!=null);return;}
        android.net.Uri uri=data.getData();exporting=true;controls(false);
        worker.execute(()->{
            boolean verified=false;
            try{
                SessionArchive.LogFingerprint expected;
                try(java.io.InputStream in=SessionArchive.openFamilyLog(sessionsRoot(),session,rc5?"SRS_RC5":"LUCAS_5AS");
                    java.io.OutputStream out=getContentResolver().openOutputStream(uri,"wt")){
                    if(out==null)throw new IOException("Destination");
                    expected=SessionArchive.transferLog(in,out);
                }
                try(java.io.InputStream readback=getContentResolver().openInputStream(uri)){
                    verified=expected.same(SessionArchive.transferLog(readback,null));
                }
            }catch(IOException|RuntimeException ignored){}
            final boolean ok=verified;
            post(()->{exporting=false;controls(active||pending!=null);showHelpText(getString(title),getString(ok?saved:failed));});
        });
    }
    private void choose5asLog(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.listFamily(sessionsRoot(),"LUCAS_5AS");
        if(sessions.isEmpty()){showHelpText(getString(R.string.five_log_verified_save),getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle(R.string.five_log_verified_save).setItems(sessions.toArray(new String[0]),(d,i)->{
            if(analysisAvailable())startAuxLogExport(sessions.get(i),false);
        }).setNegativeButton(android.R.string.cancel,null).show();
    }
    private void choose5asHistory(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.listFamily(sessionsRoot(),"LUCAS_5AS");
        if(sessions.isEmpty()){showHelpText(getString(R.string.five_history_local),getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle(R.string.five_history_local).setItems(sessions.toArray(new String[0]),(d,i)->{
            if(analysisAvailable()){showDesktopPage(ANALYSIS);loadReport(sessions.get(i));}
        }).setNegativeButton(android.R.string.cancel,null).show();
    }
    private void chooseReportSession(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.list(sessionsRoot());
        if(sessions.isEmpty()){analysisStatus.setText(getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle("Choisir un rapport")
            .setItems(sessions.toArray(new String[0]),(d,i)->loadReport(sessions.get(i))).setNegativeButton("Annuler",null).show();
    }
    private void loadReport(String name){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);analysisStatus.setText("Lecture du rapport");
        worker.execute(()->{
            String report=null,error=null;
            try{report=SessionReport.read(sessionsRoot(),name);}catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            final String result=report,failure=error;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch){analysisStatus.setText("Rapport fermé");return;}
                if(result==null){analysisStatus.setText(failure);return;}
                analysisStatus.setText("Rapport : "+name);
                ScrollView scroll=new ScrollView(this);TextView text=label(result,14,WHITE);text.setTextIsSelectable(true);
                text.setPadding(dp(16),dp(12),dp(16),dp(12));text.setBackgroundColor(palette.plot);scroll.addView(text);
                new android.app.AlertDialog.Builder(this).setTitle("Rapport atelier").setView(scroll).setPositiveButton(getString(R.string.help_close),null).show();
            });
        });
    }
    private boolean analysisAvailable(){return !captureBusy&&!active&&!simulationActive&&pending==null&&!exporting&&!analysisBusy&&pendingExport==null&&pendingCaptureExport==null&&!pending5asImport&&pending5asNamedExport==null&&!pendingCommunicationImport&&!pendingMeasurementImport&&!cableBusy()&&!destroyed;}
    private String measurementTitle(SessionAnalysis.Key key){
        if(key.family.startsWith("WINDOWS_"))return key.measurement+" — "+key.family;
        String title=key.family.equals("LUCAS_5AS")?Lucas5AsStatusSample.labelForKey(key.measurement):measurementTitles.get(key.measurement);
        return (title==null?key.measurement:title+" ("+key.measurement+")")+" — "+key.family;
    }
    private String measurementUnit(SessionAnalysis.Key key){return key.family.startsWith("WINDOWS_")?"":key.family.equals("LUCAS_5AS")?(Lucas5AsStatusSample.isPlipKey(key.measurement)?"octet brut":"0/1"):key.measurement.startsWith("ram_")?"valeur brute":measurementUnits.getOrDefault(key.measurement,"");}
    private String formatAnalysis(double value){return String.format(Locale.FRANCE,"%.5g",value);}
    private void chooseCommunication(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.list(sessionsRoot());
        ArrayList<String> choices=new ArrayList<>();choices.add(getString(R.string.comm_external));choices.addAll(sessions);
        new android.app.AlertDialog.Builder(this).setTitle(R.string.comm_view)
            .setItems(choices.toArray(new String[0]),(d,i)->{
                if(!analysisAvailable())return;
                if(i==0){startCommunicationImport();return;}
                String name=sessions.get(i-1);
                showCommunicationPage(name,()->CommunicationText.openSession(sessionsRoot(),name),0);
            }).setNegativeButton(android.R.string.cancel,null).show();
    }
    private void startCommunicationImport(){
        if(!analysisAvailable())return;
        pendingCommunicationImport=true;controls(false);
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*"); // Read only; the UTF-8 parser, not MIME, checks document contents.
        try{startActivityForResult(intent,IMPORT_COMMUNICATION);}
        catch(RuntimeException e){pendingCommunicationImport=false;controls(false);analysisStatus.setText(getString(R.string.comm_read_error));}
    }
    private void finishCommunicationImport(int resultCode,Intent data){
        boolean requested=pendingCommunicationImport;pendingCommunicationImport=false;controls(active||pending!=null);
        if(!requested||resultCode!=RESULT_OK||data==null||data.getData()==null||!analysisAvailable())return;
        android.net.Uri uri=data.getData();
        showCommunicationPage(getString(R.string.comm_external),()->getContentResolver().openInputStream(uri),0);
    }
    private void showCommunicationPage(String name,CommunicationText.Source source,long offset){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);
        worker.execute(()->{
            CommunicationText.Page page=null;
            try{page=CommunicationText.read(source,offset);}catch(IOException|RuntimeException e){/* Unreadable or non-text document. */}
            final CommunicationText.Page result=page;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch)return;
                if(result==null){analysisStatus.setText(getString(R.string.comm_read_error));return;}
                ScrollView scroll=new ScrollView(this);
                TextView text=label(result.text,14,palette.text);text.setTypeface(android.graphics.Typeface.MONOSPACE);
                text.setTextIsSelectable(true);text.setPadding(dp(12),dp(10),dp(12),dp(10));scroll.addView(text);
                android.app.AlertDialog.Builder dialog=new android.app.AlertDialog.Builder(this)
                    .setTitle(getString(R.string.comm_page,name,offset,result.end))
                    .setView(scroll).setPositiveButton(R.string.help_close,null);
                if(offset>0)dialog.setNeutralButton(R.string.comm_start,(d,i)->showCommunicationPage(name,source,0));
                if(result.more)dialog.setNegativeButton(R.string.comm_next,(d,i)->showCommunicationPage(name,source,result.end));
                dialog.show();
            });
        });
    }
    private void startMeasurementImport(){
        if(!analysisAvailable())return;pendingMeasurementImport=true;controls(false);
        Intent intent=new Intent(Intent.ACTION_OPEN_DOCUMENT);intent.addCategory(Intent.CATEGORY_OPENABLE);intent.setType("*/*");
        try{startActivityForResult(intent,IMPORT_MEASUREMENTS);}catch(RuntimeException e){pendingMeasurementImport=false;controls(false);analysisStatus.setText(R.string.windows_read_error);}
    }
    private void finishMeasurementImport(int resultCode,Intent data){
        boolean requested=pendingMeasurementImport;pendingMeasurementImport=false;controls(active||pending!=null);
        if(!requested||resultCode!=RESULT_OK||data==null||data.getData()==null||!analysisAvailable())return;
        android.net.Uri uri=data.getData();SessionAnalysis.RowSource source=WindowsSessionCsv.source(()->getContentResolver().openInputStream(uri));
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);analysisStatus.setText(R.string.windows_reading);
        worker.execute(()->{
            SessionAnalysis.Catalog catalog=null;String error=null;try{catalog=SessionAnalysis.scanSource(source);}catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            final SessionAnalysis.Catalog result=catalog;final String failure=error;
            post(()->{analysisBusy=false;controls(active||pending!=null);if(epoch!=analysisEpoch)return;
                if(result==null){analysisStatus.setText(getString(R.string.windows_read_error)+" : "+failure);return;}
                analysisStatus.setText(getString(R.string.windows_summary,result.series.size(),result.ignoredRows));showAnalysisCatalog(getString(R.string.windows_import),result,source);
            });
        });
    }
    private void chooseAnalysisSession(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.list(sessionsRoot());
        if(sessions.isEmpty()){analysisStatus.setText(getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle("Analyser une session")
            .setItems(sessions.toArray(new String[0]),(d,i)->loadAnalysisCatalog(sessions.get(i)))
            .setNegativeButton("Annuler",null).show();
    }
    private void loadAnalysisCatalog(String name){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);analysisStatus.setText("Lecture des mesures : "+name);
        worker.execute(()->{
            SessionAnalysis.Catalog catalog=null;String error=null;
            try{catalog=SessionAnalysis.scan(sessionsRoot(),name);}catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            final SessionAnalysis.Catalog result=catalog;final String failure=error;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch){analysisStatus.setText("Analyse fermée");return;}
                if(result==null){analysisStatus.setText("Analyse impossible : "+failure);return;}
                analysisStatus.setText(result.series.size()+" séries · "+result.ignoredRows+" ligne(s) ignorée(s)");
                showAnalysisCatalog(name,result);
            });
        });
    }
    private void showAnalysisCatalog(String name,SessionAnalysis.Catalog catalog){showAnalysisCatalog(name,catalog,null);}
    private void showAnalysisCatalog(String name,SessionAnalysis.Catalog catalog,SessionAnalysis.RowSource source){
        if(!analysisAvailable())return;
        if(catalog.series.isEmpty()){
            showHelpText("Session "+name,"Aucune mesure numérique exploitable dans ce CSV. Les trames et observations peuvent rester disponibles dans le journal exporté.");return;
        }
        String[] labels=new String[catalog.series.size()];
        for(int i=0;i<labels.length;i++){
            SessionAnalysis.Summary s=catalog.series.get(i);
            labels[i]=measurementTitle(s.key)+" · "+s.count+" valeur(s)";
        }
        boolean[] checked=new boolean[labels.length];
        new android.app.AlertDialog.Builder(this).setTitle(getString(R.string.parity_series)+" — "+name)
            .setMultiChoiceItems(labels,checked,(d,i,selected)->checked[i]=selected)
            .setNegativeButton(getString(R.string.help_close),null)
            .setPositiveButton(R.string.parity_display,(d,i)->{
                ArrayList<SessionAnalysis.Summary> selected=new ArrayList<>();
                for(int j=0;j<checked.length;j++)if(checked[j])selected.add(catalog.series.get(j));
                if(selected.isEmpty()){showAnalysisCatalog(name,catalog,source);return;}
                if(selected.size()>8){Toast.makeText(this,R.string.parity_series_limit,Toast.LENGTH_LONG).show();showAnalysisCatalog(name,catalog,source);return;}
                if(selected.size()==1)loadAnalysisTimeline(name,catalog,selected.get(0),source);
                else loadParityAnalysis(name,catalog,selected,source);
            }).show();
    }

    private void loadParityAnalysis(String name,SessionAnalysis.Catalog catalog,List<SessionAnalysis.Summary> series,SessionAnalysis.RowSource source){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);analysisStatus.setText(getString(R.string.parity_loading_series));
        worker.execute(()->{
            ArrayList<SessionAnalysis.Timeline> timelines=new ArrayList<>();String failure=null;
            try{for(SessionAnalysis.Summary item:series)timelines.add(source==null?SessionAnalysis.timeline(sessionsRoot(),name,item,240):SessionAnalysis.timelineSource(source,item,240));}
            catch(IOException|RuntimeException e){failure=String.valueOf(e.getMessage());}
            final String message=failure;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch)return;
                if(message!=null){analysisStatus.setText(message);return;}
                analysisStatus.setText(name);showParityAnalysis(name,catalog,timelines,source);
            });
        });
    }
    private void showParityAnalysis(String name,SessionAnalysis.Catalog catalog,List<SessionAnalysis.Timeline> timelines,SessionAnalysis.RowSource source){
        if(!analysisAvailable()||timelines.isEmpty())return;
        ScrollView scroll=new ScrollView(this);LinearLayout content=column();content.setPadding(dp(12),dp(8),dp(12),dp(8));scroll.addView(content);
        float[] weights={2,1,1,1,1};
        LinearLayout summary=column();otherTableRow(summary,new String[]{getString(R.string.other_parameter),"N","Min","Max",getString(R.string.parity_mean)},weights,true);
        LinkedHashMap<String,List<SessionAnalysis.Timeline>> groups=new LinkedHashMap<>();
        long first=Long.MAX_VALUE,last=Long.MIN_VALUE;
        for(SessionAnalysis.Timeline timeline:timelines){
            SessionAnalysis.Summary t=timeline.summary;String unit=measurementUnit(t.key);
            first=Math.min(first,t.firstMs);last=Math.max(last,t.lastMs);
            // Unknown unit is never interpreted as equal to another series.
            String group=unit.isEmpty()?"?"+t.key.toString():unit;
            groups.computeIfAbsent(group,k->new ArrayList<>()).add(timeline);
            otherTableRow(summary,new String[]{measurementTitle(t.key)+" "+unit,Long.toString(t.count),formatAnalysis(t.min),formatAnalysis(t.max),formatAnalysis(t.mean)},weights,false);
            if(t.clockRegressions>0)margin(content,label(measurementTitle(t.key)+" · "+getString(R.string.parity_clock_warning),12,ORANGE),-2);
        }
        margin(content,summary,-2);
        for(List<SessionAnalysis.Timeline> group:groups.values()){
            String unit=measurementUnit(group.get(0).summary.key);
            ArrayList<String> names=new ArrayList<>();for(SessionAnalysis.Timeline t:group)names.add(measurementTitle(t.summary.key));
            MultiSessionPlotView plot=new MultiSessionPlotView(this);plot.setSeries(group,names,unit,first,last);margin(content,plot,220);
            LinearLayout legend=column();for(int i=0;i<names.size();i++){TextView nameLabel=label("● "+names.get(i),13,MultiSessionPlotView.seriesColor(i));margin(legend,nameLabel,-2);}margin(content,legend,-2);
        }
        margin(content,label(getString(R.string.parity_plot_notice),12,GREY),-2);
        if(catalog.ignoredRows>0)margin(content,label("CSV : "+catalog.ignoredRows+" · "+getString(R.string.parity_ignored),12,ORANGE),-2);
        new android.app.AlertDialog.Builder(this).setTitle(name).setView(scroll).setNegativeButton(R.string.parity_series,(d,i)->showAnalysisCatalog(name,catalog,source)).setPositiveButton(R.string.help_close,null).show();
    }
    private void loadAnalysisTimeline(String name,SessionAnalysis.Catalog catalog,SessionAnalysis.Summary selected,SessionAnalysis.RowSource source){
        if(!analysisAvailable())return;
        analysisBusy=true;long epoch=++analysisEpoch;controls(false);analysisStatus.setText("Préparation de la courbe");
        worker.execute(()->{
            SessionAnalysis.Timeline timeline=null;String error=null;
            try{timeline=source==null?SessionAnalysis.timeline(sessionsRoot(),name,selected,240):SessionAnalysis.timelineSource(source,selected,240);}catch(IOException|RuntimeException e){error=String.valueOf(e.getMessage());}
            final SessionAnalysis.Timeline result=timeline;final String failure=error;
            post(()->{
                analysisBusy=false;controls(active||pending!=null);
                if(epoch!=analysisEpoch){analysisStatus.setText("Analyse fermée");return;}
                if(result==null){analysisStatus.setText("Courbe indisponible : "+failure);return;}
                analysisStatus.setText("Session : "+name);showAnalysisTimeline(name,catalog,result,source);
            });
        });
    }
    private void showAnalysisTimeline(String name,SessionAnalysis.Catalog catalog,SessionAnalysis.Timeline timeline,SessionAnalysis.RowSource source){
        if(!analysisAvailable())return;
        SessionAnalysis.Summary s=timeline.summary;String unit=measurementUnit(s.key);
        ScrollView scroll=new ScrollView(this);LinearLayout content=column();content.setPadding(dp(16),dp(10),dp(16),dp(10));scroll.addView(content);
        int color=palette.text;content.setBackgroundColor(palette.plot);
        margin(content,label(s.count+" mesures · durée "+formatAnalysis((s.lastMs-s.firstMs)/1000.0)+" s",15,color),-2);
        margin(content,label("Minimum : "+formatAnalysis(s.min)+" "+unit+"\nMaximum : "+formatAnalysis(s.max)+" "+unit
            +"\nMoyenne des valeurs : "+formatAnalysis(s.mean)+" "+unit+"\nDernière valeur lue : "+formatAnalysis(s.last)+" "+unit,16,color),-2);
        SessionPlotView plot=new SessionPlotView(this);plot.setTimeline(timeline,unit);margin(content,plot,245);
        margin(content,label("Points reçus et étendue min/max par intervalle de temps. Aucun raccordement de données absentes. La moyenne n’est pas pondérée dans le temps.",13,palette.muted),-2);
        if(catalog.ignoredRows>0)margin(content,label(catalog.ignoredRows+" ligne(s) de la session ignorée(s) : format, valeur ou nombre de séries non exploitable.",13,ORANGE),-2);
        if(s.clockRegressions>0)margin(content,label("Horloge revenue en arrière "+s.clockRegressions+" fois : axe temporel à interpréter avec prudence.",13,ORANGE),-2);
        new android.app.AlertDialog.Builder(this).setTitle(measurementTitle(s.key)).setView(scroll)
            .setNegativeButton("Autre mesure",(d,i)->showAnalysisCatalog(name,catalog,source)).setPositiveButton(getString(R.string.help_close),null).show();
    }
    private void chooseSession(){
        if(!analysisAvailable())return;
        List<String> sessions=SessionArchive.list(sessionsRoot());
        if(sessions.isEmpty()){exportStatus.setText(getString(R.string.sessions_empty));return;}
        new android.app.AlertDialog.Builder(this).setTitle("Choisir une session")
            .setItems(sessions.toArray(new String[0]),(dialog,index)->{
                pendingExport=sessions.get(index);controls(false);
                Intent intent=new Intent(Intent.ACTION_CREATE_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("application/zip");
                intent.putExtra(Intent.EXTRA_TITLE,"ECU-MEMS-"+pendingExport+".zip");
                try{startActivityForResult(intent,EXPORT_SESSION);}
                catch(RuntimeException e){pendingExport=null;controls(false);exportStatus.setText("Sélecteur de fichiers indisponible");}
            }).setNegativeButton("Annuler",null).show();
    }
    @Override protected void onSaveInstanceState(Bundle out){
        super.onSaveInstanceState(out);out.putString("pendingCaptureExport",pendingCaptureExport);out.putString("pendingExport",pendingExport);out.putBoolean("pending5asImport",pending5asImport);out.putBoolean("pending5asImportTarget",pending5asImportTarget);out.putBoolean("pending5asImportImage",pending5asImportImage);out.putString("pending5asNamedExport",pending5asNamedExport);out.putBoolean("pending5asNamedExportOriginal",pending5asNamedExportOriginal);save5asDocuments(out);out.putBoolean("pendingCommunicationImport",pendingCommunicationImport);out.putBoolean("pendingMeasurementImport",pendingMeasurementImport);
        out.putBoolean("navCollapsed",navCollapsed);out.putInt("desktopPage",currentPage);
    }
    @Override protected void onActivityResult(int requestCode,int resultCode,Intent data){
        super.onActivityResult(requestCode,resultCode,data);
        if(requestCode==EXPORT_CAPTURE){finishCaptureExport(resultCode,data);return;}
        if(requestCode==IMPORT_5AS){finish5asImport(resultCode,data);return;}
        if(requestCode==EXPORT_5AS_NAMED){finish5asNamedExport(resultCode,data);return;}
        if(requestCode==EXPORT_RC5_LOG||requestCode==EXPORT_5AS_LOG){finishAuxLogExport(resultCode,data,requestCode==EXPORT_RC5_LOG);return;}
        if(requestCode==IMPORT_COMMUNICATION){finishCommunicationImport(resultCode,data);return;}
        if(requestCode==IMPORT_MEASUREMENTS){finishMeasurementImport(resultCode,data);return;}
        if(requestCode!=EXPORT_SESSION)return;
        String session=pendingExport;pendingExport=null;
        if(session==null||resultCode!=RESULT_OK||data==null||data.getData()==null){controls(active||pending!=null);return;}
        android.net.Uri uri=data.getData();
        exporting=true;controls(false);exportStatus.setText("Export en cours…");
        worker.execute(()->{
            String message;
            try(java.io.OutputStream out=getContentResolver().openOutputStream(uri,"w")){
                if(out==null)throw new IOException("Destination inaccessible");
                SessionArchive.write(sessionsRoot(),session,out);
                message="Session exportée : "+session;
            }catch(IOException|RuntimeException e){message="Échec export : "+String.valueOf(e.getMessage())+" (le fichier de destination peut être incomplet)";}
            final String result=message;
            post(()->{exporting=false;exportStatus.setText(result);controls(active||pending!=null);});
        });
    }
    private void stopSession(String reason){
        recordingReady=false;SessionJournal closing=currentJournal;if(closing!=null)closing.recording().requestStop();refreshFileToolbar();
        if(simulationActive){stopSimulation();return;}
        contactCycle.cancel(reason);refreshContactCycle();
        if(pending!=null){pending=null;activeDevice=-1;resetInteractiveOnClose();clearFamily(pendingFamily);setFamilyStatus(pendingFamily,getString(R.string.state_disconnected),GREY,reason);activeFamily=-1;refreshAdapters();return;}
        if(active&&stop!=null){if(sensorObservation!=null)sensorObservation.interrupt(reason);stop.set(true);refreshSensor();setFamilyStatus(activeFamily,getString(R.string.state_disconnecting),GREY,reason);disconnect.setEnabled(false);for(Button b:auxDisconnect)b.setEnabled(false);refreshParityActions();}
    }
    @Override protected void onResume(){super.onResume();cableForeground=true;finishCablePermission();if(adapter!=null&&!active&&pending==null)refreshAdapters();}
    @Override protected void onStop(){super.onStop();cableForeground=false;analysisEpoch++;if(cableMonitoring)finishCableMonitor(getString(R.string.cable_cancelled));stopSession("Application en arrière-plan");}
    @Override protected void onDestroy(){
        simulationActive=false;simulationHandler.removeCallbacks(simulationTimer);cableMonitoring=false;cableHandler.removeCallbacks(cableTick);cablePending=null;cableApproved=false;
        contactCycle.cancel("Application fermée");if(cycleStatus!=null)cycleStatus.removeCallbacks(cycleTimer);
        destroyed=true;if(stop!=null)stop.set(true);pending=null;
        if(replacement.inFlight()){replacement.interrupted();persistReplacementTracking();}
        if(receiversRegistered){unregisterReceiver(permissionReceiver);unregisterReceiver(detachReceiver);}
        // Let the serial owner finish its bounded release and close even if the UI is destroyed.
        if(faultTone!=null){faultTone.release();faultTone=null;}
        fileUi.removeCallbacks(recordingTick);fileWorker.shutdown();worker.shutdown();super.onDestroy();
    }
}
