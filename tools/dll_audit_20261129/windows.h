#ifndef AUDIT_WINDOWS_H
#define AUDIT_WINDOWS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
typedef void *HANDLE;
typedef unsigned long DWORD;
typedef int BOOL;
#define TRUE 1
#define FALSE 0
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define WAIT_OBJECT_0 0
#define WAIT_ABANDONED 0x80
#define WAIT_TIMEOUT 258
#define INFINITE 0xffffffffUL
#define GENERIC_READ 1
#define GENERIC_WRITE 2
#define OPEN_EXISTING 3
#define FILE_ATTRIBUTE_NORMAL 0
#define CBR_9600 9600
#define DTR_CONTROL_DISABLE 0
#define RTS_CONTROL_DISABLE 0
#define NOPARITY 0
#define ONESTOPBIT 0
#define ZeroMemory(p,n) memset(p,0,n)
typedef struct {DWORD DCBlength,BaudRate; unsigned fBinary,fParity,fOutxCtsFlow,fOutxDsrFlow,fDtrControl,fRtsControl,fOutX,fInX,ByteSize,Parity,StopBits,fNull,fErrorChar,fAbortOnError,fDsrSensitivity;} DCB;
typedef struct {DWORD ReadIntervalTimeout,ReadTotalTimeoutMultiplier,ReadTotalTimeoutConstant,WriteTotalTimeoutMultiplier,WriteTotalTimeoutConstant;} COMMTIMEOUTS;
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
HANDLE CreateMutexA(void*,BOOL,const char*);
DWORD WaitForSingleObject(HANDLE,DWORD);
BOOL ReleaseMutex(HANDLE);
BOOL CloseHandle(HANDLE);
HANDLE CreateFileA(const char*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
BOOL GetCommState(HANDLE,DCB*);
BOOL SetCommState(HANDLE,DCB*);
BOOL GetCommTimeouts(HANDLE,COMMTIMEOUTS*);
BOOL SetCommTimeouts(HANDLE,COMMTIMEOUTS*);
#endif
