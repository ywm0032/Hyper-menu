#include "touch_image.hpp"
#include "ui_math.hpp"
#include <webp/decode.h>
#include <cstring>
#include <cstdlib>
#include <memory>

// Bound decoder scratch space too. A small PNG can have a very large stream
// of compressed metadata or more decompressed data than its declared size.
namespace {
constexpr std::size_t imageBudget=32u*1024u*1024u;
struct alignas(std::max_align_t) Block {std::size_t size;};
thread_local std::size_t inUse=0;
void* allocatePixels(std::size_t bytes){
    if(bytes>imageBudget-inUse)return nullptr;
    auto block=static_cast<Block*>(std::malloc(sizeof(Block)+bytes));
    if(!block)return nullptr;
    block->size=bytes;inUse+=bytes;
    return block+1;
}
void freePixels(void* p){
    if(!p)return;
    auto b=static_cast<Block*>(p)-1;inUse-=b->size;std::free(b);
}
void* resizePixels(void* p,std::size_t bytes){
    if(!p)return allocatePixels(bytes);
    auto b=static_cast<Block*>(p)-1;
    auto old=b->size;
    if(bytes>imageBudget-inUse+old)return nullptr;
    auto fresh=static_cast<Block*>(std::realloc(b,sizeof(Block)+bytes));
    if(!fresh)return nullptr;
    inUse=inUse-old+bytes;fresh->size=bytes;return fresh+1;
}
}
#define STBI_MALLOC(sz) allocatePixels(sz)
#define STBI_REALLOC(p,sz) resizePixels(p,sz)
#define STBI_FREE(p) freePixels(p)
#define STBI_NO_STDIO
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_MAX_DIMENSIONS 1024
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
namespace hypermenu {
TouchImage decodeTouchImage(std::vector<std::uint8_t> const& data){
    if(data.size()<16||data.size()>maxAvatarBytes)return {};
    auto p=data.data();
    const auto n=int(data.size());
    TouchImage result;
    auto& w=result.width;auto& h=result.height;
    auto valid=[&](){return w>0&&w<=1024&&h>0&&h<=1024;};
    if(!std::memcmp(p,"RIFF",4)&&!std::memcmp(p+8,"WEBP",4)){
        auto len=unsigned(p[4])|(unsigned(p[5])<<8)|(unsigned(p[6])<<16)|(unsigned(p[7])<<24);
        WebPBitstreamFeatures info{};
        if(len!=data.size()-8||WebPGetFeatures(p,n,&info)!=VP8_STATUS_OK||info.has_animation)return {};
        w=info.width;h=info.height;
        if(!valid())return {};
        result.pixels.resize(w*h*4);
        if(!WebPDecodeRGBAInto(p,n,result.pixels.data(),result.pixels.size(),w*4))return {};
    }else{
        bool jpeg=p[0]==255&&p[1]==216&&p[2]==255&&p[n-2]==255&&p[n-1]==217;
        if(!jpeg&&!validAvatarPng(data))return {};
        int components=0;
        if(!stbi_info_from_memory(p,n,&w,&h,&components)||!valid())return {};
        std::unique_ptr<unsigned char,decltype(&stbi_image_free)> pixels(
            stbi_load_from_memory(p,n,&w,&h,&components,4),stbi_image_free);
        if(!pixels||!valid())return {};
        result.pixels.assign(pixels.get(),pixels.get()+w*h*4);
    }
    return result;
}
} // namespace hypermenu

#define STBI_WRITE_NO_STDIO
#define STB_IMAGE_WRITE_STATIC
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
std::vector<std::uint8_t> hypermenu::encodeIconPng(std::vector<std::uint8_t> const& rgba256){
    using Bytes=std::vector<std::uint8_t>;
    Bytes png;
    if(rgba256.size()!=256*256*4)return {};
    auto append=[](void* out,void* data,int size){
        auto& bytes=*static_cast<Bytes*>(out);
        auto first=static_cast<std::uint8_t*>(data);
        bytes.insert(bytes.end(),first,first+size);
    };
    if(!stbi_write_png_to_func(append,&png,256,256,4,rgba256.data(),256*4))return {};
    return png;
}
