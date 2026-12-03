// SPDX-License-Identifier: GPL-3.0-or-later
#include "asset_inventory.hpp"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
namespace fs=std::filesystem;
unsigned checks{};
void check(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
const std::string abc="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad";
const std::string empty="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
const std::string million_a="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0";
void write(const fs::path& path,const std::string& bytes){fs::create_directories(path.parent_path());std::ofstream stream(path,std::ios::binary);stream.write(bytes.data(),std::streamsize(bytes.size()));check(bool(stream),"write synthetic fixture");}
struct Fixture {
    fs::path parent=fs::weakly_canonical(fs::temp_directory_path());
    fs::path root=parent/("space-asset-inventory-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Fixture(){check(fs::create_directory(root),"create fresh fixture");}
    ~Fixture(){
        // A computed recursive cleanup is permitted only inside this fresh
        // fixture under the canonical temp parent, never any source/cache root.
        std::error_code error;
        const auto resolved=fs::weakly_canonical(root,error);
        if(!error&&resolved==root&&root.parent_path()==parent&&root.filename().string().rfind("space-asset-inventory-",0)==0)
            fs::remove_all(root,error);
    }
};
std::string baseline(const fs::path& root){
    std::string inventory;
    for(const char* name:{"assets.tsv","font.tsv","font.rgba.bin","space_sky.rgba.bin","radar.rgba.bin"}){
        write(root/name,"abc");inventory+=abc+"  "+name+'\n';
    }
    write(root/"empty.bin","");inventory+=empty+"  empty.bin\n";
    write(root/"cache-ready.txt","SVASSET1\npal\n");
    write(root/"asset-manifest.json","synthetic receipt excluded to prevent a hash cycle");
    return inventory;
}
}
int main(){
    try{
        using spacevoyages::verify_asset_inventory;
        Fixture fixture;const auto pack=fixture.root/"cache";
        const auto inventory=baseline(pack);const auto manifest=pack/"cache-inventory.sha256";
        write(manifest,inventory);
#ifdef _WIN32
        check(verify_asset_inventory(pack),"actual BCrypt empty and abc SHA-256 vectors");
        write(pack/"large.bin",std::string(1000000,'a'));write(manifest,inventory+million_a+"  large.bin\n");
        check(verify_asset_inventory(pack),"streaming million-a SHA-256 vector");fs::remove(pack/"large.bin");
        write(manifest,inventory);write(pack/"font.rgba.bin","abd");
        check(!verify_asset_inventory(pack),"same-size payload corruption");write(pack/"font.rgba.bin","abc");
        fs::remove(pack/"font.tsv");check(!verify_asset_inventory(pack),"removed payload");write(pack/"font.tsv","abc");
        write(pack/"unlisted.bin","abc");check(!verify_asset_inventory(pack),"every referenced or extra file must be covered");fs::remove(pack/"unlisted.bin");
        write(manifest,inventory+abc+"  assets.tsv\n");check(!verify_asset_inventory(pack),"duplicate listed path");
        write(manifest,inventory+abc+"  ASSETS.TSV\n");check(!verify_asset_inventory(pack),"case alias of the same Windows path");
        for(const auto& bad:std::vector<std::string>{"../outside.bin","/outside.bin","C:/outside.bin","folder\\outside.bin","./assets.tsv","folder//file.bin","assets.tsv.","assets.tsv ","cache-inventory.sha256","cache-ready.txt","asset-manifest.json",std::string("bad\0name",8)}){
            write(manifest,inventory+abc+"  "+bad+'\n');check(!verify_asset_inventory(pack),"unsafe or excluded name");
        }
        auto invalid=inventory;invalid[0]='A';write(manifest,invalid);check(!verify_asset_inventory(pack),"uppercase hex rejected");
        invalid=inventory;invalid[0]='g';write(manifest,invalid);check(!verify_asset_inventory(pack),"invalid hex rejected");
        invalid=inventory;invalid[64]='*';write(manifest,invalid);check(!verify_asset_inventory(pack),"exact two-space separator required");
        write(manifest,inventory.substr(0,inventory.size()-1));check(!verify_asset_inventory(pack),"unterminated inventory rejected");
        write(manifest,inventory.substr(inventory.find('\n')+1));check(!verify_asset_inventory(pack),"required runtime files must be listed");
        const auto unicode=fs::u8path(u8"dati/\u00e8 voce.bin");write(pack/unicode,"abc");write(manifest,inventory+abc+"  "+unicode.generic_u8string()+'\n');
        check(verify_asset_inventory(pack),"UTF-8 relative filenames and spaces");fs::remove(pack/unicode);fs::remove((pack/unicode).parent_path());
        // A file exceeding its budget is rejected before hashing its contents.
        write(pack/"too-large.bin","");fs::resize_file(pack/"too-large.bin",128ull*1024*1024+1);
        write(manifest,inventory+empty+"  too-large.bin\n");check(!verify_asset_inventory(pack),"128 MiB per-file budget");fs::remove(pack/"too-large.bin");
        const auto outside=fixture.root/"outside";fs::create_directory(outside);write(outside/"payload.bin","abc");
        std::error_code link_error;fs::create_directory_symlink(outside,pack/"escape",link_error);
        if(!link_error){
            write(manifest,inventory+abc+"  escape/payload.bin\n");check(!verify_asset_inventory(pack),"directory symlink cannot escape the root");
            fs::remove(pack/"escape");
        }else std::puts("SKIP: directory symlink fixture requires Windows developer mode or privilege");
        // Resource count is bounded even when every digest and file is valid.
        auto excessive=inventory;
        for(unsigned i=0;i<4091;++i){const auto name="many/"+std::to_string(i)+".bin";write(pack/name,"");excessive+=empty+"  "+name+'\n';}
        write(manifest,excessive);check(!verify_asset_inventory(pack),"4096-file count budget");
        fs::remove_all(pack/"many");write(manifest,inventory);
        check(verify_asset_inventory(pack),"failure never mutates the owned cache");
#else
        check(!verify_asset_inventory(pack),"unsupported native hashing fails closed");
#endif
        check(!verify_asset_inventory({}),"empty root rejected");
        check(!verify_asset_inventory(fixture.root/"missing"),"missing root rejected");
        std::printf("PASS: asset inventory (%u checks), native SHA-256, full coverage, path safety and resource bounds\n",checks);
        return 0;
    }catch(const std::exception& error){std::fprintf(stderr,"asset inventory: %s\n",error.what());return 1;}
}
