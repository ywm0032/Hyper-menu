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
struct BoxHistory:History<BoxSample,60>{
    double next=0;
    void reset(){clear();next=0;}
    void observe(BoxSample const& b,double dt){
        if(!b.outer.valid()||!b.inner.valid()||!std::isfinite(b.time))return;
        if(size){
            auto const& last=recent(0);
            if(b.time<last.time||std::hypot(b.outer.x-last.outer.x,b.outer.y-last.outer.y)>200)reset();
            else if(b.time<=last.time||b.time+1e-7<next)return;
        }
        push(b);
        next=std::max(next+dt,b.time+dt*.5);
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
