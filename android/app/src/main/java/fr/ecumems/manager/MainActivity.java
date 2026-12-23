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

public final class MainActivity extends Activity {
    private static final String USB_PERMISSION="fr.ecumems.manager.USB_PERMISSION";
    private static final int GREY=0xff8493a3, ORANGE=0xffff9a41, GREEN=0xff65d48a, WHITE=0xfff0f3f5;
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private final ArrayList<UsbSerialPort> ports=new ArrayList<>();
    private final LinkedHashMap<String,TextView> live=new LinkedHashMap<>();
    private final TextView[] dtc=new TextView[6];
    private UsbManager manager;
    private Spinner adapter, family;
    private Button refresh,connect,disconnect;
    private TextView status,identity,detail,raw;
    private View bar;
    private UsbSerialPort pending;
    private boolean pending19,active,receiversRegistered,destroyed;
    private int activeDevice=-1;
    private AtomicBoolean stop;
    private long lastClosed=-1; // accessed only on worker
    private final BroadcastReceiver permissionReceiver=new BroadcastReceiver(){
        @Override public void onReceive(Context c,Intent intent){
            if(!USB_PERMISSION.equals(intent.getAction())||pending==null)return;
            UsbDevice device=device(intent);
            if(device==null||device.getDeviceId()!=pending.getDriver().getDevice().getDeviceId())return;
            UsbSerialPort selected=pending;boolean is19=pending19;pending=null;
            if(intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED,false)&&manager.hasPermission(device))
                begin(selected,is19);
            else {activeDevice=-1;setStatus("Déconnecté",GREY,"Autorisation USB refusée");controls(false);}
        }
    };
    private final BroadcastReceiver detachReceiver=new BroadcastReceiver(){
        @Override public void onReceive(Context c,Intent intent){
            UsbDevice d=device(intent);
            if(d!=null&&d.getDeviceId()==activeDevice)stopSession("Adaptateur USB retiré");
            if(!active&&pending==null)refreshAdapters();
        }
    };
    private static UsbDevice device(Intent i){
        return Build.VERSION.SDK_INT>=33?i.getParcelableExtra(UsbManager.EXTRA_DEVICE,UsbDevice.class):
            (UsbDevice)i.getParcelableExtra(UsbManager.EXTRA_DEVICE);
    }
    @Override public void onCreate(Bundle b){
        super.onCreate(b);
        manager=(UsbManager)getSystemService(USB_SERVICE);
        createUi();
        if(Build.VERSION.SDK_INT>=33){
            registerReceiver(permissionReceiver,new IntentFilter(USB_PERMISSION),Context.RECEIVER_NOT_EXPORTED);
            registerReceiver(detachReceiver,new IntentFilter(UsbManager.ACTION_USB_DEVICE_DETACHED),Context.RECEIVER_EXPORTED);
        }else{
            registerReceiver(permissionReceiver,new IntentFilter(USB_PERMISSION));
            registerReceiver(detachReceiver,new IntentFilter(UsbManager.ACTION_USB_DEVICE_DETACHED));
        }
        receiversRegistered=true;refreshAdapters();
    }
    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}
    private TextView label(String text,int sp,int color){
        TextView t=new TextView(this);t.setText(text);t.setTextSize(sp);t.setTextColor(color);return t;
    }
    private LinearLayout column(){LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);return l;}
    private Button button(String text){Button b=new Button(this);b.setText(text);b.setAllCaps(false);return b;}
    private void margin(LinearLayout root,View v,int h){
        LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,h<0?h:dp(h));p.bottomMargin=dp(8);root.addView(v,p);
    }
    private void createUi(){
        ScrollView scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setBackgroundColor(0xff141922);
        LinearLayout root=column();root.setPadding(dp(16),dp(12),dp(16),dp(16));scroll.addView(root);
        scroll.setOnApplyWindowInsetsListener((v,insets)->{
            if(Build.VERSION.SDK_INT>=30){
                android.graphics.Insets bars=insets.getInsets(WindowInsets.Type.systemBars());
                root.setPadding(dp(16)+bars.left,dp(12)+bars.top,dp(16)+bars.right,dp(16)+bars.bottom);
            }return insets;
        });
        setContentView(scroll);
        TextView title=label("ECU MEMS Manager",26,WHITE);title.setTypeface(null,android.graphics.Typeface.BOLD);margin(root,title,-2);
        status=label("Déconnecté",16,GREY);margin(root,status,-2);
        bar=new View(this);bar.setBackgroundColor(GREY);margin(root,bar,5);
        detail=label("USB OTG",14,GREY);margin(root,detail,-2);
        margin(root,label("Adaptateur USB",14,WHITE),-2);
        adapter=new Spinner(this);margin(root,adapter,-2);
        refresh=button("Actualiser les ports USB");margin(root,refresh,-2);refresh.setOnClickListener(v->refreshAdapters());
        margin(root,label("Calculateur",14,WHITE),-2);
        family=new Spinner(this);
        family.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,new String[]{"MEMS 1.9 — K-Line","MEMS 1.3 / 1.6 — ROSCO direct"}));
        margin(root,family,-2);
        LinearLayout buttons=new LinearLayout(this);buttons.setOrientation(LinearLayout.HORIZONTAL);
        connect=button("Connecter");disconnect=button("Déconnecter");
        buttons.addView(connect,new LinearLayout.LayoutParams(0,-2,1));buttons.addView(disconnect,new LinearLayout.LayoutParams(0,-2,1));
        margin(root,buttons,-2);connect.setOnClickListener(v->requestConnection());disconnect.setOnClickListener(v->stopSession("Arrêt demandé"));
        identity=label("Identification ECU : --",15,WHITE);margin(root,identity,-2);
        margin(root,label("Mesures moteur",20,WHITE),-2);
        addValue(root,"rpm","Régime","tr/min");
        addValue(root,"coolant_c","Liquide de refroidissement","°C");
        addValue(root,"intake_c","Température d'air","°C");
        addValue(root,"map_kpa","Pression collecteur","kPa");
        addValue(root,"battery_v","Tension batterie","V");
        addValue(root,"throttle_deg","Papillon","°");
        addValue(root,"lambda_mv","Sonde lambda","mV");
        addValue(root,"idle_steps","Moteur pas à pas","pas");
        addValue(root,"coil_us","Temps charge bobine","µs");
        margin(root,label("Groupes DTC — octets reçus",20,WHITE),-2);
        for(int i=0;i<6;i++){dtc[i]=label("DTC "+i+" : --",15,GREY);margin(root,dtc[i],-2);}
        margin(root,label("Trames diagnostic (dernière lecture)",17,WHITE),-2);
        raw=label("--",12,GREY);raw.setTypeface(android.graphics.Typeface.MONOSPACE);margin(root,raw,-2);
        controls(false);
    }
    private void addValue(LinearLayout root,String key,String caption,String unit){
        LinearLayout row=new LinearLayout(this);row.setGravity(Gravity.CENTER_VERTICAL);row.setPadding(dp(10),dp(8),dp(10),dp(8));row.setBackgroundColor(0xff222a36);
        row.addView(label(caption,15,WHITE),new LinearLayout.LayoutParams(0,-2,1));
        TextView value=label("-- "+unit,16,WHITE);value.setTag(unit);row.addView(value);live.put(key,value);margin(root,row,-2);
    }
    private void controls(boolean busy){
        adapter.setEnabled(!busy);family.setEnabled(!busy);refresh.setEnabled(!busy);
        connect.setEnabled(!busy&&!ports.isEmpty());disconnect.setEnabled(busy);
    }
    private void setStatus(String s,int color,String message){status.setText(s);status.setTextColor(color);bar.setBackgroundColor(color);detail.setText(message);}
    private void clearValues(){
        identity.setText("Identification ECU : --");
        for(TextView t:live.values())t.setText("-- "+t.getTag());
        for(int i=0;i<6;i++)dtc[i].setText("DTC "+i+" : --");
        raw.setText("--");
    }
    private void refreshAdapters(){
        if(active||pending!=null)return;
        ports.clear();ArrayList<String> names=new ArrayList<>();
        if(manager!=null){
            try{
                for(UsbSerialDriver driver:UsbSerialProber.getDefaultProber().findAllDrivers(manager)){
                    List<UsbSerialPort> p=driver.getPorts();
                    for(int i=0;i<p.size();i++){
                        ports.add(p.get(i));UsbDevice d=driver.getDevice();
                        names.add(String.format(Locale.ROOT,"%s — %04X:%04X / %d",driver.getClass().getSimpleName(),d.getVendorId(),d.getProductId(),i+1));
                    }
                }
            }catch(RuntimeException e){setStatus("Déconnecté",GREY,"Erreur d'énumération USB");}
        }
        if(names.isEmpty())names.add("Aucun adaptateur série USB détecté");
        adapter.setAdapter(new ArrayAdapter<>(this,android.R.layout.simple_spinner_dropdown_item,names));
        controls(false);
    }
    private void requestConnection(){
        if(active||pending!=null||ports.isEmpty())return;
        int n=adapter.getSelectedItemPosition();if(n<0||n>=ports.size())return;
        UsbSerialPort selected=ports.get(n);UsbDevice d=selected.getDriver().getDevice();
        boolean is19=family.getSelectedItemPosition()==0;
        clearValues();
        activeDevice=d.getDeviceId();controls(true);setStatus("Connexion",ORANGE,"Ouverture USB et dialogue ECU");
        if(manager.hasPermission(d)){begin(selected,is19);return;}
        pending=selected;pending19=is19;
        PendingIntent permission=PendingIntent.getBroadcast(this,1,new Intent(USB_PERMISSION).setPackage(getPackageName()),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        try{manager.requestPermission(d,permission);}
        catch(RuntimeException e){pending=null;activeDevice=-1;setStatus("Déconnecté",GREY,"Impossible de demander l'autorisation USB");controls(false);}
    }
    private void begin(UsbSerialPort selected,boolean is19){
        if(active||destroyed)return;
        active=true;stop=new AtomicBoolean(false);AtomicBoolean cancelled=stop;
        worker.execute(()->{
            String reason="Déconnexion";
            try(UsbSerialLink link=UsbSerialLink.open(manager,selected);
                RoscoSession ecu=new RoscoSession(link,is19,cancelled::get,s->{})){
                long since=lastClosed<0?-1:Wire.now()-lastClosed;
                byte[] id=ecu.connect(since);
                post(()->{
                    if(!cancelled.get()){identity.setText("Identification ECU : "+Hex.of(id));setStatus("Connecté",GREEN,is19?"MEMS 1.9 / K-Line USB":"ROSCO direct USB");}
                });
                while(!cancelled.get()){
                    try{RoscoSample sample=ecu.readSample();post(()->{if(!cancelled.get())showSample(sample);});}
                    catch(RoscoSession.PartialReadException e){
                        RoscoSample sample=e.sample;post(()->{if(!cancelled.get())showSample(sample);});throw e;
                    }
                    Thread.sleep(250);
                }
            }catch(InterruptedException e){Thread.currentThread().interrupt();reason="Arrêt demandé";}
            catch(IOException|RuntimeException e){reason=cancelled.get()?"Arrêt demandé":"Échange interrompu : "+e.getMessage();}
            finally{
                lastClosed=Wire.now();
                final String result=reason;
                post(()->{active=false;activeDevice=-1;clearValues();setStatus("Déconnecté",GREY,result);refreshAdapters();});
            }
        });
    }
    private void post(Runnable action){runOnUiThread(()->{if(!destroyed)action.run();});}
    private void showSample(RoscoSample sample){
        for(Map.Entry<String,TextView> pair:live.entrySet()){
            TextView t=pair.getValue();Double value=sample.values().get(pair.getKey());
            t.setText(value==null?"-- "+t.getTag():String.format(Locale.FRANCE,Math.abs(value-Math.rint(value))<1e-8?"%.0f %s":"%.1f %s",value,t.getTag()));
        }
        for(int i=0;i<6;i++){
            Integer b=sample.dtcBytes().get(i);
            dtc[i].setText("DTC "+i+" : "+(b==null?"--":String.format(Locale.ROOT,"%02X (brut)",b)));
        }
        raw.setText("80 : "+sample.frame80+"\n7D : "+(sample.frame7d.isEmpty()?"--":sample.frame7d));
    }
    private void stopSession(String reason){
        if(pending!=null){pending=null;activeDevice=-1;clearValues();setStatus("Déconnecté",GREY,reason);refreshAdapters();return;}
        if(active&&stop!=null){stop.set(true);setStatus("Déconnexion",GREY,reason);disconnect.setEnabled(false);}
    }
    @Override protected void onStop(){super.onStop();stopSession("Application en arrière-plan");}
    @Override protected void onDestroy(){
        destroyed=true;if(stop!=null)stop.set(true);pending=null;
        if(receiversRegistered){unregisterReceiver(permissionReceiver);unregisterReceiver(detachReceiver);}
        worker.shutdownNow();super.onDestroy();
    }
}
