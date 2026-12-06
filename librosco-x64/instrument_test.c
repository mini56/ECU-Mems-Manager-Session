#include "instrument_test.h"

/* Safety is evaluated from the current ordinary-frame sample on the
 * compatible instrument path, never from firmware catalogue membership. */

static bool cancelled(mems_diagnostic_cancel_fn cancel,void* user)
{
    return cancel&&cancel(user);
}
static bool send_ack(mems_info* info,bool kline,bool echo,uint8_t cmd)
{
    uint8_t reply=0xFFu;
    const bool ok=kline?mems_command_kline19(info,cmd,echo,&reply):
        mems_test_actuator(info,(actuator_cmd)cmd,&reply);
    return ok&&reply==0u;
}
static mems_diagnostic_result safe_sample(mems_info* info,bool kline,bool echo)
{
    mems_raw_frames raw;
    const ULONGLONG start=GetTickCount64();
    if(!mems_read_frames(info,kline,echo,&raw))return MEMS_DIAG_IO_FAILED;
    if(GetTickCount64()-start>400u)return MEMS_DIAG_TIMEOUT;
    if(raw.frame80[0]<26u||raw.frame7d[0]<2u)return MEMS_DIAG_BAD_REPLY;
    const bool alternate_ignition=kline&&raw.frame7d[1]==64u;
    const bool have_off=raw.frame80[0]>=28u;
    /* The historical direct ignition-on byte 01 is sufficient when the
     * independent OFF field is absent. The alternate mask still requires
     * the complementary field. When the OFF field is present on the
     * compatible instrument path, do not ignore inconsistent or
     * unqualified safety evidence merely because the ECU has no name. */
    if(alternate_ignition&&!have_off)return MEMS_DIAG_BAD_REPLY;
    if(raw.frame80[1]||raw.frame80[2]||raw.frame80[25]||
       (raw.frame7d[1]!=1u&&!alternate_ignition)||
       (have_off&&raw.frame80[27]!=0u))return MEMS_DIAG_INVALID;
    return MEMS_DIAG_OK;
}
mems_diagnostic_result mems_manager_rosco_test_rpm_gauge(
    mems_info* info,bool kline,bool local_echo,const char* firmware,size_t length,
    uint32_t identity,uint8_t action,bool no_other_forced,
    mems_instrument_report* report,mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_instrument_report r={0};
    mems_diagnostic_result status=MEMS_DIAG_INVALID;
    bool close_link=false;
    uint8_t mode=0;
    /* Retain the public ABI. Optional identity metadata is not read,
     * validated, or used to select a different safety policy. */
    (void)firmware;(void)length;(void)identity;
    if(!info||!report||!no_other_forced||(!kline&&local_echo)||
       action<1u||action>3u||kline!=(action==MEMS_INSTRUMENT_TACHOMETER))return status;
    if(cancelled(cancel,user)){*report=r;return MEMS_DIAG_CANCELLED;}
    if(!mems_lock(info)){*report=r;return MEMS_DIAG_IO_FAILED;}
    status=mems_manager_rosco_read_f0(info,local_echo,&mode,cancel,user);
    if(status!=MEMS_DIAG_OK){close_link=status==MEMS_DIAG_RESTORE_FAILED;goto done;}
    if(mode!=0x50u){status=MEMS_DIAG_WRONG_MODE;goto done;}
    if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    status=safe_sample(info,kline,local_echo);
    if(status!=MEMS_DIAG_OK)goto done;
    ++r.safe_samples;
    if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;goto done;}
    const uint8_t command=action==MEMS_INSTRUMENT_GAUGE_MIN?0x00u:action==MEMS_INSTRUMENT_GAUGE_MAX?0x10u:0x6Bu;
    const ULONGLONG start=GetTickCount64();
    r.start_attempted=1u;
    r.start_ack=send_ack(info,kline,local_echo,command);
    if(!r.start_ack){status=MEMS_DIAG_IO_FAILED;close_link=true;}
    else for(;;){
        if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        const ULONGLONG elapsed=GetTickCount64()-start;
        if(elapsed>=1500u)break;
        /* Bound idle time; read again before allowing continued force. */
        const DWORD delay=(DWORD)(1500u-elapsed);
        Sleep(delay>50u?50u:delay);
        if(cancelled(cancel,user)){status=MEMS_DIAG_CANCELLED;break;}
        if(GetTickCount64()-start>=1500u)break;
        status=safe_sample(info,kline,local_echo);
        if(status!=MEMS_DIAG_OK){close_link=status!=MEMS_DIAG_INVALID;break;}
        ++r.safe_samples;
    }
    r.stop_attempted=1u;
    r.stop_ack=send_ack(info,kline,local_echo,0xF4u);
    if(!r.stop_ack){status=MEMS_DIAG_RESTORE_FAILED;close_link=true;}
    else if(status==MEMS_DIAG_OK&&cancelled(cancel,user))status=MEMS_DIAG_CANCELLED;
done:
    if(close_link){mems_disconnect(info);r.disconnected=!mems_is_connected(info);}
    mems_unlock(info);
    *report=r;
    return status;
}
