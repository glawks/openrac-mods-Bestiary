// SPDX-License-Identifier: GPL-3.0-or-later
#include "native_thumbnails.hpp"
#include "../../shared/owned-model-raster/raster.hpp"
#include "common/json.h"
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#endif
namespace salvage {
namespace {
using openrac::json::Value;namespace fs=std::filesystem;
using Bytes=std::vector<unsigned char>;
constexpr unsigned Size=ThumbnailBitmap::dimension;
using owned_model_raster::utf8_path;
using owned_model_raster::Model;
constexpr std::string_view kRobotRasterVersion = "robot-thumb-1";
std::uint64_t hash(const unsigned char* bytes,std::size_t count,std::uint64_t n=14695981039346656037ull){for(std::size_t i=0;i<count;++i){n^=bytes[i];n*=1099511628211ull;}return n;}
Bytes read_file(const fs::path& path,std::size_t maximum=64*1024*1024){
 std::ifstream stream(path,std::ios::binary|std::ios::ate);if(!stream)throw std::runtime_error("Cannot read part asset: "+path.filename().string());
 const auto length=stream.tellg();if(length<0||std::uint64_t(length)>maximum)throw std::runtime_error("Part asset exceeds safe size");
 Bytes bytes(static_cast<std::size_t>(length));stream.seekg(0);if(!bytes.empty()&&!stream.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(bytes.size())))throw std::runtime_error("Truncated part asset");return bytes;
}
#ifdef _WIN32
using Microsoft::WRL::ComPtr;
struct ComScope {HRESULT result=CoInitializeEx(nullptr,COINIT_MULTITHREADED);~ComScope(){if(SUCCEEDED(result))CoUninitialize();}};
void checked(HRESULT result,const char* operation){if(FAILED(result))throw std::runtime_error(operation);}
ComPtr<IWICImagingFactory> imaging(){ComPtr<IWICImagingFactory> factory;checked(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)),"Cannot create thumbnail decoder");return factory;}
void indexed(const Bytes& rgba,ThumbnailBitmap& out){
 ComScope com;
 auto factory=imaging();ComPtr<IWICBitmap> image;checked(factory->CreateBitmapFromMemory(Size,Size,GUID_WICPixelFormat32bppRGBA,Size*4,UINT(rgba.size()),const_cast<BYTE*>(rgba.data()),&image),"Cannot create part raster");
 ComPtr<IWICPalette> palette;checked(factory->CreatePalette(&palette),"Cannot create part palette");checked(palette->InitializeFromBitmap(image.Get(),255,TRUE),"Cannot quantize part raster");
 std::array<WICColor,256> colors{};UINT count{};checked(palette->GetColors(UINT(colors.size()),colors.data(),&count),"Cannot copy part palette");
 unsigned transparent=0;for(unsigned i=0;i<count;++i)if((colors[i]>>24)==0){transparent=i;break;}
 ComPtr<IWICFormatConverter> convert;checked(factory->CreateFormatConverter(&convert),"Cannot create indexed converter");
 checked(convert->Initialize(image.Get(),GUID_WICPixelFormat8bppIndexed,WICBitmapDitherTypeNone,palette.Get(),50,WICBitmapPaletteTypeCustom),"Cannot index part raster");
 checked(convert->CopyPixels(nullptr,Size,UINT(out.pixels.size()),out.pixels.data()),"Cannot copy indexed raster");
 for(auto& pixel:out.pixels)pixel=std::uint8_t(pixel==transparent?0:pixel==0?transparent:pixel);
 for(unsigned i=0;i<count;++i){const unsigned logical=i==transparent?0:i==0?transparent:i;const unsigned physical=(logical&~0x18u)|((logical&8u)<<1)|((logical&0x10u)>>1);const auto c=colors[i];
  out.palette[physical*4]=std::uint8_t(c>>16);out.palette[physical*4+1]=std::uint8_t(c>>8);out.palette[physical*4+2]=std::uint8_t(c);out.palette[physical*4+3]=std::uint8_t(((c>>24)+1)/2);}
 out.palette[3]=0;
}
#else
void indexed(const Bytes&,ThumbnailBitmap&){throw std::runtime_error("Windows WIC thumbnail quantization required");}
#endif
constexpr std::uint64_t CacheMagic=0x31544d4854535255ull;
bool read_cache(const fs::path& path,std::uint64_t expected,ThumbnailBitmap& out){
 try{
  const auto raw=read_file(path,32+Size*Size+1024);if(raw.size()!=32+Size*Size+1024)return false;
  std::uint64_t header[4];std::memcpy(header,raw.data(),sizeof header);
  if(header[0]!=CacheMagic||header[1]!=expected||header[2]!=hash(raw.data()+32,Size*Size)||header[3]!=hash(raw.data()+32+Size*Size,1024)||raw[32+Size*Size+3]!=0)return false;
  for(unsigned i=3;i<1024;i+=4)if(raw[32+Size*Size+i]>128)return false;
  std::memcpy(out.pixels.data(),raw.data()+32,Size*Size);std::memcpy(out.palette.data(),raw.data()+32+Size*Size,1024);out.source_hash=expected;return true;
 }catch(...){return false;}
}
}

fs::path thumbnail_levels(const std::vector<fs::path>& arguments,std::string_view version,
                          const fs::path& environment_data) {
 return owned_model_raster::levels_from_arguments(arguments,version,environment_data);
}

bool render_thumbnail(const fs::path& glb,ThumbnailBitmap& out,std::string& error){
 try{
  const Model model(glb,kRobotRasterVersion);ThumbnailBitmap result;result.source_hash=model.fingerprint();
  indexed(model.render(Size),result);out=result;error.clear();return true;
 }catch(const std::exception& e){error=e.what();return false;}
}
bool write_thumbnail_png(const fs::path& path,const ThumbnailBitmap& bitmap,std::string& error){
 try{
#ifdef _WIN32
  ComScope com;Bytes rgba(Size*Size*4);for(unsigned i=0;i<bitmap.pixels.size();++i){const unsigned n=bitmap.pixels[i],p=(n&~0x18u)|((n&8u)<<1)|((n&0x10u)>>1);
   for(unsigned k=0;k<3;++k)rgba[i*4+k]=bitmap.palette[p*4+k];rgba[i*4+3]=std::uint8_t(std::min(255u,unsigned(bitmap.palette[p*4+3])*2));}
  auto factory=imaging();ComPtr<IWICBitmap> image;checked(factory->CreateBitmapFromMemory(Size,Size,GUID_WICPixelFormat32bppRGBA,Size*4,UINT(rgba.size()),rgba.data(),&image),"Cannot create thumbnail output");
  ComPtr<IWICStream> stream;checked(factory->CreateStream(&stream),"Cannot create PNG stream");checked(stream->InitializeFromFilename(path.c_str(),GENERIC_WRITE),"Cannot write thumbnail PNG");
  ComPtr<IWICBitmapEncoder> encoder;checked(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder),"Cannot create PNG encoder");checked(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache),"Cannot initialize PNG encoder");
  ComPtr<IWICBitmapFrameEncode> frame;ComPtr<IPropertyBag2> properties;checked(encoder->CreateNewFrame(&frame,&properties),"Cannot create PNG frame");checked(frame->Initialize(properties.Get()),"Cannot initialize PNG frame");checked(frame->SetSize(Size,Size),"Cannot set PNG size");WICPixelFormatGUID format=GUID_WICPixelFormat32bppRGBA;checked(frame->SetPixelFormat(&format),"Cannot set PNG format");
  ComPtr<IWICFormatConverter> convert;checked(factory->CreateFormatConverter(&convert),"Cannot create PNG converter");checked(convert->Initialize(image.Get(),format,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"Cannot convert PNG output");checked(frame->WriteSource(convert.Get(),nullptr),"Cannot write PNG pixels");checked(frame->Commit(),"Cannot commit PNG frame");checked(encoder->Commit(),"Cannot commit PNG output");error.clear();return true;
#else
  (void)path;(void)bitmap;error="PNG output requires Windows";return false;
#endif
 }catch(const std::exception& e){error=e.what();return false;}
}
struct NativeThumbnails::State:NativeMemory {
 GuestArena& arena;fs::path levels,cache;std::string error;std::map<PartId,ThumbnailBitmap> bitmaps;
 unsigned storage{},capacity{};int level=-1;
 State(const openrac_api* api,GuestArena& a,fs::path l,fs::path c):NativeMemory(api),arena(a),levels(std::move(l)),cache(std::move(c)){}
 const ThumbnailBitmap* bitmap(const PartDescriptor& part){
  const auto found=bitmaps.find(part.id);if(found!=bitmaps.end())return &found->second;
  if(levels.empty()){error="No content root: pass --levels, --data or OPENRAC_DATA";return nullptr;}
  fs::path mesh;
  for(int n=0;n<=18&&mesh.empty();++n){char folder[16];std::snprintf(folder,sizeof folder,"level_%02d",n);const auto root=levels/folder;
   Value manifest;std::string parse_error;if(!openrac::json::parse_file((root/"manifest.json").string(),manifest,parse_error))continue;
   const auto& classes=manifest["classes"]["moby"];if(!classes[std::to_string(part.source_class)].is_object())continue;
   const auto file=classes[std::to_string(part.fragment_class)]["mesh"].string();if(file.empty())continue;
   const auto candidate=(root/utf8_path(file)).lexically_normal();const auto relative=candidate.lexically_relative(root.lexically_normal());
   if(relative.empty()||relative.is_absolute()||*relative.begin()=="..")continue;if(fs::is_regular_file(candidate))mesh=candidate;
  }
  if(mesh.empty()){error="Owned-disc model for this component is unavailable";return nullptr;}
  const Model model(mesh,kRobotRasterVersion);const auto expected=model.fingerprint();
  const auto target=cache/(std::to_string(part.id)+"-"+std::to_string(expected)+".rst");ThumbnailBitmap image;
  if(!cache.empty()&&read_cache(target,expected,image))return &bitmaps.emplace(part.id,std::move(image)).first->second;
  image.source_hash=expected;indexed(model.render(Size),image);
  if(!cache.empty()){std::error_code code;fs::create_directories(cache,code);if(!code){auto pending=target;pending+=".pending";
    std::ofstream file(pending,std::ios::binary|std::ios::trunc);if(file){const std::uint64_t header[4]{CacheMagic,image.source_hash,hash(image.pixels.data(),image.pixels.size()),hash(image.palette.data(),image.palette.size())};
     file.write(reinterpret_cast<const char*>(header),sizeof header);file.write(reinterpret_cast<const char*>(image.pixels.data()),image.pixels.size());file.write(reinterpret_cast<const char*>(image.palette.data()),image.palette.size());file.flush();const bool good=bool(file);file.close();
     if(good){fs::rename(pending,target,code);if(code&&fs::exists(target)){fs::remove(target,code);code.clear();fs::rename(pending,target,code);}}}}}
  return &bitmaps.emplace(part.id,std::move(image)).first->second;
 }
 bool draw(unsigned screen,const PartDescriptor& part){
  if(!api_||!api_->memory||!api_->loaded_level||!valid(screen,0x28)||!arena.begin())return false;
  const int current=api_->loaded_level();if(current!=level){storage=capacity=0;level=current;}
  const int width=read<int>(screen+0x20),height=read<int>(screen+0x24);if(width<16||height<16||width>2048||height>2048)return false;
  const auto* image=bitmap(part);if(!image)return false;
  const unsigned state=g(0x19a4e8),defs=read<unsigned>(state+0x1c),refs=read<unsigned>(state+0x20),header=read<unsigned>(state+0x18),images=read<unsigned>(state+0x24),palettes=read<unsigned>(state+0x28);
  constexpr unsigned HeaderBytes=45*4;unsigned frames=0;bool terminated=false;
  if(!valid(header,HeaderBytes)||!valid(defs,8))return false;
  for(unsigned i=0;i<1024;++i){const auto at=defs+i*8;if(!valid(at,8))return false;if(read<unsigned short>(at)==0xffff){terminated=true;break;}
   frames=std::max(frames,unsigned(read<unsigned short>(at+4))+read<unsigned short>(at+2));}
  if(!terminated||!frames||frames>16000||!valid(refs,frames*4))return false;
  unsigned image_count=read<unsigned>(header+0x44),palette_count=read<unsigned>(header+0x24);
  for(unsigned i=0;i<frames;++i){const auto value=read<unsigned>(refs+i*4);image_count=std::max(image_count,(value>>16)+1);palette_count=std::max(palette_count,(value&0xffffu)+1);}
  if(image_count>8190||palette_count>8191||!valid(images,image_count*8)||!valid(palettes,palette_count*8))return false;
  const unsigned image_bytes=(image_count+1)*8,palette_bytes=(palette_count+1)*8,refs_bytes=(frames+1)*4;
  const unsigned pixels_offset=(image_bytes+palette_bytes+refs_bytes+HeaderBytes+63)&~63u,required=pixels_offset+Size*Size+1024;
  if(!arena.owns(storage,required)||capacity<required){storage=arena.allocate(required);capacity=storage?required:0;}if(!storage)return false;
  const auto image_copy=storage,palette_copy=image_copy+image_bytes,refs_copy=palette_copy+palette_bytes,header_copy=refs_copy+refs_bytes,pixels=storage+pixels_offset,clut=pixels+Size*Size;
  std::memcpy(api_->memory+image_copy,api_->memory+images,image_count*8);std::memcpy(api_->memory+palette_copy,api_->memory+palettes,palette_count*8);std::memcpy(api_->memory+refs_copy,api_->memory+refs,frames*4);std::memcpy(api_->memory+header_copy,api_->memory+header,HeaderBytes);
  std::memcpy(api_->memory+pixels,image->pixels.data(),image->pixels.size());std::memcpy(api_->memory+clut,image->palette.data(),image->palette.size());
  write<unsigned>(header_copy+0x44,image_count+1);write<unsigned>(header_copy+0x24,palette_count+1);
  const auto own_image=image_copy+image_count*8,own_palette=palette_copy+palette_count*8;write(own_image,pixels);write<unsigned short>(own_image+4,0);write<unsigned char>(own_image+6,7);write<unsigned char>(own_image+7,7);write(own_palette,clut);write<unsigned>(own_palette+4,0);write(refs_copy+frames*4,(image_count<<16)|palette_count);
  using Begin=void(*)(int);using End=void(*)();using Draw=void(*)(int,int,int,int,int,int);
  const auto begin=reinterpret_cast<Begin>(api_->function("func_001F4630"));const auto end=reinterpret_cast<End>(api_->function("func_001F4748"));const auto draw=reinterpret_cast<Draw>(api_->function("func_00200468"));if(!begin||!end||!draw)return false;
  write(state+0x18,header_copy);write(state+0x20,refs_copy);write(state+0x24,image_copy);write(state+0x28,palette_copy);
  struct Restore {State& s;unsigned state,header,refs,images,palettes,own_header,own_refs,own_images,own_palettes;
   bool owns()const{return s.read<unsigned>(state+0x18)==own_header&&s.read<unsigned>(state+0x20)==own_refs&&s.read<unsigned>(state+0x24)==own_images&&s.read<unsigned>(state+0x28)==own_palettes;}
   ~Restore(){if(owns()){s.write(state+0x18,header);s.write(state+0x20,refs);s.write(state+0x24,images);s.write(state+0x28,palettes);}}} restore{*this,state,header,refs,images,palettes,header_copy,refs_copy,image_copy,palette_copy};
  begin(0);const int size=std::max(8,std::min(width-12,height-12));draw(int(frames),(width-size)/2,(height-size)/2,size,size,128);end();
  if(!restore.owns()){error="Another texture owner changed the pane during thumbnail drawing";return false;}
  for(unsigned i=0;i<image_count;++i)write<unsigned short>(images+i*8+4,read<unsigned short>(image_copy+i*8+4));
  for(unsigned i=0;i<palette_count;++i)write<unsigned short>(palettes+i*8+4,read<unsigned short>(palette_copy+i*8+4));
  for(unsigned i=0;i<45;++i)if(i!=0x24/4&&i!=0x44/4)write<unsigned>(header+i*4,read<unsigned>(header_copy+i*4));
  error.clear();return true;
 }
};
NativeThumbnails::NativeThumbnails(const openrac_api* api,GuestArena& arena,fs::path cache):NativeThumbnails(api,arena,owned_model_raster::levels_for_process(api&&api->version?api->version:""),std::move(cache)){}
NativeThumbnails::NativeThumbnails(const openrac_api* api,GuestArena& arena,fs::path levels,fs::path cache):state_(std::make_unique<State>(api,arena,std::move(levels),std::move(cache))){}
NativeThumbnails::~NativeThumbnails()=default;
bool NativeThumbnails::draw(unsigned screen,const PartDescriptor& part){try{return state_->draw(screen,part);}catch(const std::exception& e){state_->error=e.what();return false;}}
void NativeThumbnails::reset(){state_->storage=state_->capacity=0;state_->level=-1;}
const std::string& NativeThumbnails::last_error()const noexcept{return state_->error;}
}
