#include "mode4_transport_internal.h"

mems_diagnostic_result mems_manager_mode4_read_ram(mems_info* info,bool local_echo,
    const mems_mode4_read_request* requests,size_t count,uint16_t* values,size_t capacity,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_mode4_read_request input[MEMS_MODE4_MAX_READS];
    uint16_t output[MEMS_MODE4_MAX_READS];
    COMMTIMEOUTS saved,temporary={0};
    memory_transport t={info,local_echo,cancel,user};
    mems_diagnostic_result r=MEMS_DIAG_IO_FAILED;
    bool attempted=false,selected=false;
    uint8_t block=0;
    if(!info||!requests||!values||!count||count>MEMS_MODE4_MAX_READS||capacity<count)
        return MEMS_DIAG_INVALID;
    memcpy(input,requests,count*sizeof(*requests));
    for(size_t i=0;i<count;++i)
        if((input[i].width!=1u&&input[i].width!=2u)||
           (input[i].width==2u&&(input[i].address&1u)))return MEMS_DIAG_INVALID;
    if(cancelled(&t))return MEMS_DIAG_CANCELLED;
    if(!mems_lock(info))return MEMS_DIAG_IO_FAILED;
    if(!mems_is_connected(info)||!GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=1;
    temporary.ReadTotalTimeoutConstant=12;
    temporary.WriteTotalTimeoutConstant=60;
    if(SetCommTimeouts(info->sd,&temporary)){
        r=mode(&t,0x50u);
        if(r==MEMS_DIAG_OK){
            attempted=true;
            r=exchange(&t,0xF5u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x14u);
            if(r==MEMS_DIAG_OK)r=exchange(&t,0xC4u,NULL,0,true,false);
            if(r==MEMS_DIAG_OK)r=mode(&t,0x1Eu);
        }
        const ULONGLONG sampling_start=GetTickCount64();
        for(size_t i=0;r==MEMS_DIAG_OK&&i<count;++i){
            const uint8_t wanted=(uint8_t)(input[i].address>>8);
            uint8_t raw[2];
            if(GetTickCount64()-sampling_start>=2000u){r=MEMS_DIAG_TIMEOUT;break;}
            if(!selected||wanted!=block){
                r=exchange(&t,0xDCu,NULL,0,false,false);
                if(r==MEMS_DIAG_OK)r=exchange(&t,wanted,NULL,0,false,false);
                if(r!=MEMS_DIAG_OK)break;
                block=wanted;selected=true;
            }
            r=exchange(&t,(uint8_t)((input[i].address&0xFFu)>>1),raw,2,false,true);
            if(r==MEMS_DIAG_OK){
                const uint16_t word=(uint16_t)(raw[0]|((uint16_t)raw[1]<<8));
                output[i]=input[i].width==2u?word:(uint16_t)((word>>((input[i].address&1u)*8u))&0xFFu);
            }
        }
        if(r==MEMS_DIAG_OK&&cancelled(&t))r=MEMS_DIAG_CANCELLED;
        if(attempted&&restore(&t)!=MEMS_DIAG_OK)r=MEMS_DIAG_RESTORE_FAILED;
    }
    if(!SetCommTimeouts(info->sd,&saved))r=MEMS_DIAG_RESTORE_FAILED;
    if(r==MEMS_DIAG_OK&&cancel&&cancel(user))r=MEMS_DIAG_CANCELLED;
    if(r==MEMS_DIAG_OK)memmove(values,output,count*sizeof(*values));
done:
    mems_unlock(info);
    return r;
}
