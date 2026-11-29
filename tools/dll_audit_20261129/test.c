/* Audit only: compile unmodified production C against deterministic Win32 stubs.
 * Not a replacement for actual Windows or ECU tests. No serial hardware access. */
#include "rosco.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned char rx[70000],tx[70000];
static size_t rn,rp,tn;
static unsigned depth,closed,opens;
static DWORD nextWait;
static BOOL initialOwner;
static DCB state;
static COMMTIMEOUTS timeouts;
static int port,mutex;
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
#define PASS(id) puts("AUDIT_REPRODUCED " id)
static void reset(void){rn=rp=tn=0;depth=closed=opens=0;nextWait=WAIT_OBJECT_0;initialOwner=0;memset(&state,0,sizeof(state));memset(&timeouts,0,sizeof(timeouts));}
static void put(unsigned v){rx[rn++]=(unsigned char)v;}
static void packet(unsigned c,unsigned announced,unsigned count){put(c);put(announced);for(unsigned i=1;i<count;++i)put(i);}
static void reply(unsigned c,unsigned value){put(c);put(value);}
BOOL ReadFile(HANDLE h,void *out,DWORD n,DWORD *got,void *o){(void)o;if(h!=&port){*got=0;return FALSE;}size_t k=rn-rp;if(k>n)k=n;memcpy(out,rx+rp,k);rp+=k;*got=k;return TRUE;}
BOOL WriteFile(HANDLE h,const void *in,DWORD n,DWORD *got,void *o){(void)o;if(h!=&port||tn+n>sizeof(tx)){*got=0;return FALSE;}memcpy(tx+tn,in,n);tn+=n;*got=n;return TRUE;}
HANDLE CreateMutexA(void*a,BOOL owner,const char*b){(void)a;(void)b;initialOwner=owner;depth=owner?1:0;return &mutex;}
DWORD WaitForSingleObject(HANDLE h,DWORD ms){(void)ms;if(h!=&mutex)return 0xffffffffUL;if(nextWait==WAIT_OBJECT_0||nextWait==WAIT_ABANDONED)++depth;return nextWait;}
BOOL ReleaseMutex(HANDLE h){if(h!=&mutex||!depth)return FALSE;--depth;return TRUE;}
BOOL CloseHandle(HANDLE h){(void)h;++closed;return TRUE;}
HANDLE CreateFileA(const char*n,DWORD a,DWORD b,void*c,DWORD d,DWORD e,HANDLE f){(void)n;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;++opens;return &port;}
BOOL GetCommState(HANDLE h,DCB*d){(void)h;*d=state;return TRUE;}
BOOL SetCommState(HANDLE h,DCB*d){(void)h;state=*d;return TRUE;}
BOOL GetCommTimeouts(HANDLE h,COMMTIMEOUTS*t){(void)h;*t=timeouts;return TRUE;}
BOOL SetCommTimeouts(HANDLE h,COMMTIMEOUTS*t){(void)h;timeouts=*t;return TRUE;}
int main(void){
 mems_info s={&port,&mutex};mems_data d;mems_data_frame_80 a;mems_data_frame_7d b;unsigned char id[4],one;
 reset();packet(0x80,28,28);packet(0x7d,14,14);CHECK(!mems_read_raw(&s,&a,&b));PASS("D01_SHORT_REJECTED");
 reset();packet(0x80,28,28);packet(0x7d,33,33);CHECK(mems_read_raw(&s,&a,&b)&&rn-rp==1);PASS("D01_LONG_RESIDUE");
 reset();packet(0x80,27,28);packet(0x7d,31,32);CHECK(mems_read(&s,&d));PASS("D01_WRONG_ANNOUNCEMENT_ACCEPTED");
 reset();packet(0x80,15,15);packet(0x7d,15,15);memset(&d,0xff,sizeof(d));CHECK(mems_read_kline19(&s,&d,false)&&d.dtc5==0&&d.iac_position==0);PASS("D02_MISSING_ZERO");
 reset();mems_info zero={0};CHECK(!mems_is_connected(&zero));CHECK(!mems_openserial(&s,"mock")&&opens==0);puts("AUDIT_254_FIXES_D03_D04_PRESENT");
 reset();put(0xca);put(0x75);reply(0xf4,0x7f);put(0xd0);for(int i=0;i<4;i++)put(i+1);CHECK(mems_init_link(&s,id));PASS("D05_NONZERO_INIT_ACCEPTED");
 reset();reply(0xfb,179);reply(0xfd,180);reply(0xfd,181);CHECK(mems_move_iac(&s,181)&&tn==3);PASS("D06_LEGACY_IAC_OVER_LIMIT");
 reset();reply(0xfb,179);reply(0xfd,180);reply(0xfd,181);CHECK(mems_move_iac_kline19(&s,181,false)&&tn==3);PASS("D06_KLINE_IAC_OVER_LIMIT");
 reset();static unsigned char big[32768];rn=sizeof(big);CHECK(mems_read_serial(&s,big,sizeof(big))<0&&rp==sizeof(big));CHECK(mems_write_serial(&s,big,sizeof(big))<0&&tn==sizeof(big));PASS("D07_SUCCESS_NEGATIVE");
 reset();nextWait=WAIT_ABANDONED;CHECK(!mems_lock(&s)&&depth==1);PASS("D08_ABANDONED_ACQUIRED_NOT_RELEASED");
 reset();mems_info fresh={0};mems_init(&fresh);CHECK(initialOwner&&depth==1);CHECK(mems_connect(&fresh,"mock")&&depth==1);PASS("D09_INITIAL_OWNERSHIP_RETAINED");
 reset();fresh.sd=INVALID_HANDLE_VALUE;fresh.mutex=&mutex;state.fNull=1;state.fErrorChar=1;state.fAbortOnError=1;state.fDsrSensitivity=1;CHECK(mems_openserial(&fresh,"mock")&&state.fNull&&state.fErrorChar&&state.fAbortOnError&&state.fDsrSensitivity);PASS("D10_INHERITED_DCB");
 reset();fresh.sd=INVALID_HANDLE_VALUE;timeouts.WriteTotalTimeoutConstant=0;timeouts.WriteTotalTimeoutMultiplier=0;CHECK(mems_openserial(&fresh,"mock")&&!timeouts.WriteTotalTimeoutConstant&&!timeouts.WriteTotalTimeoutMultiplier);PASS("R01_WRITE_TIMEOUT_NOT_CONFIGURED");
 reset();packet(0x80,14,14);CHECK(!mems_read_kline19(&s,&d,false)&&rn-rp==13);PASS("D11_REJECTED_PACKET_RESIDUE");
 reset();reply(0xfb,10);reply(0xfd,12);reply(0xfd,13);CHECK(!mems_move_iac(&s,11)&&tn==4&&tx[2]==0xfd);PASS("D12_LEGACY_IAC_OVERSHOOT_CONTINUES");
 reset();reply(0xfb,10);reply(0xfd,12);reply(0xfd,13);CHECK(!mems_move_iac_kline19(&s,11,false)&&tn==4&&tx[2]==0xfd);PASS("D12_KLINE_IAC_OVERSHOOT_CONTINUES");
 reset();put(0x80);packet(0x80,28,28);put(0x7d);packet(0x7d,32,32);CHECK(mems_read_kline19(&s,&d,true)&&d.engine_rpm==258);puts("AUDIT_CONTROL_KLINE_LOCAL_ECHO_OK");
 reset();put(0x81);CHECK(!mems_send_command(&s,0x80));puts("AUDIT_CONTROL_BAD_ECHO_REJECTED");
 reset();packet(0x80,28,28);packet(0x7d,32,31);CHECK(!mems_read(&s,&d));puts("AUDIT_CONTROL_TRUNCATED_32_REJECTED");
 reset();reply(0xcc,0xff);CHECK(mems_clear_faults(&s));PASS("R03_REPLY_VALUE_NOT_CHECKED");
 reset();reply(0xfa,0xff);CHECK(mems_reset_ECU(&s));reply(0x0f,0xff);CHECK(mems_reset_adjustments(&s));reply(0xf4,0xff);CHECK(mems_heartbeat(&s));PASS("R03_OTHER_REPLY_VALUES_NOT_CHECKED");
 reset();reply(0xf7,0x55);CHECK(mems_test_actuator(&s,MEMS_TestInjectors,&one)&&one==0x55);reply(0x79,42);CHECK(mems_command_kline19(&s,0x79,false,&one)&&one==42);
 reset();packet(0x80,28,28);packet(0x7d,32,32);CHECK(mems_read(&s,&d)&&d.engine_rpm==258&&d.dtc0==13&&d.dtc1==14&&d.dtc5==22);
 reset();put(0xca);put(0x75);reply(0xf4,0);put(0xd0);for(int i=0;i<4;i++)put(i+1);CHECK(mems_init_link_kline19(&s,id,false));CHECK(mems_get_lib_version().patch==12);
 reset();fresh.sd=&port;fresh.mutex=&mutex;mems_disconnect(&fresh);CHECK(!mems_is_connected(&fresh)&&closed==1);mems_cleanup(&fresh);CHECK(!fresh.mutex&&closed==2);
 puts("AUDIT_MOCK_COMPLETE");
 return 0;
}
