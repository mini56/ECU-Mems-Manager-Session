package fr.ecumems.manager.core;

import java.io.IOException;
import java.io.ByteArrayOutputStream;
import java.net.SocketTimeoutException;
import java.util.Arrays;
import java.util.function.BooleanSupplier;
import java.util.function.Consumer;

/** Bounded, cancellable byte stream; retain surplus bytes across USB reads. */
public final class Wire {
    private final SerialLink link;
    private final BooleanSupplier cancelled;
    private final Consumer<String> trace;
    private final byte[] buffer = new byte[256];
    private int start, end;
    private boolean cleanup;
    public Wire(SerialLink link, BooleanSupplier cancelled, Consumer<String> trace) {
        this.link = link; this.cancelled = cancelled; this.trace = trace;
    }
    public static long now() { return System.nanoTime()/1_000_000L; }
    public void check() throws IOException {
        if((!cleanup&&cancelled.getAsBoolean()) || Thread.currentThread().isInterrupted()) throw new IOException("Connexion interrompue");
    }
    // Only the owning session calls this for its bounded release exchange.
    // User cancellation must not prevent an attempt to de-energize an output.
    interface Cleanup<T>{T run()throws IOException;}
    <T>T withCleanup(Cleanup<T> action)throws IOException{
        boolean prior=cleanup;cleanup=true;
        try{return action.run();}finally{cleanup=prior;}
    }
    public void waitUntil(long deadline) throws IOException {
        while(true) {
            check();
            long remaining=deadline-now();
            if(remaining<=0)return;
            try { Thread.sleep(Math.min(remaining, 20)); }
            catch(InterruptedException e){Thread.currentThread().interrupt();throw new IOException("Connexion interrompue",e);}
        }
    }
    public void pause(int ms) throws IOException { waitUntil(now()+ms); }
    public void send(byte[] data) throws IOException {
        check(); link.write(data,400); trace.accept("TX "+Hex.of(data));
    }
    void sendWithin(byte[] data,long deadline)throws IOException{
        check();long left=deadline-now();
        if(left<=0)throw new SocketTimeoutException("Fenêtre de sécurité expirée");
        link.write(data,(int)Math.min(400,left));trace.accept("TX "+Hex.of(data));
    }
    public int next(long deadline) throws IOException {
        check();
        if(now()>=deadline)throw new SocketTimeoutException("Délai de réponse ECU dépassé");
        while(start==end) {
            check();
            long remaining=deadline-now();
            if(remaining<=0)throw new SocketTimeoutException("Délai de réponse ECU dépassé");
            int n=link.read(buffer,(int)Math.min(remaining,60));
            if(n<0||n>buffer.length)throw new IOException("Lecture série invalide");
            start=0;end=n;
            if(n>0)trace.accept("RX "+Hex.of(Arrays.copyOf(buffer,n)));
        }
        return Hex.u(buffer[start++]);
    }
    /** Capture an optional unframed reply, bounded by silence and total time.
     * Silence is a normal result; only transport/cancellation errors throw.
     */
    public static final class Burst {
        public final byte[] bytes;
        public final boolean quiet,overflow;
        Burst(byte[] bytes,boolean quiet,boolean overflow){this.bytes=bytes;this.quiet=quiet;this.overflow=overflow;}
    }
    public Burst capture(int quietMs,int hardMs,int maxBytes)throws IOException{
        if(quietMs<=0||hardMs<quietMs||maxBytes<=0)throw new IllegalArgumentException("Invalid capture window");
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        long hard=now()+hardMs,idle=now()+quietMs;
        boolean overflow=false;
        while(true){
            try{
                int value=next(Math.min(hard,idle));
                if(out.size()<maxBytes)out.write(value);else overflow=true;
                idle=now()+quietMs;
            }catch(SocketTimeoutException e){
                return new Burst(out.toByteArray(),now()>=idle,overflow);
            }
        }
    }
    /** Discard old bytes only at an explicitly new request boundary. */
    public void discardInput() throws IOException {
        check();start=end=0;
        long deadline=now()+60;
        while(now()<deadline){
            int n=link.read(buffer,(int)Math.min(20,Math.max(1,deadline-now())));
            if(n<0||n>buffer.length)throw new IOException("Lecture série invalide");
            if(n==0)break;
            trace.accept("RX ANCIEN "+Hex.of(Arrays.copyOf(buffer,n)));
        }
        start=end=0;
    }
    /** Used by a rapid exact-length response before sending another word request. */
    boolean bufferedInput(){return start!=end;}
    public byte[] exact(int count,int timeout) throws IOException {
        if(count<0||count>4096)throw new IllegalArgumentException("Invalid length");
        byte[] out=new byte[count];long deadline=now()+timeout;
        for(int i=0;i<count;i++)out[i]=(byte)next(deadline);
        return out;
    }
    public void expect(int expected,long deadline,String label) throws IOException {
        int received=next(deadline);
        if(received!=expected)throw new IOException(label+" : reçu "+Hex.of(Hex.bytes(received))+", attendu "+Hex.of(Hex.bytes(expected)));
    }
}
