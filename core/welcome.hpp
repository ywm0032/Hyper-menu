#pragma once
#include "rail_motion.hpp"
#include <string_view>
namespace hypermenu::hx {
inline constexpr std::string_view greeting="Welcome to Hyper Menu";
enum class TourTopic {Launcher, Practice, Cosmetics, Touches, Formatting, Studio, Editor, Guide, Count};
inline constexpr int guideCount=int(TourTopic::Count);
enum class WelcomeStage {Greeting,Warning,Confirm,Removed,Failed,Guide};
struct WelcomeFlow {
    WelcomeStage stage=WelcomeStage::Greeting;
    bool accepted=false;
    // Build the risk panel behind the greeting without enabling its buttons yet.
    WelcomeStage notice() const {
        return stage==WelcomeStage::Greeting?WelcomeStage::Warning:stage;
    }
    void reveal(){if(stage==WelcomeStage::Greeting)stage=WelcomeStage::Warning;}
    void agree(){if(stage==WelcomeStage::Warning){accepted=true;stage=WelcomeStage::Guide;}}
    void ask(){if(stage==WelcomeStage::Warning)stage=WelcomeStage::Confirm;}
    void cancel(){if(stage==WelcomeStage::Confirm||stage==WelcomeStage::Failed)stage=WelcomeStage::Warning;}
    void outcome(bool ok){if(stage==WelcomeStage::Confirm)stage=ok?WelcomeStage::Removed:WelcomeStage::Failed;}
    bool reading()const{return stage==WelcomeStage::Guide&&accepted;}
    bool resume(bool acknowledged,bool finished,bool replay){
        if(stage!=WelcomeStage::Greeting||!acknowledged||finished||replay)return false;
        reveal();agree();return true;
    }
};
inline float easeGuide(float t){
    t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);
}
// Adjacent letters fade in together. The reveal uses elapsed time, so a
// dropped frame never queues up a backlog of individual letter animations.
inline float letterReveal(float progress,size_t index,size_t count){
    if(progress>=1)return 1;
    if(count<=1)return easeGuide(progress);
    const float span=std::max(.22f,1.8f/float(count));
    return easeGuide((progress-(1-span)*float(index)/float(count-1))/span);
}
struct WelcomeFrame {
    float shade=0,glow=0,rise=0,content=0,title=0,name=0;
    bool ready()const{return content>=1;}
};
inline WelcomeFrame welcomeFrame(float time,size_t characters,bool reduced){
    if(reduced)return {1,1,1,1,1,1};
    constexpr float nameAt=1.78f;
    float duration=std::clamp(characters*.067f,.42f,1.16f);
    float raiseAt=nameAt+duration+.48f;
    auto phase=[&](float start,float span){return std::clamp((time-start)/span,0.f,1.f);};
    return {easeGuide(phase(0,.48f)),easeGuide(phase(.12f,.65f)),easeGuide(phase(raiseAt,.6f)),
        phase(raiseAt+.26f,.6f),phase(.44f,1.16f),phase(nameAt,duration)};
}
struct GuidePages {
    float position=0,origin=0,from=0,elapsed=0;
    float duration=0,slope=0,velocity=0;
    int page=0;
    bool moving=false;
    void select(int index,bool reduced){
        page=std::clamp(index,0,guideCount-1);from=position;elapsed=0;
        const float distance=page-from;
        moving=!reduced&&std::abs(distance)>.0001f;
        if(!moving){position=float(page);velocity=0;return;}
        duration=.22f+.15f*std::min(1.f,std::abs(distance));
        slope=std::clamp(velocity*duration/distance,0.f,2.f);
    }
    // A distant progress-dot jump takes one card width. Do not fly past
    // and instantiate every intermediate page in a fraction of a second.
    bool jumping()const{return moving&&from==std::round(from)&&std::abs(page-from)>1;}
    float offset(int i)const{
        if(!jumping())return i-position;
        if(i!=int(from)&&i!=page)return 2;
        return (i-position)/std::abs(page-from);
    }
    void hold(){origin=position;velocity=0;moving=false;}
    void drag(float dx,float pitch,bool reduced){
        if(reduced||!std::isfinite(dx)||!(pitch>0))return;
        position=std::clamp(origin-dx/pitch,0.f,float(guideCount-1));
    }
    void release(float dx,float dy,float duration,float pitch,bool reduced){
        auto direction=swipeDirection(dx,dy,duration);
        if(!direction||!std::isfinite(dx+dy+pitch+duration)||!(pitch>0)){select(page,reduced);return;}
        int nearest=int(std::round(std::clamp(origin-dx/pitch,0.f,float(guideCount-1))));
        int index=direction>0?std::max(nearest,int(std::floor(origin))+1):std::min(nearest,int(std::ceil(origin))-1);
        velocity=-dx/pitch/std::max(.08f,duration);
        select(index,reduced);
    }
    bool advance(float dt){
        if(!moving||!(dt>0)||!std::isfinite(dt))return false;
        elapsed+=dt;
        float t=std::clamp(elapsed/duration,0.f,1.f);
        // Cubic Hermite motion matches the swipe velocity and lands at rest.
        position=std::lerp(from,float(page),easeGuide(t)+slope*t*(1-t)*(1-t));
        velocity=(page-from)/duration*(1-t)*(6*t+slope*(1-3*t));
        if(t>=1){position=float(page);velocity=0;moving=false;}
        return true;
    }
};
} // namespace hypermenu::hx
