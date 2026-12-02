#include "rosco.h"
#include "mems19_recovery_internal.h"

#if defined(ROSCO_BUILD_DLL) && !defined(_M_X64) && !defined(__x86_64__) && !defined(_M_IX86) && !defined(__i386__)
#error "The native DLL requires AMD64 or x86 (not ARM)."
#endif

void mems_init(mems_info* info)
{
    if (!info)
        return;

    info->sd = INVALID_HANDLE_VALUE;
    info->mutex = CreateMutexA(NULL, FALSE, NULL);
}

void mems_cleanup(mems_info* info)
{
    if (!info)
        return;

    if (mems_is_connected(info))
    {
        CloseHandle(info->sd);
        mems_internal_recovery_closed(info);
        info->sd = INVALID_HANDLE_VALUE;
    }

    if (info->mutex)
    {
        CloseHandle(info->mutex);
        info->mutex = NULL;
    }
}

librosco_version mems_get_lib_version(void)
{
    librosco_version ver;
    ver.major = LIBROSCO_VER_MAJOR;
    ver.minor = LIBROSCO_VER_MINOR;
    ver.patch = LIBROSCO_VER_PATCH;
    return ver;
}

void mems_disconnect(mems_info* info)
{
    if (!info || !info->mutex)
        return;

    if (mems_lock(info))
    {
        if (mems_is_connected(info))
        {
            CloseHandle(info->sd);
            mems_internal_recovery_closed(info);
            info->sd = INVALID_HANDLE_VALUE;
        }
        mems_unlock(info);
    }
}

bool mems_connect(mems_info* info, const char* devPath)
{
    bool result = false;

    if (!info || !info->mutex || !devPath || !devPath[0])
        return false;

    if (mems_lock(info))
    {
        result = mems_is_connected(info) || mems_openserial(info, devPath);
        mems_unlock(info);
    }

    return result;
}

static bool openserial_locked(mems_info* info, const char* devPath)
{
    DCB dcb;
    COMMTIMEOUTS commTimeouts;
    bool retVal = false;

    if (!info || !devPath || !devPath[0] || mems_is_connected(info))
        return false;

    info->sd = CreateFileA(devPath,
                           GENERIC_READ | GENERIC_WRITE,
                           0,
                           NULL,
                           OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL,
                           NULL);

    if (!mems_is_connected(info)) {
        info->sd=INVALID_HANDLE_VALUE;
        return false;
    }

    ZeroMemory(&dcb, sizeof(dcb));
    dcb.DCBlength = sizeof(dcb);

    if (GetCommState(info->sd, &dcb) == TRUE)
    {
        dcb.BaudRate = CBR_9600;
        dcb.fBinary = TRUE;
        dcb.fParity = FALSE;
        dcb.fOutxCtsFlow = FALSE;
        dcb.fOutxDsrFlow = FALSE;
        dcb.fDtrControl = DTR_CONTROL_DISABLE;
        dcb.fRtsControl = RTS_CONTROL_DISABLE;
        dcb.fOutX = FALSE;
        dcb.fInX = FALSE;
        dcb.fNull = FALSE;
        dcb.fErrorChar = FALSE;
        dcb.fAbortOnError = FALSE;
        dcb.fDsrSensitivity = FALSE;
        dcb.ByteSize = 8;
        dcb.Parity = NOPARITY;
        dcb.StopBits = ONESTOPBIT;

        if (SetCommState(info->sd, &dcb) == TRUE &&
            GetCommTimeouts(info->sd, &commTimeouts) == TRUE)
        {
            commTimeouts.ReadIntervalTimeout = 100;
            commTimeouts.ReadTotalTimeoutMultiplier = 0;
            commTimeouts.ReadTotalTimeoutConstant = 100;
            commTimeouts.WriteTotalTimeoutConstant = 100;
            commTimeouts.WriteTotalTimeoutMultiplier = 2;

            if (SetCommTimeouts(info->sd, &commTimeouts) == TRUE)
                retVal = true;
        }
    }

    if (!retVal)
    {
        CloseHandle(info->sd);
        info->sd = INVALID_HANDLE_VALUE;
    }

    if(retVal)mems_internal_recovery_open(info,devPath);
    return retVal;
}

/* Direct callers share the same recursive mutex as mems_connect(). */
bool mems_openserial(mems_info* info, const char* devPath)
{
    bool ok;
    if(!info||!devPath||!devPath[0]||!mems_lock(info))return false;
    ok=openserial_locked(info,devPath);
    mems_unlock(info);
    return ok;
}

bool mems_is_connected(mems_info* info)
{
    return info && info->sd != NULL && info->sd != INVALID_HANDLE_VALUE;
}
