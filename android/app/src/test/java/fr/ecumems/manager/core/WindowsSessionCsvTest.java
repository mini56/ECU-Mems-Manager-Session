package fr.ecumems.manager.core;
import org.junit.Test;
import java.io.ByteArrayInputStream;
import java.nio.charset.StandardCharsets;
import static org.junit.Assert.*;
public class WindowsSessionCsvTest {
    private static SessionAnalysis.RowSource source(String text){return WindowsSessionCsv.source(()->new ByteArrayInputStream(text.getBytes(StandardCharsets.UTF_8)));}
    private static SessionAnalysis.Summary find(SessionAnalysis.Catalog c,String key){for(SessionAnalysis.Summary s:c.series)if(s.key.measurement.equals(key))return s;return null;}
    @Test public void decimalCommaAndMidnight()throws Exception{
        SessionAnalysis.RowSource src=source("\uFEFFtime;rpm;voltage\n23:59:59.9;1000;12,5\n00:00:00.1;1100;\n");
        SessionAnalysis.Catalog c=SessionAnalysis.scanSource(src);SessionAnalysis.Summary rpm=find(c,"rpm"),voltage=find(c,"voltage");
        assertNotNull(rpm);assertEquals(2,rpm.count);assertEquals(200,rpm.lastMs-rpm.firstMs);assertNotNull(voltage);assertEquals(1,voltage.count);assertEquals(12.5,voltage.last,0);assertEquals(2,SessionAnalysis.timelineSource(src,rpm,16).buckets.size());
    }
    @Test public void repeatedCacheAndConflict()throws Exception{
        String a="# RECEIVED_JSON={\"rpm\":1000,\"_received_at\":{\"rpm\":1000},\"_measurement_field_sequence\":{\"rpm\":1}}\n";
        String b="# RECEIVED_JSON={\"rpm\":1100,\"_received_at\":{\"rpm\":1300},\"_measurement_field_sequence\":{\"rpm\":2}}\n";
        SessionAnalysis.Summary rpm=find(SessionAnalysis.scanSource(source("# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\ntime,rpm,rpm_received_at\n"+a+"12:00:00,1000,1000\n"+a+"12:00:01,1000,1000\n"+b+"12:00:02,9999,1300\n"+b+"12:00:03,1100,1300\n")),"rpm");
        assertNotNull(rpm);assertEquals(2,rpm.count);assertEquals(1000,rpm.firstMs);assertEquals(1300,rpm.lastMs);assertEquals(1100,rpm.max,0);
    }
    @Test public void unavailableAndComplementaryWithoutProof()throws Exception{
        SessionAnalysis.Catalog c=SessionAnalysis.scanSource(source("# STRUCTURED_SCHEMA=1\n# FAMILY=MEMS2J\ntime,rpm,rpm_received_at,ecu_immobilised,ecu_immobilised_received_at\n# RECEIVED_JSON={\"rpm\":1000,\"_received_at\":{\"rpm\":1000},\"_measurement_available\":{\"rpm\":false}}\n12:00:00,1000,1000,1,1000\n"));
        assertTrue(c.series.isEmpty());
    }
    @Test public void nativeLongCsvNoInventedZeros()throws Exception{
        SessionAnalysis.Summary rpm=find(SessionAnalysis.scanSource(source("date_ms;famille;mesure;valeur\n1000;MEMS_19;rpm;1234\n1100;MEMS_19;rpm;\n")),"rpm");
        assertNotNull(rpm);assertEquals(1,rpm.count);assertEquals(1234,rpm.last,0);
    }
}
