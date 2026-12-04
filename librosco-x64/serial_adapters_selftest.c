/* Tests production implementation, pure metadata + real read-only OS enumeration.
 * No serial port is opened, no hardware is required. */
#include "serial_adapters.c"
static int failures;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"SERIAL_ADAPTER_TEST_FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
static unsigned lookup_calls,lookup_case;
static bool lookup_setup(adapter_list* l,bool* complete)
{
    mems_manager_serial_adapter a; ++lookup_calls;*complete=false;
    CHECK(l->capacity==1&&l->only_port&&!strcmp(l->only_port,"COM7"));
    for(unsigned i=1;i<=128u;++i){
        char port[16];snprintf(port,sizeof(port),"COM%u",i);
        if(i==7u&&lookup_case!=0u&&lookup_case!=3u)continue;
        CHECK(make_adapter(port,true,&a));
        if(i==7u){absorb_ids(&a,L"USB\\VID_1A86&PID_7523");classify(&a);}
        CHECK(append(l,&a)&&l->capacity==1&&l->count<=1);
    }
    return false; /* resource/scan failure after any confirmed match */
}
static bool lookup_dos(adapter_list* l,bool* complete)
{
    mems_manager_serial_adapter a;++lookup_calls;*complete=false;
    if(lookup_case==1u||lookup_case==3u){
        CHECK(make_adapter("COM7",true,&a)&&append(l,&a));
    }
    CHECK(make_adapter("COM8",true,&a)&&append(l,&a));
    return false;
}
int main(void)
{
    bool hint;char port[16];mems_manager_serial_adapter a,b;
    adapter_list l={0};size_t total=0;
    CHECK(normalize(" \\\\.\\com010 ",port)&&strcmp(port,"COM10")==0);
    {
        DWORD next=0;
        CHECK(grow_dos_capacity(1048576u,&next)&&next==2097152u);
        CHECK(!grow_dos_capacity(0,&next));
        const uint64_t address_limit=(uint64_t)(SIZE_MAX/sizeof(wchar_t));
        const DWORD limit=(DWORD)(address_limit<UINT32_MAX?address_limit:UINT32_MAX);
        CHECK(grow_dos_capacity(limit-1u,&next)&&next==limit);
        CHECK(!grow_dos_capacity(limit,&next));
    }
    {
        const wchar_t valid[]={L'C',L'O',L'M',L'2',0,L'C',L'O',L'M',L'3',0,0};
        const wchar_t bad[]={L'C',L'O',L'M',L'2',0,L'C',L'O',L'M',L'3'};
        const wchar_t empty[]={0};
        size_t prefix=0;
        CHECK(dos_names_prefix(valid,sizeof(valid)/sizeof(valid[0]),&prefix)&&prefix==10);
        CHECK(dos_names_prefix(valid,10,&prefix)&&prefix==10);
        CHECK(!dos_names_prefix(bad,sizeof(bad)/sizeof(bad[0]),&prefix)&&prefix==5);
        CHECK(!dos_names_prefix(valid,4,&prefix)&&prefix==0);
        CHECK(dos_names_prefix(empty,1,&prefix)&&prefix==0);
        const wchar_t premature[]={L'C',L'O',L'M',L'2',0,0,L'C',L'O',L'M',L'3',0};
        const wchar_t padded[]={L'C',L'O',L'M',L'2',0,0,0};
        const wchar_t invalid_empty[]={0,L'C',L'O',L'M',L'2',0};
        CHECK(!dos_names_prefix(premature,sizeof(premature)/sizeof(premature[0]),&prefix)&&prefix==5);
        CHECK(dos_names_prefix(padded,sizeof(padded)/sizeof(padded[0]),&prefix)&&prefix==5);
        CHECK(!dos_names_prefix(invalid_empty,sizeof(invalid_empty)/sizeof(invalid_empty[0]),&prefix)&&prefix==0);

        CHECK(!dos_names_prefix(NULL,1,&prefix)&&!dos_names_prefix(valid,0,&prefix));
        for(size_t n=1;n<=sizeof(valid)/sizeof(valid[0]);++n){
            adapter_list partial={0};bool complete=false;
            CHECK(absorb_dos_names(&partial,valid,n,&complete));
            CHECK(partial.count==(n>=10?2u:n>=5?1u:0u));
            CHECK(complete==(n==5||n>=10));
            if(partial.count)CHECK(!strcmp(partial.items[0].port,"COM2")&&partial.items[0].detected_by_system);
            if(partial.count==2)CHECK(!strcmp(partial.items[1].port,"COM3"));
            free(partial.items);
        }
        adapter_list partial={0};bool complete=true;
        CHECK(absorb_dos_names(&partial,premature,sizeof(premature)/sizeof(premature[0]),&complete)&&!complete);
        CHECK(partial.count==1&&!strcmp(partial.items[0].port,"COM2"));
        CHECK(finish_snapshot(&partial,NULL,false,false)&&partial.count==1);
        free(partial.items);
    }
    {
        wchar_t bad_surrogate[]={L'C',L'O',L'M',L'3',0xd800,0};
        wchar_t long_name[65];
        for(size_t i=0;i<64;++i)long_name[i]=L' ';
        wmemcpy(long_name,L"COM3",4);long_name[63]=L'X';long_name[64]=0;
        CHECK(normalize_wide_port(L" \\\\.\\com010 ",port)&&strcmp(port,"COM10")==0);
        CHECK(normalize_wide_port(L"COM65535",port)&&strcmp(port,"COM65535")==0);
        CHECK(!normalize_wide_port(L"COM65536",port));
        CHECK(!normalize_wide_port(L"COM0",port));
        CHECK(!normalize_wide_port(L"COM4x",port));
        CHECK(!normalize_wide_port(L"COM3\u00e9",port));
        CHECK(!normalize_wide_port(bad_surrogate,port));
        CHECK(!normalize_wide_port(long_name,port));
        long_name[63]=L' ';
        CHECK(normalize_wide_port(long_name,port)&&!strcmp(port,"COM3"));
        wchar_t zeros[512];char ascii[512];
        for(size_t k=0;k<511u;++k){zeros[k]=L'0';ascii[k]='0';}
        wmemcpy(zeros,L"COM",3);memcpy(ascii,"COM",3);
        zeros[510]=L'7';ascii[510]='7';zeros[511]=0;ascii[511]=0;
        CHECK(normalize(ascii,port)&&!strcmp(port,"COM7"));
        CHECK(normalize_wide_port(zeros,port)&&!strcmp(port,"COM7"));
        CHECK(normalize_registry_port(zeros,511,port)&&!strcmp(port,"COM7"));
        zeros[510]=L'X';
        CHECK(!normalize_wide_port(zeros,port));
        CHECK(!normalize_registry_port(zeros,512,port));
        CHECK(!normalize_wide_port(NULL,port));
        CHECK(!normalize_wide_port(L"",port));
    }
    {
        const wchar_t names[][12]={L"COM3",L"com010",L"COM65535",L"COM0",L"COM65536",L"COM3\0X",L"COM3\0COM4",L"COM3\0\0",L"COM3\u00e9",L"COM3x",L"",L"COM4\0\u00e9"};
        const size_t counts[]={5,6,8,5,9,6,9,7,6,6,1,6};
        const bool expected[]={true,true,true,false,false,false,false,true,false,false,false,false};
        for(size_t i=0;i<sizeof(counts)/sizeof(counts[0]);++i)
            CHECK(normalize_registry_port(names[i],counts[i],port)==expected[i]);
        const wchar_t unterminated[]={L'C',L'O',L'M',L'7'};
        CHECK(normalize_registry_port(unterminated,4,port)&&strcmp(port,"COM7")==0);
        CHECK(!normalize_registry_port(NULL,4,port));
        CHECK(!normalize_registry_port(unterminated,0,port));
        wchar_t padded[512]={L'C',L'O',L'M',L'7'};
        CHECK(normalize_registry_port(padded,512,port)&&!strcmp(port,"COM7"));
        padded[511]=L'X';
        CHECK(!normalize_registry_port(padded,512,port));
    }
    {
        for(lookup_case=0;lookup_case<4u;++lookup_case){
            mems_manager_serial_adapter previous;memset(&previous,0xA5,sizeof(previous));
            memcpy(&a,&previous,sizeof(a));lookup_calls=0;
            CHECK(lookup_adapter("COM7",&a,lookup_setup,lookup_dos)==(lookup_case!=2u));
            CHECK(lookup_calls==2u);
            if(lookup_case==2u)CHECK(!memcmp(&a,&previous,sizeof(a)));
            else{
                CHECK(a.detected_by_system&&!strcmp(a.port,"COM7"));
                CHECK(a.has_vendor_id==(lookup_case!=1u)&&a.has_product_id==(lookup_case!=1u));
                CHECK(a.prefers_kline_first==(lookup_case!=1u));
            }
        }
    }
    CHECK(!normalize("COM0",port));CHECK(!normalize("COM65536",port));
    CHECK(!normalize("COM4x",port));CHECK(!normalize("LPT1",port));
    CHECK(!normalize("COM",port));CHECK(!normalize(NULL,port));
    CHECK(mems_manager_detect_adapter_family(0x0403,true,0x6001,true,NULL,NULL,&hint)==MEMS_MANAGER_ADAPTER_FTDI&&!hint);
    CHECK(mems_manager_detect_adapter_family(0x1A86,true,0x7523,true,NULL,NULL,&hint)==MEMS_MANAGER_ADAPTER_WCH&&hint);
    CHECK(mems_manager_detect_adapter_family(0x1A86,true,0x5523,true,NULL,NULL,&hint)==MEMS_MANAGER_ADAPTER_WCH&&!hint);
    CHECK(mems_manager_detect_adapter_family(0,false,0,false,"prolific",NULL,&hint)==MEMS_MANAGER_ADAPTER_PROLIFIC&&!hint);
    CHECK(mems_manager_detect_adapter_family(0,false,0,false,NULL,"CP2102",&hint)==MEMS_MANAGER_ADAPTER_CP210X);
    CHECK(mems_manager_detect_adapter_family(0x9999,true,0,false,NULL,NULL,NULL)==MEMS_MANAGER_ADAPTER_USB_OTHER);
    CHECK(mems_manager_detect_adapter_family(0,false,0,false,NULL,NULL,NULL)==MEMS_MANAGER_ADAPTER_SERIAL);
    {
        uint16_t v=0;
        CHECK(id_token(L"USB\\VID_1A86&PID_7523\\SERIAL",L"VID_",&v)&&v==0x1a86);
        CHECK(id_token(L"FTDIBUS\\VID_0403+PID_6001+ABC\\0000",L"PID_",&v)&&v==0x6001);
        CHECK(id_token(L"usb\\vid_067b&pid_2303&rev_0400",L"VID_",&v)&&v==0x067b);
        CHECK(!id_token(L"ROOT\\SERIAL\\VID_1A86&PID_7523",L"VID_",&v));
        CHECK(!id_token(L"USB\\NOTVID_1A86&PID_7523",L"VID_",&v));
        CHECK(!id_token(L"USB\\VID_1A86Q&PID_7523",L"VID_",&v));
        CHECK(!id_token(L"USB\\VID_1A86&REV_0100\\PID_7523",L"PID_",&v));
        CHECK(!id_token(L"FTDIBUS\\VID_0403+PID_6001+SERIAL_PID_7523",L"VID_",NULL));
        CHECK(!id_token(NULL,L"VID_",&v));
        CHECK(make_adapter("COM23",true,&a));
        absorb_ids(&a,L"ROOT\\SERIAL\\VID_1A86&PID_7523");
        classify(&a);
        CHECK(!a.has_vendor_id&&!a.has_product_id&&!a.prefers_kline_first);
    }
    {
        /* A complete useful ID after >2048 WCHARs must not be hidden
         * by the previous temporary metadata capacity. */
        wchar_t ids[4096];
        for(size_t i=0;i<3000u;++i)ids[i]=L'X';
        ids[3000]=0;
        const wchar_t usb[]=L"USB\\VID_1A86&PID_7523";
        const size_t count=3001u+sizeof(usb)/sizeof(usb[0]);
        memcpy(ids+3001,usb,sizeof(usb));
        CHECK(make_adapter("COM7",true,&a));
        absorb_hardware_ids(&a,ids,count);
        classify(&a);
        CHECK(a.has_vendor_id&&a.has_product_id&&a.vendor_id==0x1A86u&&a.product_id==0x7523u&&a.prefers_kline_first);
        CHECK(make_adapter("COM7",true,&a));
        absorb_hardware_ids(&a,ids,count-1u);
        CHECK(!a.has_vendor_id&&!a.has_product_id);
        ids[3000]=0;ids[3001]=0;
        CHECK(make_adapter("COM7",true,&a));
        absorb_hardware_ids(&a,ids,count);
        CHECK(!a.has_vendor_id&&!a.has_product_id);
        const wchar_t malformed[]={L'A',0,L'B',0};
        CHECK(!text_span(malformed,4)&&text_span(malformed,2)&&!text_span(malformed,1));
        wchar_t description[4096];
        for(size_t i=0;i<4095u;++i)description[i]=L'A';
        description[4095]=0;
        utf8(description,a.description,sizeof(a.description));
        CHECK(strlen(a.description)==sizeof(a.description)-1u&&a.description[0]=='A');
    }
    CHECK(make_adapter("COM12",true,&a));CHECK(make_adapter("COM2",true,&b));
    absorb_ids(&a,L"FTDIBUS\\VID_0403+PID_6001+ABC");
    CHECK(a.has_vendor_id&&a.has_product_id&&a.vendor_id==0x0403&&a.product_id==0x6001);
    classify(&a);CHECK(a.family==MEMS_MANAGER_ADAPTER_FTDI);
    CHECK(append(&l,&a)&&append(&l,&b)&&append(&l,&a)&&l.count==2);
    {
        mems_manager_serial_adapter duplicate;
        CHECK(make_adapter("COM12",true,&duplicate));
        strcpy(duplicate.description,"USB serial");
        CHECK(append(&l,&duplicate)&&l.count==2);
        CHECK(l.items[0].has_vendor_id&&l.items[0].has_product_id&&l.items[0].vendor_id==0x0403);
        CHECK(strcmp(l.items[0].description,"USB serial")==0);
        CHECK(mems_manager_detect_adapter_family(0x1A86,true,0x7523,true,"FTDI",NULL,&hint)==MEMS_MANAGER_ADAPTER_WCH&&hint);
    }
    CHECK(order(&l,NULL)&&strcmp(l.items[0].port,"COM2")==0);
    CHECK(order(&l,"\\\\.\\COM12")&&strcmp(l.items[0].port,"COM12")==0);
    CHECK(order(&l,"COM99")&&l.count==3&&!l.items[0].detected_by_system&&l.items[0].family==MEMS_MANAGER_ADAPTER_CONFIGURED);
    free(l.items);
    /* Both enumerators fail after SetupAPI has supplied one valid port.
     * Preserve its identity, and order the manual fallback independently. */
    l=(adapter_list){0};
    CHECK(make_adapter("COM7",true,&a)&&append(&l,&a));
    CHECK(finish_snapshot(&l,NULL,false,false)&&l.count==1&&
          !strcmp(l.items[0].port,"COM7")&&l.items[0].detected_by_system);
    CHECK(finish_snapshot(&l,"COM7",false,false)&&l.count==1&&l.items[0].detected_by_system);
    CHECK(finish_snapshot(&l,"COM8",false,false)&&l.count==2&&
          !strcmp(l.items[0].port,"COM8")&&!l.items[0].detected_by_system&&
          !strcmp(l.items[1].port,"COM7")&&l.items[1].detected_by_system);
    free(l.items);l=(adapter_list){0};
    CHECK(!finish_snapshot(&l,NULL,false,false)&&!l.count);
    CHECK(finish_snapshot(&l,NULL,true,false)&&!l.count);
    CHECK(finish_snapshot(&l,"COM9",false,false)&&l.count==1&&!l.items[0].detected_by_system);
    free(l.items);
    CHECK(!mems_manager_list_serial_adapters(NULL,NULL,1,&total));
    CHECK(!mems_manager_get_adapter_details("invalid",&a));
    CHECK(mems_manager_list_serial_adapters("COM65535",NULL,0,&total)&&total>=1);
    CHECK(mems_manager_list_serial_adapters("COM65535",&a,1,&total)&&total>=1);
    CHECK(strcmp(a.port,"COM65535")==0&&strcmp(a.device_path,"\\\\.\\COM65535")==0);
    if(!a.detected_by_system)CHECK(!mems_manager_get_adapter_details("COM65535",&b));
    if(failures)return 1;
    puts("SERIAL_ADAPTER_TEST_PASS: normalization, USB classification, preference, deduplication and read-only Windows enumeration");
    return 0;
}
