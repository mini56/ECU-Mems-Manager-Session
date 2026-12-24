package fr.ecumems.manager.core;

/** Exact addresses and calculation metadata from the desktop mappedinjection_profiles*.inc
 * and injection_mode4_rpm_profile.h, Android branch PC baseline. No firmware
 * filter on diagnostic connection, no inference from a prefix; RAM read only.
 */
public final class RoscoMode4Map {
    private RoscoMode4Map(){}
    public enum Kind { DIRECT, CONDITIONAL_13, ADDITIVE, ASYNC, SCHEDULED_19 }
    public static final class Map {
        public final int base,source,state,rpm;public final boolean stateWord,increment;
        public final Kind kind;public final double baseScale,sourceScale;
        Map(int base,int source,int state,int rpm,Kind kind,boolean increment,double baseScale,double sourceScale){
            this.base=base;this.source=source;this.state=state;this.rpm=rpm;this.kind=kind;
            this.stateWord=kind==Kind.CONDITIONAL_13;this.increment=increment;this.baseScale=baseScale;this.sourceScale=sourceScale;
        }
    }
    public static Map find(boolean mems19,String firmware){
        if(firmware==null)return null;
        switch(firmware){
            case "AANMP000":
            case "AANMP001":
            case "ABNMF030":
            case "ABNMP000":
            case "ABNMP002":
            case "TAP7P004":
            case "TAP8P003":
            case "TAP8P005":
            case "TBP7P000":
                return !mems19?new Map(0x03C8,0x0270,0x00EB,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "AANMP002":
            case "ABNMP003":
                return !mems19?new Map(0x03C8,0x026E,0x0280,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "ABEMR002":
                return !mems19?new Map(0x00C8,0x0000,0x0000,0x0000,Kind.DIRECT,false,0.001,0):null;
            case "ABNMF032":
            case "ABNMP005":
            case "ABNMP006":
            case "EKDMF009":
                return !mems19?new Map(0x03C8,0x0270,0x0283,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "ACNMF024":
            case "KCE8F007":
            case "KCE8F008":
            case "KCE8F009":
            case "KCE8P004":
                return !mems19?new Map(0x03C8,0x026E,0x0282,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "ACNMF026":
            case "ACNMP004":
            case "ACNMP005":
                return !mems19?new Map(0x03C8,0x0270,0x0285,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "ACNMP001":
                return !mems19?new Map(0x03C8,0x0270,0x00EC,0x005E,Kind.ASYNC,true,0.001333,0.001):null;
            case "ACNMP003":
                return !mems19?new Map(0x03C8,0x0270,0x0285,0x005C,Kind.ASYNC,true,0.001333,0.001):null;
            case "EKDMF000":
                return !mems19?new Map(0x0308,0x0266,0x00EE,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "EKDMF002":
            case "EKDMF003":
                return !mems19?new Map(0x1208,0x0266,0x00EE,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "EKDMF004":
            case "KBP8P000":
            case "TAP8P000":
                return !mems19?new Map(0x03CA,0x026C,0x00EF,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "EKDMF005":
            case "EKDMF006":
            case "KAE6P000":
                return !mems19?new Map(0x03C8,0x026A,0x00EB,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "EKDMF007":
            case "KBACF000":
            case "KBACP000":
            case "KBACP001":
            case "KBP8P005":
                return !mems19?new Map(0x03CC,0x026E,0x027E,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "EKDMF008":
                return !mems19?new Map(0x0140,0x0262,0x0287,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBACF001":
                return !mems19?new Map(0x03CC,0x026E,0x0280,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBE6R003":
                return !mems19?new Map(0x00C6,0xC100,0x0078,0x0000,Kind.CONDITIONAL_13,false,0.001,0.001):null;
            case "KBHBG009":
            case "KBHBV002":
            case "KJH6V004":
                return mems19?new Map(0x004E,0x014A,0x0000,0x0046,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "KBHBG010":
            case "KLH3G020":
                return mems19?new Map(0x004E,0x014C,0x0000,0x0046,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "KBHBV001":
            case "KBHHV002":
            case "KFACG002":
            case "KFACV000":
            case "KFACV001":
            case "KFHBG008":
            case "KFHBG010":
            case "KFHBV001":
            case "KFHBV002":
            case "KFHBV003":
            case "KFHBV004":
            case "KFHBV010":
            case "KFHHV002":
            case "KFHHV003":
            case "KIH6G011":
            case "KIH6V003":
            case "KIH6V004":
            case "KIHBG000":
            case "KIHBV000":
            case "KJH6G009":
            case "KJH6G012":
            case "KJH6V000":
            case "KJH6V001":
            case "KJH6V002":
            case "KJH6V003":
            case "KJH6V005":
            case "KLHBG001":
            case "KLHBV000":
            case "KLHBV001":
            case "KLHBV002":
            case "KRHBG016":
            case "KRHBG018":
            case "KRHBV000":
            case "KRHBV001":
            case "KRHBV002":
            case "KRHBV003":
            case "KRHBV004":
            case "KRHBV005":
            case "KTH6G012":
            case "KTH6V000":
            case "KTH6V001":
            case "KTH6V002":
            case "KTH6V003":
            case "KTH6V004":
            case "KTH6V005":
            case "KTHBG013":
            case "KTHBV000":
            case "KTHBV001":
            case "KTHBV002":
            case "KTHBV003":
            case "KTHBV004":
            case "KTHBV005":
            case "KTHHG000":
            case "KTHHV000":
            case "KUHHG000":
                return mems19?new Map(0x004E,0x014A,0x0000,0x0000,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "KBHHG008":
            case "KFACG001":
            case "KFHBG007":
            case "KFHBG009":
            case "KIH6G010":
            case "KIH6G012":
            case "KJH6G008":
            case "KJH6G011":
            case "KLH3G015":
            case "KLH3G017":
            case "KLH3G018":
            case "KLH3G019":
            case "KLH3V004":
            case "KLH3V005":
            case "KLH3V006":
            case "KLHBG000":
            case "KLHBG002":
            case "KLHCG000":
            case "KLHCG001":
            case "KLHCG002":
            case "KLHCV000":
            case "KLHCV001":
            case "KRHBG015":
            case "KRHBG017":
            case "KTH6G008":
            case "KTH6G011":
            case "KTHBG010":
            case "KTHBG012":
            case "KTHBG014":
            case "KTHBG015":
            case "KUH3G000":
            case "KUH3G001":
            case "KUH3G002":
            case "KUH3G003":
            case "KUHHG001":
            case "TAH7G018":
            case "TAH7V001":
            case "TAH7V002":
            case "TAH7V003":
            case "TAH7V004":
            case "TAH8V000":
            case "TAH8V001":
            case "TAHHG013":
            case "TAHHG019":
            case "TAHHV003":
            case "TAHHV004":
            case "TAHHV005":
            case "TAHHV006":
            case "TBH7G016":
            case "TBH7G017":
            case "TBH7G019":
            case "TBH7V002":
            case "TBH7V003":
            case "TBH7V004":
            case "TBH7V005":
            case "TBH7V006":
            case "TBH7V007":
            case "TFH7G025":
            case "TFH7G026":
            case "TFH7G027":
            case "TFH7G028":
            case "TFH7G029":
            case "TFH7G031":
            case "TFH7V004":
            case "TFH7V005":
            case "TFH7V006":
            case "TFH7V007":
            case "TFHSG011":
            case "TFHSG012":
            case "TFHSG013":
            case "TFHSG014":
            case "TFHSV000":
            case "TFHSV001":
            case "TFHSV002":
            case "TFHSV003":
            case "TFHSV004":
            case "TFHSV005":
            case "TFHSV006":
                return mems19?new Map(0x004E,0x014C,0x0000,0x0000,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "KBM6P005":
            case "KBM6P006":
            case "KBP8P007":
            case "KBP8P009":
            case "KBP8P011":
            case "KBP8P012":
                return !mems19?new Map(0x03CC,0x0262,0x0268,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBP8F053":
            case "KBP8P008":
            case "KBP8P010":
            case "KBP8P014":
            case "KBP8P015":
                return !mems19?new Map(0x03CC,0x0262,0x0269,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBP8F062":
            case "KBP8F064":
            case "KBP8P016":
                return !mems19?new Map(0x03CC,0x0266,0x026C,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBP8F063":
            case "KBP8F065":
            case "KBP8P017":
                return !mems19?new Map(0x03CC,0x026E,0x0281,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBP8F066":
                return !mems19?new Map(0x03CC,0x026E,0x0281,0x005C,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KBP8P001":
            case "TAEDP000":
            case "TAP7P000":
            case "TAP8P001":
            case "TBP7P003":
                return !mems19?new Map(0x03C8,0x026E,0x00EA,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "KBP8P002":
                return !mems19?new Map(0x03C8,0x026C,0x00EF,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "KBP8P003":
            case "KBP8P004":
            case "KCD8P000":
            case "KCE6P000":
            case "KCE6P001":
            case "KCE6P002":
            case "KDE6P001":
            case "KDE6P002":
            case "TAP7P003":
                return !mems19?new Map(0x03C8,0x026E,0x00EB,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "KBP8P013":
            case "TAEDP001":
            case "TAPDF008":
            case "TAPDP000":
            case "TAPDP001":
            case "TAPDP002":
                return !mems19?new Map(0x03CC,0x026E,0x027F,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KCE6F014":
            case "KCE6F018":
            case "KCE6P004":
            case "KGM6F001":
            case "KGM6P002":
            case "TBP7F016":
            case "TBP7P005":
            case "TBP7P006":
                return !mems19?new Map(0x03C8,0x026E,0x0281,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KCE6P003":
            case "KCE8P000":
            case "KDE6P004":
            case "TAP8F019":
            case "TAP8F022":
            case "TAP8F023":
            case "TAP8F027":
                return !mems19?new Map(0x03C8,0x026E,0x027E,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KCE8F000":
            case "KCE8F005":
            case "KCE8F006":
            case "KCE8P001":
            case "KCE8P003":
            case "TAP7F017":
            case "TAP7P005":
            case "TAP7P006":
            case "TAP8P006":
            case "TAP8P007":
                return !mems19?new Map(0x03C8,0x026E,0x027F,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KDE6F015":
                return !mems19?new Map(0x03D8,0x0272,0x0284,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KDE6F022":
                return !mems19?new Map(0x03D8,0x0274,0x0289,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KDE6P005":
                return !mems19?new Map(0x03C8,0x026E,0x0283,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KGE6F021":
            case "KGM6P000":
            case "KGM6P001":
            case "TBP7P004":
                return !mems19?new Map(0x03C8,0x0270,0x00EC,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "KGM6F004":
            case "KGM6P003":
                return !mems19?new Map(0x03C8,0x0272,0x0286,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KGM6F007":
            case "KGM6F008":
            case "KGM6P004":
            case "KGM6P005":
                return !mems19?new Map(0x03C8,0x0272,0x0287,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "KLH4G017":
            case "KLH4G020":
            case "KLH4V006":
            case "KLH4V007":
            case "KLH4V008":
            case "KLH4V009":
            case "KLQ4G000":
            case "KLQ4G002":
            case "KLQ4G004":
            case "KLQ4G007":
            case "KLQ4V002":
            case "KLQ4V003":
            case "KLQ4V004":
            case "KLQ4V005":
                return mems19?new Map(0x004E,0x014A,0x0000,0x0000,Kind.SCHEDULED_19,false,0.016,0.001):null;
            case "KLH4G018":
                return mems19?new Map(0x004E,0x014C,0x0000,0x0046,Kind.SCHEDULED_19,false,0.016,0.001):null;
            case "KLH4G019":
            case "KLQ4G001":
            case "KLQ4G003":
            case "KLQ4G005":
            case "KLQ4G006":
                return mems19?new Map(0x004E,0x014C,0x0000,0x0000,Kind.SCHEDULED_19,false,0.016,0.001):null;
            case "KLH4V010":
            case "KLQ4V006":
                return mems19?new Map(0x004E,0x014A,0x0000,0x0046,Kind.SCHEDULED_19,false,0.016,0.001):null;
            case "MGE7R002":
                return !mems19?new Map(0x00C6,0xC0E2,0x0078,0x0000,Kind.CONDITIONAL_13,false,0.001,0.001):null;
            case "OCLIP000":
                return !mems19?new Map(0x03C8,0x0262,0x0265,0x0000,Kind.ADDITIVE,false,0.002,0.002):null;
            case "TAH7V000":
            case "TBH7V000":
            case "TFH7V000":
                return mems19?new Map(0x004E,0x0148,0x0000,0x0000,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "TAP8P002":
                return !mems19?new Map(0x03C8,0x0268,0x00EB,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "TAPDF010":
            case "TAPDF011":
            case "TAPDF012":
            case "TAPDF013":
            case "TAPDP003":
                return !mems19?new Map(0x03CC,0x0270,0x0283,0x0000,Kind.ASYNC,true,0.001333,0.001):null;
            case "TBP7F015":
                return mems19?new Map(0x0056,0x0040,0x0000,0x0000,Kind.SCHEDULED_19,false,0.008,0.001):null;
            case "TCF7X005":
            case "TCF8X005":
            case "TFF8X000":
            case "TFFSX000":
                return !mems19?new Map(0x0630,0x0000,0x0000,0x0000,Kind.DIRECT,false,0.001,0):null;
            default:return null;
        }
    }
}
