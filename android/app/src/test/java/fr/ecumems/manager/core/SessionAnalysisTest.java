package fr.ecumems.manager.core;

import org.junit.Rule;
import org.junit.Test;
import org.junit.rules.TemporaryFolder;
import java.io.*;
import java.nio.charset.StandardCharsets;
import static org.junit.Assert.*;

public class SessionAnalysisTest {
    @Rule public TemporaryFolder temp=new TemporaryFolder();
    private static final String NAME="20261224-100000-aabbccdd";
    private File data(String text)throws IOException{
        File root=temp.newFolder(),dir=new File(root,NAME);assertTrue(dir.mkdir());
        try(Writer out=new OutputStreamWriter(new FileOutputStream(new File(dir,"mesures.csv")),StandardCharsets.UTF_8)){out.write(text);}
        return root;
    }
    private static final String HEADER="date_ms;famille;mesure;valeur\n";
    @Test public void measurementsQualifiedByFamilyAndMissingNeverZero()throws IOException{
        File root=data(HEADER+"100;MEMS_19;rpm;800\n100;MEMS_19;coolant_c;82\n110;MEMS_3;rpm;900\n200;MEMS_19;rpm;1000\n201;MEMS_19;rpm;NaN\ninvalid\n");
        SessionAnalysis.Catalog catalog=SessionAnalysis.scan(root,NAME);
        assertEquals(3,catalog.series.size());assertEquals(2,catalog.ignoredRows);
        SessionAnalysis.Summary rpm=catalog.series.get(0);
        assertEquals("MEMS_19",rpm.key.family);assertEquals(2,rpm.count);assertEquals(800,rpm.min,0);
        assertEquals(1000,rpm.max,0);assertEquals(900,rpm.mean,0);assertEquals(1000,rpm.last,0);
        SessionAnalysis.Timeline timeline=SessionAnalysis.timeline(root,NAME,rpm,20);
        assertEquals(2,timeline.buckets.size());assertEquals(100,timeline.buckets.get(0).fromMs);assertEquals(200,timeline.buckets.get(1).toMs);
    }
    @Test public void extremaAndActualTimestampsInSameBucket()throws IOException{
        File root=data(HEADER+"10;MEMS_19;rpm;850\n11;MEMS_19;rpm;3000\n12;MEMS_19;rpm;600\n");
        SessionAnalysis.Summary rpm=SessionAnalysis.scan(root,NAME).series.get(0);
        SessionAnalysis.Bucket bucket=SessionAnalysis.timeline(root,NAME,rpm,1).buckets.get(0);
        assertEquals(3,bucket.count);assertEquals(600,bucket.min,0);assertEquals(3000,bucket.max,0);
        assertEquals(10,bucket.fromMs);assertEquals(12,bucket.toMs);
    }
    @Test public void regressionReportedNotSilentlyReordered()throws IOException{
        File root=data(HEADER+"50;MEMS_2J;rpm;1000\n40;MEMS_2J;rpm;800\n");
        SessionAnalysis.Summary summary=SessionAnalysis.scan(root,NAME).series.get(0);
        assertEquals(1,summary.clockRegressions);assertEquals(40,summary.firstMs);assertEquals(50,summary.lastMs);assertEquals(800,summary.last,0);
    }
    @Test public void overlongAndPartialRowsAreIgnored()throws IOException{
        StringBuilder bad=new StringBuilder();for(int i=0;i<2200;i++)bad.append('x');
        File root=data(HEADER+bad+"\n100;MEMS_19;rpm;\n200;MEMS_19;rpm;0");
        SessionAnalysis.Catalog catalog=SessionAnalysis.scan(root,NAME);
        assertEquals(2,catalog.ignoredRows);assertEquals(1,catalog.series.get(0).count);
        assertEquals(0,catalog.series.get(0).min,0);
    }
    @Test(expected=IOException.class) public void rejectsWrongHeader()throws IOException{
        SessionAnalysis.scan(data("date;value\n10;8\n"),NAME);
    }
    @Test(expected=IOException.class) public void rejectsTraversal()throws IOException{
        SessionAnalysis.scan(temp.newFolder(),"../"+NAME);
    }
    @Test(expected=IOException.class) public void rejectsChangedData()throws IOException{
        File root=data(HEADER+"10;MEMS_19;rpm;800\n");
        SessionAnalysis.Summary old=SessionAnalysis.scan(root,NAME).series.get(0);
        try(FileWriter out=new FileWriter(new File(new File(root,NAME),"mesures.csv"),true)){out.write("11;MEMS_19;rpm;900\n");}
        SessionAnalysis.timeline(root,NAME,old,10);
    }
    @Test public void liveTraceMissingAndWindowExpiry(){
        SessionAnalysis.LiveTrace trace=new SessionAnalysis.LiveTrace(new SessionAnalysis.Key("MEMS_19","rpm"));
        trace.observe(1000,800.0);trace.observe(2000,null);assertFalse(trace.fresh());
        assertEquals(1,trace.snapshot().summary.count);assertEquals(800,trace.snapshot().summary.min,0);
        trace.observe(61001,null);assertNull(trace.snapshot());
        trace.observe(62000,0.0);assertTrue(trace.fresh());assertEquals(0,trace.snapshot().summary.max,0);
        trace.observe(1000,700.0);assertEquals(1,trace.clockResets());assertEquals(700,trace.snapshot().summary.last,0);
    }
    @Test public void liveTraceCapacityIsBounded(){
        SessionAnalysis.LiveTrace trace=new SessionAnalysis.LiveTrace(new SessionAnalysis.Key("MEMS_2J","rpm"));
        for(int i=0;i<900;i++)trace.observe(i,(double)i);
        assertEquals(600,trace.snapshot().summary.count);assertEquals(300,trace.snapshot().summary.min,0);
    }
}
