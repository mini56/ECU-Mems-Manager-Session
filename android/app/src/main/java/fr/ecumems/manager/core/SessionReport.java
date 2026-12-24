package fr.ecumems.manager.core;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.*;

/** Readable diagnostic snapshot; not a certificate and not a reproduction of the full journal. */
public final class SessionReport {
    public static final String FILE="rapport-atelier.txt";
    private static final int MAX_FIELD=12000,MAX_EVENTS=24,MAX_EVENT=1500,MAX_MEASURES=256,MAX_PREVIEW=196608;
    private final String family;private final long started;
    private String identity="",diagnostic="",reason="Non renseignée";
    private long diagnosticAt=-1,measuredAt=-1;
    private final LinkedHashMap<String,Double> values=new LinkedHashMap<>();
    private final ArrayDeque<String> events=new ArrayDeque<>();
    private long omittedEvents;
    public SessionReport(String family,long started){this.family=limit(family,100);this.started=started;}
    private static String limit(String value,int max){if(value==null)return "";return value.length()<=max?value:value.substring(0,max)+"… [tronqué]";}
    private static String date(long at){return at<0?"Non reçue":new SimpleDateFormat("yyyy-MM-dd HH:mm:ss.SSS Z",Locale.ROOT).format(new Date(at));}
    public void identity(String text){identity=limit(text,1000);}
    public void diagnostic(long timestamp,String text){diagnosticAt=timestamp;diagnostic=limit(text,MAX_FIELD);}
    public void measures(long timestamp,Map<String,Double> sample){
        measuredAt=timestamp;values.clear();
        for(Map.Entry<String,Double> e:sample.entrySet())if(e.getValue()!=null&&Double.isFinite(e.getValue())&&values.size()<MAX_MEASURES)values.put(limit(e.getKey(),120),e.getValue());
    }
    public void event(long timestamp,String text){
        if(events.size()==MAX_EVENTS){events.removeFirst();omittedEvents++;}
        events.addLast(date(timestamp)+" — "+limit(text,MAX_EVENT));
    }
    public void reason(String text){reason=limit(text,1000);}
    private static String measure(String family,String key){
        if("LUCAS_5AS".equals(family))return Lucas5AsStatusSample.labelForKey(key)+" (0/1)";
        switch(key){
            case "rpm":return "Régime (tr/min)";
            case "coolant_c":return "Liquide de refroidissement (°C)";
            case "intake_c":return "Air admission (°C)";
            case "oil_c":return "Huile (°C)";
            case "ambient_c":return "Température ambiante (°C)";
            case "map_kpa":return "Pression collecteur (kPa)";
            case "battery_v":return "Tension batterie (V)";
            case "throttle_deg":return "Papillon (°)";
            case "throttle_mv":return "Tension papillon (mV)";
            case "lambda_mv":return "Sonde lambda (mV)";
            case "idle_steps":return "Moteur pas à pas (pas)";
            case "coil_us":return "Charge bobine (µs)";
            default:return key+" (clé du CSV)";
        }
    }
    public String render(String session,long ended,String journalError){
        StringBuilder b=new StringBuilder("ECU MEMS — Rapport d’atelier Android\n\n");
        b.append("Session : ").append(session).append("\nFamille : ").append(family)
            .append("\nDébut : ").append(date(started)).append("\nFin : ").append(date(ended)).append("\nMotif de fin : ").append(reason)
            .append("\nIdentification / dialogue : ").append(identity.isEmpty()?"Non confirmée":identity);
        if(journalError!=null)b.append("\nErreur journal : ").append(limit(journalError,1000));
        b.append("\n\nDERNIER ÉTAT DE DIAGNOSTIC REÇU — ").append(date(diagnosticAt)).append('\n')
            .append(diagnostic.isEmpty()?"Aucune lecture enregistrée.":diagnostic);
        b.append("\n\nDERNIÈRE ACQUISITION NUMÉRIQUE — ").append(date(measuredAt)).append('\n');
        if(values.isEmpty())b.append("Aucune valeur disponible pour cette acquisition.\n");
        else for(Map.Entry<String,Double> entry:values.entrySet())b.append(measure(family,entry.getKey())).append(" : ").append(String.format(Locale.FRANCE,"%.6g",entry.getValue())).append('\n');
        b.append("\nDERNIERS RÉSULTATS ET OBSERVATIONS JOURNALISÉS\n");
        if(omittedEvents>0)b.append(omittedEvents).append(" événement(s) antérieur(s) dans communication.log.\n");
        if(events.isEmpty())b.append("Aucun résultat supplémentaire enregistré.\n");
        else for(String event:events)b.append(event).append('\n');
        return b.append("\nCes informations décrivent les réceptions et observations enregistrées, pas un certificat d’état mécanique ou de sécurité. Le dernier état n’est pas nécessairement l’état final du calculateur. Un champ non reçu n’est pas égal à zéro. Le CSV et le journal complet restent les références de session.\n").toString();
    }
    public static String read(File root,String name)throws IOException{
        if(name==null||!name.matches("[0-9]{8}-[0-9]{6}-[a-f0-9]{8}"))throw new IOException("Nom de session invalide");
        File dir=new File(root,name);
        if(!dir.isDirectory()||!dir.getCanonicalFile().equals(new File(root.getCanonicalFile(),name)))throw new IOException("Session invalide");
        File file=new File(dir,FILE);
        if(!file.isFile()||!file.getCanonicalFile().equals(new File(dir.getCanonicalFile(),FILE)))throw new IOException("Rapport non disponible (ancienne session ou écriture incomplète)");
        try(Reader in=new InputStreamReader(new FileInputStream(file),StandardCharsets.UTF_8)){
            StringBuilder output=new StringBuilder();char[] buffer=new char[4096];int n;
            while((n=in.read(buffer))!=-1){if(output.length()+n>MAX_PREVIEW)throw new IOException("Rapport trop volumineux");output.append(buffer,0,n);}
            return output.toString();
        }
    }
}
