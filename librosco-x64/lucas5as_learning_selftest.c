#include "lucas5as_internal.h"
#include <stdio.h>
#include <string.h>
static unsigned checks,failures,writes;
static bool fail_write,short_write;
static uint8_t last_byte;
#define CHECK(x) do{++checks;if(!(x)){++failures;if(failures<15)fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static BOOL fake_write(HANDLE h,const void* bytes,DWORD n,DWORD* sent,void* ov){
    (void)ov;CHECK(h==(HANDLE)(uintptr_t)1&&bytes&&n==1u);++writes;
    last_byte=*(const uint8_t*)bytes;*sent=short_write?0u:1u;return !fail_write;
}
#define WriteFile fake_write
static unsigned direct_count;
static uint8_t direct_last;
static void capture_direct(int direction,const uint8_t* bytes,size_t length)
{
    CHECK(direction==1&&bytes&&length==1);
    ++direct_count;direct_last=bytes[0];
}
#define MEMS_NATIVE_TRACE_FALLBACK capture_direct
#include "lucas5as_learning.c"
#undef WriteFile
int main(void){
    mems_manager_lucas5as_session s;
    for(unsigned phase=0;phase<=2;++phase)for(unsigned connected=0;connected<2;++connected)
    for(unsigned busy=0;busy<2;++busy)for(unsigned port=0;port<3;++port)
    for(unsigned fault=0;fault<4;++fault)for(unsigned stop=0;stop<2;++stop){
        memset(&s,0,sizeof(s));s.connected=connected!=0;s.busy=busy!=0;s.learning_phase=(uint8_t)phase;
        s.serial=port==0?NULL:port==1?INVALID_HANDLE_VALUE:(HANDLE)(uintptr_t)1;
        fail_write=(fault&1u)!=0;short_write=(fault&2u)!=0;writes=0;last_byte=0;
        direct_count=0;direct_last=0;
        const bool allowed=port==2&&!busy&&(stop?phase!=0:connected&&phase==0);
        const bool ok=stop?mems_manager_lucas5as_stop_fob_learning(&s):mems_manager_lucas5as_start_fob_learning(&s);
        CHECK(ok==(allowed&&fault==0));CHECK(writes==(allowed?1u:0u));
        CHECK(last_byte==(allowed?(stop?0x6Fu:0x5Fu):0u));
        CHECK(direct_count==(allowed&&!short_write?1u:0u));
        CHECK(direct_last==(allowed&&!short_write?last_byte:0u));
        CHECK(s.learning_phase==(allowed?(fault?2u:stop?0u:1u):phase));
        uint8_t state=255;CHECK(mems_manager_lucas5as_get_learning_state(&s,&state)&&state==s.learning_phase);
        CHECK(s.connected==(connected!=0)&&s.busy==(busy!=0));
    }
    memset(&s,0,sizeof(s));s.serial=(HANDLE)(uintptr_t)1;s.connected=true;writes=0;
    fail_write=true;short_write=false;
    CHECK(!mems_manager_lucas5as_start_fob_learning(&s)&&s.learning_phase==2&&writes==1);
    CHECK(!mems_manager_lucas5as_start_fob_learning(&s)&&writes==1);
    CHECK(!mems_manager_lucas5as_stop_fob_learning(&s)&&s.learning_phase==2&&writes==2);
    fail_write=false;CHECK(mems_manager_lucas5as_stop_fob_learning(&s)&&s.learning_phase==0&&writes==3);
    CHECK(!mems_manager_lucas5as_start_fob_learning(NULL));CHECK(!mems_manager_lucas5as_stop_fob_learning(NULL));
    uint8_t phase=99;CHECK(!mems_manager_lucas5as_get_learning_state(NULL,&phase)&&phase==99);
    CHECK(!mems_manager_lucas5as_get_learning_state(&s,NULL));
    printf("LUCAS5AS_LEARNING %u/%u\n",checks-failures,checks);return failures?1:0;
}
