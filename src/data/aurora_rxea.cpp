#include "data/aurora_rxea.h"
#include <cstring>
namespace metrone {
static std::uint32_t be32(const std::uint8_t* p){
  return ((std::uint32_t)p[0]<<24)|((std::uint32_t)p[1]<<16)|
         ((std::uint32_t)p[2]<<8)|p[3]; }
bool parseRxeaHeader(const std::uint8_t* d,size_t size,
                     std::vector<RxeaEntry>& out){
  out.clear();
  if(!d||size<0x800||std::memcmp(d,"RXEA",4)!=0) return false;
  for(size_t off=0x10;off<0x7c0;off+=0x40){
    std::uint32_t sz=be32(d+off+8);
    if(!sz) continue;
    RxeaEntry e;
    e.payloadOffset=be32(d+off);
    e.payloadSize=sz;
    std::uint32_t packed=be32(d+off+0x34);
    e.width=(int)(packed&0x1fff)+1;
    e.height=(int)((packed>>13)&0x1fff)+1;
    out.push_back(e);
  }
  return !out.empty();
}
} // namespace metrone
