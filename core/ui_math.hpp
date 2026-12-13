#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstddef>
#include "rail_motion.hpp"
namespace hypermenu {
inline float toastRemaining(float elapsed,float duration){
    return duration>0 ? std::clamp(1.f-elapsed/duration,0.f,1.f) : 0.f;
}
struct UiPoint{float x,y;};
inline UiPoint clampOrb(UiPoint p,float w,float h,float margin){
    auto axis=[margin](float v,float limit){float m=std::min(margin,std::max(0.f,limit*.5f));return std::clamp(std::isfinite(v)?v:limit*.5f,m,std::max(m,limit-m));};
    return {axis(p.x,w),axis(p.y,h)};
}
inline UiPoint orbFraction(UiPoint p,float w,float h){
    if(!(w>0&&h>0)||!std::isfinite(w+h+p.x+p.y))return {.94f,.72f};
    return {std::clamp(p.x/w,0.f,1.f),std::clamp(p.y/h,0.f,1.f)};
}
inline UiPoint orbPosition(UiPoint normal,float w,float h,float radius){
    if(!std::isfinite(normal.x+normal.y)||normal.x<0||normal.x>1||normal.y<0||normal.y>1)normal={.94f,.72f};
    return clampOrb({normal.x*w,normal.y*h},w,h,radius+3);
}
inline UiPoint finishOrb(UiPoint p,float w,float h,float margin,bool snap){
    p=clampOrb(p,w,h,margin);
    if(snap)p.x=p.x<w*.5f?std::min(margin,w*.5f):std::max(w*.5f,w-margin);
    return p;
}
// A single target survives a stream of move events. Limit lag even after a fast flick.
inline UiPoint followOrb(UiPoint shown,UiPoint target,double dt,bool dragging){
    float dx=target.x-shown.x,dy=target.y-shown.y;
    auto distance=std::hypot(dx,dy);
    if(!std::isfinite(distance)||distance<.045f)return target;
    float remainder=float(std::exp(-std::max(0.,dt)*(dragging?165.:33.)));
    if(dragging)remainder=std::min(remainder,2.f/distance);
    if(distance*remainder<.045f)return target;
    return {target.x-dx*remainder,target.y-dy*remainder};
}
inline float cornerInset(float radius,float y){
    return radius-std::sqrt(std::max(0.f,y*(2*radius-y)));
}
struct LongPress {
    int id=-1;
    double at=0;
    bool lost=false;
    void begin(int target,double now){id=target;at=now;lost=false;}
    void move(int target,float dx,float dy){
        if(id>=0&&(target!=id||std::hypot(dx,dy)>10))lost=true;
    }
    int take(double now){
        if(lost||id<0||now-at<.45)return -1;
        int target=id;id=-1;return target;
    }
};
inline float panelScale(float screenW,float screenH,float w,float h,bool expanded){
    return std::min(screenW/w,screenH/h)*(expanded?.965f:.80f);
}
inline constexpr std::size_t maxAvatarBytes = 2u * 1024u * 1024u;
template<class Bytes>bool validAvatarPng(Bytes const& data){
    if(data.size()<58||data.size()>maxAvatarBytes)return false;
    constexpr unsigned char sig[]={137,80,78,71,13,10,26,10};
    auto byte=[&](std::size_t i){return static_cast<unsigned char>(data[i]);};
    for(std::size_t i=0;i<8;++i)if(byte(i)!=sig[i])return false;
    auto u32=[&](std::size_t i){return (std::uint32_t(byte(i))<<24)|(std::uint32_t(byte(i+1))<<16)|(std::uint32_t(byte(i+2))<<8)|std::uint32_t(byte(i+3));};
    if(u32(8)!=13||byte(12)!='I'||byte(13)!='H'||byte(14)!='D'||byte(15)!='R')return false;
    const auto w=u32(16),h=u32(20);
    if(!w||!h||w>1024||h>1024||byte(26)||byte(27)||byte(28)>1)return false;
    const auto depth=byte(24),type=byte(25);
    if(type!=0&&type!=2&&type!=3&&type!=4&&type!=6)return false;
    if(depth!=8&&!(depth==16&&type!=3)&&!((type==0||type==3)&&(depth==1||depth==2||depth==4)))return false;
    // Reject incomplete imports before handing them to the platform decoder.
    // The CRC covers the four type bytes and payload of each PNG chunk.
    static constexpr auto table=[]{
        std::array<std::uint32_t,256> values{};
        for(unsigned i=0;i<256;++i){
            std::uint32_t v=i;
            for(int k=0;k<8;++k)v=(v>>1)^((v&1)?0xedb88320u:0u);
            values[i]=v;
        }
        return values;
    }();
    bool imageData=false,palette=false;
    for(std::size_t i=8; i+12<=data.size();){
        const auto length=u32(i);
        if(length>data.size()-i-12)return false;
        const auto tag=u32(i+4);
        std::uint32_t crc=0xffffffffu;
        for(std::size_t j=i+4;j<i+8+length;++j)crc=table[(crc^byte(j))&255]^(crc>>8);
        if((crc^0xffffffffu)!=u32(i+8+length))return false;
        if(tag==0x49484452u&&i!=8)return false;
        if(tag==0x504c5445u){
            if(imageData||palette||!length||length>768||length%3)return false;
            palette=true;
        }
        if(tag==0x49444154u&&length>0){
            if(type==3&&!palette)return false;
            imageData=true;
        }
        if(tag==0x49454e44u)return imageData&&length==0;
        i+=12+length;
    }
    return false;
}

// Native home coordinates, in a 245-point landscape viewport. At 16:9
// these land on the reference gutters. Wider phones expand both columns.
inline float fullscreenWidth(float w, float h) {
    return std::clamp(w / std::max(1.f, h) * 245.f, 440.f, 720.f);
}
inline float dashboardWidth(float full) { return full - 42.f; }

struct HomeLayout {
    float left, leftWidth, right, rightWidth, railBottom, railTop, bottom, top;
    float profileBottom, menuTop, menuBottom, logTop, welcomeBottom, studioTop;
};

inline HomeLayout homeLayout(float w, float h) {
    const float left = 22.5f, gap = 6.5f, top = h - 36.5f;
    const float lw = std::clamp(w * .265f, 105.5f, 160.f);
    const float right = left + lw + gap;
    return {left, lw, right, w - right - 12.f, top - 122.f, top - 39.5f, 21.f, top,
            top - 38.f, top - 44.f, top - 99.f, top - 105.f, top - 33.f, top - 129.f};
}

struct CarouselGeometry {
    float leftX, centerX, rightX, leftPeek, rightPeek, cardWidth, cardY, cardHeight;
};
inline float railStep(float width) { return width + 5.5f; }
inline CarouselGeometry carouselGeometry(float x, float w, float bottom) {
    const float margin = .6f, card = w * .572f;
    // Leave four extra points of the next card visible, as on the dashboard.
    const float center = x + (w - card) * .5f - 4.f;
    const float next = center + railStep(card);
    const float previousEnd = center - railStep(card) + card;
    return {x + margin, center, next, previousEnd - x - margin,
            x + w - margin - next, card, bottom + 13.5f, 43.5f};
}

inline float fontScale(float requested, float measuredLineHeight) {
    return requested * 1.10f / std::max(1.f, measuredLineHeight);
}
}
