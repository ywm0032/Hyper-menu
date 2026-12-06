#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstddef>
namespace hypermenu {
struct UiPoint{float x,y;};
inline UiPoint clampOrb(UiPoint p,float w,float h,float margin){
    auto axis=[margin](float v,float limit){float m=std::min(margin,std::max(0.f,limit*.5f));return std::clamp(std::isfinite(v)?v:limit*.5f,m,std::max(m,limit-m));};
    return {axis(p.x,w),axis(p.y,h)};
}
inline UiPoint finishOrb(UiPoint p,float w,float h,float margin,bool snap){
    p=clampOrb(p,w,h,margin);
    if(snap)p.x=p.x<w*.5f?std::min(margin,w*.5f):std::max(w*.5f,w-margin);
    return p;
}
inline float panelScale(float screenW,float screenH,float w,float h,bool expanded){
    return std::min(screenW/w,screenH/h)*(expanded?.965f:.80f);
}
template<class Bytes>bool validAvatarPng(Bytes const& data){
    if(data.size()<33||data.size()>2u*1024u*1024u)return false;
    constexpr unsigned char sig[]={137,80,78,71,13,10,26,10};
    auto byte=[&](std::size_t i){return static_cast<unsigned char>(data[i]);};
    for(std::size_t i=0;i<8;++i)if(byte(i)!=sig[i])return false;
    auto u32=[&](std::size_t i){return (std::uint32_t(byte(i))<<24)|(std::uint32_t(byte(i+1))<<16)|(std::uint32_t(byte(i+2))<<8)|std::uint32_t(byte(i+3));};
    if(u32(8)!=13||byte(12)!='I'||byte(13)!='H'||byte(14)!='D'||byte(15)!='R')return false;
    auto w=u32(16),h=u32(20);return w>0&&h>0&&w<=1024&&h<=1024;
}
}
