package fr.ecumems.manager.core;

import java.io.IOException;

/** Windows USB cable diagnostic: host-side port opening only, no ECU dialogue. */
public final class CableDiagnostic {
    private CableDiagnostic(){}
    public static String chipName(int vid,int pid,String fallback){
        switch((vid<<16)|pid){
            case 0x04036001:return "FTDI FT232";
            case 0x04036015:return "FTDI FT230X";
            case 0x04036014:return "FTDI FT232H";
            case 0x04036010:return "FTDI FT2232";
            case 0x067B2303:return "Prolific PL2303";
            case 0x1A867523:return "CH340";
            case 0x1A865523:return "CH341";
            case 0x10C4EA60:return "Silicon Labs CP210x";
            default:return fallback;
        }
    }
    /** Takes ownership of the opened link and always closes it. No reads, writes or breaks. */
    public static void probe(SerialLink opened)throws IOException{
        try(SerialLink link=opened){link.configure(9600,SerialLink.Parity.NONE);}
    }
}
