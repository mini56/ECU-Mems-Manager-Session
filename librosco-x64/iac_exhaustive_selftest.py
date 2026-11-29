#!/usr/bin/env python3
"""Exhaustive offline IAC state-machine test; GCC/Clang on Linux, no serial I/O."""
from pathlib import Path
import os
import subprocess
import tempfile

source = Path(__file__).with_name("protocol.c").read_text(encoding="utf-8")
functions = []
for name in ("mems_move_iac_kline19", "mems_move_iac"):
    start = source.index("bool " + name + "(")
    end = source.index("\n}", start) + 2
    functions.append(source[start:end])

mock = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define IAC_MAXIMUM 0xB4
#define MEMS_GetIACPosition 0xFB
#define MEMS_OpenIAC 0xFD
#define MEMS_CloseIAC 0xFE
typedef struct { unsigned lock; uint8_t pos; unsigned steps,reads,mode; } mems_info;
static bool mems_lock(mems_info *i){if(!i)return false;++i->lock;return true;}
static void mems_unlock(mems_info *i){--i->lock;}
static bool mems_read_iac_position(mems_info *i,uint8_t *out){++i->reads;*out=i->pos;return true;}
static bool mems_test_actuator(mems_info *i,int cmd,uint8_t *out){
    uint8_t prev=i->pos; ++i->steps;
    if(i->mode==2){*out=prev;return true;}
    if(cmd==MEMS_OpenIAC){if(i->pos<255)++i->pos;}
    else if(cmd==MEMS_CloseIAC){if(i->pos>0)--i->pos;}
    else return false;
    *out=i->mode==1?prev:i->pos;return true;
}
static bool mems_command_kline19(mems_info *i,uint8_t cmd,bool echo,uint8_t *out){
    (void)echo;return cmd==MEMS_GetIACPosition?mems_read_iac_position(i,out):mems_test_actuator(i,cmd,out);
}
'''
driver = r'''
int main(void){
    unsigned total=0,fail=0;
    for(unsigned transport=0;transport<3;transport++)
    for(unsigned mode=0;mode<3;mode++)
    for(unsigned start=0;start<256;start++)
    for(unsigned target=0;target<256;target++){
        mems_info i={0,(uint8_t)start,0,0,mode};
        bool ok=transport?mems_move_iac_kline19(&i,(uint8_t)target,transport==2):mems_move_iac(&i,(uint8_t)target);
        unsigned distance=start>target?start-target:target-start;
        bool valid=target<=180;
        bool wanted=valid&&(mode!=2||start==target);
        unsigned steps=!valid?0:mode==2?(distance!=0):distance;
        unsigned reads=!valid?0:mode==0?1:1+steps;
        if(ok!=wanted||i.lock!=0||i.steps!=steps||i.reads!=reads||i.pos!=(wanted?target:start)){
            if(fail<10)fprintf(stderr,"FAIL %u %u %u %u\n",transport,mode,start,target);
            ++fail;
        }
        ++total;
    }
    printf("IAC simulated cases %u/%u\n",total-fail,total);
    return fail!=0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / "test.c"
    exe = Path(tmp) / "test"
    c.write_text(mock + "\n\n".join(functions) + "\n" + driver, encoding="utf-8")
    subprocess.run([os.environ.get("CC", "gcc"), "-std=c11", "-O2",
                    "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
                    str(c), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
