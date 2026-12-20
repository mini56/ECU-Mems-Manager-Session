/* Native transport test without an ECU or serial device. */
#include "../rosco.h"
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
int main(void)
{
    mems_info info;
    mems_init(&info);
    if(!info.mutex_initialized || mems_is_connected(&info)) return 1;
    if(!mems_lock(&info)) return 2;
    if(!mems_lock(&info)) return 3;
    mems_unlock(&info);
    mems_unlock(&info);
    int pair[2];
    if(socketpair(AF_UNIX,SOCK_STREAM,0,pair)!=0) return 4;
    info.sd=pair[0];
    const uint8_t input[]={0x12,0x34,0x56};
    uint8_t output[sizeof(input)]={0};
    if(write(pair[1],input,sizeof(input))!=sizeof(input)) return 5;
    if(mems_read_serial(&info,output,sizeof(output))!=sizeof(output) ||
        memcmp(input,output,sizeof(input))) return 6;
    if(mems_read_serial(&info,output,1)!=0) return 7;
    if(mems_write_serial(&info,output,sizeof(output))!=sizeof(output)) return 8;
    uint8_t returned[sizeof(input)]={0};
    if(read(pair[1],returned,sizeof(returned))!=sizeof(returned) ||
        memcmp(input,returned,sizeof(input))) return 9;
    close(pair[1]);
    mems_disconnect(&info);
    if(mems_is_connected(&info)) return 10;
    mems_cleanup(&info);
    return info.mutex_initialized ? 11 : 0;
}
