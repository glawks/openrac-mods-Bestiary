// SPDX-License-Identifier: GPL-3.0-or-later
#include "asset_inventory.hpp"
#include <array>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#endif

namespace spacevoyages {
#ifdef _WIN32
namespace {
namespace fs=std::filesystem;
constexpr std::uint64_t file_limit=128ull*1024*1024,total_limit=2ull*1024*1024*1024;
constexpr std::size_t count_limit=4096,inventory_limit=2*1024*1024,path_limit=4096;

struct Handle {
    HANDLE value=INVALID_HANDLE_VALUE;
    explicit Handle(HANDLE handle):value(handle){}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){if(value&&value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
    explicit operator bool()const{return value&&value!=INVALID_HANDLE_VALUE;}
};
struct Algorithm {
    BCRYPT_ALG_HANDLE value{};
    Algorithm(){if(BCryptOpenAlgorithmProvider(&value,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)value=nullptr;}
    ~Algorithm(){if(value)BCryptCloseAlgorithmProvider(value,0);}
};
struct Hash {
    BCRYPT_HASH_HANDLE value{};
    ~Hash(){if(value)BCryptDestroyHash(value);}
};
std::wstring final_path(HANDLE file){
    const DWORD needed=GetFinalPathNameByHandleW(file,nullptr,0,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!needed||needed>32768)return {};
    std::wstring result(needed,L'\0');
    const DWORD written=GetFinalPathNameByHandleW(file,result.data(),needed,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!written||written>=needed)return {};
    result.resize(written);
    while(!result.empty()&&result.back()==L'\\')result.pop_back();
    return result;
}
bool below(const std::wstring& file,const std::wstring& root){
    return file.size()>root.size()&&file[root.size()]==L'\\'&&
        CompareStringOrdinal(file.data(),int(root.size()),root.data(),int(root.size()),TRUE)==CSTR_EQUAL;
}
struct OrdinalLess {
    bool operator()(const std::wstring& left,const std::wstring& right)const{
        return CompareStringOrdinal(left.c_str(),int(left.size()),right.c_str(),int(right.size()),TRUE)==CSTR_LESS_THAN;
    }
};
bool regular_size(HANDLE file,std::uint64_t& size){
    FILE_STANDARD_INFO info{};
    if(!GetFileInformationByHandleEx(file,FileStandardInfo,&info,sizeof info)||info.Directory||info.EndOfFile.QuadPart<0)return false;
    size=std::uint64_t(info.EndOfFile.QuadPart);return true;
}
bool relative_name(const std::string& value){
    if(value.empty()||value.size()>path_limit||value.front()=='/'||value.find_first_of("\\:")!=std::string::npos)return false;
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,value.data(),int(value.size()),nullptr,0))return false;
    for(unsigned char c:value)if(c<32||c==127)return false;
    std::size_t start=0;
    while(start<value.size()){
        const auto end=value.find('/',start),length=(end==std::string::npos?value.size():end)-start;
        if(!length)return false;
        const auto part=value.substr(start,length);
        if(part=="."||part==".."||part.back()=='.'||part.back()==' ')return false;
        if(end==std::string::npos)return true;
        start=end+1;
    }
    return false;
}
bool digest(HANDLE file,BCRYPT_ALG_HANDLE algorithm,std::array<unsigned char,32>& result,std::uint64_t size){
    DWORD object_size{},hash_size{},written{};
    if(BCryptGetProperty(algorithm,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&object_size),sizeof object_size,&written,0)<0||
       written!=sizeof object_size||!object_size||object_size>1024*1024)return false;
    if(BCryptGetProperty(algorithm,BCRYPT_HASH_LENGTH,reinterpret_cast<PUCHAR>(&hash_size),sizeof hash_size,&written,0)<0||
       written!=sizeof hash_size||hash_size!=result.size())return false;
    std::vector<unsigned char> storage(object_size);Hash hash;
    if(BCryptCreateHash(algorithm,&hash.value,storage.data(),object_size,nullptr,0,0)<0)return false;
    std::array<unsigned char,65536> buffer{};std::uint64_t consumed=0;
    for(;;){
        DWORD got{};if(!ReadFile(file,buffer.data(),DWORD(buffer.size()),&got,nullptr))return false;
        if(!got)break;
        if(got>size-consumed||BCryptHashData(hash.value,buffer.data(),got,0)<0)return false;
        consumed+=got;
    }
    return consumed==size&&BCryptFinishHash(hash.value,result.data(),ULONG(result.size()),0)>=0;
}
bool verify(const fs::path& requested_root,AssetInventoryKind kind){
    const bool native=kind==AssetInventoryKind::NativeSdk42;
    const char* inventory_name=native?"native-inventory.sha256":"cache-inventory.sha256";
    const char* ready_name=native?"native-ready.txt":"cache-ready.txt";
    const char* receipt_name=native?"native-assets.json":"asset-manifest.json";
    if(requested_root.empty())return false;
    std::error_code error;
    const auto root=fs::absolute(requested_root,error).lexically_normal();if(error)return false;
    if(fs::is_symlink(fs::symlink_status(root,error))||error)return false;
    Handle directory(CreateFileW(root.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,nullptr));
    if(!directory)return false;
    BY_HANDLE_FILE_INFORMATION root_info{};
    if(!GetFileInformationByHandle(directory.value,&root_info)||!(root_info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))return false;
    const auto root_name=final_path(directory.value);if(root_name.empty())return false;
    const auto inventory=root/inventory_name;
    if(fs::is_symlink(fs::symlink_status(inventory,error))||error)return false;
    Handle input(CreateFileW(inventory.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    std::uint64_t inventory_size{};
    if(!input||!below(final_path(input.value),root_name)||!regular_size(input.value,inventory_size)||!inventory_size||inventory_size>inventory_limit)return false;
    std::string records(std::size_t(inventory_size),'\0');DWORD read{};
    if(!ReadFile(input.value,records.data(),DWORD(records.size()),&read,nullptr)||read!=records.size()||records.back()!='\n')return false;
    Algorithm algorithm;if(!algorithm.value)return false;
    std::set<std::string> listed;
    std::set<std::wstring,OrdinalLess> resolved;
    std::uint64_t total=0;std::size_t start=0;
    while(start<records.size()){
        const auto end=records.find('\n',start);
        if(end==std::string::npos||end-start<67||records[start+64]!=' '||records[start+65]!=' ')return false;
        std::array<unsigned char,32> expected{};
        for(std::size_t i=0;i<64;++i){
            const char c=records[start+i];unsigned nibble{};
            if(c>='0'&&c<='9')nibble=unsigned(c-'0');else if(c>='a'&&c<='f')nibble=unsigned(c-'a'+10);else return false;
            expected[i/2]|=static_cast<unsigned char>(nibble<<(i%2?0:4));
        }
        const auto name=records.substr(start+66,end-start-66);
        if(!relative_name(name)||name==inventory_name||name==ready_name||name==receipt_name||!listed.insert(name).second||listed.size()>count_limit)return false;
        const auto path=root/fs::u8path(name);
        if(fs::is_symlink(fs::symlink_status(path,error))||error)return false;
        Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
        if(!file)return false;
        const auto physical=final_path(file.value);std::uint64_t size{};
        if(!below(physical,root_name)||!resolved.insert(physical).second||!regular_size(file.value,size)||size>file_limit||size>total_limit-total)return false;
        total+=size;std::array<unsigned char,32> actual{};
        if(!digest(file.value,algorithm.value,actual,size)||actual!=expected)return false;
        start=end+1;
    }
    if(native){if(!listed.count("native-assets.tsv"))return false;}
    else for(const char* required:{"assets.tsv","font.tsv","font.rgba.bin","space_sky.rgba.bin","radar.rgba.bin"})
        if(!listed.count(required))return false;
    // Exact coverage makes every manifest reference subject to the digest:
    // an existing unlisted payload cannot pass even before SceneAssets::read.
    std::size_t entries=0,files=0;
    fs::recursive_directory_iterator item(root,fs::directory_options::none,error),last;if(error)return false;
    for(;item!=last;item.increment(error)){
        if(error||++entries>count_limit*2+2)return false;
        const auto status=item->symlink_status(error);if(error||fs::is_symlink(status))return false;
        if(fs::is_directory(status))continue;
        if(!fs::is_regular_file(status))return false;
        const auto name=item->path().lexically_relative(root).generic_u8string();
        if(name==inventory_name||name==ready_name||name==receipt_name)continue;
        if(!listed.count(name)||++files>count_limit)return false;
    }
    return !error&&files==listed.size();
}
}
#endif

bool verify_asset_inventory(const std::filesystem::path& root,AssetInventoryKind kind) noexcept {
#ifdef _WIN32
    try{return verify(root,kind);}catch(...){return false;}
#else
    (void)root;(void)kind;return false;
#endif
}
}
