#pragma once
#include <algorithm>
#include <cmath>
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
}
