#pragma once
#include <array>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <string_view>
#include <vector>
#if defined(_WIN32)
#include <sys/stat.h>
// GCC-built raylib uses the unprefixed MinGW spelling of this CRT function.
extern "C" int stat64i32(const char *path,struct _stat64i32 *s){return _stat64i32(path,s);}
extern "C" __declspec(dllimport) unsigned long __stdcall GetModuleFileNameW(void *,wchar_t *,unsigned long);
#endif
namespace gs {
namespace fs=std::filesystem;
inline fs::path executablePath(const char* arg){
#if defined(_WIN32)
    std::array<wchar_t,32768> buf{};
    auto count=GetModuleFileNameW(nullptr,buf.data(),(unsigned long)buf.size());
    if(count && count<buf.size())return fs::path(buf.data());
#elif defined(__linux__)
    std::error_code ec;
    auto target=fs::read_symlink("/proc/self/exe",ec);
    if(!ec)return target;
#endif
    return fs::path(arg);
}
struct Bytes {
    const u8* data=nullptr;
    int size=0;
    explicit operator bool()const{return data!=nullptr;}
    std::string text()const{return data?std::string((const char*)data,size):"";}
};
class Bundle {
    struct Entry {std::streamoff offset=0;int size=0;std::vector<u8> buffer;};
    std::map<std::string,Entry,std::less<>> entries;
    std::ifstream source;
public:
    bool open(const fs::path& path){
        source.open(path,std::ios::binary);
        if(!source)return false;
        source.seekg(0,std::ios::end);
        std::streamoff end=source.tellg();
        if(end<20)return false;
        source.seekg(end-20);
        u64 pos=0;u32 count=0;char magic[8]{};
        source.read((char*)&pos,8);source.read((char*)&count,4);source.read(magic,8);
        if(memcmp(magic,"GUTTER01",8)||pos>u64(end-20)||count>4096)return false;
        source.seekg(pos);
        for(u32 i=0;i<count;++i){
            char name[65]{};u32 size=0;
            source.read(name,64);source.read((char*)&size,4);
            auto offset=std::streamoff(source.tellg());
            if(!source||offset<0||offset+size>end-20||size>128*1024*1024)return false;
            entries[name]={offset,int(size),{}};
            source.seekg(size,std::ios::cur);
        }
        return source&&source.tellg()==end-20;
    }
    Bytes get(std::string_view path){
        auto it=entries.find(path);
        if(it==entries.end())return {};
        auto &entry=it->second;
        if(entry.buffer.empty()){
            source.clear();source.seekg(entry.offset);
            entry.buffer.resize(entry.size);
            if(!source.read((char*)entry.buffer.data(),entry.size)){entry.buffer.clear();return {};}
        }
        return {entry.buffer.data(),entry.size};
    }
    std::string text(std::string_view name){return get(name).text();}
    int count()const{return int(entries.size());}
};
} // namespace gs
