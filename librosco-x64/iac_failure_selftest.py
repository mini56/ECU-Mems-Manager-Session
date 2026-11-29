#!/usr/bin/env python3
"""Offline regression of IAC failure paths; no ECU or serial access."""
from pathlib import Path
import os
import subprocess
import tempfile

source = Path(__file__).with_name('protocol.c').read_text(encoding='utf-8')
functions = []
for name in ('mems_move_iac_kline19', 'mems_move_iac'):
    start = source.index('bool ' + name + '(')
    functions.append(source[start:source.index('\n}', start) + 2])
mock = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define IAC_MAXIMUM 180
#define MEMS_GetIACPosition 0xFB
#define MEMS_OpenIAC 0xFD
#define MEMS_CloseIAC 0xFE
typedef struct { unsigned lock,steps,reads,mode,fail_at; uint8_t pos; } mems_info;
static bool mems_lock(mems_info *s){if(!s||s->mode==0)return false;++s->lock;return true;}
static void mems_unlock(mems_info *s){--s->lock;}
static bool mems_read_iac_position(mems_info *s,uint8_t *out){
    ++s->reads;
    if(s->mode==1&&s->reads==1)return false;
    if(s->mode==3&&s->reads==s->fail_at+1)return false;
    *out=s->pos;return true;
}
static bool mems_test_actuator(mems_info *s,int cmd,uint8_t *out){
    uint8_t prev=s->pos;
    ++s->steps;
    if(s->mode==2&&s->steps==s->fail_at)return false;
    if(cmd==MEMS_OpenIAC)++s->pos;
    else if(cmd==MEMS_CloseIAC)--s->pos;
    else return false;
    *out=s->mode==3?prev:s->pos;return true;
}
static bool mems_command_kline19(mems_info *s,uint8_t cmd,bool echo,uint8_t *out){
    (void)echo;return cmd==MEMS_GetIACPosition?mems_read_iac_position(s,out):mems_test_actuator(s,cmd,out);
}
'''
driver = r'''
int main(void){
    unsigned total=0,failed=0;
    for(unsigned transport=0;transport<3;++transport)
    for(unsigned start=0;start<=180;++start)
    for(unsigned target=0;target<=180;++target){
        unsigned distance=start>target?start-target:target-start;
        int direction=target>start?1:-1;
        for(unsigned mode=0;mode<4;++mode){
            unsigned limit=mode<2?1:distance;
            for(unsigned at=1;at<=limit;++at){
                mems_info s={0,0,0,mode,at,(uint8_t)start};
                bool ok=transport?mems_move_iac_kline19(&s,(uint8_t)target,transport==2):mems_move_iac(&s,(uint8_t)target);
                unsigned steps=mode<2?0:at;
                unsigned reads=mode==0?0:mode==3?at+1:1;
                unsigned moved=mode<2?0:mode==2?at-1:at;
                if(ok||s.lock||s.steps!=steps||s.reads!=reads||s.pos!=(uint8_t)((int)start+direction*(int)moved)){
                    if(failed<5)fprintf(stderr,"FAIL transport=%u start=%u target=%u mode=%u at=%u\n",transport,start,target,mode,at);
                    ++failed;
                }
                ++total;
            }
        }
    }
    printf("IAC_FAILURE_PASS: %u/%u\n",total-failed,total);
    return failed!=0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    c = Path(tmp) / 'test.c'
    exe = Path(tmp) / 'test'
    c.write_text(mock + '\n\n'.join(functions) + '\n' + driver, encoding='utf-8')
    subprocess.run([os.environ.get('CC', 'gcc'), '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-fsanitize=undefined', str(c), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
