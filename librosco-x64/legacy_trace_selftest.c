#include "legacy_trace.h"
#include <stdio.h>
static unsigned checks,failures;
#define CHECK(x) do {++checks; if(!(x)){++failures;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
static void observe(void *u,int d,uint64_t t,const uint8_t *p,size_t n){(void)d;(void)t;(void)p;*(unsigned*)u+=(unsigned)n;}
int main(void){
    mems_info a={0},b={0},other={0};
    a.sd=(HANDLE)(uintptr_t)1;b.sd=(HANDLE)(uintptr_t)2;other.sd=(HANDLE)(uintptr_t)3;
    mems_internal_trace_scope outer,inner,shadow;
    unsigned ca=0,cb=0,cs=0;
    const uint8_t data[]={1,2,3};
    mems_internal_trace_begin(&outer,&a,observe,&ca);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==1);
    mems_internal_trace_begin(&inner,&b,observe,&cb);
    mems_internal_trace_bytes(a.sd,1,0,data,2); CHECK(ca==3&&cb==0);
    mems_internal_trace_bytes(b.sd,2,0,data,3); CHECK(cb==3);
    mems_internal_trace_bytes(other.sd,2,0,data,3); CHECK(ca==3&&cb==3);
    mems_internal_trace_begin(&shadow,&a,observe,&cs);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(cs==1&&ca==3);
    mems_internal_trace_bytes(b.sd,2,0,data,1); CHECK(cb==4);
    mems_internal_trace_end(&shadow);
    mems_internal_trace_end(&inner);
    mems_internal_trace_bytes(a.sd,1,0,data,3); CHECK(ca==6);
    mems_internal_trace_end(&outer);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==6);
    /* An outer scope can finish before an inner scope without leaving a
     * dangling pointer to the outer caller's stack. */
    ca=cb=0;
    mems_internal_trace_begin(&outer,&a,observe,&ca);
    mems_internal_trace_begin(&inner,&b,observe,&cb);
    mems_internal_trace_end(&outer);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==0);
    mems_internal_trace_bytes(b.sd,2,0,data,2); CHECK(cb==2);
    mems_internal_trace_end(&inner);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==0);
    mems_internal_trace_end(&outer);
    mems_internal_trace_begin(&outer,&a,observe,&ca);
    mems_internal_trace_begin(&outer,&b,observe,&cb);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==1&&cb==2);
    mems_internal_trace_end(&outer);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==1);
    mems_internal_trace_begin(NULL,&a,observe,&ca);
    mems_internal_trace_end(NULL);
    mems_internal_trace_bytes(a.sd,1,0,data,1); CHECK(ca==1);
    ca=cb=0;
    mems_internal_trace_begin(&outer,&a,observe,&ca);
    mems_internal_trace_begin(&shadow,&a,NULL,NULL);
    mems_internal_trace_begin(&inner,&b,observe,&cb);
    mems_internal_trace_bytes(a.sd,2,0,data,3);CHECK(ca==3&&cb==0);
    mems_internal_trace_bytes(b.sd,2,0,data,2);CHECK(cb==2);
    mems_internal_trace_end(&inner);mems_internal_trace_end(&shadow);
    mems_internal_trace_end(&outer);
    printf("%u/%u\n",checks-failures,checks);return failures!=0;
}
