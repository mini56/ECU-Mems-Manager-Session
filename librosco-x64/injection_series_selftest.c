#include "injection_series.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static struct {
    uint32_t calls,callbacks,pause,fail_at,stop_at,cancel_at,cancel_call;
    uint64_t clock,last_tick;
    bool kline,echo,incremental,pulse_cancel,pulse_seen;
    mems_diagnostic_result fault;
    mems_injection_profile* external;
} g;
static uint64_t fake_clock(void){return g.clock;}
static void fake_sleep(uint32_t n){CHECK(n>0&&n<=10);g.clock+=n;}
static bool fake_cancel(void* user){
    CHECK(user==&g);
    const bool stop=(g.cancel_at&&g.clock>=g.cancel_at)||(g.cancel_call&&g.calls>=g.cancel_call);
    if(!g.pulse_cancel)return stop;
    if(stop&&!g.pulse_seen){g.pulse_seen=true;return true;}
    return false;
}
static bool receive(void* user,uint32_t index,uint64_t tick,const mems_injection_acquired* sample){
    CHECK(user==&g&&index==g.callbacks&&sample&&sample->rpm_before==1000u&&sample->base_raw==index);
    CHECK(tick==g.clock&&(!index||tick==g.last_tick+17u+g.pause));
    CHECK(sample->calculated.state_known==(g.incremental&&index>0));
    g.last_tick=tick;++g.callbacks;
    if(g.external)g.external->base_address=0;
    return g.callbacks!=g.stop_at;
}
mems_diagnostic_result mems_manager_injection_acquire_sample(mems_info* info,bool kline,bool echo,
    const mems_injection_profile* p,bool have_previous,uint8_t previous,mems_injection_acquired* sample,
    mems_diagnostic_cancel_fn cancel,void* user){
    CHECK(info&&p&&sample&&kline==g.kline&&echo==g.echo&&cancel==fake_cancel&&user==&g);
    CHECK(p->base_address==0x200u&&p->incremental==g.incremental);
    CHECK(have_previous==(g.incremental&&g.calls!=0));
    CHECK(previous==(have_previous?(uint8_t)(g.calls-1u):0u));
    const uint32_t i=g.calls++;
    g.clock+=17u;
    if(g.fail_at==g.calls)return g.fault;
    memset(sample,0,sizeof(*sample));sample->rpm_before=1000u;sample->base_raw=(uint16_t)i;
    sample->state_received=g.incremental;sample->state_raw=(uint8_t)i;sample->calculated.state_known=have_previous;
    return MEMS_DIAG_OK;
}
mems_diagnostic_result mems_manager_injection_acquire_sample_ex(mems_info* info,bool kline,bool echo,
    const mems_injection_profile* p,bool have_previous,uint8_t previous,mems_injection_acquired* sample,bool* rpm_present,
    mems_diagnostic_cancel_fn cancel,void* user){
    mems_diagnostic_result r=mems_manager_injection_acquire_sample(info,kline,echo,p,have_previous,previous,sample,cancel,user);
    if(r==MEMS_DIAG_OK)*rpm_present=false;
    return r;
}
mems_diagnostic_result mems_manager_injection_acquire_evidence(mems_info* info,bool kline,bool echo,
    const mems_injection_profile* p,bool have_previous,uint8_t previous,mems_injection_evidence* ev,
    mems_diagnostic_cancel_fn cancel,void* user){
    memset(ev,0,sizeof(*ev));
    mems_diagnostic_result r=mems_manager_injection_acquire_sample(info,kline,echo,p,have_previous,previous,&ev->sample,cancel,user);
    ev->present=r==MEMS_DIAG_OK?(MEMS_INJ_EVIDENCE_RPM|MEMS_INJ_EVIDENCE_BASE|MEMS_INJ_EVIDENCE_CALCULATED):MEMS_INJ_EVIDENCE_RPM;
    if(r!=MEMS_DIAG_OK)ev->sample.rpm_before=1000;
    return r;
}
static bool receive_evidence(void* user,uint32_t index,uint64_t tick,const mems_injection_evidence* ev,mems_diagnostic_result status){
    if(status==MEMS_DIAG_OK)return receive(user,index,tick,&ev->sample);
    CHECK(user==&g&&index==g.callbacks&&ev->present==MEMS_INJ_EVIDENCE_RPM&&ev->sample.rpm_before==1000);
    CHECK(status==g.fault);++g.callbacks;return true;
}
static bool receive_ex(void* user,uint32_t index,uint64_t tick,const mems_injection_acquired* sample,bool rpm_present){
    CHECK(!rpm_present);
    return receive(user,index,tick,sample);
}
#define GetTickCount64 fake_clock
#define Sleep fake_sleep
#include "injection_series.c"
static void reset(bool incremental){memset(&g,0,sizeof(g));g.incremental=incremental;g.fault=MEMS_DIAG_IO_FAILED;}
int main(void){
    mems_info info={0};mems_injection_profile p={0};uint32_t n;
    for(unsigned transport=0;transport<3;++transport)for(unsigned incremental=0;incremental<2;++incremental)
    for(unsigned pause=0;pause<=1000;pause+=100){
        reset(incremental!=0);g.kline=transport!=0;g.echo=transport==2;g.pause=pause;p.base_address=0x200;p.incremental=(uint8_t)incremental;
        g.external=&p;n=999;
        CHECK(mems_manager_injection_acquire_series(&info,g.kline,g.echo,&p,260,pause,receive,fake_cancel,&g,&n)==MEMS_DIAG_OK);
        CHECK(n==260&&g.callbacks==n&&g.calls==n&&g.clock==260u*17u+259u*pause);
    }
    for(unsigned fail=1;fail<=10;++fail)for(unsigned status=1;status<=8;++status){
        reset(true);p.base_address=0x200;p.incremental=1;g.fail_at=fail;g.fault=(mems_diagnostic_result)status;
        CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,10,0,receive,fake_cancel,&g,&n)==g.fault);
        CHECK(n==fail-1&&g.callbacks==n&&g.calls==fail);
    }
    for(unsigned stop=1;stop<=10;++stop){
        reset(true);g.stop_at=stop;CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,10,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED);CHECK(n==stop&&g.calls==stop);
        reset(true);g.cancel_call=stop;CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,10,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED);CHECK(n==stop&&g.callbacks==stop&&g.calls==stop);
    }
    for(unsigned t=18;t<=117;++t){
        reset(true);g.pause=100;g.cancel_at=t;CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,10,100,receive,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED);CHECK(n==1&&g.calls==1&&g.clock>=t&&g.clock<=t+9);
    }
    reset(false);p.incremental=0;CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,MEMS_INJECTION_MAX_SERIES,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_OK);CHECK(n==MEMS_INJECTION_MAX_SERIES);
    reset(false);n=42;CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,0,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_INVALID);
    CHECK(mems_manager_injection_acquire_series(&info,false,true,&p,1,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_INVALID);
    CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,1,0,NULL,fake_cancel,&g,&n)==MEMS_DIAG_INVALID);
    CHECK(n==42&&!g.calls&&!g.callbacks);
    reset(false);CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,4097,0,receive,fake_cancel,&g,&n)==MEMS_DIAG_OK&&n==4097);
    reset(false);g.pause=1001;
    CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,2,1001,receive,fake_cancel,&g,&n)==MEMS_DIAG_OK&&n==2);
    reset(false);g.cancel_at=30;
    CHECK(mems_manager_injection_acquire_series(&info,false,false,&p,2,UINT32_MAX,receive,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED&&n==1);
    reset(false);p.incremental=0;g.pause=1001;
    CHECK(mems_manager_injection_acquire_series_ex(&info,false,false,&p,2,1001,receive_ex,fake_cancel,&g,&n)==MEMS_DIAG_OK&&n==2);
    reset(false);CHECK(mems_manager_injection_acquire_series_ex(&info,false,false,&p,4097,0,receive_ex,fake_cancel,&g,&n)==MEMS_DIAG_OK&&n==4097);
    reset(false);g.cancel_call=1;
    CHECK(mems_manager_injection_acquire_series_ex(&info,false,false,&p,2,0,receive_ex,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED&&n==1);
    reset(false);g.fail_at=3;g.fault=MEMS_DIAG_RESTORE_FAILED;
    CHECK(mems_manager_injection_acquire_series_evidence(&info,false,false,&p,10,0,receive_evidence,fake_cancel,&g,&n)==MEMS_DIAG_RESTORE_FAILED);
    CHECK(n==3&&g.callbacks==3&&g.calls==3);
    reset(false);g.cancel_call=1;
    CHECK(mems_manager_injection_acquire_series_evidence(&info,false,false,&p,10,0,receive_evidence,fake_cancel,&g,&n)==MEMS_DIAG_CANCELLED&&n==1);
    /* A cancellation pulse after a successful acquisition must be
     * remembered even when the callback subsequently returns true. */
    for(unsigned transport=0;transport<3u;++transport)
    for(unsigned api=0;api<3u;++api)
    for(unsigned stop=1;stop<=3u;++stop){
        reset(true);g.kline=transport!=0;g.echo=transport==2;
        g.pulse_cancel=true;g.cancel_call=stop;
        p.base_address=0x200;p.incremental=1;n=999;
        const mems_diagnostic_result r=api==0?
            mems_manager_injection_acquire_series(&info,g.kline,g.echo,&p,5,0,receive,fake_cancel,&g,&n):
            api==1?mems_manager_injection_acquire_series_ex(&info,g.kline,g.echo,&p,5,0,receive_ex,fake_cancel,&g,&n):
            mems_manager_injection_acquire_series_evidence(&info,g.kline,g.echo,&p,5,0,receive_evidence,fake_cancel,&g,&n);
        CHECK(r==MEMS_DIAG_CANCELLED&&g.pulse_seen&&n==stop&&g.callbacks==stop&&g.calls==stop);
    }
    printf("INJECTION_SERIES %u/%u\n",checks-failures,checks);return failures?1:0;
}
