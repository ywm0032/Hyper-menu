#pragma once
#include "lab.hpp"
#include <cmath>
#include <cstdio>
namespace hypermenu::hx {
namespace input {
constexpr int slots=16;
constexpr int presetCount=4;
// Bank zero holds the current style. Keep bank one at the original save keys.
inline std::string imagePrefix(int bank){
    if(!bank)return "touch-active-";
    return bank==1?"touch-preset-":"touch-preset-"+std::to_string(bank)+"-";
}
inline std::string presetPrefix(std::string prefix,int bank){
    if(bank>1)prefix+="slot-"+std::to_string(bank)+"-";
    return prefix;
}
constexpr int capacity=128;
constexpr float pi=3.14159265f;
inline constexpr double ringSeconds=3.;
inline constexpr double tapSeconds=.055;
inline constexpr float ringRadius=11.5f,ringSpan=28.f;
inline constexpr int ringSide=160;
// One antialiased annulus per style. The renderer only clips its angle during a hold.
inline std::vector<unsigned char> ringPixels(float width){
    std::vector<unsigned char> pixels(ringSide*ringSide*4,255);
    for(int y=0;y<ringSide;++y)for(int x=0;x<ringSide;++x){
        float radius=std::hypot(x+.5f-ringSide/2,y+.5f-ringSide/2)*ringSpan/ringSide;
        float edge=width*.5f-std::abs(radius-ringRadius);
        pixels[4*(y*ringSide+x)+3]=static_cast<unsigned char>(255*std::clamp(.5f+edge/.32f,0.f,1.f));
    }
    return pixels;
}
enum class Phase {Press,Hold,Release};
enum class Effect {None,Ripple,Pulse,Expand,Shrink,Fade,Bounce};
enum class Shape {Circle,Ring,Rounded,Square,Triangle,Diamond,Hexagon,Star,Crosshair,Image,Custom};
struct Style {
    Shape shape=Shape::Circle;
    TouchOutline custom;
    bool simple,separate,shadow,stateColours,pointers,keys,timer,trail,taper,dots,rainbow,tint;
    int fill,outline,pressed,holding,released,trailColour,timerColour,imageColour;
    int timerStyle,side;
    float size,alpha,stroke,glow,imageScale,imageAngle,fontSize,interval,ringWidth=2;
    float trailWidth,length,life,trailAlpha,smooth,fadeTime,trailGlow,rate,amount;
    Effect press,hold,release;
    unsigned info=0;
    explicit Style(Bag const& bag){
        simple=!bag.yes("advancedTouch");
        if(simple){
            // Keep images, advanced presets and their effects intact underneath.
            ringWidth=float(bag.n("ringWidth",2,1,4));
            fill=outline=pressed=holding=released=trailColour=imageColour=bag.color("color",0xba78ff);
            timer=bag.yes("timer");trail=bag.yes("trail");
            pointers=keys=taper=true;
            separate=shadow=stateColours=dots=rainbow=tint=false;
            press=hold=release=Effect::None;
            size=8;alpha=.86f;stroke=glow=trailGlow=amount=imageAngle=0;
            imageScale=rate=1;interval=float(ringSeconds);
            timerColour=0xffffff;fontSize=10;timerStyle=1;side=0;
            trailWidth=4;length=92;life=.38f;trailAlpha=.72f;smooth=.5f;fadeTime=.24f;
            return;
        }
        // Parse once per settings revision. The frame loop only reads numbers.
        Bag a;
        for(auto const& f:specs[TouchDots].fields)a.put(f.key,f.restored(f.read(bag)));
        auto choice=[&](View k,View list){
            auto choices=split(list);
            auto it=std::find(choices.begin(),choices.end(),a.get(k));
            return it==choices.end()?0:int(it-choices.begin());
        };
        shape=Shape(choice("shape",touchShapes));separate=a.yes("separate");
        custom=TouchOutline(a.get("outlineShape"));
        shadow=a.yes("shadow");stateColours=a.yes("stateColours");pointers=a.yes("pointers");keys=a.yes("keys");
        timer=a.yes("timer");trail=a.yes("trail");taper=a.yes("taper");dots=a.yes("dots");rainbow=a.yes("rainbow");tint=a.yes("tint");
        fill=a.color("color");outline=a.color("outline");pressed=a.color("pressed");holding=a.color("holding");
        released=a.color("released");trailColour=a.color("trailColour");timerColour=a.color("timerColour");imageColour=a.color("imageColour");
        timerStyle=choice("timerStyle",timerModes);side=choice("side",timerSides);
        size=float(a.n("size"));alpha=float(a.n("alpha"));stroke=float(a.n("stroke"));glow=float(a.n("glow"));
        imageScale=float(a.n("imageScale"));imageAngle=float(a.n("imageAngle"));fontSize=float(a.n("fontSize"));interval=float(a.n("interval"));
        trailWidth=float(a.n("trailWidth"));length=float(a.n("length"));life=float(a.n("life"));trailAlpha=float(a.n("trailAlpha"));
        smooth=float(a.n("smooth"));fadeTime=float(a.n("fadeTime"));trailGlow=float(a.n("trailGlow"));
        rate=float(a.n("rate"));amount=float(a.n("amount"));
        press=Effect(choice("pressFx",touchEffects));hold=Effect(choice("holdFx",touchEffects));release=Effect(choice("releaseFx",touchEffects));
        for(unsigned i=0;i<touchTabs[6].size();++i)if(a.yes(touchTabs[6][i].key))info|=1u<<i;
    }
};
struct Point {float x=0,y=0;double t=0;};
inline float distance(Point a,Point b){return std::hypot(a.x-b.x,a.y-b.y);}
inline Point mix(Point a,Point b,float t){
    return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t),std::lerp(a.t,b.t,double(t))};
}
struct Track {
    bool used=false,down=false,key=false,shown=false;
    int id=0;
    unsigned ordinal=0;
    double began=0,ended=0,gap=-1;
    float speed=0;
    Point head{};
    std::array<Point,capacity> points{};
    int count=0,next=0;
    double duration(double now)const{return std::max(0.,(down?now:ended)-began);}
    bool briefTap(double now)const{
        // A down/up pair can arrive in the same input batch. Give just the dot
        // a minimum exposure, even on a late frame. Never replay stale presses.
        return used&&!down&&ended-began<tapSeconds&&
            (now-began<tapSeconds||(!shown&&now-ended<.5));
    }
    float ring(double now)const{
        return down&&std::isfinite(now)?float(std::min(1.,duration(now)/ringSeconds)):0.f;
    }
    int millis(double now)const{return int(std::min(2147483647.,duration(now)*1000+.5));}
    Point at(int i)const{return points[(next-1-i+capacity)%capacity];}
    void push(Point p){points[next]=p;next=(next+1)%capacity;count=std::min(capacity,count+1);}
    void start(int number,bool keyboard,unsigned order,Point p,double interval){
        id=number;key=keyboard;ordinal=order;used=down=true;shown=false;
        began=p.t;ended=0;gap=interval;speed=0;head=p;
        next=count=0;push(p);
    }
    void move(Point p){
        if(!down||p.t<head.t)return;
        double dt=p.t-head.t;
        auto d=distance(head,p);
        if(dt>.00001&&d>.001f)speed=float(std::min(1000000.,d/dt));
        if(distance(at(0),p)>=.35f)push(p);
        head=p;
    }
    void prune(double now,double life){
        while(count&&now-at(count-1).t>life)--count;
    }
};
struct Tracks {
    std::array<Track,slots> list{};
    unsigned presses=0;
    double previous=-1;
    int held=0;
    void clear(){
        for(auto& t:list)t.used=t.down=false;
        held=0;presses=0;previous=-1;
    }
    Track* find(int id,bool key){
        for(auto& t:list)if(t.used&&t.down&&t.id==id&&t.key==key)return &t;
        return nullptr;
    }
    static bool valid(Point p){
        return std::isfinite(p.t)&&p.t>=0&&std::abs(p.x)<100000&&std::abs(p.y)<100000;
    }
    Track* begin(int id,bool key,Point p){
        if(!valid(p)||find(id,key))return nullptr;
        Track* slot=nullptr;
        for(auto& t:list){
            if(!t.used){slot=&t;break;}
            if(!t.down&&(!slot||slot->ended>t.ended))slot=&t;
        }
        if(!slot)return nullptr;
        slot->start(id,key,++presses,p,previous<0?-1:std::max(0.,p.t-previous));
        previous=p.t;++held;return slot;
    }
    bool move(int id,bool key,Point p){
        auto t=find(id,key);
        if(!t||!valid(p))return false;
        t->move(p);return true;
    }
    bool release(int id,bool key,double now,bool cancel=false){
        auto t=find(id,key);if(!t)return false;
        t->down=false;--held;t->ended=std::isfinite(now)?std::max(now,t->head.t):t->head.t;
        if(cancel)t->used=false;
        return true;
    }
    bool prune(double now,Style const& style,bool reduced){
        bool active=false;
        for(auto& t:list)if(t.used){
            t.prune(now,style.life);
            auto end=reduced||style.release==Effect::None?0:.32/style.rate;
            if(!t.down&&now-t.ended>=end&&(!style.trail||t.count<2)&&
                !(style.simple&&t.briefTap(now)))t.used=false;
            active|=t.used;
        }
        return active;
    }
};
struct Pose {
    float scale=1,alpha=1,wave=0;
    Phase phase=Phase::Press;
    int colour=0;
};
inline Pose pose(Track const& t,Style const& s,double now,bool reduced){
    Pose p;
    double age=t.duration(now)*s.rate;
    p.phase=!t.down?Phase::Release:age<.16?Phase::Press:Phase::Hold;
    p.colour=!s.stateColours?s.fill:p.phase==Phase::Press?s.pressed:p.phase==Phase::Hold?s.holding:s.released;
    if(s.simple&&t.briefTap(now))return p;
    auto effect=p.phase==Phase::Press?s.press:t.down?s.hold:s.release;
    float u=t.down?(p.phase==Phase::Press?float(age/.16):float(std::fmod((age-.16)*1.2,1.))):
        std::clamp(float((now-t.ended)*s.rate/.32),0.f,1.f);
    if(!t.down&&(reduced||effect==Effect::None||u>=1)){p.alpha=0;return p;}
    if(reduced||effect==Effect::None||s.amount<=0)return p;
    // A time just below the phase boundary can round to float(1).
    // Keep sin(float(pi)) from pushing a fade above full opacity.
    auto progress=t.down?std::max(0.f,std::sin(u*pi)):u;
    auto cycle=.5f-.5f*std::cos(2*pi*u);
    switch(effect){
        case Effect::Ripple:p.wave=u;break;
        case Effect::Pulse:p.scale+=cycle*.25f*s.amount;break;
        case Effect::Expand:p.scale+=progress*.55f*s.amount;break;
        case Effect::Shrink:p.scale-=progress*.62f*s.amount;break;
        case Effect::Fade:p.alpha*=1.f-progress*s.amount;break;
        case Effect::Bounce:p.scale+=std::abs(std::sin(2*pi*u))*(1-u)*.62f*s.amount;break;
        default:break;
    }
    if(!t.down)p.alpha*=1.f-u*u;
    return p;
}
inline void timeText(char* buf,size_t n,int ms,bool seconds){
    if(seconds)std::snprintf(buf,n,"%d.%03d s",ms/1000,ms%1000);
    else std::snprintf(buf,n,"%d ms",ms);
}
template<class Draw>
inline void trailSegments(Track const& t,Style const& s,double now,Draw draw){
    if(t.count<2||!s.trail||t.key)return;
    Point from=t.head;
    float travelled=0;
    for(int i=1;i<t.count;++i){
        auto to=t.at(i);
        if(i+1<t.count)to=mix(to,mix(t.at(i-1),t.at(i+1),.5f),s.smooth*.65f);
        auto length=distance(from,to);
        if(length<.01f)continue;
        if(travelled+length>s.length){to=mix(from,to,(s.length-travelled)/length);length=s.length-travelled;}
        float fraction=travelled/s.length;
        float width=s.trailWidth*(s.taper?std::max(.07f,1-fraction):1);
        float alpha=s.trailAlpha;
        if(s.fadeTime>0){
            auto remaining=float(s.life-(now-to.t));
            if(!t.down)remaining=std::min(remaining,float(s.fadeTime-(now-t.ended)));
            alpha*=std::clamp(remaining/std::min(s.life,s.fadeTime),0.f,1.f);
        }
        if(alpha>.003f&&length>.01f)draw(from,to,width,alpha,travelled);
        travelled+=length;from=to;
        if(travelled>=s.length)break;
    }
}
inline int rainbow(float f){
    f=6.f*(f-std::floor(f));int i=int(f);float t=f-i;
    int high=255,low=79,up=int(79+176*t),down=334-up;
    const int cols[][3]={{high,up,low},{down,high,low},{low,high,up},{low,down,high},{up,low,high},{high,low,down}};
    auto c=cols[i%6];return (c[0]<<16)|(c[1]<<8)|c[2];
}
} // namespace input
} // namespace hypermenu::hx
