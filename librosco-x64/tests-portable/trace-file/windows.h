#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
typedef void* HANDLE;
typedef uint32_t DWORD;
typedef int BOOL;
typedef struct { unsigned short wYear,wMonth,wDayOfWeek,wDay,wHour,wMinute,wSecond,wMilliseconds; } SYSTEMTIME;
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#define FILE_APPEND_DATA 4
#define FILE_SHARE_READ 1
#define FILE_SHARE_WRITE 2
#define FILE_SHARE_DELETE 4
#define OPEN_EXISTING 3
#define FILE_ATTRIBUTE_NORMAL 128
DWORD GetEnvironmentVariableW(const wchar_t*,wchar_t*,DWORD);
HANDLE CreateFileW(const wchar_t*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
void GetLocalTime(SYSTEMTIME*);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
BOOL CloseHandle(HANDLE);
