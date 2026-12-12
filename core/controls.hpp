#pragma once
#include "lab.hpp"
namespace hypermenu::hx {
// A row may grow by a few points. Keep a wide control inside its gutter.
inline float pressedScale(float width,float height){
    return 1+std::min({.115f,7.f/std::max(1.f,width),4.f/std::max(1.f,height)});
}
struct Caption { float icon,text; };
inline Caption centreCaption(float icon,float gap,float width){
    return {-(width+gap)*.5f,(icon+gap)*.5f};
}
inline int matchScore(View key,View pattern){
    auto fold=[](View v){string s;for(unsigned char c:v)if(std::isalnum(c))s+=char(std::tolower(c));return s;};
    auto a=fold(key),q=fold(pattern);
    if(q.empty())return 0;
    if(a==q)return 10000;
    if(auto i=a.find(q);i!=string::npos)return 5000-int(i*10+a.size());
    int points=500,start=-1;size_t index=0;
    for(auto c:q){
        auto i=a.find(c,index);
        if(i==string::npos)return -1;
        if(start<0)start=int(i);
        points-=int(i-index)*3;index=i+1;
    }
    return points-start*4-int(a.size());
}
inline bool inSpeedRange(Bag const& a,double progress){
    if(!a.yes("range"))return true;
    auto begin=a.n("from",0,0,100),end=a.n("to",100,0,100);
    return begin<end&&progress>=begin&&(progress<end||(end==100&&progress==100));
}
inline double speedTarget(Bag const& a,double progress){
    return inSpeedRange(a,progress)?a.n("factor",1,.1,4):1.;
}
inline double advanceSpeed(double current,double target,double dt,double duration){
    auto amount=duration<=0?1:1-std::exp(-std::clamp(dt,0.,.5)*4605.17/duration);
    double next=std::lerp(current,target,amount);
    return std::abs(target-next)<.0005?target:next;
}
inline bool matches(string const& key,int code){return key.size()==1&&int(key[0])==code;}
} // namespace hypermenu::hx

namespace hypermenu::hx {
// One state machine per player. Never release a jump owned by the user.
struct ClickCycle {
    double untilEdge=0;
    bool held=false,physical=false;
    void manual(bool down){physical=down;held=false;untilEdge=0;}
    template<class Send>
    void tick(bool active,double dt,double cps,double duty,Send send){
        if(!active||physical){
            if(held)send(false);
            held=false;untilEdge=0;return;
        }
        const double period=1./std::clamp(cps,1.,30.);
        const double fraction=std::clamp(duty,.1,.9);
        untilEdge-=std::clamp(dt,0.,.1);
        for(int i=0;i<8&&untilEdge<=1e-8;++i){
            held=!held;send(held);
            untilEdge+=period*(held?fraction:1-fraction);
        }
        if(untilEdge<0)untilEdge=0;
    }
};
struct FixedClock {
    double backlog=0;
    int take(double dt,double rate){
        if(!std::isfinite(dt)||dt<=0||!std::isfinite(rate)||rate<1)return 0;
        backlog=std::min(backlog+dt,.25);
        int steps=std::min(32,int(std::floor(backlog*rate+1e-8)));
        backlog=std::max(0.,backlog-steps/rate);
        return steps;
    }
};
inline const Fields menuOptions={
    {"uiScale","UI scale",1,.65,1.25,.05},{"dim","Background opacity",.91,0,1,.05},
    {"orbScale","Button scale",1,.65,1.6,.05},{"orbAlpha","Button opacity",1,.2,1,.05},
    {"orbShow","Button visibility","Everywhere","Everywhere|Main and pause|Main only"},flagField("follow","Smooth dragging",true),
    {"key","Menu key","Off",keyChoices},flagField("pop","Pop while held",true),
    flagField("animate","Menu animations",true),flagField("fadeIn","Fade on opening",true),flagField("scaleIn","Scale on opening",true),
    {"slide","Page transition","Left","Left|Right|Up|Down|Scale|Off"},{"duration","Transition (ms)",230,80,650,10},
    flagField("snow","Menu snow"),flagField("suspend","Disable cheats in menu",true),
    {"theme","Theme","Transparent","Transparent|Dark|Gradient|Image"},
    tintField("upper","Top colour","#311044"),tintField("lower","Bottom colour","#080510"),
    flagField("accentOn","Custom accent"),tintField("accent","Accent","#9419EA"),
    {"language","Menu language","English","English|Español|简体中文"},
    flagField("blur","Blur game behind menu")
};
inline const Fields shortcuts={
    flagField("float","Floating shortcuts"),{"size","Scale",1,.65,1.65,.05},
    {"x","Horizontal %",3,0,100,1},{"y","Vertical %",50,0,100,1},
    tintField("tint","Icon colour","#FFFFFF"),tintField("back","Button colour","#8822C8"),
    {"alpha","Opacity",.9,.2,1,.05},flagField("hold","Hold to run"),
    {"restart","Restart key","Off",keyChoices},{"practice","Practice key","Off",keyChoices},
    {"pause","Pause key","Off",keyChoices},{"step","Step key","Off",keyChoices},
    flagField("restartOn","Restart button",true),flagField("practiceOn","Practice button",true),
    flagField("pauseOn","Pause button",true),flagField("speedOn","Speed button",true)
};
inline void setDefaults(Bag& bag,Fields const& fields){for(auto& f:fields)bag.put(f.key,f.initial);}
} // namespace hypermenu::hx
