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
inline string keys="Off|A|B|C|D|E|F|G|H|I|J|K|L|M|N|O|P|Q|R|S|T|U|V|W|X|Y|Z|0|1|2|3|4|5|6|7|8|9";
inline bool matches(string const& key,int code){return key.size()==1&&int(key[0])==code;}
} // namespace hypermenu::hx
