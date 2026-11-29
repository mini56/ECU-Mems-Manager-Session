#include "protocol_catalogue.h"
#include <stdio.h>
#include <string.h>
typedef unsigned DWORD;
typedef uint64_t ULONGLONG;
typedef struct {int port;bool ready;unsigned result,negative;uint8_t received[512],sent[101];size_t received_count,sent_count;} session;
typedef session mems_manager_mems2j_session;
typedef session mems_manager_mems3_session;
enum {OK,TIMEOUT,CANCELLED,PORT_FAILURE,PROTOCOL_FAILURE,NEGATIVE_RESPONSE};
#define MEMS_MANAGER_2J_OK OK
#define MEMS_MANAGER_2J_TIMEOUT TIMEOUT
#define MEMS_MANAGER_2J_CANCELLED CANCELLED
#define MEMS_MANAGER_2J_PORT_FAILURE PORT_FAILURE
#define MEMS_MANAGER_2J_PROTOCOL_FAILURE PROTOCOL_FAILURE
#define MEMS_MANAGER_2J_NEGATIVE_RESPONSE NEGATIVE_RESPONSE
#define MEMS_MANAGER_3_OK OK
#define MEMS_MANAGER_3_TIMEOUT TIMEOUT
#define MEMS_MANAGER_3_CANCELLED CANCELLED
#define MEMS_MANAGER_3_PORT_FAILURE PORT_FAILURE
#define MEMS_MANAGER_3_PROTOCOL_FAILURE PROTOCOL_FAILURE
#define MEMS_MANAGER_3_NEGATIVE_RESPONSE NEGATIVE_RESPONSE
static uint64_t tick;
static bool cancel,fail_read,overreport,cancel_on_read;
static uint8_t queue[128];static size_t queued,cursor,traced;
static ULONGLONG GetTickCount64(void){return tick;}
static uint32_t elapsed_ms(ULONGLONG start){return (uint32_t)(tick-start);}
static bool is_cancelled(session *s){(void)s;return cancel;}
static bool delay_cancelable(session *s,DWORD ms){(void)s;tick+=ms;return !cancel;}
static void set_result(session *s,unsigned result,uint8_t neg,uint32_t duration){(void)duration;s->result=result;s->negative=neg;}
static void consume(session *s,size_t n){memmove(s->received,s->received+n,s->received_count-n);s->received_count-=n;}
static void report_io(session *s,int d,const uint8_t *p,size_t n){(void)s;(void)d;(void)p;traced+=n;}
static bool ReadFile(int port,uint8_t *out,DWORD max,DWORD *got,void *ov){(void)port;(void)ov;tick++;if(cancel_on_read)cancel=true;if(fail_read)return false;if(overreport){*got=max+1;return true;}size_t n=queued-cursor;if(n>max)n=max;if(n>3)n=3;memcpy(out,queue+cursor,n);cursor+=n;*got=(DWORD)n;return true;}
#include "rx.inc"
static void push(const uint8_t *data,size_t n){size_t len=0;
#ifdef MEMS3
    if(!mems3_frame_encode(data,n,queue+queued,sizeof(queue)-queued,&len))__builtin_trap();
#else
    if(!mems2j_frame_encode(data,n,queue+queued,sizeof(queue)-queued,&len))__builtin_trap();
#endif
    queued+=len;
}
static unsigned checks,failures;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"case %u: %s\n",i,#x);}}while(0)
int main(void){
 const uint8_t pos[]={0x61,0x09}, reply[]={0x61,0x09,0x12,0x34}, neg[]={0x7f,0x21,0x31}, pending[]={0x7f,0x21,0x78};
 const struct {bool initial,fail,over,cancel_read;unsigned packets;bool ok,ready;unsigned status,negative;} cases[]={
 {0,0,0,0,1,1,1,OK,0}, {0,0,0,0,2,1,1,OK,0}, {0,0,0,0,3,0,1,NEGATIVE_RESPONSE,0x31}, {0,0,0,0,0,0,1,TIMEOUT,0},
 {1,0,0,0,1,0,1,CANCELLED,0}, {0,1,0,0,0,0,0,PORT_FAILURE,0}, {0,1,0,1,0,0,0,CANCELLED,0},
 {0,0,1,0,0,0,0,PORT_FAILURE,0}, {0,0,1,1,0,0,0,CANCELLED,0}, {0,0,0,1,1,0,1,CANCELLED,0}
 };
 for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i){session s={.port=1,.ready=true};uint8_t out[8];memset(out,0xa5,sizeof(out));size_t n=987;tick=0;queued=cursor=traced=0;cancel=cases[i].initial;fail_read=cases[i].fail;overreport=cases[i].over;cancel_on_read=cases[i].cancel_read;
 if(cases[i].packets==2)push(pending,sizeof(pending));if(cases[i].packets==1||cases[i].packets==2)push(reply,sizeof(reply));if(cases[i].packets==3)push(neg,sizeof(neg));
 bool ok=receive_expected(&s,pos,sizeof(pos),0x21,100,out,sizeof(out),&n);
 CHECK(ok==cases[i].ok);CHECK(s.ready==cases[i].ready);CHECK(s.result==cases[i].status);CHECK(s.negative==cases[i].negative);CHECK(n==(ok?sizeof(reply):987));CHECK(ok?!memcmp(out,reply,sizeof(reply)):out[0]==0xa5&&out[7]==0xa5);CHECK(traced==cursor);
 }
 printf("%u/%u checks\n",checks-failures,checks);return failures!=0;
}
