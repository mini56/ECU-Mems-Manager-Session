#include "mems19_recovery_internal.h"
#include <stdlib.h>
#include <string.h>

/* Native equivalent of the current program's per-port closure timer.
 * 5200 ms is empirical, not a proven ECU timeout. No protocol probes. */
typedef struct recovery_port {
    struct recovery_port* next;
    mems_info* active;
    ULONGLONG closed;
    bool has_closed,started_19;
    char key[1];
} recovery_port;
static SRWLOCK recovery_lock=SRWLOCK_INIT;
static recovery_port* ports;
static const char* port_key(const char* path)
{
    if(strncmp(path,"\\\\.\\",4)==0)path+=4;
    return path;
}
static unsigned char fold(unsigned char c){return c>='a'&&c<='z'?(unsigned char)(c-'a'+'A'):c;}
/* Explicit COM aliases accept leading zeroes in the auto-session path.
 * Use that same identity for recovery history, without changing the
 * actual path supplied to CreateFile or normalizing arbitrary devices. */
static const char* com_number(const char* s)
{
    if(fold((unsigned char)s[0])!='C'||fold((unsigned char)s[1])!='O'||
       fold((unsigned char)s[2])!='M')return NULL;
    const char* p=s+3;
    unsigned n=0;
    if(*p<'0'||*p>'9')return NULL;
    while(*p>='0'&&*p<='9'){
        if(n>6553u)return NULL;
        n=n*10u+(unsigned)(*p++-'0');
        if(n>65535u)return NULL;
    }
    if(*p||!n)return NULL;
    p=s+3;while(*p=='0')++p;
    return p;
}
static bool equal_port(const char* a,const char* b)
{
    const char* na=com_number(a),*nb=com_number(b);
    if(na&&nb)return strcmp(na,nb)==0;
    while(*a&&*b)if(fold((unsigned char)*a++)!=fold((unsigned char)*b++))return false;
    return *a==*b;
}
static void prune(ULONGLONG now)
{
    recovery_port** p=&ports;
    while(*p){
        recovery_port* item=*p;
        if(!item->active&&(!item->has_closed||now-item->closed>=5200u)){
            *p=item->next;free(item);
        }else p=&item->next;
    }
}
void mems_internal_recovery_open(mems_info* info,const char* path)
{
    if(!info||!path||!*path)return;
    const char* key=port_key(path);
    const size_t n=strlen(key);
    if(n>SIZE_MAX-sizeof(recovery_port))return;
    AcquireSRWLockExclusive(&recovery_lock);
    prune(GetTickCount64());
    recovery_port* item=ports;
    while(item&&!equal_port(item->key,key))item=item->next;
    if(!item){
        item=(recovery_port*)calloc(1,sizeof(*item)+n);
        if(item){memcpy(item->key,key,n+1);item->next=ports;ports=item;}
    }
    if(item&&!item->active){item->active=info;item->started_19=false;}
    ReleaseSRWLockExclusive(&recovery_lock);
}
void mems_internal_recovery_closed(mems_info* info)
{
    AcquireSRWLockExclusive(&recovery_lock);
    const ULONGLONG now=GetTickCount64();
    for(recovery_port* item=ports;item;item=item->next)if(item->active==info){
        if(item->started_19){item->closed=now;item->has_closed=true;}
        item->active=NULL;item->started_19=false;break;
    }
    prune(now);
    ReleaseSRWLockExclusive(&recovery_lock);
}
DWORD mems_internal_mems19_quiet_ms(mems_info* info)
{
    DWORD wait=2000u;
    AcquireSRWLockShared(&recovery_lock);
    const ULONGLONG now=GetTickCount64();
    for(recovery_port* item=ports;item;item=item->next)if(item->active==info&&item->has_closed){
        const ULONGLONG elapsed=now-item->closed;
        if(elapsed<3200u)wait=(DWORD)(5200u-elapsed);
        break;
    }
    ReleaseSRWLockShared(&recovery_lock);
    return wait;
}
void mems_internal_mems19_begin(mems_info* info)
{
    AcquireSRWLockExclusive(&recovery_lock);
    for(recovery_port* item=ports;item;item=item->next)if(item->active==info){item->started_19=true;break;}
    ReleaseSRWLockExclusive(&recovery_lock);
}
