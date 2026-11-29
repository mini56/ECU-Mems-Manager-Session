#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#define _WIN32 1
#ifndef HEADER
#define HEADER "manager_trace_io.h"
#endif
#include HEADER
static unsigned opens,closes,writes,fail_at,mode,checks,failures;static int no_env,no_file;
static char logbuf[4096];static size_t logsize;
#define CHECK(x) do{++checks;if(!(x)){++failures;fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);}}while(0)
DWORD GetEnvironmentVariableW(const wchar_t* name,wchar_t* path,DWORD n){(void)name;(void)n;if(no_env)return 0;path[0]=L'a';path[1]=0;return 1;}
HANDLE CreateFileW(const wchar_t* path,DWORD access,DWORD share,void* sa,DWORD disposition,DWORD attr,HANDLE template){(void)path;(void)access;(void)share;(void)sa;(void)disposition;(void)attr;(void)template;++opens;return no_file?INVALID_HANDLE_VALUE:(HANDLE)1;}
void GetLocalTime(SYSTEMTIME*t){*t=(SYSTEMTIME){.wYear=2026,.wMonth=11,.wDay=29,.wHour=12,.wMinute=34,.wSecond=56,.wMilliseconds=789};}
BOOL WriteFile(HANDLE h,const void*p,DWORD n,DWORD*w,void* ov){(void)h;(void)ov;++writes;*w=n;if(writes==fail_at){if(mode==1)*w=n/2;else *w=0;}if(logsize+*w>sizeof(logbuf))abort();memcpy(logbuf+logsize,p,*w);logsize+=*w;return !(writes==fail_at&&mode==2);}
BOOL CloseHandle(HANDLE h){(void)h;++closes;return 1;}
static void reset(void){opens=closes=writes=fail_at=mode=0;no_env=no_file=0;logsize=0;memset(logbuf,0,sizeof(logbuf));}
int main(void){uint8_t bytes[289];for(unsigned i=0;i<sizeof(bytes);i++)bytes[i]=(uint8_t)i;
for(unsigned len=1;len<=sizeof(bytes);len++)for(unsigned d=0;d<2;d++){
 reset();const char*dir=d?"RX":"TX";ecu_trace_bytes(dir,bytes,len);CHECK(opens==1&&closes==1&&writes==(len+95)/96);
 char expected[4096];size_t n=0;for(unsigned i=0;i<len;i++){if(i%96==0)n+=(size_t)sprintf(expected+n,"2026-11-29 12:34:56.789 | %s |",dir);n+=(size_t)sprintf(expected+n," %02X",bytes[i]);if(i%96==95||i==len-1){expected[n++]='\r';expected[n++]='\n';}}CHECK(n==logsize&&!memcmp(logbuf,expected,n));
}
for(unsigned i=1;i<=4;i++)for(unsigned m=1;m<=2;m++){reset();fail_at=i;mode=m;ecu_trace_bytes("RX",bytes,sizeof(bytes));CHECK(writes==i);CHECK(opens==1&&closes==1);}
reset();no_env=1;ecu_trace_bytes("RX",bytes,1);CHECK(!opens&&!writes&&!closes);
reset();no_file=1;ecu_trace_bytes("RX",bytes,1);CHECK(opens==1&&!writes&&!closes);
reset();ecu_trace_bytes("RX",NULL,1);ecu_trace_bytes("TX",bytes,0);CHECK(!opens&&!writes);
#ifndef BASELINE
const char* bad[]={NULL,"","T","R","AX","TX\n","RX junk"};for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++){reset();ecu_trace_bytes(bad[i],bytes,1);CHECK(!opens&&!writes&&!closes);}
#endif
printf("TRACE_FILE_TEST %u/%u\n",checks-failures,checks);return failures!=0;}
