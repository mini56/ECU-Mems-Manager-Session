#ifndef MEMS19_RECOVERY_INTERNAL_H
#define MEMS19_RECOVERY_INTERNAL_H
#include "rosco.h"
/* Private timing history only, never a firmware or protocol selection cache. */
void mems_internal_recovery_open(mems_info* info,const char* path);
void mems_internal_recovery_closed(mems_info* info);
DWORD mems_internal_mems19_quiet_ms(mems_info* info);
void mems_internal_mems19_begin(mems_info* info);
#endif
