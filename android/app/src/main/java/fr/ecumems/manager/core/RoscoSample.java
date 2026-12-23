package fr.ecumems.manager.core;

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/** Partial 80/7D decode; missing/invalid fields are absent, never replaced by zero. */
public final class RoscoSample {
    private final Map<String, Double> values = new LinkedHashMap<>();
    private final Map<Integer, Integer> dtcBytes = new LinkedHashMap<>();
    public final String frame80, frame7d;
    public final long receivedAtMs;

    public RoscoSample(byte[] a, byte[] b, boolean mems19, long receivedAtMs) {
        check(a); check(b);
        this.frame80 = Hex.of(a);
        this.frame7d = Hex.of(b);
        this.receivedAtMs = receivedAtMs;
        word("rpm", a, 1, 1);
        temp("coolant_c", a, 3);
        temp("intake_c", a, 5);
        single("map_kpa", a, 7, 1);
        single("battery_v", a, 8, 0.1);
        single("idle_steps", a, 18, 1);
        word("coil_us", a, 23, 2);
        // Keep ambiguous fields as raw values unless a generation-specific
        // conversion is established. 1.9 uses the ordinary 0.5 deg factor.
        if (mems19) single("throttle_deg", b, 2, 0.5);
        single("throttle_raw", b, 2, 1);
        single("lambda_mv", b, 6, 5);
        single("coolant_raw", a, 3, 1);
        single("intake_raw", a, 5, 1);
        single("ambient_raw", a, 4, 1);
        single("fuel_temp_raw", a, 6, 1);
        single("throttle_pot_raw", a, 9, 1);
        single("idle_switch_raw", a, 10, 1);
        single("loop_status_raw", b, 10, 1);
        single("injection_correction_raw", b, 11, 1);
        single("lambda_correction_raw", b, 12, 1);
        fault(0, a, 13); fault(1, a, 14); fault(2, b, 5);
        fault(3, b, 14); fault(4, b, 17); fault(5, b, 22);
    }
    private static void check(byte[] f) {
        if (f != null && (f.length == 0 || f.length > 255 || Hex.u(f[0]) != f.length))
            throw new IllegalArgumentException("Invalid ROSCO length");
    }
    private static boolean has(byte[] f, int i) { return f != null && i < f.length; }
    private void temp(String k, byte[] f, int i) {
        if (has(f, i)) { int raw = Hex.u(f[i]); if (raw > 0 && raw < 250) values.put(k, (double)(raw - 55)); }
    }
    private void single(String k, byte[] f, int i, double scale) { if (has(f,i)) values.put(k, Hex.u(f[i])*scale); }
    private void word(String k, byte[] f, int i, double scale) { if(has(f,i+1)) values.put(k, ((Hex.u(f[i])<<8)|Hex.u(f[i+1]))*scale); }
    private void fault(int group, byte[] f, int i) { if(has(f,i)) dtcBytes.put(group, Hex.u(f[i])); }
    public Map<String, Double> values() { return Collections.unmodifiableMap(values); }
    public Map<Integer, Integer> dtcBytes() { return Collections.unmodifiableMap(dtcBytes); }
}
