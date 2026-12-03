// Standalone regression vectors; no hardware or DLL needed.
#include "../mems_independent_read.h"
#include <cassert>
#include <vector>
int main(){
    for(unsigned n=1;n<=255;++n){
        for(int fail=0;fail<3;++fail){
            std::uint8_t a[255]={},b[255]={};
            unsigned sends=0,pos=0;
            std::vector<std::uint8_t> wire;
            for(unsigned k=0;k<2;++k){wire.push_back(std::uint8_t(n));for(unsigned i=1;i<n;++i)wire.push_back(std::uint8_t(i));}
            const auto send=[&](std::uint8_t c){++sends;return c==(sends==1?0x80:0x7d)&&!(fail==1&&sends==1)&&!(fail==2&&sends==2);};
            const auto read=[&](std::uint8_t *p,std::uint16_t q){for(unsigned i=0;i<q;++i)p[i]=wire[pos++];return int(q);};
            assert(MemsIndependent::pair(a,b,send,read)==(fail==0));
            assert(a[0]==(fail==1?0:n)&&b[0]==(fail==0?n:0));
            assert(sends==(fail==1?1u:2u));
        }
    }
}
