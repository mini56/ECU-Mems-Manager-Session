package fr.ecumems.manager.core;

import java.util.Locale;

public final class Hex {
    private Hex() {}
    public static int u(byte b) { return b & 255; }
    public static byte[] bytes(int... values) {
        byte[] out = new byte[values.length];
        for (int i = 0; i < values.length; i++) out[i] = (byte) values[i];
        return out;
    }
    public static String of(byte[] bytes) {
        if (bytes == null) return "";
        StringBuilder out = new StringBuilder();
        for (byte b : bytes) {
            if (out.length() != 0) out.append(' ');
            out.append(String.format(Locale.ROOT, "%02X", u(b)));
        }
        return out.toString();
    }
}
