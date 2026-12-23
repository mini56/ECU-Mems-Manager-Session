package fr.ecumems.manager.core;
import org.junit.Test;
import static org.junit.Assert.*;

public class KwpDtcTest {
    @Test public void twoJSeparatesFaultRoles(){
        byte[] p=new byte[29];p[0]=0x61;p[1]=0x19;
        p[4]=4;p[12]=4;p[15]=4;p[28]=1;
        KwpDtc.Result r=KwpDtc.mems2j(p);
        assertTrue(r.received);assertTrue(r.complete);assertFalse(r.unknown);
        assertEquals(4,r.recognized);
        assertTrue(r.text.contains("Présents\n• Température liquide : présent"));
        assertTrue(r.text.contains("Détectés\n• Étage de commande groupe A"));
        assertTrue(r.text.contains("Mémorisés\n• Température liquide : tension basse"));
        assertTrue(r.text.contains("Vitesse route : historique (variante)"));
    }
    @Test public void unclassifiedAndIncompleteAreNotNoFault(){
        KwpDtc.Result r=KwpDtc.mems2j(Hex.bytes(0x61,0x19,0x80));
        assertTrue(r.received);assertFalse(r.complete);assertTrue(r.unknown);
        assertEquals(0,r.recognized);assertTrue(r.text.contains("partielle"));
        assertFalse(KwpDtc.mems2j(null).received);
        assertFalse(KwpDtc.mems2j(Hex.bytes(0x7f,0x21,0x12)).received);
    }
    @Test public void mems3DistinguishesCodesStatusAndTruncation(){
        KwpDtc.Result r=KwpDtc.mems3(Hex.bytes(0x58,0,0x12,0x32,0x61,0x01,0x18,0x20,0x99,0x88,0xFE,0x01));
        assertEquals(2,r.recognized);assertFalse(r.complete);assertTrue(r.unknown);
        assertTrue(r.text.contains("1232 : Relais pompe carburant, circuit ouvert (présent)"));
        assertTrue(r.text.contains("0118 : Sonde liquide, court-circuit (historique)"));
        assertTrue(r.text.contains("9988 : Défaut non catalogué"));
        assertTrue(KwpDtc.mems3(Hex.bytes(0x58,0)).complete);
        assertFalse(KwpDtc.mems3(Hex.bytes(0x58)).complete);
    }
    @Test public void sampleKeepsRawAndDoesNotReusePreviousFaults(){
        KwpSample s=new KwpSample(false);
        s.receipt(Hex.bytes(0x21,0x19),Hex.bytes(0x61,0x19,0,0,4));
        assertTrue(s.faults().contains("tension basse"));
        s.receipt(Hex.bytes(0x21,0x19),null);
        assertEquals("DTC non reçus",s.faults());
        assertTrue(s.evidence().contains("61 19 00 00 04"));
    }
}
