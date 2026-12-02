/* Included in the 2J transport so the checked exchange remains private. */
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
       timeout_ms<50u||timeout_ms>3000u)goto invalid;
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
    ok=exchange(s,command,request_length,expected,prefix_length,timeout_ms,raw,sizeof(raw),&n);
    /* Independently check the exchange result before publishing bytes.
     * Raw API still accepts every matching reply from prefix length upwards.
     * Checked API uses only the explicit caller-provided reply bounds. */
    if(ok&&(n<minimum_reply||n>maximum_reply||memcmp(raw,expected,prefix_length)!=0)){
        set_result(s,MEMS_MANAGER_2J_PROTOCOL_FAILURE,0,s->last_duration);ok=false;
    }
    if(ok&&n>capacity){set_result(s,MEMS_MANAGER_2J_INVALID_ARGUMENT,0,s->last_duration);ok=false;}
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
