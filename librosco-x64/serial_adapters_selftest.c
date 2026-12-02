/* Tests production implementation, pure metadata + real read-only OS enumeration.
 * No serial port is opened, no hardware is required. */
#include "serial_adapters.c"
static int failures;
#define CHECK(x) do{if(!(x)){fprintf(stderr,"SERIAL_ADAPTER_TEST_FAIL %d %s\n",__LINE__,#x);++failures;}}while(0)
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
        CHECK(valid_dos_names(valid,sizeof(valid)/sizeof(valid[0])));
        CHECK(valid_dos_names(valid,10));
        CHECK(!valid_dos_names(bad,sizeof(bad)/sizeof(bad[0])));
        CHECK(!valid_dos_names(valid,4));
        CHECK(valid_dos_names(empty,1));
        const wchar_t premature[]={L'C',L'O',L'M',L'2',0,0,L'C',L'O',L'M',L'3',0};
        const wchar_t padded[]={L'C',L'O',L'M',L'2',0,0,0};
        const wchar_t invalid_empty[]={0,L'C',L'O',L'M',L'2',0};
        CHECK(!valid_dos_names(premature,sizeof(premature)/sizeof(premature[0])));
        CHECK(valid_dos_names(padded,sizeof(padded)/sizeof(padded[0])));
        CHECK(!valid_dos_names(invalid_empty,sizeof(invalid_empty)/sizeof(invalid_empty[0])));

        CHECK(!valid_dos_names(NULL,1)&&!valid_dos_names(valid,0));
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
        CHECK(!normalize_registry_port(unterminated,64,port));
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
