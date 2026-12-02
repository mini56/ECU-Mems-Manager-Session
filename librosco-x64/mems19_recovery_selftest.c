#include "mems19_recovery_internal.h"
#include <stdio.h>
static ULONGLONG tick=10000;
static ULONGLONG fake_tick(void){return tick;}
#define GetTickCount64 fake_tick
#include "mems19_recovery.c"
#undef GetTickCount64
static unsigned failures,checks;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
int main(void)
{
    mems_info a={0},b={0};
    mems_internal_recovery_open(&a,"COM6");
    CHECK(mems_internal_mems19_quiet_ms(&a)==2000);
    mems_internal_mems19_begin(&a);
    mems_internal_recovery_closed(&a);
    mems_internal_recovery_open(&b,"\\\\.\\com6");
    CHECK(mems_internal_mems19_quiet_ms(&b)==5200);
    tick+=451;CHECK(mems_internal_mems19_quiet_ms(&b)==4749);
    tick+=2666;CHECK(mems_internal_mems19_quiet_ms(&b)==2083);
    tick+=83;CHECK(mems_internal_mems19_quiet_ms(&b)==2000);
    mems_internal_recovery_open(&a,"COM7");
    CHECK(mems_internal_mems19_quiet_ms(&a)==2000);
    mems_internal_recovery_closed(&a);
    mems_internal_recovery_closed(&b);
    tick+=2000;mems_internal_recovery_open(&a,"COM6");
    CHECK(mems_internal_mems19_quiet_ms(&a)==2000);
    mems_internal_mems19_begin(&a);mems_internal_recovery_closed(&a);
    mems_internal_recovery_open(&b,"COM6");
    CHECK(mems_internal_mems19_quiet_ms(&b)==5200);
    mems_internal_recovery_closed(&b);
    tick+=5200;mems_internal_recovery_open(&a,"COM6");
    CHECK(mems_internal_mems19_quiet_ms(&a)==2000);
    mems_internal_recovery_closed(&a);
    CHECK(ports==NULL);
    /* All supported numeric aliases identify the same recovery history.
     * Invalid/non-COM names never alias a valid port. */
    CHECK(equal_port("COM6","com0006")&&equal_port("COM65535","com065535"));
    CHECK(!equal_port("COM6","COM60")&&!equal_port("COM6","COM6x")&&
          !equal_port("COM6","COM0")&&!equal_port("COM6","COM65536"));
    CHECK(!equal_port("","C")&&!equal_port("CO","COM")&&equal_port("device","DEVICE"));
    mems_internal_recovery_open(&a,"COM0006");
    mems_internal_mems19_begin(&a);mems_internal_recovery_closed(&a);
    mems_internal_recovery_open(&b,"\\\\.\\com6");
    CHECK(mems_internal_mems19_quiet_ms(&b)==5200);
    mems_internal_recovery_closed(&b);
    tick+=5200;mems_internal_recovery_open(&a,"COM6");
    CHECK(mems_internal_mems19_quiet_ms(&a)==2000);
    mems_internal_recovery_closed(&a);CHECK(ports==NULL);
    printf("MEMS19_RECOVERY %u/%u\n",checks-failures,checks);
    return failures?1:0;
}
