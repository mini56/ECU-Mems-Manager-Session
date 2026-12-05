/* Included in the 2J transport so the checked exchange remains private. */
/* Only the current, fully transmitted exchange can settle an address-less
 * reply. A matching prefix alone or an old cache is never sufficient. */
static bool current_rom_reply(const mems_manager_mems2j_session* s,uint64_t before)
{
    return s->timing.sequence!=before&&s->last_reply.sequence==s->timing.sequence&&
        (s->timing.flags&MEMS_EXCHANGE_TX_COMPLETE)&&s->last_reply.terminal&&
        s->last_reply.requested_service==0x23u;
}
static bool stopped_rom_positive(const mems_manager_mems2j_session* s,uint64_t before,
    uint8_t count,const uint8_t* prefix,size_t prefix_length)
{
    return (s->last_result==MEMS_MANAGER_2J_CANCELLED||s->last_result==MEMS_MANAGER_2J_TIMEOUT)&&
        current_rom_reply(s,before)&&(s->timing.flags&MEMS_EXCHANGE_POSITIVE)&&
        s->last_reply.length==(size_t)count+1u&&prefix_length<=s->last_reply.length&&
        memcmp(s->last_reply.bytes,prefix,prefix_length)==0;
}
static bool transaction_impl(mems_manager_mems2j_session* s,
    const uint8_t* request,size_t request_length,const uint8_t* prefix,size_t prefix_length,
    uint32_t timeout_ms,uint8_t* response,size_t capacity,size_t* written,
    mems_2j_transaction_report* report,size_t minimum_reply,size_t maximum_reply)
{
    uint8_t command[5],expected[MEMS_CODEC_MAX_PAYLOAD],raw[MEMS_CODEC_MAX_PAYLOAD];
    size_t n=0;
    mems_2j_transaction_report r={MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0};
    bool allowed=false,ok=false;
    if(!report|| (s&&s->in_callback))return false;
    if(!s||!mems_manager_mems2j_is_open(s)){
        r.result=MEMS_MANAGER_2J_NOT_CONNECTED;goto finish;
    }
    if(!request||!prefix||!response||!written||!capacity||!request_length||
       request_length>sizeof(command)||!prefix_length||prefix_length>sizeof(expected)||
       !timeout_ms)goto invalid;
    memcpy(command,request,request_length);memcpy(expected,prefix,prefix_length);
    switch(command[0]){
    case 0x21u:
        allowed=request_length==2u&&prefix_length>=2u&&expected[0]==0x61u&&expected[1]==command[1];break;
    case 0x3Eu:
        allowed=request_length==1u&&expected[0]==0x7Eu;break;
    case 0x23u:
        /* Documented read-by-address request form, not a proven ECU ROM dump.
         * The caller qualifies the address, count and positive prefix. */
        allowed=request_length==5u&&command[4]>=1u&&command[4]<=32u&&
            expected[0]==0x63u&&((uint32_t)command[1]*65536u+(uint32_t)command[2]*256u+command[3]+command[4])<=0x1000000u;
        break;
    default:break;
    }
    if(!allowed||capacity<prefix_length||minimum_reply<prefix_length||
       maximum_reply<minimum_reply||maximum_reply>sizeof(raw)||capacity<minimum_reply)goto invalid;
    if(command[0]==0x23u&&s->rom_reply_uncertain){
        /* No retry or guessed drain interval can establish the address of
         * a delayed 63 payload. Re-establish the session for further 23 reads;
         * unrelated diagnostic services remain available. */
        set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,0);
        r.result=MEMS_MANAGER_2J_PROTOCOL_FAILURE;goto finish;
    }
    const uint64_t before=s->timing.sequence;
    /* Service and echoed ID identify the wire reply. Optional extra
     * prefix bytes qualify its contents, not its transport integrity.
     * Receive and retain the whole base-matching payload before applying
     * the caller's content/length contract. Never discard such a reply
     * as silence just because a data byte differs from an expectation. */
    const size_t wire_prefix_length=command[0]==0x21u?2u:1u;
    ok=exchange(s,command,request_length,expected,wire_prefix_length,timeout_ms,raw,sizeof(raw),&n);
    /* The original application contract and atomic output remain.
     * Checked API uses only the explicit caller-provided reply bounds. */
    if(ok&&(n<minimum_reply||n>maximum_reply||memcmp(raw,expected,prefix_length)!=0)){
        set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,s->last_duration);s->last_reply.call_result=MEMS_MANAGER_2J_PROTOCOL_FAILURE;ok=false;
    }
    /* A terminal negative response or a positive reply satisfying the
     * caller's contract settles this request. A capacity error after a
     * valid reply does not make the wire state uncertain. */
    if(command[0]==0x23u){
        const size_t exact=(size_t)command[4]+1u;
        const bool stopped_positive=exact>=minimum_reply&&exact<=maximum_reply&&
            stopped_rom_positive(s,before,command[4],expected,prefix_length);
        const bool stopped_negative=current_rom_reply(s,before)&&
            s->last_reply.length>=3u&&s->last_reply.bytes[0]==0x7Fu&&
            s->last_reply.bytes[1]==0x23u&&s->last_reply.bytes[2]!=0x78u;
        if((ok&&n==exact)||s->last_result==MEMS_MANAGER_2J_NEGATIVE_RESPONSE||
           stopped_positive||stopped_negative)
            s->rom_reply_uncertain=false;
    }
    if(ok&&n>capacity){set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,s->last_duration);s->last_reply.call_result=MEMS_MANAGER_2J_INVALID_ARGUMENT;ok=false;}
    if(ok){memcpy(response,raw,n);*written=n;}
    r.result=s->last_result;r.negative_response_code=s->last_negative;r.duration_ms=s->last_duration;
    goto finish;
invalid:
    set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0);
finish:
    *report=r;
    return ok;
}

bool mems_manager_mems2j_transaction(mems_manager_mems2j_session* s,
    const uint8_t* request,size_t request_length,const uint8_t* prefix,size_t prefix_length,
    uint32_t timeout_ms,uint8_t* response,size_t capacity,size_t* written,
    mems_2j_transaction_report* report)
{
    return transaction_impl(s,request,request_length,prefix,prefix_length,timeout_ms,
        response,capacity,written,report,prefix_length,MEMS_CODEC_MAX_PAYLOAD);
}
bool mems_manager_mems2j_transaction_checked(mems_manager_mems2j_session* s,
    const uint8_t* request,size_t request_length,const uint8_t* prefix,size_t prefix_length,
    uint32_t timeout_ms,size_t minimum_reply,size_t maximum_reply,
    uint8_t* response,size_t capacity,size_t* written,mems_2j_transaction_report* report)
{
    return transaction_impl(s,request,request_length,prefix,prefix_length,timeout_ms,
        response,capacity,written,report,minimum_reply,maximum_reply);
}

static bool read_rom_range_impl(mems_manager_mems2j_session* s,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint32_t timeout_ms,uint8_t* output,size_t capacity,mems_2j_rom_read_report* report,bool publish_partial)
{
    mems_2j_rom_read_report r={0};
    uint8_t* staged=NULL;
    bool ok=false;
    if(!report||(s&&s->in_callback))return false;
    r.result=MEMS_MANAGER_2J_INVALID_ARGUMENT;r.failed_address=UINT32_MAX;
    if(!s||!mems_manager_mems2j_is_open(s)){
        r.result=MEMS_MANAGER_2J_NOT_CONNECTED;goto done;
    }
    if(!output||!length||capacity<length||!timeout_ms||
       qualified_start<MEMS_2J_ROM_FIRST||qualified_end>MEMS_2J_ROM_END||
       qualified_start>=qualified_end||address<qualified_start||address>=qualified_end||
       length>(size_t)(qualified_end-address))goto done;
    if(is_cancelled(s)){r.result=MEMS_MANAGER_2J_CANCELLED;goto done;}
    /* Partial evidence already has a caller-owned nonoverlapping buffer.
     * Store only individually validated blocks directly. The atomic API
     * still needs staging to leave the entire destination unchanged. */
    staged=publish_partial?output:(uint8_t*)malloc(length);
    if(!staged){r.result=MEMS_2J_ROM_RESOURCE_FAILURE;goto done;}
    while((size_t)r.completed<length){
        uint32_t current=address+r.completed;
        size_t remaining=length-r.completed;
        uint8_t count=(uint8_t)(remaining>32u?32u:remaining);
        uint8_t request[]={0x23u,(uint8_t)(current>>16),(uint8_t)(current>>8),(uint8_t)current,count};
        const uint8_t prefix[]={0x63u};
        uint8_t reply[33];size_t got=0;
        mems_2j_transaction_report tr={MEMS_MANAGER_2J_INVALID_ARGUMENT,0,0};
        if(is_cancelled(s)){r.result=MEMS_MANAGER_2J_CANCELLED;r.failed_address=current;goto done;}
        ++r.transactions;
        const uint64_t before=s->timing.sequence;
        if(!mems_manager_mems2j_transaction_checked(s,request,sizeof(request),prefix,sizeof(prefix),
            timeout_ms,(size_t)count+1u,(size_t)count+1u,reply,sizeof(reply),&got,&tr)){
            r.result=tr.result;r.negative_response_code=tr.negative_response_code;
            r.last_duration_ms=tr.duration_ms;r.failed_address=current;
            /* The native receiver has already checked framing and checksum.
             * Keep the exact block if the only failure was cancellation or
             * deadline processing. The atomic API still publishes nothing. */
            if(stopped_rom_positive(s,before,count,prefix,sizeof(prefix))){
                memcpy(staged+r.completed,s->last_reply.bytes+1,count);
                r.completed+=count;
            }
            goto done;
        }
        r.last_duration_ms=tr.duration_ms;
        if(got!=(size_t)count+1u){
            r.result=MEMS_MANAGER_2J_PROTOCOL_FAILURE;r.failed_address=current;goto done;
        }
        memcpy(staged+r.completed,reply+1,count);r.completed+=count;
    }
    if(is_cancelled(s)){r.result=MEMS_MANAGER_2J_CANCELLED;goto done;}
    if(!publish_partial)memcpy(output,staged,length);
    r.result=MEMS_MANAGER_2J_OK;ok=true;
done:
    if(!publish_partial)free(staged);
    *report=r;return ok;
}

bool mems_manager_mems2j_read_rom_range(mems_manager_mems2j_session* s,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint32_t timeout_ms,uint8_t* output,size_t capacity,mems_2j_rom_read_report* report)
{
    return read_rom_range_impl(s,qualified_start,qualified_end,address,length,timeout_ms,output,capacity,report,false);
}
bool mems_manager_mems2j_read_rom_partial(mems_manager_mems2j_session* s,
    uint32_t qualified_start,uint32_t qualified_end,uint32_t address,size_t length,
    uint32_t timeout_ms,uint8_t* output,size_t capacity,mems_2j_rom_read_report* report)
{
    return read_rom_range_impl(s,qualified_start,qualified_end,address,length,timeout_ms,output,capacity,report,true);
}
