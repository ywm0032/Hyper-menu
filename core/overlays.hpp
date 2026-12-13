#pragma once
#include "lab.hpp"
namespace hypermenu::hx {
struct RectSample {
    float x=0,y=0,w=0,h=0;
    bool valid()const{
        return std::isfinite(x)&&std::isfinite(y)&&w>.1f&&h>.1f&&w<5000&&h<5000;
    }
};
struct BoxSample {
    RectSample outer,inner;
    float rotation=0;
    int state=0;
    double time=0;
    void normalise(float x,float y,float vehicle){
        if(!outer.valid()){
            float size=30*std::clamp(vehicle,.1f,4.f);
            outer={x,y,size,size};
        }
        // Some transitions return the unscaled rectangle or an empty one.
        if(!inner.valid()||inner.w>=outer.w||inner.h>=outer.h||
           inner.w<outer.w*.1f||inner.h<outer.h*.1f||
           std::abs(inner.x-outer.x)>outer.w*.5f||std::abs(inner.y-outer.y)>outer.h*.5f)
            inner={outer.x,outer.y,outer.w*.3f,outer.h*.3f};
    }
};
template<typename T,size_t N> struct History {
    std::array<T,N> samples{};
    size_t size=0,head=0;
    void clear(){size=head=0;}
    void push(T const& sample){
        samples[head]=sample;head=(head+1)%N;size=std::min(size+1,N);
    }
    T const& recent(size_t i)const{return samples[(head+N-1-i)%N];}
};
inline constexpr int maxBoxSamples=144;
struct BoxHistory:History<BoxSample,maxBoxSamples>{
    double next=0;
    BoxSample previous{};
    void reset(){clear();next=0;previous={};}
    void observe(BoxSample const& b,double dt){
        if(!b.outer.valid()||!b.inner.valid()||!std::isfinite(b.time))return;
        dt=std::clamp(dt,.004,.1);
        auto const& a=previous;
        double elapsed=b.time-a.time;
        if(size){
            float distance=std::hypot(b.outer.x-a.outer.x,b.outer.y-a.outer.y);
            if(elapsed<0||elapsed>.16||distance>std::min(200.,12+elapsed*1800))reset();
            else if(!elapsed)return;
        }
        if(!size){
            push(b);previous=b;next=b.time+dt;return;
        }
        // Keep the same spacing at 30, 60 and 240 Hz. Intermediate samples
        // are visual only. Never blend across portals, stalls or size changes.
        bool resized=std::abs(a.outer.w-b.outer.w)>.1f||std::abs(a.outer.h-b.outer.h)>.1f||
                     std::abs(a.inner.w-b.inner.w)>.1f||std::abs(a.inner.h-b.inner.h)>.1f;
        if(resized){push(b);next=b.time+dt;}
        else for(int i=0;i<41&&next<=b.time+1e-7;++i,next+=dt){
            float t=float(std::clamp((next-a.time)/elapsed,0.,1.));
            auto mix=[&](RectSample const& p,RectSample const& q){
                return RectSample{std::lerp(p.x,q.x,t),std::lerp(p.y,q.y,t),q.w,q.h};
            };
            BoxSample sample=b;sample.time=next;
            sample.outer=mix(a.outer,b.outer);sample.inner=mix(a.inner,b.inner);
            sample.rotation=a.rotation+std::remainder(b.rotation-a.rotation,6.28318531f)*t;
            if(t<.5f)sample.state=a.state;
            push(sample);
        }
        previous=b;
    }
};
struct InputMark {float x=0,y=0;double time=0;bool down=false;};
struct OverlayHistory {
    std::array<BoxHistory,2> boxes;
    std::array<History<InputMark,64>,2> marks;
    double high=0;
    void reset(){
        for(auto& h:boxes)h.reset();
        for(auto& h:marks)h.clear();
        high=0;
    }
    int milestone(double progress,int first,int every){
        if(!std::isfinite(progress)||progress<=high||first<1||every<=0)return 0;
        double previous=high;high=progress;
        if(progress<first||progress>=100)return 0;
        int crossed=first+int((progress-first)/every)*every;
        return crossed>previous?crossed:0;
    }
};
} // namespace hypermenu::hx
