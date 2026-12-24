package fr.ecumems.manager.core;

/** Injection calculation port of mappedinjection_profiles.inc and
 * mappedinjection_runtime_part4.inc. Calculated values are not electrical
 * measurements. No duration is published with zero/unknown/stale RPM.
 */
public final class RoscoInjectionCalculation {
    private RoscoInjectionCalculation(){}
    public static Boolean active(RoscoMode4Map.Map map,Integer state,Integer previous){
        if(map==null||map.state==0||state==null)return null;
        if(map.kind==RoscoMode4Map.Kind.CONDITIONAL_13)return state==0x8000;
        if(map.increment)return previous==null?null:state!=0&&!state.equals(previous);
        return state!=0;
    }
    public static final class Values {
        public final double baseMs,finalMs;public final Double transientMs;
        public final Boolean transientActive;
        Values(double baseMs,double finalMs,Double transientMs,Boolean transientActive){
            this.baseMs=baseMs;this.finalMs=finalMs;this.transientMs=transientMs;this.transientActive=transientActive;
        }
    }
    public static Values compute(RoscoMode4Map.Map map,int base,Integer source,Integer state,Integer previous,Integer rpm){
        if(map==null||base<0||base>65535||rpm==null||rpm<=0)return null;
        if(source!=null&&(source<0||source>65535))return null;
        if(map.state!=0&&(state==null||state<0||state>(map.stateWord?65535:255)))return null;
        double baseMs=base*map.baseScale;
        Boolean active=active(map,state,previous);
        boolean transientOn=Boolean.TRUE.equals(active);
        if(transientOn&&source==null)return null;
        switch(map.kind){
            case DIRECT:return new Values(baseMs,baseMs,null,null);
            case CONDITIONAL_13:
                int finalRaw=base;
                if(transientOn){
                    int adjusted=(base+source+0x8000)&0xffff;
                    finalRaw=(adjusted&0x8000)!=0?0:adjusted;
                }
                double finalMs=finalRaw*map.baseScale;
                return new Values(baseMs,finalMs,transientOn?finalMs-baseMs:0.0,active);
            case SCHEDULED_19:
                if(source==null)return null;
                long compensation=(long)source-0x8000;
                long output;
                if(map.baseScale==0.016){
                    long pre=base*8L+compensation;
                    if(pre>0x7ffb){pre=base*4L+compensation;if(pre>0x7ffb)pre=0x7ffb;}
                    output=Math.max(0,pre)*2;
                }else output=base*8L+compensation;
                output=Math.max(0,Math.min(0xffffL,output));
                return new Values(baseMs,output*0.001,null,null);
            case ADDITIVE:
                double correction=transientOn?((source*0xc001L)>>>16)*map.sourceScale:0.0;
                return new Values(baseMs,baseMs+correction,correction,active);
            case ASYNC:
                // The first cumulative counter establishes a baseline.
                // Async width is never added to synchronous pulse width.
                Double async=active==null?null:transientOn?source*map.sourceScale:0.0;
                return new Values(baseMs,baseMs,async,active);
            default:return null;
        }
    }
}
