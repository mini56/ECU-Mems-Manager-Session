#pragma once
#include <cstdint>
#include <cstring>
// The two ordinary requests retain their established order and echo contract.
// The first fully validated frame is not discarded if the second fails.
// No retry or further transmission after a failed first transaction.
namespace MemsIndependent {
template<class Send,class Read>
bool packet(std::uint8_t command,std::uint8_t (&output)[255],Send send,Read read) {
    std::uint8_t n=0;
    if(!send(command)||read(&n,1)!=1||!n)return false;
    std::uint8_t staged[255]={0};
    staged[0]=n;
    if(n>1&&read(staged+1,std::uint16_t(n-1))!=int(n-1))return false;
    std::memcpy(output,staged,n);
    return true;
}
template<class Send,class Read>
bool pair(std::uint8_t (&a)[255],std::uint8_t (&b)[255],Send send,Read read) {
    std::memset(a,0,sizeof(a));std::memset(b,0,sizeof(b));
    return packet(0x80,a,send,read)&&packet(0x7d,b,send,read);
}
}
