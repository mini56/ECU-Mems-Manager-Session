#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
typedef unsigned DWORD;
typedef int BOOL;
typedef struct {int port;bool ready;unsigned result;size_t received_count,sent_count;uint8_t sent[100];} session;
typedef session mems_manager_mems2j_session;
typedef session mems_manager_mems3_session;
enum {INVALID=1,CANCELLED,PORT_FAILURE,WRITE_FAILURE};
#define MEMS_MANAGER_2J_INVALID_ARGUMENT INVALID
#define MEMS_MANAGER_2J_CANCELLED CANCELLED
#define MEMS_MANAGER_2J_PORT_FAILURE PORT_FAILURE
#define MEMS_MANAGER_2J_WRITE_FAILURE WRITE_FAILURE
#define MEMS_MANAGER_3_INVALID_ARGUMENT INVALID
#define MEMS_MANAGER_3_CANCELLED CANCELLED
#define MEMS_MANAGER_3_PORT_FAILURE PORT_FAILURE
#define MEMS_MANAGER_3_WRITE_FAILURE WRITE_FAILURE
#define PURGE_RXCLEAR 8
static bool cancellation,purge_failure,write_failure,short_write,cancel_purge,cancel_write;
static unsigned purges,writes,trace_count;
static bool port_ok(int port){return port!=0;}
static bool is_cancelled(session *s){(void)s;return cancellation;}
static void set_result(session *s,unsigned r,unsigned a,unsigned b){(void)a;(void)b;if(s)s->result=r;}
static BOOL PurgeComm(int port,unsigned mode){(void)port;(void)mode;++purges;if(cancel_purge)cancellation=true;return !purge_failure;}
static BOOL WriteFile(int port,const uint8_t *p,DWORD size,DWORD *written,void *ov){(void)port;(void)p;(void)ov;++writes;*written=short_write?size-1:write_failure?0:size;if(cancel_write)cancellation=true;return !write_failure;}
static void report_io(session *s,int d,const uint8_t *p,size_t n){(void)s;(void)d;(void)p;trace_count+=(unsigned)n;}
#include "tx.inc"
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"case %u: %s\n",i,#x);}}while(0)
int main(void){
 const uint8_t data[]={0x21,0x09};
 const struct {bool initial,pf,wf,sw,cp,cw;bool ok,ready;unsigned result,purges,writes,trace;} cases[]={
 {false,false,false,false,false,false,true,true,0,1,1,2},
 {true,false,false,false,false,false,false,true,CANCELLED,0,0,0},
 {false,true,false,false,false,false,false,false,PORT_FAILURE,1,0,0},
 {false,true,false,false,true,false,false,false,CANCELLED,1,0,0},
 {false,false,false,false,true,false,false,true,CANCELLED,1,0,0},
 {false,false,true,false,false,false,false,false,WRITE_FAILURE,1,1,0},
 {false,false,true,false,false,true,false,false,CANCELLED,1,1,0},
 {false,false,false,true,false,false,false,false,WRITE_FAILURE,1,1,1},
 {false,false,false,true,false,true,false,false,CANCELLED,1,1,1},
 };
 for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i){session s={.port=1,.ready=true,.received_count=5};
 cancellation=cases[i].initial;purge_failure=cases[i].pf;write_failure=cases[i].wf;short_write=cases[i].sw;cancel_purge=cases[i].cp;cancel_write=cases[i].cw;purges=writes=trace_count=0;
 CHECK(transmit(&s,data,sizeof(data))==cases[i].ok);CHECK(s.ready==cases[i].ready);CHECK(s.result==cases[i].result);CHECK(purges==cases[i].purges);CHECK(writes==cases[i].writes);CHECK(trace_count==cases[i].trace);
 }
 printf("%u/%u checks\n",checks-failures,checks);return failures!=0;
}
