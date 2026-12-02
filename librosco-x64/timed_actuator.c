#include "timed_actuator.h"

/* Pairs from Session 298 actuatorOnOffDelayTest, never infer arbitrary
 * START/STOP pairs by subtracting an offset. */
static bool stop_command(uint8_t on,uint8_t* off)
{
    switch(on){
    case 0x11u:*off=0x01u;return true;
    case 0x12u:*off=0x02u;return true;
    case 0x13u:*off=0x03u;return true;
    case 0x18u:*off=0x08u;return true;
    case 0x19u:*off=0x09u;return true;
    case 0x1Bu:*off=0x0Bu;return true;
    case 0x1Du:*off=0x0Du;return true;
    case 0x1Eu:*off=0x0Eu;return true;
    case 0x6Fu:*off=0x67u;return true;
    default:return false;
    }
}
static bool stopped(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel&&cancel(user);
}
static bool actuator(mems_info* info,bool kline,bool echo,uint8_t command,uint8_t* reply)
{
    return kline?mems_command_kline19(info,command,echo,reply):
                 mems_test_actuator(info,(actuator_cmd)command,reply);
}
mems_diagnostic_result mems_manager_rosco_timed_actuator(
    mems_info* info,bool kline,bool local_echo,uint8_t on_command,
    uint32_t duration_ms,mems_timed_actuator_result* output,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_timed_actuator_result result={0};
    mems_diagnostic_result status;
    uint8_t off=0,mode=0,reply=0;
    if(!info||!output||(!kline&&local_echo)||duration_ms==0u||duration_ms>1000u||
       !stop_command(on_command,&off))return MEMS_DIAG_INVALID;
    if(stopped(cancel,user)){*output=result;return MEMS_DIAG_CANCELLED;}
    if(!mems_lock(info)){*output=result;return MEMS_DIAG_IO_FAILED;}
    status=mems_manager_rosco_read_f0(info,local_echo,&mode,cancel,user);
    if(status!=MEMS_DIAG_OK)goto done;
    if(mode!=0x50u){status=MEMS_DIAG_WRONG_MODE;goto done;}
    if(stopped(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    result.start_attempted=1u;
    if(actuator(info,kline,local_echo,on_command,&reply)){
        result.start_received=1u;result.start_reply=reply;
        const ULONGLONG began=GetTickCount64();
        status=MEMS_DIAG_OK;
        for(;;){
            /* Remember cancellation once observed. A pulse from the caller
             * must not disappear during the mandatory OFF exchange. */
            if(stopped(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
            const ULONGLONG elapsed=GetTickCount64()-began;
            if(elapsed>=duration_ms)break;
            const DWORD left=(DWORD)(duration_ms-elapsed);
            Sleep(left<10u?left:10u);
        }
    }else status=MEMS_DIAG_IO_FAILED;
    /* A failed start response may mean the ECU has already activated it.
     * Always request the matched OFF, even on cancellation or I/O failure. */
    result.stop_attempted=1u;
    if(actuator(info,kline,local_echo,off,&reply)){
        result.stop_received=1u;result.stop_reply=reply;
    }else status=MEMS_DIAG_RESTORE_FAILED;
    if(status==MEMS_DIAG_OK&&stopped(cancel,user))status=MEMS_DIAG_CANCELLED;
done:
    mems_unlock(info);
    *output=result;
    return status;
}
