#pragma once
#include "Arduino.h"
#include <map>
class Preferences{ public: static std::map<std::string,std::string>& store(){static std::map<std::string,std::string> m;return m;}
  bool begin(const char*,bool=false){return true;} void end(){}
  size_t putBytes(const char*k,const void*p,size_t n){store()[k]=std::string((const char*)p,n);return n;}
  size_t getBytesLength(const char*k){auto i=store().find(k);return i==store().end()?0:i->second.size();}
  size_t getBytes(const char*k,void*p,size_t n){auto i=store().find(k);if(i==store().end())return 0;size_t m=std::min(n,i->second.size());memcpy(p,i->second.data(),m);return m;}
  bool isKey(const char*k){return store().count(k);} bool remove(const char*k){return store().erase(k);} };
