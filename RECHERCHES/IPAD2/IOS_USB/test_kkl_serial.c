/* Host-only unit tests; no physical USB hardware opened. */
#include "kkl_serial.c"
#include <assert.h>
#include <stdio.h>
static unsigned req[20],val[20],idx[20],calls=0;
static unsigned char payload[512];
static int payload_len=0,bulk_rc=0,control_rc=0;
int __wrap_libusb_control_transfer(libusb_device_handle*d,uint8_t type,uint8_t request,uint16_t value,uint16_t index,unsigned char*data,uint16_t len,unsigned timeout){
    (void)d;(void)timeout;
    assert(calls<20); req[calls]=request;val[calls]=value;idx[calls++]=index;
    if(control_rc<0)return control_rc;
    if((type&0x80)&&len){memset(data,0,len);data[0]=0x30;if(request==0x95)data[0]=1;}
    return len;
}
int __wrap_libusb_bulk_transfer(libusb_device_handle*d,unsigned char ep,unsigned char*data,int len,int*actual,unsigned timeout){
    (void)d;(void)timeout;
    assert(payload_len<=len); *actual=payload_len;
    if(ep&0x80)memcpy(data,payload,payload_len);
    payload_len=0;return bulk_rc;
}
static double ch_rate(uint16_t v){
    unsigned p=v&3,f=(v>>2)&1,d=256-(v>>8);
    return 48000000.0/((1U<<(12-3*p-f))*d);
}
static double ft_rate(uint32_t v){
    static const unsigned inverse[8]={0,4,2,1,3,5,6,7};
    if(v==0)return 3000000;
    if(v==1)return 2000000;
    unsigned n=(v&0x3fff)*8+inverse[(v>>14)&7];
    return 24000000.0/n;
}
int main(void){
    const unsigned speeds[]={1200,4800,9600,10400,19200,38400,115200};
    for(size_t i=0;i<sizeof speeds/sizeof speeds[0];i++){
        for(int limited=0;limited<2;limited++){
            uint16_t c;assert(ch_div(speeds[i],limited,&c)==0);
            double rate=ch_rate(c);assert(rate>speeds[i]*0.98 && rate<speeds[i]*1.02);
        }
        uint32_t f;assert(ft_div(speeds[i],&f)==0);
        double rate=ft_rate(f);assert(rate>speeds[i]*0.98 && rate<speeds[i]*1.02);
    }
    puts("PASS baud encoding at seven rates, including MEMS 9600/10400");
    kkl_serial ch={.chip=CH340,.packet=32,.in_ep=0x82,.out_ep=2},ft={.chip=FT232R,.packet=64,.in_ep=0x81,.out_ep=2};
    assert(setup(&ch)==0 && ch.ready && ch.baud==9600);
    assert(req[0]==0x5f && req[1]==0xa1 && req[2]==0x95 && req[3]==0x9a && idx[3]&0x80);
    calls=0;assert(kkl_set_baud(&ch,10400)==0 && req[0]==0x9a && val[0]==0x1312);
    assert(ch_rate((uint16_t)idx[0])>10300);
    calls=0;assert(setup(&ft)==0 && ft.ready && ft.baud==9600);
    calls=0;assert(kkl_set_baud(&ft,10400)==0 && req[0]==3);
    assert(ft_rate(val[0]|(idx[0]<<16))>10300);
    puts("PASS CH340/FT232R setup and serial baud control");
    calls=0;assert(kkl_set_lines(&ch,1,0)==0 && req[0]==0xa4 && val[0]==0xffdf);
    calls=0;assert(kkl_set_lines(&ft,1,1)==0 && req[0]==1 && val[0]==0x303);
    calls=0;assert(kkl_set_break(&ft,1)==0 && val[0]==0x4008);
    assert(kkl_set_baud(&ft,10400)==KKL_E_STATE);
    assert(kkl_set_break(&ft,0)==0 && val[1]==8);
    puts("PASS line control and break state");
    unsigned char b[8]={0};
    payload[0]=0x01;payload[1]=0x60;payload[2]=0x12;payload[3]=0x34;payload[4]=0x56;payload_len=5;
    assert(kkl_read(&ft,b,1,20)==1 && b[0]==0x12);
    assert(kkl_read(&ft,b,8,20)==2 && b[0]==0x34 && b[1]==0x56);
    payload[0]=0;payload[1]=0x02;payload[2]=0xaa;payload_len=3;
    assert(kkl_read(&ft,b,8,20)==KKL_E_UART);
    payload[0]=0x11;payload[1]=0x22;payload_len=2;
    assert(kkl_read(&ch,b,8,20)==2 && b[0]==0x11 && b[1]==0x22);
    bulk_rc=LIBUSB_ERROR_TIMEOUT;payload_len=2;
    assert(kkl_write(&ch,b,4,20)==2);
    assert(kkl_read(&ch,b,8,20)==0);
    puts("PASS byte preservation, FTDI status removal, UART error, partial write, timeout");
    control_rc=LIBUSB_ERROR_NO_DEVICE;
    assert(kkl_set_baud(&ft,9600)==LIBUSB_ERROR_NO_DEVICE && ft.baud==10400);
    puts("PASS control error propagation");
    return 0;
}
