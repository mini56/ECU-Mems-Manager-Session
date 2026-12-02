#ifndef ECU_COMMUNICATION_TRACE_IO_H
#define ECU_COMMUNICATION_TRACE_IO_H
/* Win32 raw-byte recorder; never modifies serial commands or replies. */
#include <stdint.h>
#include <stddef.h>
#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static inline void ecu_trace_bytes(const char *direction,const uint8_t *bytes,size_t size)
{
    if(!bytes||!size||!direction)return;
    /* Only the two actual wire directions are valid record labels. */
    if(!((direction[0]=='T'||direction[0]=='R')&&direction[1]=='X'&&direction[2]=='\0'))return;
    /* Query the actual required buffer, not an arbitrary path ceiling.
     * If the environment changes between calls, grow and retry. */
    DWORD capacity=GetEnvironmentVariableW(L"ECU_MEMS_COMM_TRACE_FILE",NULL,0);
    wchar_t* path=NULL;
    for(;;){
        if(!capacity||(uint64_t)capacity>SIZE_MAX/sizeof(*path)){free(path);return;}
        wchar_t* next=(wchar_t*)realloc(path,(size_t)capacity*sizeof(*path));
        if(!next){free(path);return;}path=next;
        const DWORD n=GetEnvironmentVariableW(L"ECU_MEMS_COMM_TRACE_FILE",path,capacity);
        if(!n){free(path);return;}
        if(n<capacity)break;
        if(n==capacity){free(path);return;} /* non-growing inconsistent API result */
        capacity=n;
    }
    HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    free(path);
    if(f==INVALID_HANDLE_VALUE)return;
    SYSTEMTIME t;GetLocalTime(&t);
    for(size_t offset=0;offset<size;){
        size_t k=size-offset>96?96:size-offset;
        char line[420];
        int used=snprintf(line,sizeof(line),"%04u-%02u-%02u %02u:%02u:%02u.%03u | %s |",
            (unsigned)t.wYear,(unsigned)t.wMonth,(unsigned)t.wDay,(unsigned)t.wHour,
            (unsigned)t.wMinute,(unsigned)t.wSecond,(unsigned)t.wMilliseconds,direction);
        if(used<0||(size_t)used+3*k+2>sizeof(line))break;
        static const char hex[]="0123456789ABCDEF";
        for(size_t i=0;i<k;++i){
            const uint8_t byte=bytes[offset+i];
            line[used++]=' ';line[used++]=hex[byte>>4];line[used++]=hex[byte&15u];
        }
        line[used++]='\r';line[used++]='\n';
        DWORD written=0;
        /* Do not append later chunks after a failed or truncated record. */
        if(!WriteFile(f,line,(DWORD)used,&written,NULL)||written!=(DWORD)used)break;
        offset+=k;
    }
    CloseHandle(f);
}
#ifdef __cplusplus
static inline BOOL ecu_trace_read_file(HANDLE h,LPVOID bytes,DWORD qty,LPDWORD got,LPOVERLAPPED ov)
{
    BOOL ok=::ReadFile(h,bytes,qty,got,ov);
    if(bytes&&got&&*got&&*got<=qty)ecu_trace_bytes("RX",(const uint8_t*)bytes,*got);
    return ok;
}
static inline BOOL ecu_trace_write_file(HANDLE h,LPCVOID bytes,DWORD qty,LPDWORD got,LPOVERLAPPED ov)
{
    BOOL ok=::WriteFile(h,bytes,qty,got,ov);
    if(bytes&&got&&*got&&*got<=qty)ecu_trace_bytes("TX",(const uint8_t*)bytes,*got);
    return ok;
}
#endif
#else
static inline void ecu_trace_bytes(const char *dir,const uint8_t *data,size_t n)
{(void)dir;(void)data;(void)n;}
#endif
#endif
