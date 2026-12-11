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

// Geometry shared with the native home renderer.
struct HomeLayout {float left,leftWidth,right,rightWidth,railBottom,railTop,cardWidth,cardHeight,bottom;};
inline HomeLayout homeLayout(float w,float h){
    constexpr float left=18, gap=8;
    float lw=std::clamp(w*.26f,102.f,160.f),right=left+lw+gap,rw=w-right-7;
    float rb=82.f,rt=h-79.f;
    return {left,lw,right,rw,rb,rt,rw*.56f,43.f,17.f};
}

struct CarouselGeometry{float leftX,centerX,rightX,peekWidth,cardWidth,cardY,cardHeight;};
inline CarouselGeometry carouselGeometry(float x,float w,float bottom){
    const float margin=6.f,gap=8.f,card=w*.56f,peek=(w-2*margin-2*gap-card)/2;
    return {x+margin,x+margin+peek+gap,x+w-margin-peek,peek,card,bottom+11.f,43.f};
}

// Use measured line height; stable across density-scaled bitmap font metrics.
inline float fontScale(float requested,float measuredLineHeight){
    return requested*1.10f/std::max(1.f,measuredLineHeight);
}

inline int wrapRail(int n,int count){return count>0?((n%count)+count)%count:0;}
inline int railDirection(int from,int to,int count){
    if(count<=1)return 0;
    int delta=wrapRail(to-from,count);
    return delta==0?0:delta<=count/2?1:-1;
}
inline float railDrag(float dx,float limit){
    if(!std::isfinite(dx)||limit<=0)return 0.f;
    return limit*std::tanh(dx/limit);
}
inline int swipeDirection(float dx,float dy,float seconds){
    if(!std::isfinite(dx)||!std::isfinite(dy)||std::abs(dx)<=std::abs(dy)*1.2f)return 0;
    const float speed=std::abs(dx)/std::max(.03f,seconds);
    if(std::abs(dx)<24.f&&(std::abs(dx)<10.f||speed<180.f))return 0;
    return dx<0?1:-1;
}

inline float fullscreenWidth(float w,float h){
    return std::clamp(w/std::max(1.f,h)*245.f,440.f,720.f);
}

inline float railStep(float width){return width+8.f;}
inline float trackDrag(float dx,float step){
    if(!std::isfinite(dx)||step<=0)return 0.f;
    return std::clamp(dx,-step,step);
}
inline float settleDuration(float remaining,float step){
    return std::clamp(.14f+.17f*std::abs(remaining)/std::max(1.f,step),.14f,.38f);
}

inline float dashboardWidth(float full){return full-42.f;}

inline int signedRailDelta(int from,int to,int count){
    int d=wrapRail(to-from,count);
    return d<=count/2?d:d-count;
}
}
