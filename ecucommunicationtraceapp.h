#pragma once
// Application-only adapter. The C header and the native DLL are unchanged.
#define ecu_trace_bytes ecu_trace_bytes_direct
#define ecu_trace_read_file ecu_trace_read_file_direct
#define ecu_trace_write_file ecu_trace_write_file_direct
#include "ecucommunicationtraceio.h"
#undef ecu_trace_bytes
#undef ecu_trace_read_file
#undef ecu_trace_write_file
#include "sessionbufferedwriter.h"
#ifdef _WIN32
static inline void ecu_trace_bytes(const char *direction,const uint8_t *bytes,size_t size){
    if(!bytes||!size)return;
    wchar_t path[4096];
    const DWORD n=GetEnvironmentVariableW(L"ECU_MEMS_COMM_TRACE_FILE",path,4096);
    if(!n||n>=4096)return;
    SYSTEMTIME t;GetLocalTime(&t);
    QByteArray lines;
    for(size_t offset=0;offset<size;offset+=96){
        const size_t k=size-offset>96?96:size-offset;
        char line[420];
        int used=snprintf(line,sizeof(line),"%04u-%02u-%02u %02u:%02u:%02u.%03u | %s |",
            (unsigned)t.wYear,(unsigned)t.wMonth,(unsigned)t.wDay,(unsigned)t.wHour,
            (unsigned)t.wMinute,(unsigned)t.wSecond,(unsigned)t.wMilliseconds,direction);
        if(used<0||used>=400)break;
        for(size_t i=0;i<k;++i)
            used+=snprintf(line+used,sizeof(line)-(size_t)used," %02X",(unsigned)bytes[offset+i]);
        line[used++]='\r';line[used++]='\n';
        lines.append(line,used);
    }
    if(!SessionBufferedWriter::instance().trace(QString::fromWCharArray(path,int(n)),lines,[&]{
        ecu_trace_bytes_direct(direction,bytes,size);
    }))qCritical()<<"Session TX/RX buffer could not accept data";
}
static inline BOOL ecu_trace_read_file(HANDLE h,LPVOID bytes,DWORD qty,LPDWORD got,LPOVERLAPPED ov){
    const BOOL ok=::ReadFile(h,bytes,qty,got,ov);
    if(ok&&bytes&&got&&*got)ecu_trace_bytes("RX",(const uint8_t*)bytes,*got);
    return ok;
}
static inline BOOL ecu_trace_write_file(HANDLE h,LPCVOID bytes,DWORD qty,LPDWORD got,LPOVERLAPPED ov){
    const BOOL ok=::WriteFile(h,bytes,qty,got,ov);
    if(bytes&&got&&*got)ecu_trace_bytes("TX",(const uint8_t*)bytes,*got);
    return ok;
}
#else
static inline void ecu_trace_bytes(const char *dir,const uint8_t *data,size_t n){
    ecu_trace_bytes_direct(dir,data,n);
}
#endif
