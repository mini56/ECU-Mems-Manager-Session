#include "mode4_transport_internal.h"
#include <stdlib.h>

/* Both public contracts share a single acquisition engine. Historical API
 * publishes atomically; the evidence API also publishes completed prefixes. */
static mems_diagnostic_result read_ram_impl(mems_info* info,bool local_echo,
    const mems_mode4_read_request* requests,size_t count,uint16_t* values,size_t capacity,
    size_t* completed_out,mems_diagnostic_cancel_fn cancel,void* user)
{
    mems_mode4_read_request* input;
    uint16_t* output;
    COMMTIMEOUTS saved,temporary={0};
    memory_transport t={info,local_echo,cancel,user};
    mems_diagnostic_result r=MEMS_DIAG_IO_FAILED;
    size_t completed=0;
    if(!info||!requests||!values||!count||capacity<count||
       count>SIZE_MAX/sizeof(*input)||count>SIZE_MAX/sizeof(*output))return MEMS_DIAG_INVALID;
    if(completed_out)*completed_out=0;
    if(cancelled(&t))return MEMS_DIAG_CANCELLED;
    input=(mems_mode4_read_request*)malloc(count*sizeof(*input));
    /* Partial evidence has a nonoverlapping caller buffer and explicitly
     * publishes completed reads even on failure. Do not require a second
     * full-sized allocation to retain that evidence. Historical atomic
     * output still requires staging, including overlapping buffers. */
    output=completed_out?values:(uint16_t*)malloc(count*sizeof(*output));
    if(!input||!output){free(input);if(!completed_out)free(output);return r;}
    memcpy(input,requests,count*sizeof(*input));
    for(size_t i=0;i<count;++i)
        if((input[i].width!=1u&&input[i].width!=2u)||
           (input[i].width==2u&&(input[i].address&1u))){r=MEMS_DIAG_INVALID;goto release;}
    if(!mems_lock(info))goto release;
    if(!mems_is_connected(info)||!GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=1;
    temporary.ReadTotalTimeoutConstant=12;
    temporary.WriteTotalTimeoutConstant=60;
    if(SetCommTimeouts(info->sd,&temporary)){
        r=MEMS_DIAG_OK;
        while(r==MEMS_DIAG_OK&&completed<count){
            bool attempted=false,selected=false;
            uint8_t block=0;
            const size_t before=completed;
            t.cancel=cancel;
            r=mode(&t,0x50u);
            if(r==MEMS_DIAG_OK){
                attempted=true;
                r=exchange(&t,0xF5u,NULL,0,true,false);
                if(r==MEMS_DIAG_OK)r=mode(&t,0x14u);
                if(r==MEMS_DIAG_OK)r=exchange(&t,0xC4u,NULL,0,true,false);
                if(r==MEMS_DIAG_OK)r=mode(&t,0x1Eu);
            }
            const ULONGLONG start=GetTickCount64();
            while(r==MEMS_DIAG_OK&&completed<count&&GetTickCount64()-start<2000u){
                const mems_mode4_read_request* req=&input[completed];
                const uint8_t wanted=(uint8_t)(req->address>>8);
                uint8_t raw[2];
                if(!selected||wanted!=block){
                    r=select_read_block(&t,wanted);
                    if(r!=MEMS_DIAG_OK)break;
                    block=wanted;selected=true;
                }
                bool received=false;
                r=exchange_word(&t,(uint8_t)((req->address&255u)>>1),raw,&received);
                if(received){
                    const uint16_t word=(uint16_t)(raw[0]|((uint16_t)raw[1]<<8));
                    output[completed++]=req->width==2u?word:(uint16_t)((word>>((req->address&1u)*8u))&255u);
                }
            }
            if(r==MEMS_DIAG_OK&&cancelled(&t))r=MEMS_DIAG_CANCELLED;
            if(r==MEMS_DIAG_OK&&completed==before)r=MEMS_DIAG_TIMEOUT;
            if(attempted&&r!=MEMS_DIAG_RESTORE_FAILED&&restore(&t)!=MEMS_DIAG_OK)r=MEMS_DIAG_RESTORE_FAILED;
        }
    }
    if(!SetCommTimeouts(info->sd,&saved))r=MEMS_DIAG_RESTORE_FAILED;
    if(r==MEMS_DIAG_OK&&cancel&&cancel(user))r=MEMS_DIAG_CANCELLED;
    if(!completed_out&&r==MEMS_DIAG_OK&&completed)memmove(values,output,completed*sizeof(*values));
    if(completed_out)*completed_out=completed;
done:
    mems_unlock(info);
release:
    free(input);if(!completed_out)free(output);
    return r;
}
mems_diagnostic_result mems_manager_mode4_read_ram(mems_info* info,bool local_echo,
    const mems_mode4_read_request* requests,size_t count,uint16_t* values,size_t capacity,
    mems_diagnostic_cancel_fn cancel,void* user)
{
    return read_ram_impl(info,local_echo,requests,count,values,capacity,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_mode4_read_ram_partial(mems_info* info,bool local_echo,
    const mems_mode4_read_request* requests,size_t count,uint16_t* values,size_t capacity,
    size_t* completed,mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!completed)return MEMS_DIAG_INVALID;
    return read_ram_impl(info,local_echo,requests,count,values,capacity,completed,cancel,user);
}

static mems_diagnostic_result read_rom_impl(mems_info* info,bool local_echo,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint8_t* output,size_t capacity,size_t* completed_out,mems_diagnostic_cancel_fn cancel,void* user)
{
    COMMTIMEOUTS saved,temporary={0};
    uint8_t* staged;
    size_t completed=0;
    mems_diagnostic_result r=MEMS_DIAG_IO_FAILED;
    memory_transport t={info,local_echo,cancel,user};
    /* The wire operation reads a whole aligned word, including for a
     * single requested byte. Both bytes must be inside the qualified ROM. */
    if(!info||!output||!length||capacity<length||
       qualified_start>=qualified_end||qualified_end>0x10000u||
       address<qualified_start||address>=qualified_end||
       length>(size_t)(qualified_end-address))return MEMS_DIAG_INVALID;
    /* Only the aligned words actually requested must fit the independently
     * qualified interval. An odd boundary elsewhere cannot invalidate them.
     * Arithmetic is bounded by the validated 16-bit address space above. */
    const uint32_t first_word=address&~UINT32_C(1);
    const uint32_t last_word=(address+(uint32_t)length-1u)&~UINT32_C(1);
    if(first_word<qualified_start||last_word+2u>qualified_end)return MEMS_DIAG_INVALID;
    if(completed_out)*completed_out=0;
    if(cancelled(&t))return MEMS_DIAG_CANCELLED;
    /* Partial reads can retain each qualified word directly; the
     * historical atomic API keeps its private buffer. */
    staged=completed_out?output:(uint8_t*)malloc(length);
    if(!staged)return MEMS_DIAG_IO_FAILED;
    if(!mems_lock(info)){if(!completed_out)free(staged);return MEMS_DIAG_IO_FAILED;}
    if(!mems_is_connected(info)||!GetCommTimeouts(info->sd,&saved))goto done;
    temporary.ReadIntervalTimeout=1;
    temporary.ReadTotalTimeoutConstant=12;
    temporary.WriteTotalTimeoutConstant=60;
    if(SetCommTimeouts(info->sd,&temporary)){
        r=MEMS_DIAG_OK;
        while(r==MEMS_DIAG_OK&&completed<length){
            bool attempted=false,selected=false;
            uint8_t block=0;
            const size_t before=completed;
            t.cancel=cancel;
            r=mode(&t,0x50u);
            if(r==MEMS_DIAG_OK){
                attempted=true;
                r=exchange(&t,0xF5u,NULL,0,true,false);
                if(r==MEMS_DIAG_OK)r=mode(&t,0x14u);
                if(r==MEMS_DIAG_OK)r=exchange(&t,0xC4u,NULL,0,true,false);
                if(r==MEMS_DIAG_OK)r=mode(&t,0x1Eu);
            }
            const ULONGLONG start=GetTickCount64();
            while(r==MEMS_DIAG_OK&&completed<length&&GetTickCount64()-start<2000u){
                const uint32_t current=address+(uint32_t)completed;
                const uint8_t wanted=(uint8_t)(current>>8);
                uint8_t raw[2];
                if(!selected||wanted!=block){
                    r=select_read_block(&t,wanted);
                    if(r!=MEMS_DIAG_OK)break;
                    block=wanted;selected=true;
                }
                bool received=false;
                r=exchange_word(&t,(uint8_t)((current&0xFFu)>>1),raw,&received);
                if(!received)break;
                if(current&1u)staged[completed++]=raw[1];
                else{
                    staged[completed++]=raw[0];
                    if(completed<length)staged[completed++]=raw[1];
                }
            }
            if(r==MEMS_DIAG_OK&&cancelled(&t))r=MEMS_DIAG_CANCELLED;
            if(r==MEMS_DIAG_OK&&completed==before)r=MEMS_DIAG_TIMEOUT;
            if(attempted&&r!=MEMS_DIAG_RESTORE_FAILED&&restore(&t)!=MEMS_DIAG_OK)r=MEMS_DIAG_RESTORE_FAILED;
        }
    }
    if(!SetCommTimeouts(info->sd,&saved))r=MEMS_DIAG_RESTORE_FAILED;
    if(r==MEMS_DIAG_OK&&cancel&&cancel(user))r=MEMS_DIAG_CANCELLED;
    if(!completed_out&&r==MEMS_DIAG_OK&&completed)memmove(output,staged,completed);
    if(completed_out)*completed_out=completed;
done:
    mems_unlock(info);
    if(!completed_out)free(staged);
    return r;
}

mems_diagnostic_result mems_manager_mode4_read_rom_range(mems_info* info,bool local_echo,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint8_t* output,size_t capacity,mems_diagnostic_cancel_fn cancel,void* user)
{
    return read_rom_impl(info,local_echo,qualified_start,qualified_end,address,length,output,capacity,NULL,cancel,user);
}
mems_diagnostic_result mems_manager_mode4_read_rom_partial(mems_info* info,bool local_echo,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint8_t* output,size_t capacity,size_t* completed,mems_diagnostic_cancel_fn cancel,void* user)
{
    if(!completed)return MEMS_DIAG_INVALID;
    return read_rom_impl(info,local_echo,qualified_start,qualified_end,address,length,output,capacity,completed,cancel,user);
}
