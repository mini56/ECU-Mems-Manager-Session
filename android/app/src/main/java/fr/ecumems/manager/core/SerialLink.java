package fr.ecumems.manager.core;

import java.io.Closeable;
import java.io.IOException;

/** Exclusive owner of an ECU serial link; implementations run off the UI thread. */
public interface SerialLink extends Closeable {
    enum Parity { NONE, EVEN }
    void configure(int baud, Parity parity) throws IOException;
    void setBreak(boolean active) throws IOException;
    void write(byte[] data, int timeoutMs) throws IOException;
    int read(byte[] buffer, int timeoutMs) throws IOException;
    /** Explicit local transport restart; unsupported links fail without sending ECU commands. */
    default void suspendForRestart()throws IOException{throw new IOException("Redémarrage de liaison non disponible");}
    default void resumeAfterRestart()throws IOException{throw new IOException("Redémarrage de liaison non disponible");}
    @Override void close() throws IOException;
}
