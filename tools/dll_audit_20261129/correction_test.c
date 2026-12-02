/* Audit only: compile unmodified production C against deterministic Win32 stubs.
 * Not a replacement for actual Windows or ECU tests. No serial hardware access. */
#include "rosco.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned char rx[70000],tx[70000];
static size_t rn,rp,tn,readLimit;
static unsigned depth,closed,opens;
static DWORD nextWait;
static BOOL initialOwner;
static DCB state;
static COMMTIMEOUTS timeouts;
static int port,mutex;
#define CHECK(x) do {if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
#define PASS(id) puts("DLL_FIXED " id)
static void reset(void){rn=rp=tn=readLimit=0;depth=closed=opens=0;nextWait=WAIT_OBJECT_0;initialOwner=0;memset(&state,0,sizeof(state));memset(&timeouts,0,sizeof(timeouts));}
static void put(unsigned v){rx[rn++]=(unsigned char)v;}
static void packet(unsigned c,unsigned announced,unsigned count){put(c);put(announced);for(unsigned i=1;i<count;++i)put(i);}
static void reply(unsigned c,unsigned value){put(c);put(value);}
BOOL ReadFile(HANDLE h,void *out,DWORD n,DWORD *got,void *o){(void)o;if(h!=&port){*got=0;return FALSE;}size_t k=rn-rp;if(k>n)k=n;if(readLimit&&k>readLimit)k=readLimit;memcpy(out,rx+rp,k);rp+=k;*got=k;return TRUE;}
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
 mems_info s={&port,&mutex};mems_data d,old;mems_data_frame_80 a;mems_data_frame_7d b;mems_raw_frames raw;unsigned char id[4],one;
 reset();packet(0x80,28,28);packet(0x7d,14,14);CHECK(mems_read_raw(&s,&a,&b)&&b.bytes_in_frame==14&&rn==rp);PASS("D01_SHORT_RAW_ACCEPTED");
 reset();packet(0x80,28,28);packet(0x7d,33,33);CHECK(mems_read_frames(&s,false,false,&raw)&&raw.frame7d[0]==33&&raw.frame7d[32]==32&&rn==rp);PASS("D01_LONG_COMPLETE");
 reset();packet(0x80,27,28);packet(0x7d,31,32);CHECK(!mems_read(&s,&d));PASS("D01_WRONG_ANNOUNCEMENT_REJECTED");
 reset();packet(0x80,15,15);packet(0x7d,15,15);memset(&d,0xff,sizeof(d));old=d;CHECK(!mems_read_kline19(&s,&d,false)&&!memcmp(&d,&old,sizeof(d))&&rn==rp);PASS("D02_NO_FAKE_MEASUREMENTS");
 reset();packet(0x80,15,15);packet(0x7d,14,14);CHECK(mems_read_frames(&s,true,false,&raw)&&raw.frame80[0]==15&&raw.frame7d[0]==14&&rn==rp);PASS("D02_PARTIAL_RAW_AVAILABLE");
 reset();mems_info zero={0};CHECK(!mems_is_connected(&zero));CHECK(!mems_openserial(&s,"mock")&&opens==0);PASS("D03_D04");
 reset();put(0xca);put(0x75);reply(0xf4,0x7f);put(0xd0);for(int i=0;i<4;i++)put(i+1);CHECK(!mems_init_link(&s,id)&&tn==3);PASS("D05");
 reset();CHECK(!mems_move_iac(&s,181)&&tn==0);CHECK(!mems_move_iac_kline19(&s,181,false)&&tn==0);PASS("D06");
 reset();static unsigned char big[32768];rn=sizeof(big);CHECK(mems_read_serial(&s,big,sizeof(big))==0&&rp==0);CHECK(mems_write_serial(&s,big,sizeof(big))<0&&tn==0);PASS("D07");
 reset();nextWait=WAIT_ABANDONED;CHECK(!mems_lock(&s)&&depth==0);CHECK(!mems_connect(&s,"mock")&&depth==0);mems_disconnect(&s);CHECK(depth==0);PASS("D08");
 reset();mems_info fresh={0};mems_init(&fresh);CHECK(!initialOwner&&depth==0);CHECK(mems_connect(&fresh,"mock")&&depth==0);PASS("D09");
 reset();fresh.sd=INVALID_HANDLE_VALUE;fresh.mutex=&mutex;state.fNull=1;state.fErrorChar=1;state.fAbortOnError=1;state.fDsrSensitivity=1;CHECK(mems_openserial(&fresh,"mock")&&!state.fNull&&!state.fErrorChar&&!state.fAbortOnError&&!state.fDsrSensitivity);CHECK(timeouts.WriteTotalTimeoutConstant>0&&timeouts.WriteTotalTimeoutMultiplier>0);PASS("D10");
 reset();packet(0x80,14,14);CHECK(!mems_read_kline19(&s,&d,false)&&rn==rp);PASS("D11");
 /* Exercise the real transport entry point with every pair of nonzero
  * announced lengths, on ROSCO and both K-Line echo modes. */
 for(unsigned mode=0;mode<3;++mode){
   const bool kline=mode!=0, local=mode==2;
   for(unsigned na=1;na<=255;++na){
     for(unsigned nb=1;nb<=255;++nb){
       reset();
       if(local)put(0x80);
       packet(0x80,na,na);
       if(local)put(0x7d);
       packet(0x7d,nb,nb);
       memset(&raw,0xa5,sizeof(raw));
       CHECK(mems_read_frames(&s,kline,local,&raw));
       CHECK(raw.frame80[0]==na&&raw.frame7d[0]==nb);
       CHECK(rn==rp&&tn==2&&tx[0]==0x80&&tx[1]==0x7d&&depth==0);
       for(unsigned i=1;i<255;++i){
         CHECK(raw.frame80[i]==(i<na?i:0));
         CHECK(raw.frame7d[i]==(i<nb?i:0));
       }
     }
   }
   reset();readLimit=1;
   if(local)put(0x80);
   packet(0x80,255,255);
   if(local)put(0x7d);
   packet(0x7d,255,255);
   CHECK(mems_read_frames(&s,kline,local,&raw)&&raw.frame80[254]==254&&raw.frame7d[254]==254&&rn==rp&&depth==0);
   /* Failure must leave the caller's raw buffer unchanged. */
   for(unsigned bad=0;bad<6;++bad){
     mems_raw_frames previous;
     reset();memset(&raw,0xa5,sizeof(raw));previous=raw;
     if(local)put(0x80);
     if(bad==0){put(0x80);put(0);}
     else if(bad==1){packet(0x80,5,4);}
     else if(bad==2){put(0x81);}
     else {
       packet(0x80,1,1);
       if(local)put(0x7d);
       if(bad==3){put(0x7d);put(0);}
       else if(bad==4){packet(0x7d,5,4);}
       else {put(0x7c);}
     }
     CHECK(!mems_read_frames(&s,kline,local,&raw)&&!memcmp(&raw,&previous,sizeof(raw))&&depth==0);
     CHECK(tn==(bad<3?1:2));
   }
 }
 puts("RAW_TRANSPORT_ALL_195075_LENGTH_PAIRS_AND_INTEGRITY_CASES_OK");
 reset();packet(0x80,1,1);packet(0x7d,1,1);
 CHECK(mems_read_raw(&s,&a,&b)&&a.bytes_in_frame==1&&b.bytes_in_frame==1&&rn==rp);
 reset();packet(0x80,1,1);packet(0x7d,1,1);
 memset(&d,0xa5,sizeof(d));old=d;
 CHECK(!mems_read(&s,&d)&&!memcmp(&d,&old,sizeof(d))&&rn==rp);
 reset();packet(0x80,1,1);packet(0x7d,1,1);
 CHECK(!mems_read_kline19(&s,&d,false)&&!memcmp(&d,&old,sizeof(d))&&rn==rp);
 reset();reply(0xfb,10);reply(0xfd,12);reply(0xfd,13);CHECK(!mems_move_iac(&s,11)&&tn==2&&depth==0);PASS("D12_LEGACY");
 reset();reply(0xfb,10);reply(0xfd,12);reply(0xfd,13);CHECK(!mems_move_iac_kline19(&s,11,false)&&tn==2&&depth==0);PASS("D12_KLINE");
 reset();reply(0xfb,10);reply(0xfd,11);reply(0xfd,12);CHECK(mems_move_iac(&s,12)&&tn==3&&depth==0);PASS("CONTROL_IAC_OPEN");
 reset();reply(0xfb,12);reply(0xfe,11);reply(0xfe,10);CHECK(mems_move_iac_kline19(&s,10,false)&&tn==3&&depth==0);PASS("CONTROL_IAC_CLOSE");
 reset();reply(0xfb,10);reply(0xfd,10);reply(0xfb,11);CHECK(mems_move_iac(&s,11)&&tn==3&&tx[2]==0xfb&&rn==rp&&depth==0);PASS("IAC_STALE_STEP_REPLY_LEGACY");
 reset();reply(0xfb,12);reply(0xfe,12);reply(0xfb,11);CHECK(mems_move_iac_kline19(&s,11,false)&&tn==3&&tx[2]==0xfb&&rn==rp&&depth==0);PASS("IAC_STALE_STEP_REPLY_KLINE");
 reset();reply(0xfb,10);reply(0xfd,10);reply(0xfb,10);CHECK(!mems_move_iac(&s,11)&&tn==3&&depth==0);PASS("IAC_CONFIRMED_STALL");
 reset();reply(0xfb,10);reply(0xfd,10);put(0xfb);CHECK(!mems_move_iac_kline19(&s,11,false)&&tn==3&&depth==0);PASS("IAC_READBACK_MISSING");
 reset();reply(0xfb,10);reply(0xfd,10);reply(0xfb,9);CHECK(!mems_move_iac(&s,11)&&tn==3&&depth==0);PASS("IAC_READBACK_REVERSED");
 reset();put(0x80);packet(0x80,28,28);put(0x7d);packet(0x7d,32,32);CHECK(mems_read_kline19(&s,&d,true)&&d.engine_rpm==258);PASS("CONTROL_LOCAL_ECHO");
 reset();put(0x81);CHECK(!mems_send_command(&s,0x80));PASS("CONTROL_BAD_ECHO");
 reset();packet(0x80,28,28);packet(0x7d,32,31);CHECK(!mems_read(&s,&d));PASS("CONTROL_TRUNCATED");
 reset();reply(0xcc,0);CHECK(mems_clear_faults(&s));reply(0xfa,0);CHECK(mems_reset_ECU(&s));reply(0x0f,0);CHECK(mems_reset_adjustments(&s));reply(0xf4,0);CHECK(mems_heartbeat(&s));
 reset();reply(0xf7,0x55);CHECK(mems_test_actuator(&s,MEMS_TestInjectors,&one)&&one==0x55);reply(0x79,42);CHECK(mems_command_kline19(&s,0x79,false,&one)&&one==42);
 reset();packet(0x80,28,28);packet(0x7d,32,32);CHECK(mems_read(&s,&d)&&d.engine_rpm==258&&d.dtc0==13&&d.dtc1==14&&d.dtc5==22);
 reset();put(0xca);put(0x75);reply(0xf4,0);put(0xd0);for(int i=0;i<4;i++)put(i+1);CHECK(mems_init_link(&s,id)&&id[3]==4&&depth==0);
 reset();put(0xca);put(0x75);reply(0xf4,0);put(0xd0);for(int i=0;i<4;i++)put(i+1);CHECK(mems_init_link_kline19(&s,id,false)&&depth==0);CHECK(mems_get_lib_version().patch==12);
 reset();fresh.sd=&port;fresh.mutex=&mutex;mems_disconnect(&fresh);CHECK(!mems_is_connected(&fresh)&&closed==1);mems_cleanup(&fresh);CHECK(!fresh.mutex&&closed==2);
 /* Reference layout extracted from x86 mems_read (RVA 0x1D17).
  * Exercise every byte of the historical 60-byte output, including padding. */
 for(unsigned seed=0;seed<256;++seed){
   unsigned char fa[28],fb[32],expected[60]={0};
   fa[0]=28;fb[0]=32;
   for(unsigned i=1;i<28;++i)fa[i]=(unsigned char)(seed+i*17u);
   for(unsigned i=1;i<32;++i)fb[i]=(unsigned char)(seed*3u+i*29u);
   expected[0]=fa[2];expected[1]=fa[1];
   for(unsigned i=3;i<=12;++i)expected[i-1]=fa[i];
   expected[12]=(fa[13]&3u)|((fa[14]&2u)?4u:0u)|((fa[14]&128u)?8u:0u);
   for(unsigned i=15;i<=18;++i)expected[i-2]=fa[i];
   expected[18]=fa[20];expected[19]=fa[19];expected[20]=fa[21];expected[21]=fa[22];
   expected[22]=fa[24];expected[23]=fa[23];
   for(unsigned i=25;i<=27;++i)expected[i-1]=fa[i];
   for(unsigned i=1;i<=31;++i)expected[i+26]=fb[i];
   expected[58]=fa[13];expected[59]=fa[14];
   reset();put(0x80);for(unsigned i=0;i<28;++i)put(fa[i]);put(0x7d);for(unsigned i=0;i<32;++i)put(fb[i]);
   CHECK(mems_read(&s,&d)&&sizeof(d)==60&&!memcmp(&d,expected,60)&&rn==rp);
   reset();put(0x80);put(0x80);for(unsigned i=0;i<28;++i)put(fa[i]);put(0x7d);put(0x7d);for(unsigned i=0;i<32;++i)put(fb[i]);
   CHECK(mems_read_kline19(&s,&d,true)&&!memcmp(&d,expected,60)&&rn==rp);
 }
 puts("ORIGINAL_MAPPING_512_PAIRS_60_BYTES_OK");
 /* All restored named exports: correct request, complete echo and reply,
  * untouched output on failure, mutex released, no repeated command. */
 struct {bool (*fn)(mems_info*,uint8_t*);uint8_t cmd;} named[]={
   {mems_Boost_Valve_Off,0xB},
   {mems_Boost_Valve_On,0x1B},
   {mems_CloseIAC,0xFE},
   {mems_Fan1_Off,0xD},
   {mems_Fan1_On,0x1D},
   {mems_Fan2_Off,0xE},
   {mems_Fan2_On,0x1E},
   {mems_O2Heater_Off,0x9},
   {mems_O2Heater_On,0x19},
   {mems_OpenIAC,0xFD},
   {mems_Purge_Valve_Off,0x8},
   {mems_Purge_Valve_On,0x18},
   {mems_fuel_trim_minus,0x7A},
   {mems_fuel_trim_plus,0x79},
   {mems_idle_decay_minus,0x8A},
   {mems_idle_decay_plus,0x89},
   {mems_idle_speed_minus,0x92},
   {mems_idle_speed_plus,0x91},
   {mems_ignition_advance_minus,0x94},
   {mems_ignition_advance_plus,0x93},
 };
 for(unsigned i=0;i<sizeof(named)/sizeof(named[0]);++i){
   reset();reply(named[i].cmd,0xA5);one=0;
   CHECK(named[i].fn(&s,&one)&&one==0xA5&&tn==1&&tx[0]==named[i].cmd&&rn==rp&&depth==0);
   reset();put(named[i].cmd);one=0x5A;
   CHECK(!named[i].fn(&s,&one)&&one==0x5A&&depth==0);
   reset();put(named[i].cmd^1);one=0x5A;
   CHECK(!named[i].fn(&s,&one)&&one==0x5A&&depth==0);
 }
 struct {bool (*fn)(mems_info*);uint8_t cmd;} single[]={
   {mems_Save,0x81},
   {mems_reset_ADJ,0xFA},
   {mems_reset_EMI,0xF},
   {mems_save,0x81},
   {mems_reset_emi,0xF},
   {mems_reset_ECU_rosco45,0xAF},
   {mems_reset_ECU,0xFA},
   {mems_reset_adjustments,0xF},
 };
 for(unsigned i=0;i<sizeof(single)/sizeof(single[0]);++i){
   reset();reply(single[i].cmd,0);CHECK(single[i].fn(&s)&&tn==1&&tx[0]==single[i].cmd&&rn==rp&&depth==0);
   reset();put(single[i].cmd);CHECK(!single[i].fn(&s)&&depth==0);
 }
 CHECK(temperature_value_to_degrees_f(0)==-67);
 CHECK(temperature_value_to_degrees_f(54)==30);
 CHECK(temperature_value_to_degrees_f(55)==32);
 CHECK(temperature_value_to_degrees_f(155)==212);
 CHECK(temperature_value_to_degrees_f(255)==392);
 puts("ROSCO_NAMED_EXPORTS_27_TESTED");
 puts("DLL_CORRECTION_TESTS_OK");return 0;
}
