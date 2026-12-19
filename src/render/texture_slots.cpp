#include "render/texture_slots.h"
namespace metrone {
TextureSlots::TextureSlots(int coverSlots){
  slots_.push_back({TextureSlotKind::Background,1280,720,-1,"",0});
  slots_.push_back({TextureSlotKind::BigCover,448,608,-1,"",0});
  for(int i=0;i<coverSlots;i++)
    slots_.push_back({TextureSlotKind::Cover,224,320,-1,"",0});
  lastUsed_.assign(slots_.size(),0);
}
int TextureSlots::acquire(TextureSlotKind kind,
                          const std::string& key,bool& needsUpload){
  tick_++;
  int freeSlot=-1, lru=-1;
  for(int i=0;i<(int)slots_.size();i++){
    if(slots_[i].kind!=kind) continue;
    if(slots_[i].key==key&&!key.empty()){
      lastUsed_[i]=tick_; needsUpload=false; return i;
    }
    if(slots_[i].key.empty()&&freeSlot<0) freeSlot=i;
    if(lru<0||lastUsed_[i]<lastUsed_[lru]) lru=i;
  }
  int idx=freeSlot>=0?freeSlot:lru;
  if(idx<0){ needsUpload=false; return -1; }
  slots_[idx].key=key;
  slots_[idx].generation++;
  lastUsed_[idx]=tick_;
  uploads_++;
  needsUpload=true;
  return idx;
}
void TextureSlots::bindTextureId(int slot,int textureId){
  if(slot>=0&&slot<(int)slots_.size())
    slots_[slot].textureId=textureId;
}
void LatestRequest::request(const std::string& key){
  if(pending_&&key_!=key) dropped_++;
  key_=key; pending_=true;
}
bool LatestRequest::take(std::string& key){
  if(!pending_) return false;
  key=key_; pending_=false; return true;
}
} // namespace metrone
