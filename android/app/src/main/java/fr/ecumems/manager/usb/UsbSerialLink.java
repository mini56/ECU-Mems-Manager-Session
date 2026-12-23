package fr.ecumems.manager.usb;

import android.hardware.usb.UsbDeviceConnection;
import android.hardware.usb.UsbManager;
import com.hoho.android.usbserial.driver.UsbSerialPort;
import fr.ecumems.manager.core.SerialLink;
import java.io.IOException;

/** Android USB Host only. A compatible electrical interface is still required. */
public final class UsbSerialLink implements SerialLink {
    private final UsbSerialPort port;
    private final UsbManager manager;
    private boolean closed,opened;
    private UsbSerialLink(UsbManager manager,UsbSerialPort p){this.manager=manager;port=p;opened=true;}
    public static UsbSerialLink open(UsbManager manager,UsbSerialPort port) throws IOException{
        if(!manager.hasPermission(port.getDriver().getDevice()))throw new IOException("Autorisation USB absente");
        UsbDeviceConnection connection=manager.openDevice(port.getDriver().getDevice());
        if(connection==null)throw new IOException("Ouverture USB impossible");
        try {port.open(connection);return new UsbSerialLink(manager,port);}
        catch(IOException|RuntimeException e){connection.close();throw new IOException("Ouverture série impossible",e);}
    }
    @Override public void configure(int baud, Parity parity) throws IOException{
        port.setParameters(baud,8,UsbSerialPort.STOPBITS_1,parity==Parity.EVEN?UsbSerialPort.PARITY_EVEN:UsbSerialPort.PARITY_NONE);
        if(port.getSupportedFlowControl().contains(UsbSerialPort.FlowControl.NONE))port.setFlowControl(UsbSerialPort.FlowControl.NONE);
    }
    @Override public void setBreak(boolean active)throws IOException{port.setBreak(active);}
    @Override public void write(byte[] data,int timeout)throws IOException{port.write(data,timeout);}
    @Override public int read(byte[] data,int timeout)throws IOException{return port.read(data,timeout);}
    @Override public void suspendForRestart()throws IOException{
        if(closed||!opened)throw new IOException("Liaison USB déjà fermée");
        opened=false;port.close();
    }
    @Override public void resumeAfterRestart()throws IOException{
        if(closed||opened)throw new IOException("État USB incompatible avec la reprise");
        if(!manager.hasPermission(port.getDriver().getDevice()))throw new IOException("Autorisation USB absente");
        UsbDeviceConnection connection=manager.openDevice(port.getDriver().getDevice());
        if(connection==null)throw new IOException("Réouverture USB impossible");
        try{port.open(connection);opened=true;}
        catch(IOException|RuntimeException e){connection.close();throw new IOException("Réouverture série impossible",e);}
    }
    @Override public void close()throws IOException{
        if(closed)return;closed=true;if(opened){opened=false;port.close();}
    }
}
