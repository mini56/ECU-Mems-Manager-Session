#define _POSIX_C_SOURCE 200809L
#include "kkl_serial.h"
#include <libusb.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum chip { CH340, FT232R };
struct kkl_serial {
    libusb_context *ctx;
    libusb_device_handle *dev;
    enum chip chip;
    int iface, claimed, ready, in_break;
    unsigned char in_ep, out_ep, version, limited;
    unsigned packet, baud;
    unsigned char cache[512];
    unsigned cache_begin, cache_end;
};

/* CH341 USB-UART clock relationship: 48MHz / (2^(12-3*p-f)*d).
   Search admissible integer ratios instead of relying on a speed lookup.
   Bound the relative error by 2%; prefer the lower clock for equal error. */
static int ch_div(unsigned baud, int limited, uint16_t *value) {
    if (baud < 46 || baud > 3000000 || !value) return KKL_E_INVALID;
    uint64_t best_error=0, best_den=1;
    unsigned bp=0,bf=0,bd=0;
    for (unsigned f=0;f<=1;f++) for (unsigned p=0;p<4;p++) {
        if (limited && f && p<3) continue;
        for (unsigned d=f?9:2;d<=256;d++) {
            uint64_t den=(uint64_t)(1U<<(12-3*p-f))*d;
            uint64_t product=(uint64_t)baud*den;
            uint64_t error=product>48000000?product-48000000:48000000-product;
            if (!bd || error*best_den<best_error*den) {
                best_error=error;best_den=den;bp=p;bf=f;bd=d;
            }
        }
    }
    if (!bd || best_error*100>2*(uint64_t)baud*best_den) return KKL_E_UNSUPPORTED;
    *value=(uint16_t)(((256-bd)<<8)|(bf<<2)|bp);
    return 0;
}
/* FT232R (full-speed R family): base 3 MHz, fractional 1/8 divisor.
   The high divisor bit travels in wIndex for the single-channel part. */
static int ft_div(unsigned baud, uint32_t *value) {
    static const unsigned frac[8]={0,3,2,4,1,5,6,7};
    if (!value || baud<184 || baud>3000000) return KKL_E_INVALID;
    unsigned n=(24000000U+baud/2)/baud;
    if (n<8 || n>131071 || (n>8 && n<12)) return KKL_E_UNSUPPORTED;
    uint64_t target=(uint64_t)baud*n;
    uint64_t error=target>24000000?target-24000000:24000000-target;
    if (error*100>target*2) return KKL_E_UNSUPPORTED;
    uint32_t v=(n>>3)|(frac[n&7]<<14);
    *value=(v==1)?0:(v==0x4001)?1:v;
    return 0;
}
static int control(kkl_serial*s, unsigned type, unsigned req,
                   unsigned value,unsigned index, unsigned char *data,unsigned len) {
    int r=libusb_control_transfer(s->dev,(uint8_t)type,(uint8_t)req,
                    (uint16_t)value,(uint16_t)index,data,(uint16_t)len,1000);
    if(r<0) return r;
    return (unsigned)r==len?0:KKL_E_SHORT;
}
static int out(kkl_serial*s,unsigned req,unsigned value,unsigned index) {
    return control(s,0x40,req,value,index,NULL,0);
}
static int in(kkl_serial*s,unsigned req,unsigned value,unsigned index,
                unsigned char*data,unsigned len) {
    return control(s,0xc0,req,value,index,data,len);
}
static int baud_impl(kkl_serial*s,unsigned baud) {
    int r;
    if(s->chip==CH340) {
        uint16_t d;
        if((r=ch_div(baud,s->limited,&d))<0) return r;
        if(s->version>0x27) d|=0x80;
        if((r=out(s,0x9a,0x1312,d))<0) return r;
        if(s->version>=0x30 && (r=out(s,0x9a,0x2518,0xc3))<0) return r;
    } else {
        uint32_t d;
        if((r=ft_div(baud,&d))<0) return r;
        if((r=out(s,3,d&0xffff,d>>16))<0) return r;
    }
    s->baud=baud;
    return 0;
}
static int lines_impl(kkl_serial*s,int dtr,int rts) {
    unsigned v;
    if(s->chip==CH340){
        v=(unsigned)(uint16_t)~((dtr?0x20:0)|(rts?0x40:0));
        return out(s,0xa4,v,0);
    }
    return out(s,1,0x300|(dtr?1:0)|(rts?2:0),0);
}
static int break_impl(kkl_serial*s,int enable) {
    int r;
    if(s->chip==FT232R) return out(s,4,8|(enable?0x4000:0),0);
    if(s->limited) return KKL_E_UNSUPPORTED;
    unsigned char reg[2];
    if((r=in(s,0x95,0x1805,0,reg,2))<0) return r;
    if(enable){reg[0]&=0xfe;reg[1]&=0xbf;}
    else{reg[0]|=1;reg[1]|=0x40;}
    return out(s,0x9a,0x1805,(unsigned)reg[0]|((unsigned)reg[1]<<8));
}
static int setup(kkl_serial*s) {
    int r;
    if(s->chip==CH340) {
        unsigned char reg[2];
        if((r=in(s,0x5f,0,0,reg,2))<0) return r;
        s->version=reg[0];
        if((r=out(s,0xa1,0,0))<0) return r;
        r=in(s,0x95,0x05,0,reg,2);
        if(r==LIBUSB_ERROR_PIPE) s->limited=1;
        else if(r<0) return r;
    } else {
        if((r=out(s,0,0,0))<0) return r;
        if((r=out(s,4,8,0))<0) return r;
        if((r=out(s,2,0,0))<0) return r;
        if((r=out(s,9,2,0))<0) return r;
    }
    if((r=baud_impl(s,9600))<0) return r;
    if((r=lines_impl(s,0,0))<0) return r;
    s->ready=1;
    return 0;
}
static int identify(const struct libusb_device_descriptor*d,enum chip*c) {
    if(d->idVendor==0x1a86 && (d->idProduct==0x7523 || d->idProduct==0x5523)) {
        *c=CH340;return 1;
    }
    /* FT232R uses bcdDevice 0x0600; 0403:6001 also names other FTDI
       generations whose divisor/control registers differ. */
    if(d->idVendor==0x0403 && d->idProduct==0x6001 &&
       (d->bcdDevice>>8)==6) {*c=FT232R;return 1;}
    return 0;
}
static int endpoints(kkl_serial*s,libusb_device*d) {
    struct libusb_config_descriptor *cfg=NULL;
    int r=libusb_get_active_config_descriptor(d,&cfg);
    if(r<0) return r;
    unsigned found=0;
    for(unsigned i=0;i<cfg->bNumInterfaces;i++){
        const struct libusb_interface *it=&cfg->interface[i];
        for(int j=0;j<it->num_altsetting;j++){
            const struct libusb_interface_descriptor *a=&it->altsetting[j];
            if(a->bAlternateSetting!=0 || a->bInterfaceClass!=0xff) continue;
            unsigned char inp=0,outp=0;
            unsigned size=0,ni=0,no=0;
            for(unsigned k=0;k<a->bNumEndpoints;k++){
                const struct libusb_endpoint_descriptor *e=&a->endpoint[k];
                if((e->bmAttributes&3)!=LIBUSB_TRANSFER_TYPE_BULK)continue;
                if(e->bEndpointAddress&0x80){inp=e->bEndpointAddress;size=e->wMaxPacketSize&0x7ff;ni++;}
                else {outp=e->bEndpointAddress;no++;}
            }
            if(ni==1 && no==1 && size>2 && size<=sizeof s->cache){
                ++found;s->iface=a->bInterfaceNumber;s->in_ep=inp;s->out_ep=outp;s->packet=size;
            }
        }
    }
    libusb_free_config_descriptor(cfg);
    return found==1?0:found?KKL_E_AMBIGUOUS:KKL_E_UNSUPPORTED;
}
int kkl_open(kkl_serial **result) {
    if(!result) return KKL_E_INVALID;
    *result=NULL;
    kkl_serial*s=calloc(1,sizeof *s);
    if(!s)return LIBUSB_ERROR_NO_MEM;
    libusb_device **list=NULL,*chosen=NULL;
    int r=libusb_init(&s->ctx); if(r<0)goto fail;
    ssize_t n=libusb_get_device_list(s->ctx,&list);
    if(n<0){r=(int)n;goto fail;}
    for(ssize_t i=0;i<n;i++){
        struct libusb_device_descriptor d;
        enum chip chip;
        if(libusb_get_device_descriptor(list[i],&d)!=0 || !identify(&d,&chip))continue;
        if(chosen){r=KKL_E_AMBIGUOUS;goto fail;}
        chosen=list[i];s->chip=chip;
    }
    if(!chosen){r=LIBUSB_ERROR_NO_DEVICE;goto fail;}
    if((r=endpoints(s,chosen))<0)goto fail;
    if((r=libusb_open(chosen,&s->dev))<0)goto fail;
    if((r=libusb_claim_interface(s->dev,s->iface))<0)goto fail;
    s->claimed=1;
    if((r=setup(s))<0)goto fail;
    libusb_free_device_list(list,1);
    *result=s;return 0;
fail:
    if(list)libusb_free_device_list(list,1);
    kkl_close(s);
    return r;
}
void kkl_close(kkl_serial *s) {
    if(!s)return;
    if(s->claimed){
        if(s->in_break)(void)break_impl(s,0);
        if(s->ready)(void)lines_impl(s,0,0);
        (void)libusb_release_interface(s->dev,s->iface);
    }
    if(s->dev)libusb_close(s->dev);
    if(s->ctx)libusb_exit(s->ctx);
    free(s);
}
int kkl_set_baud(kkl_serial*s,unsigned baud) {
    if(!s||!s->ready||s->in_break)return KKL_E_STATE;
    return baud_impl(s,baud);
}
int kkl_set_lines(kkl_serial*s,int dtr,int rts) {
    if(!s||!s->ready)return KKL_E_STATE;
    return lines_impl(s,!!dtr,!!rts);
}
int kkl_set_break(kkl_serial*s,int enabled) {
    if(!s||!s->ready)return KKL_E_STATE;
    int r=break_impl(s,!!enabled);
    if(!r)s->in_break=!!enabled;
    return r;
}
static uint64_t millis(void) {
    struct timespec t;
#ifdef __APPLE__
    /* clock_gettime appeared in iOS 10; mach_absolute_time is available
       on armv7/iOS9. See platform implementation below. */
    extern uint64_t kkl_mach_millis(void);
    (void)t;
    return kkl_mach_millis();
#else
    if(clock_gettime(CLOCK_MONOTONIC,&t)!=0)return 0;
    return (uint64_t)t.tv_sec*1000+(unsigned long)t.tv_nsec/1000000;
#endif
}
int kkl_read(kkl_serial*s,void*data,size_t count,unsigned timeout_ms) {
    if(!s||!s->ready)return KKL_E_STATE;
    if((!data&&count)||count>INT_MAX||!timeout_ms)return KKL_E_INVALID;
    if(!count)return 0;
    uint64_t start=millis();
    while(s->cache_begin==s->cache_end){
        uint64_t elapsed=millis()-start;
        if(elapsed>=timeout_ms)return 0;
        int got=0;
        int r=libusb_bulk_transfer(s->dev,s->in_ep,s->cache,(int)s->packet,&got,
                                  timeout_ms-(unsigned)elapsed);
        if(r<0 && r!=LIBUSB_ERROR_TIMEOUT)return r;
        if(got<0||(unsigned)got>s->packet)return KKL_E_SHORT;
        if(got==0){if(r==LIBUSB_ERROR_TIMEOUT)return 0;continue;}
        unsigned skip=0;
        if(s->chip==FT232R){
            if(got<2)return KKL_E_SHORT;
            /* UART line-status: overrun, parity, framing, break. Do not
               deliver potentially corrupt bytes as valid protocol data. */
            if(s->cache[1]&0x1e)return KKL_E_UART;
            skip=2;
        }
        s->cache_begin=skip;s->cache_end=(unsigned)got;
    }
    size_t n=s->cache_end-s->cache_begin;if(n>count)n=count;
    memcpy(data,s->cache+s->cache_begin,n);s->cache_begin+=(unsigned)n;
    return (int)n;
}
int kkl_write(kkl_serial*s,const void*data,size_t count,unsigned timeout_ms) {
    if(!s||!s->ready||s->in_break)return KKL_E_STATE;
    if((!data&&count)||count>INT_MAX||!timeout_ms)return KKL_E_INVALID;
    if(!count)return 0;
    int sent=0;
    int r=libusb_bulk_transfer(s->dev,s->out_ep,(unsigned char*)data,(int)count,&sent,timeout_ms);
    if(sent<0||(size_t)sent>count)return KKL_E_SHORT;
    /* A timeout may still have transmitted bytes: return the true count,
       never automatically retry a partial write. */
    if(r==LIBUSB_ERROR_TIMEOUT)return sent;
    return r<0?r:sent;
}
const char*kkl_error(int code) {
    switch(code){
    case KKL_E_INVALID:return "Invalid argument";
    case KKL_E_AMBIGUOUS:return "Multiple eligible devices/interfaces";
    case KKL_E_SHORT:return "Unexpected USB transfer length";
    case KKL_E_UART:return "UART framing/parity/overrun/break";
    case KKL_E_STATE:return "Serial device not ready";
    case KKL_E_UNSUPPORTED:return "Unsupported device/serial configuration";
    default:return libusb_error_name(code);
    }
}
