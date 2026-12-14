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
inline size_t prefixLength(std::string_view value,size_t count){
    size_t i=0;
    while(i<value.size()&&count--){
        ++i;
        while(i<value.size()&&(value[i]&0xc0)==0x80)++i;
    }
    return i;
}
struct WelcomeFrame {
    float shade=0,glow=0,rise=0,content=0;
    size_t title=0,name=0;
    bool ready()const{return content>=1;}
};
inline WelcomeFrame welcomeFrame(float time,size_t characters,bool reduced){
    if(reduced)return {1,1,1,1,greeting.size(),characters};
    float nameAt=.57f+greeting.size()*.052f+.55f;
    float duration=std::clamp(characters*.074f,.25f,1.3f);
    float raiseAt=nameAt+duration+.42f;
    auto typed=[&](float t,float span,size_t n){
        return size_t(std::clamp(t/span,0.f,1.f)*n);
    };
    return {easeGuide(time/.46f),easeGuide((time-.16f)/.56f),easeGuide((time-raiseAt)/.62f),
        easeGuide((time-raiseAt-.18f)/.48f),typed(time-.57f,greeting.size()*.052f,greeting.size()),typed(time-nameAt,duration,characters)};
}
struct GuidePages {
    float position=0,origin=0,from=0,elapsed=0;
    int page=0;
    bool moving=false;
    void select(int index,bool reduced){
        page=std::clamp(index,0,guideCount-1);from=position;elapsed=0;
        moving=!reduced&&float(page)!=position;
        if(!moving)position=float(page);
    }
    void hold(){origin=position;moving=false;}
    void drag(float dx,float pitch,bool reduced){
        if(reduced||!std::isfinite(dx)||!(pitch>0))return;
        position=std::clamp(origin-dx/pitch,0.f,float(guideCount-1));
    }
    void release(float dx,float dy,float duration,float pitch,bool reduced){
        auto direction=swipeDirection(dx,dy,duration);
        if(!direction||!std::isfinite(dx+dy+pitch+duration)||!(pitch>0)){select(page,reduced);return;}
        int nearest=int(std::round(std::clamp(origin-dx/pitch,0.f,float(guideCount-1))));
        int index=direction>0?std::max(nearest,int(std::floor(origin))+1):std::min(nearest,int(std::ceil(origin))-1);
        select(index,reduced);
    }
    bool advance(float dt){
        if(!moving||!(dt>0)||!std::isfinite(dt))return false;
        elapsed+=dt;
        float t=std::clamp(elapsed/.32f,0.f,1.f);
        position=std::lerp(from,float(page),1-(1-t)*(1-t)*(1-t));
        if(t>=1){position=float(page);moving=false;}
        return true;
    }
};
} // namespace hypermenu::hx
