#include "update/version.h"
#include <cstdlib>
#include <vector>
namespace metrone {
static std::vector<std::string> split(const std::string& s,char sep){
  std::vector<std::string> out; size_t start=0;
  while(start<=s.size()){ size_t p=s.find(sep,start);
    if(p==std::string::npos){ out.push_back(s.substr(start)); break; }
    out.push_back(s.substr(start,p-start)); start=p+1; }
  return out;
}
static bool toNonNeg(const std::string& s,int& out){
  if(s.empty()) return false;
  for(char c:s) if(c<'0'||c>'9') return false;
  out=std::atoi(s.c_str()); return true;
}
Version parseVersion(const std::string& text){
  Version v; std::string s=text;
  if(!s.empty()&&(s[0]=='v'||s[0]=='V')) s=s.substr(1);
  size_t plus=s.find('+'); if(plus!=std::string::npos) s=s.substr(0,plus);
  size_t dash=s.find('-');
  if(dash!=std::string::npos){ v.prerelease=s.substr(dash+1); s=s.substr(0,dash); }
  auto parts=split(s,'.');
  if(parts.size()<1||parts.size()>3) return v;
  int nums[3]={0,0,0};
  for(size_t i=0;i<parts.size();i++) if(!toNonNeg(parts[i],nums[i])) return v;
  v.major=nums[0]; v.minor=nums[1]; v.patch=nums[2]; v.valid=true;
  return v;
}
static int cmpInt(int a,int b){ return a<b?-1:(a>b?1:0); }
int compareVersions(const Version& a,const Version& b){
  if(int c=cmpInt(a.major,b.major)) return c;
  if(int c=cmpInt(a.minor,b.minor)) return c;
  if(int c=cmpInt(a.patch,b.patch)) return c;
  if(a.prerelease.empty()&&b.prerelease.empty()) return 0;
  if(a.prerelease.empty()) return 1;    // estavel > prerelease
  if(b.prerelease.empty()) return -1;
  auto pa=split(a.prerelease,'.'), pb=split(b.prerelease,'.');
  for(size_t i=0;i<pa.size()&&i<pb.size();i++){
    int na,nb; bool ia=toNonNeg(pa[i],na), ib=toNonNeg(pb[i],nb);
    if(ia&&ib){ if(int c=cmpInt(na,nb)) return c; }
    else if(ia!=ib) return ia?-1:1;     // numerico < alfanumerico
    else if(pa[i]!=pb[i]) return pa[i]<pb[i]?-1:1;
  }
  return cmpInt((int)pa.size(),(int)pb.size());
}
bool isNewer(const std::string& candidate,const std::string& current){
  Version a=parseVersion(candidate), b=parseVersion(current);
  return a.valid&&b.valid&&compareVersions(a,b)>0;
}
} // namespace metrone
