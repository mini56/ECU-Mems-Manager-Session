package fr.ecumems.manager.core;

/** Three non-motor output tests, documented by the PC diagnostic implementation. */
public enum Lucas5AsOutput {
    HORN(8,"Avertisseur sonore"),LED(9,"LED antidémarrage"),HAZARDS(13,"Feux de détresse");
    private final int code;
    private final String label;
    Lucas5AsOutput(int code,String label){this.code=code;this.label=label;}
    byte[] start(){return Hex.bytes(0x30|code);}
    byte[] stop(){return Hex.bytes(0x20|code);}
    @Override public String toString(){return label;}
}
