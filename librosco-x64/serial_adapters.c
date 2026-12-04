/* Native read-only COM discovery, based on Session 205 serialadapterdetector.h.
 * SetupAPI Ports class + QueryDosDevice fallback for virtual serial aliases.
 * No CreateFile, serial writes, driver installation or USB configuration.
 */
#include "serial_adapters.h"
#include <setupapi.h>
#include <cfgmgr32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <limits.h>

static const GUID ports_class={0x4d36e978,0xe325,0x11ce,{0xbf,0xc1,0x08,0x00,0x2b,0xe1,0x03,0x18}};
typedef struct adapter_list {
    mems_manager_serial_adapter *items;
    size_t count,capacity;
    const char* only_port; /* NULL for full list; canonical name for lookup. */
} adapter_list;

static char ascii_upper(char c){return c>='a'&&c<='z'?(char)(c-'a'+'A'):c;}
static bool contains_ci(const char *s,const char *needle)
{
    size_t i,j,n=strlen(needle);
    if(!s)return false;
    for(i=0;s[i];++i){
        for(j=0;j<n && s[i+j] && ascii_upper(s[i+j])==needle[j];++j){}
        if(j==n)return true;
    }
    return false;
}
static bool labelled(const char *m,const char *d,const char *s)
{return contains_ci(m,s)||contains_ci(d,s);}
mems_manager_adapter_family mems_manager_detect_adapter_family(
    uint16_t vid,bool has_vid,uint16_t pid,bool has_pid,
    const char *manufacturer,const char *description,bool *prefer_kline)
{
    if(prefer_kline)*prefer_kline=has_vid&&has_pid&&vid==0x1A86u&&pid==0x7523u;
    /* USB numeric identity takes precedence over a conflicting label. */
    if(has_vid){
        switch(vid){
        case 0x0403u:return MEMS_MANAGER_ADAPTER_FTDI;
        case 0x067Bu:return MEMS_MANAGER_ADAPTER_PROLIFIC;
        case 0x1A86u:return MEMS_MANAGER_ADAPTER_WCH;
        case 0x10C4u:return MEMS_MANAGER_ADAPTER_CP210X;
        default:return MEMS_MANAGER_ADAPTER_USB_OTHER;
        }
    }
    if(labelled(manufacturer,description,"FTDI")||labelled(manufacturer,description,"FT232"))
        return MEMS_MANAGER_ADAPTER_FTDI;
    if((has_vid&&vid==0x067Bu)||labelled(manufacturer,description,"PROLIFIC")||labelled(manufacturer,description,"PL2303"))
        return MEMS_MANAGER_ADAPTER_PROLIFIC;
    if((has_vid&&vid==0x1A86u)||labelled(manufacturer,description,"CH340")||labelled(manufacturer,description,"CH341")||labelled(manufacturer,description,"WCH"))
        return MEMS_MANAGER_ADAPTER_WCH;
    if((has_vid&&vid==0x10C4u)||labelled(manufacturer,description,"CP210")||labelled(manufacturer,description,"SILICON LABS"))
        return MEMS_MANAGER_ADAPTER_CP210X;
    return has_vid?MEMS_MANAGER_ADAPTER_USB_OTHER:MEMS_MANAGER_ADAPTER_SERIAL;
}
static bool normalize(const char *in,char port[16])
{
    unsigned long n=0;
    if(!in)return false;
    while(*in==' '||*in=='\t')++in;
    if(strncmp(in,"\\\\.\\",4)==0)in+=4;
    if(strlen(in)<4||ascii_upper(in[0])!='C'||ascii_upper(in[1])!='O'||ascii_upper(in[2])!='M')return false;
    in+=3;
    if(*in<'0'||*in>'9')return false;
    while(*in>='0'&&*in<='9'){
        if(n>6553u)return false;
        n=n*10u+(unsigned)(*in++-'0');
        if(n>65535u)return false;
    }
    while(*in==' '||*in=='\t')++in;
    if(*in||!n)return false;
    snprintf(port,16,"COM%lu",n);
    return true;
}
/* Parse bounded wide identifiers directly, without a scratch-size limit. */
static bool normalize_wide_span(const wchar_t* in,size_t count,char port[16])
{
    unsigned long n=0;
    size_t i=0;
    if(!in||!count)return false;
    while(i<count&&(in[i]==L' '||in[i]==L'\t'))++i;
    if(count-i>=4u&&wmemcmp(in+i,L"\\\\.\\",4u)==0)i+=4u;
    if(count-i<4u||
       (in[i]!=L'C'&&in[i]!=L'c')||
       (in[i+1]!=L'O'&&in[i+1]!=L'o')||
       (in[i+2]!=L'M'&&in[i+2]!=L'm'))return false;
    i+=3u;
    if(in[i]<L'0'||in[i]>L'9')return false;
    while(i<count&&in[i]>=L'0'&&in[i]<=L'9'){
        if(n>6553u)return false;
        n=n*10u+(unsigned)(in[i++]-L'0');
        if(n>65535u)return false;
    }
    while(i<count&&(in[i]==L' '||in[i]==L'\t'))++i;
    if(i!=count||!n)return false;
    snprintf(port,16,"COM%lu",n);
    return true;
}
static bool normalize_wide_port(const wchar_t *in,char port[16])
{
    return in&&normalize_wide_span(in,wcslen(in),port);
}
/* REG_SZ may lack a terminator; reject any nonzero suffix after an embedded NUL. */
static bool normalize_registry_port(const wchar_t *in,size_t count,char port[16])
{
    size_t end=0;
    if(!in||!count)return false;
    while(end<count&&in[end])++end;
    for(size_t i=end;i<count;++i)if(in[i])return false;
    return normalize_wide_span(in,end,port);
}
/* Read the complete registry value; never silently truncate a port name.
 * If the value grows between queries, retry only on a strictly larger size. */
static bool read_registry_port(HKEY key,char port[16])
{
    DWORD type=0,bytes=0;
    wchar_t* data=NULL;
    bool ok=false;
    if(RegQueryValueExW(key,L"PortName",NULL,&type,NULL,&bytes)!=ERROR_SUCCESS||
       type!=REG_SZ||!bytes)return false;
    for(;;){
        if(bytes%sizeof(wchar_t)||(uint64_t)bytes>SIZE_MAX)break;
        wchar_t* next=(wchar_t*)realloc(data,(size_t)bytes);
        if(!next)break;
        data=next;
        DWORD actual=bytes;
        const LONG rc=RegQueryValueExW(key,L"PortName",NULL,&type,(LPBYTE)data,&actual);
        if(rc==ERROR_MORE_DATA&&actual>bytes){bytes=actual;continue;}
        if(rc==ERROR_SUCCESS&&type==REG_SZ&&actual<=bytes&&!(actual%sizeof(wchar_t)))
            ok=normalize_registry_port(data,actual/sizeof(wchar_t),port);
        break;
    }
    free(data);return ok;
}
static void utf8(const wchar_t *w,char *dst,size_t capacity)
{
    size_t n;
    if(!capacity)return;
    dst[0]=0;
    if(!w)return;
    n=wcslen(w);
    if(n>=capacity)n=capacity-1u;
    if(n>INT_MAX)n=INT_MAX;
    while(n){
        /* Do not split a surrogate pair when truncating. */
        if(w[n-1]>=0xD800 && w[n-1]<=0xDBFF){--n;continue;}
        int got=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w,(int)n,dst,(int)capacity-1,NULL,NULL);
        if(got>0){dst[got]=0;return;}
        --n;
    }
}
static int hex_value(wchar_t c)
{
    if(c>=L'0'&&c<=L'9')return (int)(c-L'0');
    if(c>=L'A'&&c<=L'F')return (int)(c-L'A'+10);
    if(c>=L'a'&&c<=L'f')return (int)(c-L'a'+10);
    return -1;
}
static bool id_token(const wchar_t *s,const wchar_t *token,uint16_t *value)
{
    if(!s||!token||!value)return false;
    /* PnP IDs are enumerator\\device-id[\\instance-id]. Only the device
     * component carries USB VID/PID. Do not parse arbitrary serial text. */
    const wchar_t *device=wcschr(s,L'\\');
    if(!device)return false;
    ++device;
    const wchar_t *end=wcschr(device,L'\\');
    size_t n=end?(size_t)(end-device):wcslen(device);
    if(n<8||_wcsnicmp(device,L"VID_",4)!=0)return false;
    unsigned vid=0,pid=0;
    for(size_t i=4;i<8;++i){
        int h=hex_value(device[i]);
        if(h<0)return false;
        vid=(vid<<4)|(unsigned)h;
    }
    if(n>8&&device[8]!=L'&'&&device[8]!=L'+')return false;
    if(_wcsnicmp(token,L"VID_",4)==0){*value=(uint16_t)vid;return true;}
    if(_wcsnicmp(token,L"PID_",4)!=0||n<17||_wcsnicmp(device+9,L"PID_",4)!=0)return false;
    for(size_t i=13;i<17;++i){
        int h=hex_value(device[i]);
        if(h<0)return false;
        pid=(pid<<4)|(unsigned)h;
    }
    if(n>17&&device[17]!=L'&'&&device[17]!=L'+')return false;
    *value=(uint16_t)pid;return true;
}
static void absorb_ids(mems_manager_serial_adapter *a,const wchar_t *id)
{
    uint16_t vid=0,pid=0;
    bool v=id_token(id,L"VID_",&vid),p=id_token(id,L"PID_",&pid);
    /* Keep IDs from the same identifier rather than combining unrelated parents. */
    if(v&&(!a->has_vendor_id||(!a->has_product_id&&a->vendor_id==vid&&p))){
        a->vendor_id=vid;a->has_vendor_id=1;
        if(p){a->product_id=pid;a->has_product_id=1;}
    }
}
static void classify(mems_manager_serial_adapter *a)
{
    bool hint=false;
    a->family=a->detected_by_system?(uint32_t)mems_manager_detect_adapter_family(
        a->vendor_id,a->has_vendor_id!=0,a->product_id,a->has_product_id!=0,
        a->manufacturer,a->description,&hint):MEMS_MANAGER_ADAPTER_CONFIGURED;
    a->prefers_kline_first=(uint8_t)hint;
}
static bool append(adapter_list *l,const mems_manager_serial_adapter *a)
{
    size_t i;
    if(l->only_port&&strcmp(l->only_port,a->port)!=0)return true;
    for(i=0;i<l->count;++i)if(strcmp(l->items[i].port,a->port)==0){
        /* SetupAPI metadata takes precedence over a generic DOS alias. */
        mems_manager_serial_adapter *old=&l->items[i];
        if(!old->description[0]&&a->description[0])memcpy(old->description,a->description,sizeof(old->description));
        if(!old->manufacturer[0]&&a->manufacturer[0])memcpy(old->manufacturer,a->manufacturer,sizeof(old->manufacturer));
        if(a->has_vendor_id && (!old->has_vendor_id ||
            (!old->has_product_id && a->has_product_id && old->vendor_id==a->vendor_id))){
            old->vendor_id=a->vendor_id;old->has_vendor_id=1;
            old->product_id=a->product_id;old->has_product_id=a->has_product_id;
        }
        if(a->detected_by_system)old->detected_by_system=1;
        classify(old);
        return true;
    }
    if(l->count==l->capacity){
        /* Exact lookup uses caller-local storage for one canonical port.
         * A duplicate merges above; never realloc a borrowed buffer. */
        if(l->only_port)return false;
        size_t next=l->capacity?l->capacity*2:16;
        mems_manager_serial_adapter *tmp;
        if(next<l->capacity||next>SIZE_MAX/sizeof(*tmp))return false;
        tmp=(mems_manager_serial_adapter*)realloc(l->items,next*sizeof(*tmp));
        if(!tmp)return false;
        l->items=tmp;l->capacity=next;
    }
    l->items[l->count++]=*a;return true;
}
static bool make_adapter(const char *port,bool detected,mems_manager_serial_adapter *a)
{
    memset(a,0,sizeof(*a));
    if(!normalize(port,a->port))return false;
    snprintf(a->device_path,sizeof(a->device_path),"\\\\.\\%s",a->port);
    a->detected_by_system=(uint8_t)detected;classify(a);return true;
}
/* Read optional metadata at its actual size. The extra terminating
 * wchar_t is private storage, not evidence of an OS-supplied terminator.
 * Consumers validate the returned span before parsing. */
static wchar_t* property(HDEVINFO set,SP_DEVINFO_DATA *dev,DWORD which,DWORD expected,size_t* count)
{
    DWORD bytes=0,type=0;
    wchar_t* buf=NULL;
    *count=0;
    if(SetupDiGetDeviceRegistryPropertyW(set,dev,which,&type,NULL,0,&bytes)||
       GetLastError()!=ERROR_INSUFFICIENT_BUFFER)return NULL;
    for(;;){
        if(!bytes||bytes%sizeof(wchar_t)||(uint64_t)bytes>SIZE_MAX-sizeof(wchar_t))break;
        wchar_t* next=(wchar_t*)realloc(buf,(size_t)bytes+sizeof(wchar_t));
        if(!next)break;
        buf=next;
        DWORD actual=0;
        if(SetupDiGetDeviceRegistryPropertyW(set,dev,which,&type,(PBYTE)buf,bytes,&actual)){
            if(type!=expected||actual>bytes||actual%sizeof(wchar_t))break;
            *count=actual/sizeof(wchar_t);buf[*count]=0;
            return buf;
        }
        if(GetLastError()!=ERROR_INSUFFICIENT_BUFFER||actual<=bytes)break;
        bytes=actual;
    }
    free(buf);return NULL;
}
static bool text_span(const wchar_t* buf,size_t count)
{
    if(!buf||!count)return false;
    const wchar_t* end=wmemchr(buf,0,count);
    if(!end)return false;
    for(size_t i=(size_t)(end-buf);i<count;++i)if(buf[i])return false;
    return true;
}
static void absorb_hardware_ids(mems_manager_serial_adapter* a,const wchar_t* buf,size_t count)
{
    if(!buf)return;
    for(size_t i=0;i<count;){
        const wchar_t* end=wmemchr(buf+i,0,count-i);
        if(!end||end==buf+i)break;
        absorb_ids(a,buf+i);
        i=(size_t)(end-buf)+1;
    }
}
static void text_property(HDEVINFO set,SP_DEVINFO_DATA* dev,DWORD which,char* out,size_t capacity)
{
    size_t count=0;
    wchar_t* buf=property(set,dev,which,REG_SZ,&count);
    if(text_span(buf,count))utf8(buf,out,capacity);
    free(buf);
}
static void absorb_device_id(mems_manager_serial_adapter* a,DEVINST node)
{
    ULONG chars=0;
    if(CM_Get_Device_ID_Size(&chars,node,0)!=CR_SUCCESS||
       chars==ULONG_MAX||(uint64_t)chars+1u>SIZE_MAX/sizeof(wchar_t))return;
    wchar_t* buf=(wchar_t*)malloc(((size_t)chars+1u)*sizeof(*buf));
    if(!buf)return;
    if(CM_Get_Device_IDW(node,buf,chars+1u,0)==CR_SUCCESS&&
       wmemchr(buf,0,(size_t)chars+1u))absorb_ids(a,buf);
    free(buf);
}
static bool enumerate_setup(adapter_list *l,bool *success)
{
    HDEVINFO set=SetupDiGetClassDevsW(&ports_class,NULL,NULL,DIGCF_PRESENT);
    DWORD i;
    *success=false;
    if(set==INVALID_HANDLE_VALUE)return true; /* DOS fallback still available. */
    for(i=0;;++i){
        SP_DEVINFO_DATA dev;
        HKEY key;
        char port[16];
        mems_manager_serial_adapter a;
        memset(&dev,0,sizeof(dev));dev.cbSize=sizeof(dev);
        if(!SetupDiEnumDeviceInfo(set,i,&dev)){
            *success=GetLastError()==ERROR_NO_MORE_ITEMS;
            break;
        }
        key=SetupDiOpenDevRegKey(set,&dev,DICS_FLAG_GLOBAL,0,DIREG_DEV,KEY_QUERY_VALUE);
        if(key==INVALID_HANDLE_VALUE)continue;
        const bool valid_port=read_registry_port(key,port);
        RegCloseKey(key);
        if(!valid_port)continue;
        if(l->only_port&&strcmp(l->only_port,port)!=0)continue;
        if(!make_adapter(port,true,&a))continue;
        text_property(set,&dev,SPDRP_FRIENDLYNAME,a.description,sizeof(a.description));
        if(!a.description[0])text_property(set,&dev,SPDRP_DEVICEDESC,a.description,sizeof(a.description));
        text_property(set,&dev,SPDRP_MFG,a.manufacturer,sizeof(a.manufacturer));
        size_t id_count=0;
        wchar_t* ids=property(set,&dev,SPDRP_HARDWAREID,REG_MULTI_SZ,&id_count);
        absorb_hardware_ids(&a,ids,id_count);
        free(ids);
        /* FTDI bus children may expose VID/PID only in the device ancestry. */
        DEVINST node=dev.DevInst;
        for(unsigned depth=0;depth<6&&!a.has_product_id;++depth){
            absorb_device_id(&a,node);
            /* Stop after the device and immediate bus parents; don't assign a hub ID. */
            if(depth>=1 || (!a.has_vendor_id && !labelled(a.manufacturer,a.description,"FTDI") &&
                !labelled(a.manufacturer,a.description,"FT232")) ||
                CM_Get_Parent(&node,node,0)!=CR_SUCCESS)break;
        }
        classify(&a);
        if(!append(l,&a)){SetupDiDestroyDeviceInfoList(set);return false;}
    }
    SetupDiDestroyDeviceInfoList(set);return true;
}
/* Validate the bounded MULTI_SZ and separately return the complete
 * prefix. An incomplete final name cannot erase independently terminated
 * names. Never interpret bytes after the first empty terminator. */
static bool dos_names_prefix(const wchar_t *buf,size_t count,size_t* prefix)
{
    size_t at=0;
    *prefix=0;
    if(!buf||!count)return false;
    while(at<count){
        const wchar_t *end=wmemchr(buf+at,L'\0',count-at);
        if(!end)return false;
        if(end==buf+at){
            for(size_t i=at+1;i<count;++i)if(buf[i])return false;
            return true;
        }
        at=(size_t)(end-buf)+1;
        *prefix=at;
    }
    return true;
}
static bool absorb_dos_names(adapter_list* l,const wchar_t* buf,size_t count,bool* complete)
{
    size_t prefix=0;
    *complete=dos_names_prefix(buf,count,&prefix);
    for(size_t at=0;at<prefix;){
        /* dos_names_prefix proved a terminator inside this range. */
        const wchar_t* p=buf+at;
        char port[16];mems_manager_serial_adapter a;
        if(normalize_wide_port(p,port)&&make_adapter(port,true,&a)&&!append(l,&a))return false;
        at+=wcslen(p)+1u;
    }
    return true;
}
/* QueryDosDevice takes a DWORD count of wchar_t. Grow only up to the
 * actual API and address-space limits, not a fixed metadata quota. */
static bool grow_dos_capacity(DWORD capacity,DWORD *next)
{
    const uint64_t address_limit=(uint64_t)(SIZE_MAX/sizeof(wchar_t));
    const uint64_t limit=address_limit<UINT32_MAX?address_limit:UINT32_MAX;
    if(!next||!capacity||(uint64_t)capacity>=limit)return false;
    const uint64_t doubled=(uint64_t)capacity*2u;
    *next=(DWORD)(doubled<limit?doubled:limit);
    return true;
}
static bool enumerate_dos(adapter_list *l,bool *success)
{
    DWORD capacity=4096,got=0;
    wchar_t *buf=NULL;
    *success=false;
    for(;;){
        wchar_t *tmp=(wchar_t*)realloc(buf,(size_t)capacity*sizeof(*tmp));
        if(!tmp){free(buf);return false;}buf=tmp;
        got=QueryDosDeviceW(NULL,buf,capacity);
        if(got)break;
        if(GetLastError()!=ERROR_INSUFFICIENT_BUFFER){free(buf);return true;}
        DWORD next;
        if(!grow_dos_capacity(capacity,&next)){free(buf);return false;}
        capacity=next;
    }
    if(got>capacity){free(buf);return true;}
    const bool ok=absorb_dos_names(l,buf,got,success);
    free(buf);return ok;
}
static int port_compare(const void *p,const void *q)
{
    const mems_manager_serial_adapter *a=(const mems_manager_serial_adapter*)p,*b=(const mems_manager_serial_adapter*)q;
    long x=strtol(a->port+3,NULL,10),y=strtol(b->port+3,NULL,10);
    return x<y?-1:x>y?1:0;
}
static bool order(adapter_list *l,const char *preferred)
{
    char port[16];size_t i;mems_manager_serial_adapter a;
    if(l->count>1)qsort(l->items,l->count,sizeof(*l->items),port_compare);
    if(!normalize(preferred,port))return true;
    for(i=0;i<l->count;++i)if(strcmp(l->items[i].port,port)==0)break;
    if(i==l->count){
        if(!make_adapter(port,false,&a)||!append(l,&a))return false;
    }
    a=l->items[i];
    if(i)memmove(l->items+1,l->items,i*sizeof(*l->items));
    l->items[0]=a;return true;
}
static bool finish_snapshot(adapter_list *l,const char *preferred,bool setup,bool dos)
{
    if(!setup&&!dos&&!l->count){
        char port[16];
        /* No confirmed entries and neither enumerator completed. Only an
         * explicitly configured port can still be returned. */
        if(!normalize(preferred,port))return false;
    }
    /* SetupAPI may have returned individually valid devices before an
     * enumeration error. Preserve them even if DOS enumeration fails.
     * Each row's detected_by_system describes that row, not completeness. */
    return order(l,preferred);
}
static bool snapshot(adapter_list *l,const char *preferred)
{
    bool setup=false,dos=false;
    if(!enumerate_setup(l,&setup)||!enumerate_dos(l,&dos))return false;
    return finish_snapshot(l,preferred,setup,dos);
}
bool mems_manager_list_serial_adapters(const char *preferred_device,
    mems_manager_serial_adapter *out,size_t capacity,size_t *total)
{
    adapter_list l={0};size_t n;
    if(!total||(!out&&capacity))return false;
    *total=0;
    if(!snapshot(&l,preferred_device)){free(l.items);return false;}
    n=l.count<capacity?l.count:capacity;
    if(n)memcpy(out,l.items,n*sizeof(*out));
    *total=l.count;free(l.items);return true;
}
typedef bool (*adapter_enumerator)(adapter_list*,bool*);
static bool lookup_adapter(const char* port,mems_manager_serial_adapter* out,
    adapter_enumerator setup_scan,adapter_enumerator dos_scan)
{
    mems_manager_serial_adapter row={0};
    adapter_list l={0};
    bool setup=false,dos=false;
    l.items=&row;l.capacity=1;l.only_port=port;
    /* The requested port's own evidence is sufficient for a lookup.
     * Unrelated devices need no list storage or metadata allocations.
     * Try both sources even after one fails; merge confirmed metadata.
     * Do not fabricate a configured fallback for this OS lookup. */
    (void)setup_scan(&l,&setup);
    (void)dos_scan(&l,&dos);
    if(l.count!=1||!row.detected_by_system||strcmp(row.port,port)!=0)return false;
    *out=row;return true;
}
bool mems_manager_get_adapter_details(const char *device,mems_manager_serial_adapter *out)
{
    char port[16];
    if(!out||!normalize(device,port))return false;
    return lookup_adapter(port,out,enumerate_setup,enumerate_dos);
}
